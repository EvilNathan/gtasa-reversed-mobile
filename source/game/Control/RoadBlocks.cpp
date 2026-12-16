#include "RoadBlocks.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

#include "../Core/FileMgr.h"    // CFileMgr::OpenFile/CloseFile
#include "../Core/FireManager.h" // CFireManager/CFire
#include "../Core/GangWars.h"   // CZoneInfo
#include "../Core/PathFind.h"   // CPathFind/ThePaths, CPathNode
#include "../Core/Streaming.h"  // CStreaming, CStreamingInfo
#include "../Core/Timer.h"      // CTimer
#include "../Core/Wanted.h"     // CWanted
#include "../Core/World.h"      // CWorld, CEntity, CColPoint
#include "../Maths/Maths.h"     // Multiply3x3, operator*(CMatrix, CVector)
#include "../Maths/Matrix.h"    // CMatrix
#include "../Peds/PopCycle.h"   // CPopCycle::m_pCurrZoneInfo
#include "../Peds/Population.h" // CPopulation::PickRiotRoadBlockCar
#include "../Vehicles/DamageMgr.h" // CDamageManager, eDoors

// Reimplemented from arm64 disassembly of the locked target build:
//   Init 0x3ED354, ClearScriptRoadBlocks 0x3ED418,
//   GenerateRoadBlocks 0x3ED464, GetRoadBlockNodeInfo 0x3EDCA4,
//   CreateRoadBlockBetween2Points 0x3EDDE4,
//   GenerateRoadBlockPedsForCar 0x3EEAF0,
//   ClearSpaceForRoadBlockObject 0x3EF280,
//   RegisterScriptRoadBlock 0x3EF3C0.
// Status: reversed, NOT verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Headers that cannot coexist with the ones above (placeholder
// CNodeAddress/CPools/CObject/CPed/CVehicle/CWorld redefinitions
// in Vehicles/CarCtrl.h, Vehicles/Automobile.h, Objects/Object.h,
// Peds/Ped.h, ModelInfo/ModelInfo.h, Renderer/
// VisibilityPlugins.h) are not included; those externals are
// reached by asm label with their canonical signatures and
// fields by raw offset (canonical offsets in the owning
// headers, cited at each use). Dedupe when they can coexist.
//
// Quirks kept (TERAMATI), per function below and in the header:
// - Init never checks the roadblox.dat handle; NumRoadBlocks and
//   the full 325-node table are read unconditionally.
// - GenerateRoadBlocks re-reads NumRoadBlocks every iteration,
//   calls FindPlayerCoors twice per node, and declares two
//   CMatrix locals (OurMat/OurMat2, DWARF) that are never used
//   beyond construction/destruction in this build.
// - CreateRoadBlockBetween2Points: gang/rhino cars never face
//   the player and consume no rand() for orientation; the
//   AlongLine step adds an extra CarWidth/2 per car (see code).
// - GenerateRoadBlockPedsForCar calls FindPlayerVehicle twice
//   and discards both results; the gang model search proceeds
//   with modelId 0 when every zone gang strength is 0 (the
//   uninitialised-modelId path in the original, deterministic
//   in this build); vecPositionsVan[2] duplicates [0].

class CPed;

// ---- externals reached by asm label (canonical signatures) ----
CWanted* FindPlayerWanted(int32 player)
    asm("_Z16FindPlayerWantedi"); // 0x4F0454
CVector FindPlayerCoors(int32 player)
    asm("_Z15FindPlayerCoorsi"); // 0x4EFEA8
CVehicle* FindPlayerVehicle(int32 player, bool a)
    asm("_Z17FindPlayerVehicleib"); // 0x4EFDEC
CPed* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi"); // 0x4EFAE0
int32 OS_FileRead(void* file, void* data, int32 size)
    asm("_Z11OS_FileReadPvS_i"); // 0x31C190
// CModelInfo::ms_modelInfoPtrs (ModelInfo/ModelInfo.h); entry
// +0x30 is CBaseModelInfo::m_pColModel, whose bound box is at
// +0x00 (min) / +0x0C (max) and bound-sphere radius at +0x24.
extern void* ModelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint16 MI_ROADBLOCKFUCKEDCAR1; // 0x886206
extern uint16 MI_ROADWORKBARRIER1;    // 0x886204
extern CFireManager gFireManager asm("gFireManager"); // 0xBC12D8
// CGangs (Peds/Gangs.h, not yet reversed as a header): Gang
// stride 0x10, weapon types at +0x04/+0x08/+0x0C (TERAMATI).
int32 ChooseGangPedModel(int16 gang)
    asm("_ZN6CGangs18ChooseGangPedModelEs"); // 0x594BE0
extern char GangInfo[] asm("_ZN6CGangs4GangE"); // 0xC88744
void JoinCarWithRoadSystem(CVehicle* vehicle)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle"); // 0x3AFDD8
bool VehicleUsesSiren(const CVehicle* vehicle)
    asm("_ZNK8CVehicle9UsesSirenEv"); // 0x6A8B3C
bool VehicleCanBeDeleted(const CVehicle* vehicle)
    asm("_ZNK8CVehicle12CanBeDeletedEv"); // 0x6A67F8
void SetClumpAlpha(void* clump, int32 alpha)
    asm("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi"); // 0x6FB9C0
void DeleteAllTempObjectsInArea(CVector pos, float radius)
    asm("_ZN7CObject26DeleteAllTempObjectsInAreaE7CVectorf"); // 0x53F0B0
extern uint16 nNoTempObjects
    asm("_ZN7CObject14nNoTempObjectsE"); // 0xC32714
uint8 ObjectCanBeDeleted(void* object)
    asm("_ZN7CObject12CanBeDeletedEv"); // 0x53C750, Bool8
uint8 PedCanBeDeleted(void* ped)
    asm("_ZN4CPed12CanBeDeletedEv"); // 0x59B0D8, Bool8
