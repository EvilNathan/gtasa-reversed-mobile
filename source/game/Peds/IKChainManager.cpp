#include "IKChainManager.h"

#include <cstddef>

// Reimplemented from the arm64 disassembly of the locked
// target: IKChainManager_c 0x5D2FAC..0x5D3EA8 (21 ledger
// symbols; C1/C2 and D1/D2 share bodies). External
// calls/globals, all via PLT/GOT in the original:
//   List_c ctor/dtor/AddItem/RemoveItem/RemoveHead/
//     RemoveAll (Effects/fxList.cpp; IKChain.h's List_c
//     declares no methods, hence asm labels here)
//   IKChain_c::Init/Exit/Update/IsFacingTarget (direct
//     calls, IKChain.cpp; Exit is inlined in the original
//     at Exit/Reset/RemoveIKChain, called here instead)
//   CWorld::ms_nCurrentScanCode + ClearScanCodes,
//     CEntity::UpdateRpHAnim/GetIsOnScreen,
//     CPed::IsAlive, RpAnimBlendClumpGetAssociation,
//     TheCamera (PlayerWeaponMode u16 @ +0x80C)
//   CTaskManager::Get/SetTaskSecondary,
//     CTask::operator new, CTaskSimpleIKManager ctor/
//     GetTaskAtSlot/AddIKChainTask, CTaskSimpleIKChain::
//     BlendOut/GetIKChain, CTaskSimpleIKLookAt ctor/
//     UpdateLookAtInfo/GetLookAtEntity/GetLookAtOffset,
//     CTaskSimpleIKPointArm ctor/UpdatePointArmInfo
// CPed/CEntity fields are reached by DWARF offset:
// m_pRwObject +0x20, m_matrix +0x18 (position at matrix
// +0x30, else translate at +0x8), scan code u16 +0x48,
// m_pPedIntelligence +0x538 (task manager at +0x8 inside),
// bDontAcceptIKLookAts = byte +0x58E bit 6, CPedIK flags
// word +0x698 bit 4 (name BELUM TERBUKTI).
extern "C" {
void List_c_ctor(void* list) asm("_ZN6List_cC1Ev");
void List_c_dtor(void* list) asm("_ZN6List_cD1Ev");
int32 List_c_AddItem(void* list, ListItem_c* item)
    asm("_ZN6List_c7AddItemEP10ListItem_c");
int32 List_c_RemoveItem(void* list, ListItem_c* item)
    asm("_ZN6List_c10RemoveItemEP10ListItem_c");
ListItem_c* List_c_RemoveHead(void* list)
    asm("_ZN6List_c10RemoveHeadEv");
int32 List_c_RemoveAll(void* list) asm("_ZN6List_c9RemoveAllEv");

extern uint16 CWorld_ms_nCurrentScanCode
    asm("_ZN6CWorld19ms_nCurrentScanCodeE");
void CWorld_ClearScanCodes() asm("_ZN6CWorld14ClearScanCodesEv");
void CEntity_UpdateRpHAnim(void* entity)
    asm("_ZN7CEntity13UpdateRpHAnimEv");
bool CEntity_GetIsOnScreen(void* entity)
    asm("_ZN7CEntity13GetIsOnScreenEv");
bool CPed_IsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
void* RpAnimBlendClumpGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
extern uint8 TheCamera[] asm("TheCamera");

void* CTaskManager_GetTaskSecondary(const void* taskManager,
                                    int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void CTaskManager_SetTaskSecondary(void* taskManager, void* task,
                                   int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void* CTask_operator_new(std::size_t size) asm("_ZN5CTasknwEm");
void CTaskSimpleIKManager_ctor(void* task)
    asm("_ZN20CTaskSimpleIKManagerC1Ev");
void* CTaskSimpleIKManager_GetTaskAtSlot(void* task, int32 slot)
    asm("_ZN20CTaskSimpleIKManager13GetTaskAtSlotEi");
void CTaskSimpleIKManager_AddIKChainTask(void* task, void* chainTask,
                                         int32 slot)
    asm("_ZN20CTaskSimpleIKManager14AddIKChainTaskEP18CTaskSimpleIKChaini");
void CTaskSimpleIKChain_BlendOut(void* task, int32 blendTime)
    asm("_ZN18CTaskSimpleIKChain8BlendOutEi");
IKChain_c* CTaskSimpleIKChain_GetIKChain(void* task)
    asm("_ZN18CTaskSimpleIKChain10GetIKChainEv");
void CTaskSimpleIKLookAt_ctor(void* task, char* name,
                              CEntity* entity, int32 duration,
                              int32 boneTag, RwV3d offset,
                              bool8 keepHeadStill, float speed,
                              int32 blendTime, int32 priority)
    asm("_ZN19CTaskSimpleIKLookAtC1EPcP7CEntityii5RwV3dhfii");
void CTaskSimpleIKLookAt_UpdateLookAtInfo(
    void* task, char* name, CPed* ped, CEntity* entity,
    int32 duration, int32 boneTag, RwV3d offset,
    bool8 keepHeadStill, float speed, int32 blendTime,
    int32 priority)
    asm("_ZN19CTaskSimpleIKLookAt16UpdateLookAtInfoEPcP4CPedP7CEntityii5RwV3dhfii");
CEntity* CTaskSimpleIKLookAt_GetLookAtEntity(void* task)
    asm("_ZN19CTaskSimpleIKLookAt15GetLookAtEntityEv");
void CTaskSimpleIKPointArm_ctor(void* task, char* name, int32 arm,
                                CEntity* entity, int32 boneTag,
                                RwV3d offset, float speed,
                                int32 blendTime)
    asm("_ZN21CTaskSimpleIKPointArmC1EPciP7CEntityi5RwV3dfi");
void CTaskSimpleIKPointArm_UpdatePointArmInfo(void* task, char* name,
                                              CEntity* entity,
                                              int32 boneTag,
                                              RwV3d offset,
                                              float speed,
                                              int32 blendTime)
    asm("_ZN21CTaskSimpleIKPointArm18UpdatePointArmInfoEPcP7CEntityi5RwV3dfi");
}

// Outside extern "C": returns CVector by value.
CVector CTaskSimpleIKLookAt_GetLookAtOffset(void* task)
    asm("_ZN19CTaskSimpleIKLookAt15GetLookAtOffsetEv");

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(p) + offset);
}

