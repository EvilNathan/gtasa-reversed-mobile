#include "StuckCarCheck.h"

#include <cmath>
#include <cstddef>

#include "../Core/Camera.h"   // CCamera/TheCamera, CEntity, CMatrix
#include "../Core/PathFind.h" // CPathFind/ThePaths, CNodeAddress
#include "../Core/Pools.h"    // CPools::ms_pVehiclePool
#include "../Core/Timer.h"    // CTimer::m_snTimeInMilliseconds

// Reimplemented from arm64 disassembly of the locked target build:
//   Init 0x3F0950, ResetArrayElement 0x3F0EBC,
//   AttemptToWarpVehicle 0x3F0EF4, Process 0x3F0FF4,
//   AddCarToCheck 0x3F1470, RemoveCarFromCheck 0x3F164C,
//   HasCarBeenStuckForAWhile 0x3F169C, ClearStuckFlagForCar
//   0x3F17F8, IsCarInStuckCarArray 0x3F18FC.
// Externals (TERAMATI via PLT/GOT relocations): TheCamera +
// CCamera::IsSphereVisible (0x3C0430), CWorld::
// FindMissionEntitiesIntersectingCube (0x50EB50), CCarCtrl::
// SetCoordsOfScriptCar (0x3B0000), CMatrix::SetRotateZOnly
// (0x537958), CEntity::GetBoundCentre (0x4CB9F8), ThePaths +
// CPathFind::FindNthNodeClosestToCoors (0x3DDF14),
// FindNodeCoorsForScript (0x3DFA3C / 0x3DFC10),
// FindNodeOrientationForCarPlacement (0x3DEDD4),
// CPools::ms_pVehiclePool, CTimer::m_snTimeInMilliseconds,
// CModelInfo::ms_modelInfoPtrs, and CVehicle vtable slot 58
// CanPedStepOutCar (slot order in Vehicles/Vehicle.h).
//
// Integration conflicts (do not edit those files from here):
// Vehicles/Vehicle.h, Core/World.h and Vehicles/CarCtrl.h cannot
// be included next to Core/Pools.h + Core/PathFind.h + Core/
// Camera.h (placeholder CPools/CNodeAddress/CCamera redefinitions
// in Collision/ColModel.h, CarCtrl.h, ModelInfo/BaseModelInfo.h),
// so FindMissionEntitiesIntersectingCube, SetCoordsOfScriptCar
// and ms_modelInfoPtrs are reached by asm label with their
// canonical signatures, and CVehicle fields past CEntity are
// reached by raw offset (canonical offsets in Vehicles/
// Vehicle.h, Automobile.h, Bike.h). Dedupe when those headers
// can coexist.
//
// Quirks kept (TERAMATI):
// - Reset/Init/Remove never write the 0x22..0x23 tail padding.
// - Pool lookup is inlined everywhere: handle>>8 indexes the
//   flag bytes, low byte must match, storage stride 0xC68
//   (sizeof CPlane). No pool/size null checks.
// - AddCarToCheck does not check for duplicates; Remove and
//   ClearStuckFlag act on every match, HasCarBeenStuckForAWhile
//   only on the first. carId -1 matches empty slots in
//   Remove/Has/Clear/Is.
// - Process reads the timer once for all 16 slots; a driverless
//   car just refreshes LastPos/LastChecked and is never marked
//   stuck. The stuck test is unsigned (timer > LastChecked +
//   CheckTime) and bStuck is dist < StuckRadius (NaN -> 0).
// - Upside-down test dereferences m_pMat with no null check,
//   and zz < 0 alone is enough (contact wheels only gate the
//   0 <= zz < 0.3 band; NaN zz never warps).
// - Warp happens only while the car is NOT sphere-visible.
// - NumberOfNodesToCheck < 0 warps via the AutoPilot nodes in
//   one attempt, result ignored; > 0 tries that many nearest
//   nodes, re-reading the vehicle position each attempt.

// CWorld::FindMissionEntitiesIntersectingCube (Core/World.h).
void FindMissionEntitiesIntersectingCube(const CVector& min,
                                         const CVector& max,
                                         int16* count, int16 maxCount,
                                         CEntity** entities,
                                         bool vehicles, bool peds,
                                         bool objects)
    asm("_ZN6CWorld35FindMissionEntitiesIntersectingCubeERK7CVectorS2_PssPP7CEntitybbb");
// CCarCtrl::SetCoordsOfScriptCar (Vehicles/CarCtrl.h).
void SetCoordsOfScriptCar(CVehicle* vehicle, float x, float y,
                          float z, uint8 clearOrientation,
                          uint8 addOffset)
    asm("_ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh");
