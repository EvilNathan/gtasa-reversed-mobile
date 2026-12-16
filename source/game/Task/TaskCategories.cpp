// CTaskCategories — see TaskCategories.h for provenance,
// quirks and integration conflicts. Bodies follow the arm64
// disassembly at 0x667194..0x6672DC of the locked target.
#include "TaskCategories.h"

#include <cstring>

#include "../Core/Entity.h" // CEntity::GetType (m_info +0x5A)

// CPed::IsPlayer() const, 0x595400, reversed in Peds/Ped.cpp.
// Reached by asm label: Peds/Ped.h cannot be included here
// without its CPhysical stand-in colliding with
// Core/Physical.h's stub CPed in other TUs of this link
// (same pattern as Core/Streaming.cpp).
bool CPed_IsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");

uint8 CTaskCategories::ComputeTaskCategory(const CTask* pTask) {
    // TERAMATI: all three calls are IsKillPedTask inlined
    // (DWARF inline origins, TaskTypes.cpp:20/33/45) even
    // though the DWARF variable names speak of follow/flee
    // bools; the category assignments below reproduce the
    // observed transitions exactly (hit 1 -> 5, hit 2 -> 2,
    // hit 3 -> 4, starting from AMBIENT). The player bools
    // are always false after IsKillPedTask, so no assignment
    // for them survives in the binary; whether the original
    // source had such assignments is BELUM TERBUKTI.
    uint8 iTaskCategory = TASK_CATEGORY_AMBIENT;

    bool bIsKillPedTask = false;
    bool bIsKillPlayerTask = false;
    IsKillPedTask(pTask, bIsKillPedTask, bIsKillPlayerTask);
    if (bIsKillPedTask)
        iTaskCategory = TASK_CATEGORY_PLAYER_KILLER;

    bool bIsFollowPedTask = false;
    bool bIsFollowPlayerTask = false;
    IsKillPedTask(pTask, bIsFollowPedTask, bIsFollowPlayerTask);
    if (bIsFollowPedTask)
        iTaskCategory = TASK_CATEGORY_PED_FOLLOWER;

    bool bIsFleePedTask = false;
    bool bIsFleePlayerTask = false;
    IsKillPedTask(pTask, bIsFleePedTask, bIsFleePlayerTask);
    if (bIsFleePedTask)
        iTaskCategory = TASK_CATEGORY_PED_KILLER;

    return iTaskCategory;
}

void CTaskCategories::IsKillPedTask(const CTask* pTask,
                                    bool& bIsKillPedTask,
                                    bool& bIsKillPlayerTask) {
    bIsKillPedTask = false;
    bIsKillPlayerTask = false;
    const int32 iTaskType = pTask->GetTaskType();
    // Unsigned range check in the binary (sub 1019, cmp 2,
    // b.hi): exactly 1019..1021, negatives excluded.
    if (static_cast<uint32>(iTaskType - 1019) <= 2)
        bIsKillPedTask = true;
}

void CTaskCategories::IsFollowPedTask(const CTask*,
                                      bool& bIsFollowPedTask,
                                      bool& bIsFollowPlayerTask) {
    bIsFollowPedTask = false;
    bIsFollowPlayerTask = false;
}

void CTaskCategories::IsFleePedTask(const CTask* pTask,
                                    bool& bIsFleePedTask,
                                    bool& bIsFleePlayerTask) {
    bIsFleePedTask = false;
    bIsFleePlayerTask = false;
    const int32 iTaskType = pTask->GetTaskType();
    // 911 SmartFleeEntity / 909 FleeEntity (sibling headers);
    // both keep m_pFleeEntity at +0x18. Read by raw offset:
    // including either flee header pulls the duplicate
    // CTaskComplex copy that conflicts with Task.h.
    if (iTaskType != 911 && iTaskType != 909)
        return;
    const CEntity* pFleeEntity;
    std::memcpy(&pFleeEntity,
                reinterpret_cast<const char*>(pTask) + 0x18,
                sizeof(pFleeEntity));
    if (!pFleeEntity)
        return;
    // Inlined CEntity::GetType (DWARF): byte +0x5A & 7.
    if (pFleeEntity->GetType() != 3)
        return;
    bIsFleePedTask = true;
    if (CPed_IsPlayer(pFleeEntity))
        bIsFleePlayerTask = true;
}