// CPlaceable position: matrix pos, else translate.
const RwV3d& PositionOf(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    return matrix ? At<RwV3d>(matrix, 0x30)
                  : At<RwV3d>(entity, 0x8);
}

float DistSq(const RwV3d& a, const RwV3d& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// The CanAccept body, also inlined at PointArm's head.
bool8 CanAcceptDist(CPed* ped, float dist) {
    if (!At<void*>(ped, 0x20)) // m_pRwObject
        return 0;
    if (!CPed_IsAlive(ped))
        return 0;
    if (!CEntity_GetIsOnScreen(ped))
        return 0;
    if (dist >= 999.0f)
        return 1;
    if (At<uint16>(TheCamera, 0x80C) == 7) // PlayerWeaponMode
        return 1;
    return DistSq(PositionOf(ped), PositionOf(TheCamera)) >
                   dist * dist
               ? 0
               : 1;
}

void* TaskManagerOf(CPed* ped) {
    return At<uint8*>(ped, 0x538) + 0x8; // intelligence + mgr
}

// Secondary slot 5, created on demand. The original
// re-fetches it after SetTaskSecondary (TERAMATI quirk).
void* EnsureIKManager(CPed* ped) {
    void* mgr = CTaskManager_GetTaskSecondary(TaskManagerOf(ped), 5);
    if (!mgr) {
        mgr = CTask_operator_new(0x38);
        CTaskSimpleIKManager_ctor(mgr);
        CTaskManager_SetTaskSecondary(TaskManagerOf(ped), mgr, 5);
        mgr = CTaskManager_GetTaskSecondary(TaskManagerOf(ped), 5);
    }
    return mgr;
}

void* IKManagerOf(CPed* ped) {
    return CTaskManager_GetTaskSecondary(TaskManagerOf(ped), 5);
}

} // namespace

IKChainManager_c::IKChainManager_c() {
    // m_ikChains already constructed (ListItem_c only).
    List_c_ctor(&m_ikChainList);
    List_c_ctor(&m_ikChainPool);
}

IKChainManager_c::~IKChainManager_c() {
    List_c_dtor(&m_ikChainPool);
    List_c_dtor(&m_ikChainList);
    // m_ikChains destruct in reverse after the body.
}

bool8 IKChainManager_c::Init() {
    for (int32 i = 0; i < 32; i++)
        List_c_AddItem(&m_ikChainPool, &m_ikChains[i]);
    return 1;
}

void IKChainManager_c::Exit() {
    for (ListItem_c* item = m_ikChainList.m_head; item;
         item = item->m_next)
        static_cast<IKChain_c*>(item)->Exit();
    List_c_RemoveAll(&m_ikChainList);
    List_c_RemoveAll(&m_ikChainPool);
}