// CModelInfo::ms_modelInfoPtrs (ModelInfo/ModelInfo.h).
extern void* ModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

namespace {

template <typename T>
T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// Inlined CPools::GetVehicle: nullptr on flag mismatch. The
// caller guarantees carId >= 0 (sign bit checked first).
CVehicle* VehicleFromHandle(int32 carId) {
    CVehiclePool* pool = CPools::ms_pVehiclePool;
    const uint32 index = static_cast<uint32>(carId) >> 8;
    if (pool->m_aFlags[index] != (carId & 0xFF))
        return nullptr;
    return reinterpret_cast<CVehicle*>(
        reinterpret_cast<char*>(pool->m_aStorage) + index * 0xC68);
}

CEntity* AsEntity(CVehicle* vehicle) {
    return reinterpret_cast<CEntity*>(vehicle);
}

} // namespace

// 0x3F0EBC. No bounds check on index.
void CStuckCarCheck::ResetArrayElement(uint16 index) {
    stuck_car_data& data = Cars[index];
    data.CarID = -1;
    data.LastPos = CVector(-5000.0f, -5000.0f, -5000.0f);
    data.LastChecked = -1;
    data.StuckRadius = 0.0f;
    data.CheckTime = 0;
    data.bStuck = 0;
    data.bWarpCar = 0;
    data.bWarpIfStuckFlag = 0;
    data.bWarpIfUpsideDownFlag = 0;
    data.bWarpIfInWaterFlag = 0;
    data.NumberOfNodesToCheck = 0;
}

// 0x3F0950.
void CStuckCarCheck::Init() {
    for (uint16 i = 0; i < 16; ++i)
        ResetArrayElement(i);
}

// 0x3F0EF4.
bool CStuckCarCheck::AttemptToWarpVehicle(CVehicle* vehicle,
                                          CVector& warpPos,
                                          float heading) {
    if (TheCamera.IsSphereVisible(warpPos, 4.0f))
        return false;
    const CVector min(warpPos.x - 4.0f, warpPos.y - 4.0f,
                      warpPos.z - 4.0f);
    const CVector max(warpPos.x + 4.0f, warpPos.y + 4.0f,
                      warpPos.z + 4.0f);
    int16 count; // uninitialised in the original; callee sets it
    FindMissionEntitiesIntersectingCube(min, max, &count, 2, nullptr,
                                        true, true, true);
    if (count != 0)
        return false;
    SetCoordsOfScriptCar(vehicle, warpPos.x, warpPos.y, warpPos.z,
                         1, 1);
    // heading degrees -> radians: fmul by pi (0x40490FDB), fdiv 180.
    const float headingRad = heading * 3.1415927f / 180.0f;
    CEntity* entity = AsEntity(vehicle);
    if (entity->m_pMat)
        entity->m_pMat->SetRotateZOnly(headingRad);
    else
        entity->m_transform.m_heading = headingRad;
    return true;
}

