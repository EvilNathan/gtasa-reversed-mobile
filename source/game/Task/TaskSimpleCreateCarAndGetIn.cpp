#include "TaskSimpleCreateCarAndGetIn.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed/CEntity: +0x08 simple-transform position, +0x18
//   matrix* (position at +0x30), +0x32 model index (int16).
// - CVehicle/CEntity: +0x28 flags word (0x40004 tested).
// - CModelInfo: ms_modelInfoPtrs[model] +0x30 col-model*,
//   col-model +0x24 float radius (INFERENSI name, same
//   offsets as Population.cpp ColRadius).
// - CStreamingInfo: stride 0x14, m_status byte at +0x10.
// - CPool: +0x00 storage*, +0x08 flags*; vehicle stride
//   0xC68 (magic division in the original).
// - CTaskSimpleStandStill (0x28) and
//   CTaskSimpleCarSetPedInAsDriver (0x38, byte +0x30 set to
//   1 before ProcessPed) are stack objects built through
//   their out-of-line ctor/dtor; the original inlined both
//   (including the RegisterReference/CleanUpOldReference
//   pair inside the SetPedInAsDriver ctor/dtor), which the
//   out-of-line bodies reproduce exactly (TERAMATI).

namespace {

extern "C" {
void ExtStandStillCtor(void* self, int32 duration, bool forever,
                       bool tillStopped, float idleBlendDelta)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
bool ExtStandStillProcessPed(void* self, CPed* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
void ExtSetPedInAsDriverCtor(void* self, CVehicle* vehicle,
                             void* lineUp)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCar");
bool ExtSetPedInAsDriverProcessPed(void* self, CPed* ped)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed");
void ExtSetPedInAsDriverDtor(void* self)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev");
CVehicle* ExtCreateCarForScript(int32 model, CVector pos,
                                uint8 addToMissionCleanup)
    asm("_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
bool ExtIsSphereVisible(void* camera, const CVector& centre,
                        float radius)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
bool ExtIsPositionClearForPed(const CVector& pos, float radius,
                              int32 maxEntities, CEntity** entities,
                              uint8 a, uint8 b, uint8 c)
    asm("_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfi"
        "PP7CEntityhhh");
void ExtCleanUpThisVehicle(CVehicle* vehicle)
    asm("_ZN11CTheScripts18CleanUpThisVehicleEP8CVehicle");
void ExtRemoveEntityFromList(void* cleanup, int32 id, uint8 type)
    asm("_ZN15CMissionCleanup20RemoveEntityFromListEih");

extern char theCamera[] asm("TheCamera");
extern uint8 streamingInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern char missionCleanUp[] asm("_ZN11CTheScripts14MissionCleanUpE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// CleanUpThisVehicle, then remove the pool handle
// (index<<8 | flag byte) from the mission cleanup list as
// type 1. Shared by the dtor and ProcessPed (TERAMATI).
void CleanupVehicle(CVehicle* vehicle) {
    ExtCleanUpThisVehicle(vehicle);
    char* objects = At<char*>(vehiclePool, 0x0);
    uint8* flags = At<uint8*>(vehiclePool, 0x8);
    const int32 index = static_cast<int32>(
        (reinterpret_cast<char*>(vehicle) - objects) / 0xC68);
    ExtRemoveEntityFromList(missionCleanUp, (index << 8) | flags[index],
                            1);
}

using Self = CTaskSimpleCreateCarAndGetIn;

} // namespace

Self::CTaskSimpleCreateCarAndGetIn(const CVector& vPedPos,
                                   int32 iDesiredCarModel)
    : m_vPedPos(vPedPos), m_iDesiredCarModel(iDesiredCarModel),
      m_pVehicle(nullptr) {
    // Timer zeroed field by field; m_vPos and the timer pad
    // bytes 0x3E..0x3F stay untouched (quirk, TERAMATI).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

Self::~CTaskSimpleCreateCarAndGetIn() {
    if (m_pVehicle)
        CleanupVehicle(m_pVehicle);
}

CTask* Self::Clone() const {
    // Only the ctor arguments are copied; m_pVehicle, m_vPos
    // and the timer start fresh (quirk, TERAMATI).
    return new Self(m_vPedPos, m_iDesiredCarModel);
}

int32 Self::GetTaskType() const { return 832; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    bool found; // written by FindNodeCoorsForScript (INFERENSI)
    const CNodeAddress node = ThePaths.FindNodeClosestToCoors(
        m_vPedPos, 0, 999999.875f, true, true, false, false, false);
    const CVector pos = ThePaths.FindNodeCoorsForScript(node, &found);
    if (!found) {
        if (!m_timer.m_bIsActive) {
            m_timer.m_bIsActive = 1;
            m_timer.m_iStartTime =
                static_cast<int32>(timeInMilliseconds);
            m_timer.m_iDuration = 2000;
        }
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime =
                static_cast<int32>(timeInMilliseconds);
        }
        return static_cast<uint32>(m_timer.m_iDuration +
                                   m_timer.m_iStartTime) <=
               timeInMilliseconds;
    }

    m_timer.m_bIsActive = 0;
    m_vPos = pos;
    if (!m_pVehicle) {
        if (ExtIsSphereVisible(theCamera, m_vPos, 3.0f))
            return true;
        void* matrix = At<void*>(ped, 0x18);
        const CVector* pedPos = reinterpret_cast<const CVector*>(
            matrix ? static_cast<char*>(matrix) + 0x30
                   : reinterpret_cast<char*>(ped) + 0x8);
        void* colModel =
            At<void*>(modelInfoPtrs[At<int16>(ped, 0x32)], 0x30);
        if (ExtIsSphereVisible(theCamera, *pedPos,
                               At<float>(colModel, 0x24)))
            return true;
        if (!ExtIsPositionClearForPed(*pedPos, 3.0f, -1, nullptr, 1,
                                      1, 1))
            return true;
    }

    alignas(8) char standStill[0x28];
    ExtStandStillCtor(standStill, 0, false, false, 8.0f);
    ExtStandStillProcessPed(standStill, ped);
    bool result;
    if (streamingInfoForModel[m_iDesiredCarModel * 0x14 + 0x10] !=
        1) {
        ExtRequestModel(m_iDesiredCarModel, 12);
        result = false;
    } else {
        if (!m_pVehicle) {
            m_pVehicle =
                ExtCreateCarForScript(m_iDesiredCarModel, m_vPos, 1);
            alignas(8) char setPedIn[0x38];
            ExtSetPedInAsDriverCtor(setPedIn, m_pVehicle, nullptr);
            At<uint8>(setPedIn, 0x30) = 1;
            ExtSetPedInAsDriverProcessPed(setPedIn, ped);
            ExtSetPedInAsDriverDtor(setPedIn);
        }
        if (At<uint32>(m_pVehicle, 0x28) & 0x40004) {
            result = false;
        } else {
            CleanupVehicle(m_pVehicle);
            m_pVehicle = nullptr;
            result = true;
        }
    }
    ExtStandStillDtor(standStill);
    return result;
}