void IKChainManager_c::Reset() {
    for (ListItem_c* item = m_ikChainList.m_head; item;
         item = item->m_next)
        static_cast<IKChain_c*>(item)->Exit();
    List_c_RemoveAll(&m_ikChainList);
    List_c_RemoveAll(&m_ikChainPool);
    for (int32 i = 0; i < 32; i++)
        List_c_AddItem(&m_ikChainPool, &m_ikChains[i]);
}

void IKChainManager_c::Update(float timeStep) {
    for (int32 slot = 0; slot < 4; slot++) {
        uint16 scanCode = CWorld_ms_nCurrentScanCode;
        if (scanCode == 0xFFFF) {
            CWorld_ClearScanCodes();
            scanCode = 1;
        } else {
            scanCode = static_cast<uint16>(scanCode + 1);
        }
        CWorld_ms_nCurrentScanCode = scanCode;
        for (ListItem_c* item = m_ikChainList.m_head; item;
             item = item->m_next) {
            IKChain_c* chain = static_cast<IKChain_c*>(item);
            if (chain->m_slotId != slot)
                continue;
            CPed* ped = chain->m_pPed;
            if (ped && At<uint16>(ped, 0x48) != scanCode) {
                CEntity_UpdateRpHAnim(ped);
                At<uint16>(ped, 0x48) =
                    CWorld_ms_nCurrentScanCode;
            }
            chain->Update(timeStep);
        }
    }
}

IKChain_c* IKChainManager_c::AddIKChain(
    char* name, int32 slotId, CPed* ped, int32 effectorBoneTag,
    RwV3d effectorVec, int32 pivotBoneTag, CEntity* entity,
    int32 offsetBoneTag, RwV3d offsetPos, float speed,
    int32 priority) {
    IKChain_c* chain = static_cast<IKChain_c*>(
        List_c_RemoveHead(&m_ikChainPool));
    if (!chain)
        return nullptr;
    if (chain->Init(name, slotId, ped, effectorBoneTag,
                    effectorVec, pivotBoneTag, entity,
                    offsetBoneTag, offsetPos, speed, priority)) {
        List_c_AddItem(&m_ikChainList, chain);
        return chain;
    }
    List_c_AddItem(&m_ikChainPool, chain);
    return nullptr;
}

void IKChainManager_c::RemoveIKChain(IKChain_c* chain) {
    chain->Exit();
    List_c_RemoveItem(&m_ikChainList, chain);
    List_c_AddItem(&m_ikChainPool, chain);
}

bool8 IKChainManager_c::CanAccept(CPed* ped, float dist) {
    return CanAcceptDist(ped, dist);
}

bool8 IKChainManager_c::CanAcceptLookAt(CPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    if (!clump)
        return 0;
    if (!CPed_IsAlive(ped))
        return 0;
    if (!CEntity_GetIsOnScreen(ped))
        return 0;
    if (At<uint16>(TheCamera, 0x80C) != 7 &&
        DistSq(PositionOf(ped), PositionOf(TheCamera)) > 400.0f)
        return 0;
    if (At<uint8>(ped, 0x58E) & 0x40) { // bDontAcceptIKLookAts
        // Blend out any existing look task, still reject.
        // Manager and task are each fetched twice in the
        // original (TERAMATI quirk, kept).
        void* mgr = IKManagerOf(ped);
        if (!mgr)
            return 0;
        if (!CTaskSimpleIKManager_GetTaskAtSlot(mgr, 0))
            return 0;
        void* task = CTaskSimpleIKManager_GetTaskAtSlot(
            IKManagerOf(ped), 0);
        if (!task)
            return 0;
        CTaskSimpleIKChain_BlendOut(task, 250);
        return 0;
    }
    if (At<uint8>(ped, 0x698) & 0x10) // CPedIK flags bit 4
        return 0;
    for (uint32 animId = 0x12B; animId <= 0x12E; animId++) {
        if (RpAnimBlendClumpGetAssociation(clump, animId))
            return 0;
    }
    return 1;
}

