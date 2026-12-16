// CPedGroupDefaultTaskAllocatorRandom::
// AllocateDefaultTasks 0x5AC524 (264 bytes), from the arm64
// disassembly of the locked target build. Reversed, NOT
// verified on device. GetType (weak 0x5B42AC, returns 5) is
// inline in the header.
//
// TERAMATI: `this` is never read and there is no rand()
// call despite the class name (any randomness lives inside
// the gang tasks themselves; BELUM TERBUKTI here). Follower
// pairs are group+0x378 + i*0x20 for i in 0..6 (i.e.
// group->m_intelligence.m_defaultPedTaskPairs[i], ped at
// +0x0, task slot at +0x8); the leader pair is i == 7
// (group+0x458, task slot group+0x460). A pair is
// (re)allocated iff its ped is non-null and
// (ped == nullptr || pair ped == ped). Followers get
// CTask::operator new(0x60) (PLT -> 0x5D7414) +
// CTaskComplexGangFollower(group,
// group->m_membership.m_pMembers[7] (group+0x50, the
// membership leader, possibly null), (uint8)i,
// CVector(x, y, 0), 10.0f) where (x, y) is
// CTaskComplexFollowLeaderInFormation::ms_offsets
// .m_offsets[i] (GOT -> 0xC9F594, stride 8, read only when
// the pair matches); the task is stored, then
// SetFollowLeader(group->m_followLeader (group+0x8, bool8,
// re-read after the store) ? 1 : 0) is called on it. The
// leader pair gets CTask::operator new(0x48) +
// CTaskComplexGangLeader(group), stored with no follow-up
// call.
//
// Quirks kept (TERAMATI): the previous task pointer in a
// slot is overwritten without being deleted (the caller,
// CPedGroupIntelligence::ComputeDefaultTasks, flushes the
// pairs first; a stale task here would leak); `group` is
// dereferenced with no null check; the same ped in several
// pairs gets a separate fresh task per pair, of the kind
// its pair index dictates, never by membership role; a
// null membership leader is passed through to the follower
// ctor as-is; m_iSlot/m_matchID/m_bUsedTask are untouched.
#include "PedGroupDefaultTaskAllocatorRandom.h"

#include "../Task/TaskComplexFollowLeaderInFormation.h" // ms_offsets
#include "../Task/TaskComplexGangFollower.h"
#include "../Task/TaskComplexGangLeader.h"

void CPedGroupDefaultTaskAllocatorRandom::AllocateDefaultTasks(
    CPedGroup* group, CPed* ped) const {
    auto& pairs = group->m_intelligence.m_defaultPedTaskPairs;
    for (int32 i = 0; i < 7; i++) {
        if (pairs[i].m_pPed && (!ped || pairs[i].m_pPed == ped)) {
            const auto& offset =
                CTaskComplexFollowLeaderInFormation::ms_offsets
                    .m_offsets[i];
            auto* task = new CTaskComplexGangFollower(
                group, group->m_membership.m_pMembers[7],
                static_cast<uint8>(i),
                CVector(offset.x, offset.y, 0.0f), 10.0f);
            pairs[i].m_pTask = task;
            task->SetFollowLeader(group->m_followLeader ? 1 : 0);
        }
    }
    if (pairs[7].m_pPed && (!ped || pairs[7].m_pPed == ped))
        pairs[7].m_pTask = new CTaskComplexGangLeader(group);
}