void FindZCoorForPed(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector"); // 0x5BFC3C
// eWeaponType is int32-sized; values used: 22 (pistol) and the
// gang weapon fields. Full enum in Peds/Ped.h.
void PedGiveDelayedWeapon(void* ped, int32 weaponType, uint32 ammo)
    asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej"); // 0x59B62C
void PedSetCurrentWeaponByType(void* ped, int32 weaponType)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType"); // 0x59B86C
void PedSetCurrentWeaponBySlot(void* ped, int32 slot)
    asm("_ZN4CPed16SetCurrentWeaponEi"); // 0x59B7B0
void* GetWeaponInfo(int32 weaponType, int8 slot)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea"); // 0x709BA8
extern const float WanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE"); // 0x760A48
extern void* const WanderCopVtable[]
    asm("_ZTV21CTaskComplexWanderCop"); // 0x839978, address point +0x10

// Pool operator new + constructors (sizes TERAMATI at call sites).
void* ObjectNew(std::size_t size) asm("_ZN7CObjectnwEm");   // 0x53C0C0
void ObjectCtor(void* self, int32 modelIndex, bool createRwObject)
    asm("_ZN7CObjectC1Eib");                                // 0x53BC64
void* VehicleNew(std::size_t size) asm("_ZN8CVehiclenwEm"); // 0x6A5858
void AutomobileCtor(void* self, int32 modelIndex, uint8 createdBy,
                    uint8 a)
    asm("_ZN11CAutomobileC1Eihh");                          // 0x66E500
void AutomobilePlaceOnRoadProperly(void* self)
    asm("_ZN11CAutomobile19PlaceOnRoadProperlyEv");         // 0x67F698
void AutomobileSetTotalDamage(void* self, bool a)
    asm("_ZN11CAutomobile14SetTotalDamageEb");              // 0x673990
void* PedNew(std::size_t size) asm("_ZN4CPednwEm");         // 0x59576C
void CopPedCtor(void* self, int32 copType)
    asm("_ZN7CCopPedC1E8eCopType");                         // 0x594024
void CivilianPedCtor(void* self, ePedType pedType, uint32 modelIndex)
    asm("_ZN12CCivilianPedC1E8ePedTypej");                  // 0x593F54
void* TaskNew(std::size_t size) asm("_ZN5CTasknwEm");       // 0x5D7414
void TaskComplexWanderCtor(void* self, int32 moveState, uint8 dir,
                           bool a, float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");                  // 0x636BE8
void TaskSimpleStandStillCtor(void* self, int32 time, bool a, bool b,
                              float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");               // 0x5EF660
void TaskComplexKillPedOnFootCtor(void* self, CPed* ped, int32 a,
                                  uint32 b, uint32 c, uint32 d, int32 e)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");    // 0x5E2FC0
void TaskManagerSetTask(void* self, void* task, int32 slot, bool a)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");             // 0x64E084
void EventScriptCommandCtor(void* self, int32 a, void* task, bool b)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");            // 0x449974
void EventScriptCommandDtor(void* self)
    asm("_ZN19CEventScriptCommandD1Ev");                    // 0x4499A0
void EventGroupAdd(void* self, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");                  // 0x4409A4

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + off);
}

// CPlaceable::SetPosition, inlined in the original at every use
// here (no symbol): matrix translation when allocated, else the
// simple transform. No null check beyond that branch.
void SetPosition(CEntity* entity, const CVector& pos) {
    if (entity->m_pMat) {
        entity->m_pMat->tx = pos.x;
        entity->m_pMat->ty = pos.y;
        entity->m_pMat->tz = pos.z;
    } else {
        entity->m_transform.m_translate = pos;
    }
}

// CPlaceable::UpdateRwMatrix pattern, inlined in the original:
// only when an RwObject exists; frame matrix at
// *(RwObject+0x08) + 0x20 (TERAMATI).
void UpdateRwMatrix(CEntity* entity) {
    if (!entity->m_pRwObject)
        return;
    RwMatrixTag* rw = reinterpret_cast<RwMatrixTag*>(
        static_cast<char*>(At<void*>(entity->m_pRwObject, 0x08)) + 0x20);
    if (entity->m_pMat)
        entity->m_pMat->UpdateRwMatrix(rw);
    else
        entity->m_transform.UpdateRwMatrix(rw);
}

// CVehicle vtable slots (order in Vehicles/Vehicle.h): 28
// OpenDoor, 43 BlowUpCarCutSceneNoExtras, 54 GetHeightAboveRoad.
void VehicleOpenDoor(void* vehicle, int32 component, int32 door,
                     float ratio, bool a) {
    using Fn = void (*)(void*, void*, int32, int32, float, bool);
    Fn fn = reinterpret_cast<Fn>(At<void*>(vehicle, 0));
    fn = reinterpret_cast<Fn>(
        reinterpret_cast<void**>(At<void*>(vehicle, 0))[28]);
    fn(vehicle, nullptr, component, door, ratio, a);
}
void VehicleBlowUpCarCutSceneNoExtras(void* vehicle) {
    using Fn = void (*)(void*, bool, bool, bool, bool);
    Fn fn = reinterpret_cast<Fn>(
        reinterpret_cast<void**>(At<void*>(vehicle, 0))[43]);
    fn(vehicle, true, true, true, true);
}
float VehicleGetHeightAboveRoad(void* vehicle) {
    using Fn = float (*)(void*);
    Fn fn = reinterpret_cast<Fn>(
        reinterpret_cast<void**>(At<void*>(vehicle, 0))[54]);
    return fn(vehicle);
}

// Bound box of a model's col model (see ModelInfoPtrs note).
void ModelBoundBox(int32 modelIndex, CVector& boundBoxMin,
                   CVector& boundBoxMax) {
    void* colModel = At<void*>(ModelInfoPtrs[modelIndex], 0x30);
    boundBoxMin = At<CVector>(colModel, 0x00);
    boundBoxMax = At<CVector>(colModel, 0x0C);
}

} // namespace

int32 CRoadBlocks::NumRoadBlocks;
CNodeAddress CRoadBlocks::RoadBlockNodes[MAXNUMROADBLOCKS];
uint8 CRoadBlocks::InOrOut[MAXNUMROADBLOCKS];
CScriptRoadBlock CRoadBlocks::aScriptRoadBlocks[MAXNUMSCRIPTROADBLOCKS];
bool CRoadBlocks::bGenerateDynamicRoadBlocks;

void CRoadBlocks::Init() {
    bGenerateDynamicRoadBlocks = false;
    std::memset(InOrOut, 1, MAXNUMROADBLOCKS);
    unsigned long long file =
        CFileMgr::OpenFile("data\\paths\\roadblox.dat", "rb");
    OS_FileRead(reinterpret_cast<void*>(file), &NumRoadBlocks, 4);
    OS_FileRead(reinterpret_cast<void*>(file), RoadBlockNodes,
                MAXNUMROADBLOCKS * 4);
    CFileMgr::CloseFile(file);
    ClearScriptRoadBlocks();
}

void CRoadBlocks::ClearScriptRoadBlocks() {
    for (int32 i = 0; i < MAXNUMSCRIPTROADBLOCKS; i++)
        aScriptRoadBlocks[i].bActive = 0;
}

bool CRoadBlocks::GetRoadBlockNodeInfo(CNodeAddress Node, float& Width,
                                       CVector& VecAlongRoadBlock) {
    // No null check on pNodes[Node.Region] (TERAMATI); only the
    // two link regions are checked (IsRegionLoaded inlined).
    CPathNode* pNode =
        &ThePaths.pNodes[Node.GetRegion()][Node.GetIndex()];
    CLinkAddress Link1 =
        ThePaths.pAdjacentLinks[Node.GetRegion()]
                               [pNode->IndexAdjacentNodes];
    if (!ThePaths.pNodes[Link1.GetRegion()])
        return false;
    CLinkAddress Link2 =
        ThePaths.pAdjacentLinks[Node.GetRegion()]
                               [pNode->IndexAdjacentNodes + 1];
    if (!ThePaths.pNodes[Link2.GetRegion()])
        return false;
    CCarPathLink* pLink1 =
        &ThePaths.pLinks[Link1.GetRegion()][Link1.GetIndex()];
    CCarPathLink* pLink2 =
        &ThePaths.pLinks[Link2.GetRegion()][Link2.GetIndex()];
    // Wider link (more lanes) wins; a tie picks Link2.
    int32 lanes1 = pLink1->LanesTo + pLink1->LanesFro;
    int32 lanes2 = pLink2->LanesTo + pLink2->LanesFro;
    Width = 5.0f + 5.0f * static_cast<float>(lanes1 > lanes2 ? lanes1
                                                             : lanes2);
    VecAlongRoadBlock = CVector(
        (pLink2->CoorsY - pLink1->CoorsY) * 0.125f,
        (pLink1->CoorsX - pLink2->CoorsX) * 0.125f, 0.0f);
    VecAlongRoadBlock.Normalise();
    return true;
}

bool CRoadBlocks::ClearSpaceForRoadBlockObject(CVector BoxMinTrans,
                                               CVector BoxMaxTrans) {
    CEntity* ObjectsInTheWay[2];
    int16 NumObjectsInRange;
    CWorld::FindObjectsIntersectingCube(
        BoxMinTrans, BoxMaxTrans, &NumObjectsInRange, 2, ObjectsInTheWay,
        false, true, true, false, true);
    if (NumObjectsInRange > 2)
        return false;
    for (int16 Obj = 0; Obj < NumObjectsInRange; Obj++) {
        CEntity* pObject = ObjectsInTheWay[Obj];
        bool bCanDelete = false;
        if (pObject->GetType() == 2) { // vehicle
            if (VehicleCanBeDeleted(
                    reinterpret_cast<CVehicle*>(pObject))) {
                // bCreateRoadBlockPeds (Vehicle.h flags +0x02
                // bit 4): keep the car, its peds are pending.
                if (At<uint8>(pObject, 0x56A) & 0x10)
                    continue;
                bCanDelete = true;
            }
        } else if (pObject->GetType() == 3) { // ped
            bCanDelete = PedCanBeDeleted(pObject) != 0;
        } else if (pObject->GetType() == 4) { // object
            // ObjectCreatedBy (Objects/Object.h +0x1A0) == 1
            // is never deletable here.
            if (At<uint8>(pObject, 0x1A0) == 1)
                return false;
            bCanDelete = ObjectCanBeDeleted(pObject) != 0;
        }
        if (!bCanDelete)
            return false;
        CWorld::Remove(pObject);
        delete pObject;
    }
    return true;
}

void CRoadBlocks::RegisterScriptRoadBlock(CVector ArgCoors1,
                                          CVector ArgCoors2,
                                          bool bGangRoadBlock) {
    for (int32 C = 0; C < MAXNUMSCRIPTROADBLOCKS; C++) {
        if (!aScriptRoadBlocks[C].bActive) {
            aScriptRoadBlocks[C].bActive = 1;
            aScriptRoadBlocks[C].bSafeToCreate = 1;
            aScriptRoadBlocks[C].Coors1 = ArgCoors1;
            aScriptRoadBlocks[C].Coors2 = ArgCoors2;
            aScriptRoadBlocks[C].bGangRoadBlock = bGangRoadBlock ? 1 : 0;
            return;
        }
    }
}

void CRoadBlocks::GenerateRoadBlocks() {
    // Declared in the original (DWARF) but never used in this
    // build beyond construction/destruction (TERAMATI).
    CMatrix OurMat;
    CMatrix OurMat2;
    (void)OurMat;
    (void)OurMat2;
    float Width, Width2, DiffX, DiffY, Distance;
    CVector VecAlongRoadBlock, VecAlongRoadBlock2, v1, v2;
    CColPoint TestColPoint;
    CEntity* pEntity;

    if (FindPlayerWanted(-1)->m_nChanceOnRoadBlock &&
        FindPlayerVehicle(-1, false)) {
        if (!bGenerateDynamicRoadBlocks)
            std::memset(InOrOut, 1, MAXNUMROADBLOCKS);
        bGenerateDynamicRoadBlocks = true;
        // One sixteenth of the node list per frame.
        int32 Batch = CTimer::m_FrameCounter & 15;
        int32 ListNode = Batch * MAXNUMROADBLOCKS / 16;
        int32 end = (Batch * MAXNUMROADBLOCKS + MAXNUMROADBLOCKS) / 16;
        for (; ListNode < (NumRoadBlocks < end ? NumRoadBlocks : end);
             ListNode++) {
            CNodeAddress Node = RoadBlockNodes[ListNode];
            if (!ThePaths.pNodes[Node.GetRegion()])
                continue;
            CPathNode* pNode =
                &ThePaths.pNodes[Node.GetRegion()][Node.GetIndex()];
            DiffX = FindPlayerCoors(-1).x - pNode->CoorsX * 0.125f;
            if (DiffX <= -90.0f || DiffX >= 90.0f) {
                InOrOut[ListNode] = 0;
                continue;
            }
            DiffY = FindPlayerCoors(-1).y - pNode->CoorsY * 0.125f;
            if (DiffY <= -90.0f || DiffY >= 90.0f) {
                InOrOut[ListNode] = 0;
                continue;
            }
            Distance = std::sqrt(std::fma(DiffX, DiffX, DiffY * DiffY));
            if (Distance >= 90.0f) {
                InOrOut[ListNode] = 0;
                continue;
            }
            if (InOrOut[ListNode])
                continue;
            InOrOut[ListNode] = 1;
            if (static_cast<uint32>(std::rand() & 127) >=
                FindPlayerWanted(-1)->m_nChanceOnRoadBlock)
                continue;
            if (!GetRoadBlockNodeInfo(Node, Width, VecAlongRoadBlock))
                continue;
            CVector nodeCoors = pNode->GetCoors();
            if (pNode->Width) {
                float half = Width * 0.5f + pNode->Width * 0.0625f;
                float inner = pNode->Width * 0.0625f;
                CreateRoadBlockBetween2Points(
                    CVector(nodeCoors.x + VecAlongRoadBlock.x * half,
                            nodeCoors.y + VecAlongRoadBlock.y * half,
                            nodeCoors.z + VecAlongRoadBlock.z * half),
                    CVector(nodeCoors.x + VecAlongRoadBlock.x * inner,
                            nodeCoors.y + VecAlongRoadBlock.y * inner,
                            nodeCoors.z + VecAlongRoadBlock.z * inner),
                    0);
                CreateRoadBlockBetween2Points(
                    CVector(nodeCoors.x - VecAlongRoadBlock.x * inner,
                            nodeCoors.y - VecAlongRoadBlock.y * inner,
                            nodeCoors.z - VecAlongRoadBlock.z * inner),
                    CVector(nodeCoors.x - VecAlongRoadBlock.x * half,
                            nodeCoors.y - VecAlongRoadBlock.y * half,
                            nodeCoors.z - VecAlongRoadBlock.z * half),
                    0);
                continue;
            }
            // Narrow node: look for a partner node within 30
            // units on both axes with the same Width, a near-
            // parallel VecAlongRoadBlock and clear line of sight.
            int32 ListNode2;
            for (ListNode2 = 0; ListNode2 < NumRoadBlocks; ListNode2++) {
                if (ListNode2 == ListNode || InOrOut[ListNode2])
                    continue;
                CNodeAddress Node2 = RoadBlockNodes[ListNode2];
                if (!ThePaths.pNodes[Node2.GetRegion()])
                    continue;
                CPathNode* pNode2 =
                    &ThePaths.pNodes[Node2.GetRegion()][Node2.GetIndex()];
                float diffX = (pNode->CoorsX - pNode2->CoorsX) * 0.125f;
                if (diffX <= -30.0f || diffX >= 30.0f)
                    continue;
                float diffY = (pNode->CoorsY - pNode2->CoorsY) * 0.125f;
                if (diffY <= -30.0f || diffY >= 30.0f)
                    continue;
                if (!GetRoadBlockNodeInfo(Node2, Width2,
                                          VecAlongRoadBlock2))
                    continue;
                if (Width2 != Width)
                    continue;
                float dot =
                    std::fma(VecAlongRoadBlock.x, VecAlongRoadBlock2.x,
                             VecAlongRoadBlock.y * VecAlongRoadBlock2.y) +
                    VecAlongRoadBlock.z * VecAlongRoadBlock2.z;
                if (std::fabs(dot) <= 0.7f)
                    continue;
                v1 = CVector(nodeCoors.x, nodeCoors.y, nodeCoors.z + 1.0f);
                CVector node2Coors = pNode2->GetCoors();
                v2 = CVector(node2Coors.x, node2Coors.y,
                             node2Coors.z + 1.0f);
                if (CWorld::ProcessLineOfSight(v1, v2, TestColPoint,
                                               pEntity, true, false,
                                               false, false, false,
                                               false, false, false))
                    continue;
                CVector dir = CVector(node2Coors.x - nodeCoors.x,
                                      node2Coors.y - nodeCoors.y,
                                      node2Coors.z - nodeCoors.z);
                dir.Normalise();
                float half = Width * 0.5f;
                CreateRoadBlockBetween2Points(
                    CVector(node2Coors.x + dir.x * half,
                            node2Coors.y + dir.y * half,
                            node2Coors.z + dir.z * half),
                    CVector(nodeCoors.x - dir.x * half,
                            nodeCoors.y - dir.y * half,
                            nodeCoors.z - dir.z * half),
                    0);
                InOrOut[ListNode2] = 1;
                break;
            }
            if (ListNode2 == NumRoadBlocks) {
                float half = Width * 0.5f;
                CreateRoadBlockBetween2Points(
                    CVector(nodeCoors.x + VecAlongRoadBlock.x * half,
                            nodeCoors.y + VecAlongRoadBlock.y * half,
                            nodeCoors.z + VecAlongRoadBlock.z * half),
                    CVector(nodeCoors.x - VecAlongRoadBlock.x * half,
                            nodeCoors.y - VecAlongRoadBlock.y * half,
                            nodeCoors.z - VecAlongRoadBlock.z * half),
                    0);
            }
        }
    } else {
        bGenerateDynamicRoadBlocks = false;
    }

    int32 ScriptRoadBlock = CTimer::m_FrameCounter & 15;
    if (aScriptRoadBlocks[ScriptRoadBlock].bActive) {
        CVector mid = CVector(
            (aScriptRoadBlocks[ScriptRoadBlock].Coors1.x +
             aScriptRoadBlocks[ScriptRoadBlock].Coors2.x) *
                0.5f,
            (aScriptRoadBlocks[ScriptRoadBlock].Coors1.y +
             aScriptRoadBlocks[ScriptRoadBlock].Coors2.y) *
                0.5f,
            (aScriptRoadBlocks[ScriptRoadBlock].Coors1.z +
             aScriptRoadBlocks[ScriptRoadBlock].Coors2.z) *
                0.5f);
        CVector player = FindPlayerCoors(-1);
        float dx = player.x - mid.x;
        float dy = player.y - mid.y;
        float dz = player.z - mid.z;
        if (std::sqrt(std::fma(dx, dx, dy * dy) + dz * dz) < 90.0f) {
            if (aScriptRoadBlocks[ScriptRoadBlock].bSafeToCreate) {
                CreateRoadBlockBetween2Points(
                    aScriptRoadBlocks[ScriptRoadBlock].Coors1,
                    aScriptRoadBlocks[ScriptRoadBlock].Coors2,
                    aScriptRoadBlocks[ScriptRoadBlock].bGangRoadBlock);
                aScriptRoadBlocks[ScriptRoadBlock].bSafeToCreate = 0;
            }
        } else {
            aScriptRoadBlocks[ScriptRoadBlock].bSafeToCreate = 1;
        }
    }
}

void CRoadBlocks::CreateRoadBlockBetween2Points(CVector Point1,
                                                CVector Point2,
                                                uint32 bGangRoadBlock) {
    CMatrix OurMat;
    CVector Diff(Point2.x - Point1.x, Point2.y - Point1.y,
                 Point2.z - Point1.z);
    CVector Center((Point1.x + Point2.x) * 0.5f,
                   (Point1.y + Point2.y) * 0.5f,
                   (Point1.z + Point2.z) * 0.5f);
    CVector DiffUnit = Diff;
    DiffUnit.Normalise();
    CVector TowardPlayerUnit(DiffUnit.y, -DiffUnit.x, 0.0f);
    TowardPlayerUnit.Normalise();
    CVector player = FindPlayerCoors(-1);
    if (TowardPlayerUnit.x * (player.x - Center.x) +
            TowardPlayerUnit.y * (player.y - Center.y) +
            TowardPlayerUnit.z * (player.z - Center.z) <
        0.0f) {
        TowardPlayerUnit.x = -TowardPlayerUnit.x;
        TowardPlayerUnit.y = -TowardPlayerUnit.y;
        TowardPlayerUnit.z = -TowardPlayerUnit.z;
    }

    uint32 ModelIndex;
    if (bGangRoadBlock) {
        int32 model = CPopulation::PickRiotRoadBlockCar();
        if (model == -1)
            return;
        ModelIndex = static_cast<uint32>(model);
    } else {
        if (FindPlayerWanted(-1)->AreArmyRequired())
            ModelIndex = 433; // rhino
        else if (FindPlayerWanted(-1)->AreFbiRequired())
            ModelIndex = 490; // fbiranch
        else if (FindPlayerWanted(-1)->AreSwatRequired())
            ModelIndex = 427; // enforcer
        else
            ModelIndex =
                static_cast<uint32>(CStreaming::GetDefaultCopCarModel(0));
        if (CStreaming::ms_aInfoForModel[ModelIndex].m_status != 1)
            ModelIndex =
                static_cast<uint32>(CStreaming::GetDefaultCopCarModel(0));
        if (ModelIndex == 523) // cop bike
            return;
    }

    float Width = std::sqrt(Diff.x * Diff.x + Diff.y * Diff.y +
                            Diff.z * Diff.z);
    CVector BoundBoxMin, BoundBoxMax;
    ModelBoundBox(static_cast<int32>(ModelIndex), BoundBoxMin, BoundBoxMax);
    float CarLength = (BoundBoxMax.x - BoundBoxMin.x) + 2.0f;
    float CarWidth = (BoundBoxMax.y - BoundBoxMin.y) + 0.2f +
                     (bGangRoadBlock ? 0.5f : 0.0f);
    bool bGangOrRhino = bGangRoadBlock || ModelIndex == 433;

    bool aCarsFacingPlayer[5];
    int32 NumCars = 1;
    float remaining;
    aCarsFacingPlayer[0] =
        bGangOrRhino ? false : (std::rand() & 1) != 0;
    if (aCarsFacingPlayer[0]) {
        if (Width < CarLength)
            goto barriers;
        remaining = Width - CarLength;
    } else {
        if (Width < CarWidth)
            goto barriers;
        remaining = Width - CarWidth;
    }
    for (int32 Num = 1; Num < 5; Num++) {
        aCarsFacingPlayer[Num] =
            bGangOrRhino ? false : (std::rand() & 1) != 0;
        float needed = aCarsFacingPlayer[Num] ? CarLength : CarWidth;
        if (remaining < needed)
            break;
        remaining -= needed;
        NumCars++;
    }
    {
        float Gap = remaining / static_cast<float>(NumCars + 1);
        // TERAMATI step: each following car is offset by
        // Gap + CarWidth/2 plus half its own needed length, so
        // the row can spill past Point2 (quirk kept).
        float AlongLine = Gap;
        float step = Gap + CarWidth * 0.5f;
        for (int32 Num = 0; Num < NumCars; Num++) {
            bool facing = aCarsFacingPlayer[Num];
            bool bPlaceOnSide = false;
            if (facing) {
                OurMat.xx = TowardPlayerUnit.y;
                OurMat.yx = -TowardPlayerUnit.x;
                OurMat.zx = 0.0f;
                OurMat.xy = TowardPlayerUnit.x;
                OurMat.yy = TowardPlayerUnit.y;
                OurMat.zy = TowardPlayerUnit.z;
                OurMat.xz = 0.0f;
                OurMat.yz = 0.0f;
                OurMat.zz = 1.0f;
                float RandomRot =
                    static_cast<float>((std::rand() & 0xFF) - 128) *
                    (bGangRoadBlock ? 0.004f : 0.002f);
                OurMat.RotateZ(RandomRot);
            } else {
                bPlaceOnSide =
                    bGangRoadBlock && (std::rand() & 0xC0) < 0x40;
                OurMat.xy = DiffUnit.x;
                OurMat.yy = DiffUnit.y;
                OurMat.zy = DiffUnit.z;
                if (bPlaceOnSide) {
                    OurMat.xx = 0.0f;
                    OurMat.yx = 0.0f;
                    OurMat.zx = 1.0f;
                    OurMat.xz = -DiffUnit.y;
                    OurMat.yz = 0.0f;
                    OurMat.zz = 0.0f;
                } else {
                    OurMat.xx = DiffUnit.y;
                    OurMat.yx = -DiffUnit.x;
                    OurMat.zx = 0.0f;
                    OurMat.xz = 0.0f;
                    OurMat.yz = 0.0f;
                    OurMat.zz = 1.0f;
                }
                if (std::rand() & 1) {
                    if (bPlaceOnSide)
                        OurMat.RotateY(3.1415927f);
                    else
                        OurMat.RotateZ(3.1415927f);
                }
                float RandomRot =
                    static_cast<float>((std::rand() & 0xFF) - 128) *
                    (bGangRoadBlock ? 0.006f : 0.003f);
                OurMat.RotateZ(RandomRot);
            }
            AlongLine += (facing ? CarLength : CarWidth) * 0.5f;
            OurMat.SetTranslateOnly(Point1.x + DiffUnit.x * AlongLine,
                                    Point1.y + DiffUnit.y * AlongLine,
                                    Point1.z + DiffUnit.z * AlongLine);
            OurMat.tz += 0.3f - (bPlaceOnSide ? BoundBoxMin.x
                                              : BoundBoxMin.z);
            CVector BoxMinTrans =
                Multiply3x3(BoundBoxMin, OurMat);
            BoxMinTrans = CVector(BoxMinTrans.x + OurMat.tx,
                                  BoxMinTrans.y + OurMat.ty,
                                  BoxMinTrans.z + OurMat.tz);
            CVector BoxMaxTrans =
                Multiply3x3(BoundBoxMax, OurMat);
            BoxMaxTrans = CVector(BoxMaxTrans.x + OurMat.tx,
                                  BoxMaxTrans.y + OurMat.ty,
                                  BoxMaxTrans.z + OurMat.tz);
            if (ClearSpaceForRoadBlockObject(BoxMinTrans, BoxMaxTrans)) {
                if (bGangRoadBlock &&
                    (bPlaceOnSide || (std::rand() & 0xC0) <= 0x3F)) {
                    void* pNewObj = ObjectNew(0x1F8);
                    ObjectCtor(pNewObj, MI_ROADBLOCKFUCKEDCAR1, true);
                    CEntity* obj = static_cast<CEntity*>(pNewObj);
                    *obj->m_pMat = OurMat;
                    SetPosition(obj, CVector(OurMat.tx, OurMat.ty,
                                             OurMat.tz));
                    obj->SetIsStatic(false);
                    nNoTempObjects++;
                    At<uint8>(pNewObj, 0x1A0) = 3; // ObjectCreatedBy
                    At<uint32>(pNewObj, 0x1B4) =
                        CTimer::m_snTimeInMilliseconds + 600000;
                    CWorld::Add(obj);
                    gFireManager.StartFire(obj, nullptr, 2.8f, 1,
                                           60000, 2);
                    void* fire = At<void*>(pNewObj, 0x1CC); // m_pFire
                    if (fire)
                        At<uint8>(fire, 0x29) = 92; // m_RemovalDist
                } else {
                    void* pNewCar = VehicleNew(0xBC8);
                    AutomobileCtor(pNewCar,
                                   static_cast<int32>(ModelIndex), 1, 1);
                    CEntity* car = static_cast<CEntity*>(pNewCar);
                    At<uint8>(pNewCar, 0x5A) =
                        (At<uint8>(pNewCar, 0x5A) & 7) | 0x20;
                    float height = VehicleGetHeightAboveRoad(pNewCar);
                    OurMat.tz += height - 0.6f;
                    *car->m_pMat = OurMat;
                    AutomobilePlaceOnRoadProperly(pNewCar);
                    car->SetIsStatic(false);
                    UpdateRwMatrix(car);
                    At<int32>(pNewCar, 0x684) = 1; // m_eDoorLockState
                    JoinCarWithRoadSystem(
                        reinterpret_cast<CVehicle*>(pNewCar));
                    At<int16>(pNewCar, 0x4E7) = 0; // AutoPilot
                    At<int16>(pNewCar, 0x4EA) = 0;
                    At<float>(pNewCar, 0x4F8) = 0.0f;
                    At<uint8>(pNewCar, 0x500) = 0;
                    uint64& flags = At<uint64>(pNewCar, 0x568);
                    flags &= ~(uint64(1) << 6 | uint64(1) << 38 |
                               uint64(1) << 51 | uint64(1) << 52);
                    flags |= uint64(1) << 38;
                    bool bStartFire = false;
                    if (bGangRoadBlock) {
                        int32 roll = static_cast<int32>(
                            static_cast<float>(std::rand() & 0xFFFF) *
                            (1.0f / 65536.0f) * 4.0f);
                        if (roll == 0) {
                            AutomobileSetTotalDamage(pNewCar, true);
                        } else {
                            VehicleBlowUpCarCutSceneNoExtras(pNewCar);
                            At<uint32>(pNewCar, 0x660) += 1000000;
                            bStartFire = true;
                        }
                    } else if (VehicleUsesSiren(
                                   reinterpret_cast<CVehicle*>(
                                       pNewCar)) &&
                               (std::rand() & 1)) {
                        flags |= uint64(1) << 47; // bSirenOrAlarm
                    }
                    if (car->m_pMat->zz <= 0.94f) {
                        delete car;
                    } else {
                        SetClumpAlpha(car->m_pRwObject, 0);
                        CWorld::Add(car);
                        flags |= uint64(1) << 20; // bCreateRoadBlockPeds
                        At<uint8>(pNewCar, 0x620) =
                            NumCars <= 3 ? 2 : 1; // NumPedsForRoadBlock
                        At<uint32>(pNewCar, 0x658) =
                            CTimer::m_snTimeInMilliseconds + 7000;
                        if (facing) {
                            At<uint8>(pNewCar, 0x61F) = 2;
                            int32 node = CDamageManager::
                                GetCarNodeIndexFromDoor(FRONT_LEFT_DOOR);
                            if (At<void*>(pNewCar,
                                          0x800 + node * 8))
                                VehicleOpenDoor(pNewCar, node,
                                                FRONT_LEFT_DOOR, 1.0f,
                                                true);
                            if (At<uint8>(pNewCar, 0x620) >= 2) {
                                node = CDamageManager::
                                    GetCarNodeIndexFromDoor(
                                        FRONT_RIGHT_DOOR);
                                if (At<void*>(pNewCar,
                                              0x800 + node * 8))
                                    VehicleOpenDoor(
                                        pNewCar, node, FRONT_RIGHT_DOOR,
                                        1.0f, true);
                            }
                        } else {
                            CVector pos = car->GetPosition();
                            CVector coors = FindPlayerCoors(-1);
                            float dot =
                                (pos.x - coors.x) * car->m_pMat->xx +
                                (pos.y - coors.y) * car->m_pMat->yx +
                                (pos.z - coors.z) * car->m_pMat->zx;
                            At<uint8>(pNewCar, 0x61F) =
                                dot >= 0.0f ? 1 : 0;
                        }
                        if (bStartFire) {
                            gFireManager.StartFire(car, nullptr, 2.8f,
                                                   1, 60000, 2);
                            void* fire = At<void*>(pNewCar, 0x5F8);
                            if (fire)
                                At<uint8>(fire, 0x29) = 92;
                        }
                    }
                }
            }
            if (Num + 1 < NumCars)
                AlongLine += step;
        }
    }
    if (bGangRoadBlock)
        return;
barriers: {
    if (bGangRoadBlock)
        return;
    int32 MI = MI_ROADWORKBARRIER1;
    ModelBoundBox(MI, BoundBoxMin, BoundBoxMax);
    float BarrierLength = (BoundBoxMax.x - BoundBoxMin.x) + 0.5f;
    int32 NumObjects = static_cast<int32>(Width / BarrierLength);
    int32 Num = NumObjects < 8 ? NumObjects : 8;
    DeleteAllTempObjectsInArea(Center, Width * 0.5f);
    if (NumObjects < 1)
        return;
    float Gap = (Width - BarrierLength * static_cast<float>(Num)) /
                static_cast<float>(Num + 1);
    for (int32 i = 0; i < Num; i++) {
        float AlongLine = BarrierLength * (static_cast<float>(i) + 0.5f) +
                          Gap * static_cast<float>(i + 1);
        OurMat.SetUnity();
        OurMat.SetTranslate(0.0f, 0.0f, 0.0f);
        OurMat.xx = DiffUnit.x;
        OurMat.yx = DiffUnit.y;
        OurMat.zx = DiffUnit.z;
        OurMat.xy = DiffUnit.y;
        OurMat.yy = -DiffUnit.x;
        OurMat.zy = 0.0f;
        OurMat.xz = 0.0f;
        OurMat.yz = 0.0f;
        OurMat.zz = 1.0f;
        float RandomRot =
            static_cast<float>((std::rand() & 0xFF) - 128) * 0.003f;
        OurMat.RotateZ(RandomRot);
        OurMat.SetTranslateOnly(
            Point1.x + DiffUnit.x * AlongLine +
                TowardPlayerUnit.x * 5.0f,
            Point1.y + DiffUnit.y * AlongLine +
                TowardPlayerUnit.y * 5.0f,
            Point1.z + DiffUnit.z * AlongLine +
                TowardPlayerUnit.z * 5.0f);
        OurMat.tx += static_cast<float>(std::rand() & 0xF) * 0.05f;
        OurMat.ty += static_cast<float>(std::rand() & 0xF) * 0.05f;
        bool bGroundFound;
        float groundZ = CWorld::FindGroundZFor3DCoord(
            OurMat.tx, OurMat.ty, OurMat.tz + 2.0f, &bGroundFound,
            nullptr);
        OurMat.tz = groundZ;
        if (!bGroundFound)
            continue;
        OurMat.tz -= BoundBoxMin.z;
        CVector BoxMinTrans = Multiply3x3(BoundBoxMin, OurMat);
        BoxMinTrans = CVector(BoxMinTrans.x + OurMat.tx,
                              BoxMinTrans.y + OurMat.ty,
                              BoxMinTrans.z + OurMat.tz);
        CVector BoxMaxTrans = Multiply3x3(BoundBoxMax, OurMat);
        BoxMaxTrans = CVector(BoxMaxTrans.x + OurMat.tx,
                              BoxMaxTrans.y + OurMat.ty,
                              BoxMaxTrans.z + OurMat.tz);
        if (!ClearSpaceForRoadBlockObject(BoxMinTrans, BoxMaxTrans))
            continue;
        void* pNewObj = ObjectNew(0x1F8);
        ObjectCtor(pNewObj, MI, true);
        CEntity* obj = static_cast<CEntity*>(pNewObj);
        *obj->m_pMat = OurMat;
        SetPosition(obj, CVector(OurMat.tx, OurMat.ty, OurMat.tz));
        nNoTempObjects++;
        At<uint8>(pNewObj, 0x1A0) = 3; // ObjectCreatedBy
        At<uint32>(pNewObj, 0x1B4) =
            CTimer::m_snTimeInMilliseconds + 600000;
        CWorld::Add(obj);
    }
}
}

bool CRoadBlocks::GenerateRoadBlockPedsForCar(CVehicle* pVehicle,
                                              int32 nOrientationToCar,
                                              ePedType pedType) {
    // Position offsets in vehicle space, indexed
    // [nOrientationToCar * 2 + i] with no bounds check.
    // vecPositionsVan[2] duplicates [0] in the original data
    // (TERAMATI quirk).
    CVector vecPositionsCar[6] = {
        CVector(-1.5f, 1.9f, 0.0f),  CVector(-1.5f, -2.6f, 0.0f),
        CVector(1.5f, 1.9f, 0.0f),   CVector(1.5f, -2.6f, 0.0f),
        CVector(-1.5f, 0.0f, 0.0f),  CVector(1.5f, 0.0f, 0.0f),
    };
    CVector vecPositionsVan[6] = {
        CVector(0.0f, 3.2f, 0.0f),   CVector(1.5f, -1.8f, 0.0f),
        CVector(0.0f, 3.2f, 0.0f),   CVector(-1.5f, -1.8f, 0.0f),
        CVector(-1.5f, 0.0f, 0.0f),  CVector(1.5f, 0.0f, 0.0f),
    };
    CMatrix matNew;
    (void)matNew; // declared in the original, unused (TERAMATI)

    // Both results discarded (TERAMATI quirk).
    if (FindPlayerVehicle(-1, false))
        FindPlayerVehicle(-1, false);

    int32 modelId = 0;
    int32 copType = 0;
    bool bCarIsVan = false;
    if (pedType == PEDTYPE_COP) {
        int16 model = At<int16>(pVehicle, 0x32); // m_nModelIndex
        if (model == 427) {                      // enforcer
            modelId = 285;
            copType = 2; // COPTYPE_SWAT
            bCarIsVan = true;
        } else if (model == 433) { // rhino
            modelId = 287;
            copType = 5; // COPTYPE_ARMY
            bCarIsVan = true;
        } else if (model == 490) { // fbiranch
            modelId = 286;
            copType = 4; // COPTYPE_FBI
            bCarIsVan = true;
        } else if (model == 599) { // copcarru
            modelId = 0;
            copType = 0;
            bCarIsVan = true;
        }
    } else if (pedType >= PEDTYPE_GANG1 && pedType <= PEDTYPE_GANG10) {
        // modelId starts as aGangStrengths[0] in this build (the
        // original leaves it uninitialised); with every strength
        // 0 the search falls through with modelId 0 instead of
        // failing (TERAMATI quirk).
        modelId = CPopCycle::m_pCurrZoneInfo->aGangStrengths[0];
        bool found = false;
        for (int32 gang = 0; gang < 10; gang++) {
            if (!CPopCycle::m_pCurrZoneInfo->aGangStrengths[gang])
                continue;
            modelId = ChooseGangPedModel(static_cast<int16>(gang));
            if (modelId != -1) {
                copType =
                    CPopCycle::m_pCurrZoneInfo->aGangStrengths[gang];
                found = true;
                break;
            }
        }
        if (!found) {
            if (modelId == -1)
                return false;
            modelId = 0;
        }
    } else {
        copType = pedType - PEDTYPE_GANG1; // stored, unused here
    }

    CEntity* vehicle = reinterpret_cast<CEntity*>(pVehicle);
    float vehicleRadius = At<float>(&vehicle->GetColModel(), 0x24);
    int32 copCarModel = CStreaming::GetDefaultCopCarModel(0);
    if (!At<uint8>(pVehicle, 0x620)) // NumPedsForRoadBlock
        return true;
    void* copColModel = At<void*>(ModelInfoPtrs[copCarModel], 0x30);
    float PosMultiplier = vehicleRadius / At<float>(copColModel, 0x24);

    for (int32 i = 0; i < At<uint8>(pVehicle, 0x620); i++) {
        CVector offset =
            (bCarIsVan ? vecPositionsVan : vecPositionsCar)
                [nOrientationToCar * 2 + i];
        CVector scaled(offset.x * PosMultiplier,
                       offset.y * PosMultiplier,
                       offset.z * PosMultiplier);
        CVector vecPositionForPed = *vehicle->m_pMat * scaled;

        void* pNewPed;
        if (pedType == PEDTYPE_COP) {
            int32 useCopType = copType;
            if (copType &&
                CStreaming::ms_aInfoForModel[modelId].m_status != 1)
                useCopType = 0;
            pNewPed = PedNew(0x9C8);
            CopPedCtor(pNewPed, useCopType);
            if (!useCopType)
                PedSetCurrentWeaponByType(pNewPed, 22);
        } else {
            pNewPed = PedNew(0x988);
            CivilianPedCtor(pNewPed, pedType,
                            static_cast<uint32>(modelId));
            PedSetCurrentWeaponByType(pNewPed, 22);
        }
        CEntity* ped = static_cast<CEntity*>(pNewPed);
        FindZCoorForPed(&vecPositionForPed);
        SetPosition(ped, vecPositionForPed);
        if (ped->m_pMat) {
            CVector t(ped->m_pMat->tx, ped->m_pMat->ty, ped->m_pMat->tz);
            ped->m_pMat->SetRotate(0.0f, 0.0f, -1.5707964f);
            ped->m_pMat->tx += t.x;
            ped->m_pMat->ty += t.y;
            ped->m_pMat->tz += t.z;
        } else {
            ped->m_transform.m_heading = -1.5707964f;
        }

        void* intelligence = At<void*>(pNewPed, 0x538);
        if (pedType == PEDTYPE_COP) {
            At<uint8>(pNewPed, 0x984) = 1; // m_bRoadBlockCop
            void* task = TaskNew(0x70);
            int32 dir = static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                (1.0f / 65536.0f) * 8.0f);
            TaskComplexWanderCtor(task, 1, static_cast<uint8>(dir),
                                  true, WanderTargetRadius);
            // CTaskComplexWanderCop construction inlined:
            // vtable swap plus zeroed tail fields (TERAMATI).
            At<void*>(task, 0) = reinterpret_cast<void*>(
                const_cast<void**>(WanderCopVtable) + 2);
            At<uint16>(task, 0x48) = 0;
            At<uint64>(task, 0x4C) = 0;
            At<uint64>(task, 0x38) = 0;
            At<uint64>(task, 0x40) = 0;
            At<uint16>(task, 0x68) = 0;
            At<uint64>(task, 0x58) = 0;
            At<uint64>(task, 0x60) = 0;
            TaskManagerSetTask(static_cast<char*>(intelligence) + 0x08,
                               task, 3, false);
        }
        {
            void* task = TaskNew(0x28);
            TaskSimpleStandStillCtor(task, 0, false, true, 8.0f);
            TaskManagerSetTask(static_cast<char*>(intelligence) + 0x08,
                               task, 4, false);
        }
        At<uint32>(pNewPed, 0x6B8) =
            CTimer::m_snTimeInMilliseconds + 10000;
        uint64& pedFlags = At<uint64>(pNewPed, 0x584);
        if (nOrientationToCar != 2 || !bCarIsVan) {
            pedFlags |= uint64(0x3200000);
        } else {
            pedFlags = (pedFlags & ~uint64(0x3200001)) | 0x1200000;
        }
        At<void*>(pNewPed, 0x708) = pVehicle; // m_pMyVehicle
        vehicle->RegisterReference(
            reinterpret_cast<CEntity**>(
                static_cast<char*>(pNewPed) + 0x708));
        pedFlags |= uint64(1) << 38;
        SetClumpAlpha(ped->m_pRwObject, 0);

        if (pedType != PEDTYPE_COP) {
            int32 RandomInt = static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                (1.0f / 65536.0f) * 100.0f);
            char* gang = GangInfo + (pedType - PEDTYPE_GANG1) * 0x10;
            int32 weapon1 = At<int32>(gang, 0x04);
            int32 weapon2 = At<int32>(gang, 0x08);
            int32 weapon3 = At<int32>(gang, 0x0C);
            int32 weaponType;
            if (weapon3) {
                weaponType = RandomInt < 33   ? weapon1
                             : RandomInt < 66 ? weapon2
                                              : weapon3;
            } else if (!weapon2) {
                weaponType = weapon1;
            } else {
                weaponType = RandomInt > 49 ? weapon2 : weapon1;
            }
            if (weaponType) {
                PedGiveDelayedWeapon(pNewPed, weaponType, 25001);
                void* info = GetWeaponInfo(weaponType, 1);
                PedSetCurrentWeaponBySlot(pNewPed,
                                          At<int32>(info, 0x14));
            }
        }
        CWorld::Add(ped);

        void* pTaskKill = TaskNew(0x50);
        TaskComplexKillPedOnFootCtor(pTaskKill, FindPlayerPed(-1), -1,
                                     0, 0, 0, 1);
        alignas(8) char event[0x48];
        EventScriptCommandCtor(event, 3, pTaskKill, false);
        EventGroupAdd(static_cast<char*>(intelligence) + 0xC8, event,
                      false);
        EventScriptCommandDtor(event);
    }
    return true;
}