void IKChainManager_c::LookAt(char* name, CPed* ped,
                              CEntity* entity, int32 duration,
                              int32 boneTag, RwV3d* offset,
                              bool8 keepHeadStill, float speed,
                              int32 blendTime, int32 priority,
                              bool8 force) {
    if (!force && !CanAcceptLookAt(ped))
        return;
    void* mgr = EnsureIKManager(ped);
    RwV3d offsetPos = offset ? *offset : RwV3d{0.0f, 0.0f, 0.0f};
    void* task = CTaskSimpleIKManager_GetTaskAtSlot(mgr, 0);
    if (!task) {
        void* lookTask = CTask_operator_new(0x70);
        CTaskSimpleIKLookAt_ctor(lookTask, name, entity, duration,
                                 boneTag, offsetPos,
                                 keepHeadStill, speed, blendTime,
                                 priority);
        CTaskSimpleIKManager_AddIKChainTask(mgr, lookTask, 0);
        return;
    }
    if (At<int8>(task, 0x6D) > priority) // existing priority
        return;
    bool8 taskKeepHeadStill = At<uint8>(task, 0x6C);
    if (!keepHeadStill && taskKeepHeadStill) {
        // Re-fetch manager + task; blend the old one out.
        void* oldTask = CTaskSimpleIKManager_GetTaskAtSlot(
            IKManagerOf(ped), 0);
        if (oldTask)
            CTaskSimpleIKChain_BlendOut(oldTask, 250);
        return;
    }
    CTaskSimpleIKLookAt_UpdateLookAtInfo(
        task, name, ped, entity, duration, boneTag, offsetPos,
        (keepHeadStill && taskKeepHeadStill) ? keepHeadStill
                                              : bool8(0),
        speed, blendTime, priority);
}

bool8 IKChainManager_c::IsLooking(CPed* ped) {
    void* mgr = IKManagerOf(ped);
    if (!mgr)
        return 0;
    return CTaskSimpleIKManager_GetTaskAtSlot(mgr, 0) ? 1 : 0;
}

void IKChainManager_c::AbortLookAt(CPed* ped, int32 blendTime) {
    // No manager null check in the original (quirk, kept).
    void* task =
        CTaskSimpleIKManager_GetTaskAtSlot(IKManagerOf(ped), 0);
    if (task)
        CTaskSimpleIKChain_BlendOut(task, blendTime);
}

CEntity* IKChainManager_c::GetLookAtEntity(CPed* ped) {
    void* mgr = IKManagerOf(ped);
    if (!mgr)
        return nullptr;
    void* task = CTaskSimpleIKManager_GetTaskAtSlot(mgr, 0);
    if (!task)
        return nullptr;
    return CTaskSimpleIKLookAt_GetLookAtEntity(task);
}

void IKChainManager_c::GetLookAtOffset(CPed* ped,
                                       CVector* offset) {
    void* mgr = IKManagerOf(ped);
    void* task =
        mgr ? CTaskSimpleIKManager_GetTaskAtSlot(mgr, 0)
            : nullptr;
    *offset = task ? CTaskSimpleIKLookAt_GetLookAtOffset(task)
                   : CVector(0.0f, 0.0f, 0.0f);
}

void IKChainManager_c::PointArm(char* name, int32 arm, CPed* ped,
                                CEntity* entity, int32 boneTag,
                                RwV3d* offset, float speed,
                                int32 blendTime, float dist) {
    if (!CanAcceptDist(ped, dist))
        return;
    void* mgr = EnsureIKManager(ped);
    RwV3d offsetPos = offset ? *offset : RwV3d{0.0f, 0.0f, 0.0f};
    int32 slot = arm + 1;
    void* task = CTaskSimpleIKManager_GetTaskAtSlot(mgr, slot);
    if (task) {
        CTaskSimpleIKPointArm_UpdatePointArmInfo(
            task, name, entity, boneTag, offsetPos, speed,
            blendTime);
        return;
    }
    void* armTask = CTask_operator_new(0x70);
    CTaskSimpleIKPointArm_ctor(armTask, name, arm, entity, boneTag,
                               offsetPos, speed, blendTime);
    CTaskSimpleIKManager_AddIKChainTask(mgr, armTask, slot);
}

bool8 IKChainManager_c::IsArmPointing(int32 arm, CPed* ped) {
    void* mgr = IKManagerOf(ped);
    if (!mgr)
        return 0;
    return CTaskSimpleIKManager_GetTaskAtSlot(mgr, arm + 1) ? 1
                                                             : 0;
}

void IKChainManager_c::AbortPointArm(int32 arm, CPed* ped,
                                     int32 blendTime) {
    // No manager null check in the original (quirk, kept).
    void* task = CTaskSimpleIKManager_GetTaskAtSlot(
        IKManagerOf(ped), arm + 1);
    if (task)
        CTaskSimpleIKChain_BlendOut(task, blendTime);
}

bool8 IKChainManager_c::IsFacingTarget(CPed* ped, int32 slot) {
    void* mgr = IKManagerOf(ped);
    if (!mgr)
        return 0;
    void* task = CTaskSimpleIKManager_GetTaskAtSlot(mgr, slot);
    if (!task)
        return 0;
    return CTaskSimpleIKChain_GetIKChain(task)->IsFacingTarget();
}