// 0x3F0FF4.
void CStuckCarCheck::Process() {
    const uint32 timer = CTimer::m_snTimeInMilliseconds;
    for (uint16 i = 0; i < 16; ++i) {
        stuck_car_data& data = Cars[i];
        if (data.CarID < 0)
            continue;
        CVehicle* vehicle = VehicleFromHandle(data.CarID);
        if (!vehicle) {
            ResetArrayElement(i);
            continue;
        }
        CEntity* entity = AsEntity(vehicle);
        if (!At<void*>(vehicle, 0x5A0)) { // CVehicle::pDriver
            data.LastPos = entity->GetPosition();
            data.LastChecked = static_cast<int32>(timer);
            continue;
        }
        if (timer > static_cast<uint32>(data.LastChecked +
                                         data.CheckTime)) {
            const CVector pos = entity->GetPosition();
            const float dx = pos.x - data.LastPos.x;
            const float dy = pos.y - data.LastPos.y;
            const float dz = pos.z - data.LastPos.z;
            // fmadd order: dx*dx + dy*dy, then + dz*dz.
            const float dist = std::sqrt(
                std::fma(dx, dx, dy * dy) + dz * dz);
            data.bStuck = dist < data.StuckRadius ? 1 : 0;
            data.LastPos = pos;
            data.LastChecked = static_cast<int32>(timer);
        }
        if (!data.bWarpCar)
            continue;
        bool warp = false;
        if (data.bWarpIfStuckFlag)
            warp = data.bStuck != 0;
        if (data.bWarpIfUpsideDownFlag) {
            const int32 type = At<int32>(vehicle, 0x734);
            uint8 contactWheels = 0;
            if (type == 9) // CBike::nNoOfContactWheels
                contactWheels = At<uint8>(vehicle, 0xA08);
            else if (type == 0) // CAutomobile::nNoOfContactWheels
                contactWheels = At<uint8>(vehicle, 0xB94);
            const float zz = entity->m_pMat->zz; // no null check
            if (zz < 0.0f || (zz < 0.3f && contactWheels < 4)) {
                // Vtable slot 58: CVehicle::CanPedStepOutCar.
                void** vtable = At<void**>(vehicle, 0);
                if (reinterpret_cast<bool (*)(CVehicle*, bool)>(
                        vtable[58])(vehicle, false))
                    warp = true;
            }
        }
        if (data.bWarpIfInWaterFlag) {
            // CPhysical::m_nPhysicalFlags bit 8 = bIsInWater.
            if (!warp && !(At<uint32>(vehicle, 0x64) & 0x100))
                continue;
        } else if (!warp) {
            continue;
        }
        const CVector boundCentre = entity->GetBoundCentre();
        void* modelInfo = ModelInfoPtrs[entity->m_nModelIndex];
        void* colModel = At<void*>(modelInfo, 0x30);
        const float radius = At<float>(colModel, 0x24);
        if (TheCamera.IsSphereVisible(boundCentre, radius))
            continue;
        if (data.NumberOfNodesToCheck < 0) {
            bool found; // uninitialised in the original
            float heading;
            CVector warpPos = ThePaths.FindNodeCoorsForScript(
                At<CNodeAddress>(vehicle, 0x4C0), // AutoPilot.OldNode
                At<CNodeAddress>(vehicle, 0x4C4), // AutoPilot.NewNode
                &heading, &found);
            if (found)
                AttemptToWarpVehicle(vehicle, warpPos, heading);
        } else if (data.NumberOfNodesToCheck > 0) {
            for (int32 attempt = 0;; ++attempt) {
                CNodeAddress node =
                    ThePaths.FindNthNodeClosestToCoors(
                        entity->GetPosition(), 0, 999999.875f, false,
                        true, attempt & 0xFF, false, false, nullptr);
                bool found; // uninitialised in the original
                CVector warpPos =
                    ThePaths.FindNodeCoorsForScript(node, &found);
                if (found) {
                    const float heading =
                        ThePaths.FindNodeOrientationForCarPlacement(
                            node);
                    if (AttemptToWarpVehicle(vehicle, warpPos,
                                             heading))
                        break;
                }
                if (!(((attempt + 1) & 0xFF) <
                      data.NumberOfNodesToCheck))
                    break;
            }
        }
    }
}

// 0x3F1470.
void CStuckCarCheck::AddCarToCheck(int32 carId, float stuckRadius,
                                   uint32 checkTime, uint8 warpCar,
                                   uint8 warpIfStuck,
                                   uint8 warpIfUpsideDown,
                                   uint8 warpIfInWater,
                                   int8 numberOfNodesToCheck) {
    if (carId < 0)
        return;
    CVehicle* vehicle = VehicleFromHandle(carId);
    if (!vehicle)
        return;
    for (auto& data : Cars) {
        if (data.CarID >= 0)
            continue;
        data.CarID = carId;
        data.LastPos = AsEntity(vehicle)->GetPosition();
        data.LastChecked =
            static_cast<int32>(CTimer::m_snTimeInMilliseconds);
        data.StuckRadius = stuckRadius;
        data.CheckTime = static_cast<int32>(checkTime);
        data.bStuck = 0;
        data.bWarpCar = warpCar;
        data.bWarpIfStuckFlag = warpIfStuck;
        data.bWarpIfUpsideDownFlag = warpIfUpsideDown;
        data.bWarpIfInWaterFlag = warpIfInWater;
        data.NumberOfNodesToCheck = numberOfNodesToCheck;
        return;
    }
}

// 0x3F164C. Every matching slot, duplicates included.
void CStuckCarCheck::RemoveCarFromCheck(int32 carId) {
    for (uint16 i = 0; i < 16; ++i)
        if (Cars[i].CarID == carId)
            ResetArrayElement(i);
}

// 0x3F169C. First match only.
uint8 CStuckCarCheck::HasCarBeenStuckForAWhile(int32 carId) {
    for (auto& data : Cars)
        if (data.CarID == carId)
            return data.bStuck != 0 ? 1 : 0;
    return 0;
}

// 0x3F17F8. Every matching slot.
void CStuckCarCheck::ClearStuckFlagForCar(int32 carId) {
    for (auto& data : Cars)
        if (data.CarID == carId)
            data.bStuck = 0;
}

// 0x3F18FC.
uint8 CStuckCarCheck::IsCarInStuckCarArray(int32 carId) {
    for (auto& data : Cars)
        if (data.CarID == carId)
            return 1;
    return 0;
}
