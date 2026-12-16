// CPedGroupDefaultTaskAllocatorFollowAnyMeans::
// AllocateDefaultTasks 0x5ABC80 (280 bytes), from the arm64
// disassembly of the locked target build. Reversed, NOT
// verified on device. GetType (weak 0x5B428C, returns 0) is
// inline in the header.
//
// TERAMATI: `this` is never read. Follower pairs are
// group+0x378 + i*0x20 for i in 0..6 (i.e.
// group->m_intelligence.m_defaultPedTaskPairs[i], ped at
// +0x0, task slot at +0x8); the leader pair is i == 7
// (group+0x458). A pair is (re)allocated iff its ped is
// non-null and (ped == nullptr || pair ped == ped).
// Followers get CTask::operator new(0x38) (PLT -> 0x5D7414)
// + CTaskComplexFollowLeaderAnyMeans(group,
// group->m_membership.m_pMembers[7] (group+0x50, the
// membership leader, possibly null), CVector(x, y, 0))
// where (x, y) is
// CTaskComplexFollowLeaderInFormation::ms_offsets.
// m_offsets[i] (GOT -> 0xC9F594, stride 8, read only when
// the pair matches). The leader pair gets
// CTask::operator new(0x48), then rand() (PLT -> libc),
// direction = trunc((rand() & 0xFFFF) * 1.52587890625e-05f
// * 8) (fcvtzs #3, constant at 0x71354C), then
// CTaskComplexWanderGang(4, direction, 5000, true,
// CTaskComplexWander::ms_fTargetRadius) (GOT -> 0x760A48).
// The new-expression below keeps the allocation sequenced
// before the rand() in its initializer (C++17, INFERENSI
// from the language rule, matching the disassembly order).
//
// Quirks kept (TERAMATI): the previous task pointer in a
// slot is overwritten without being deleted (the caller,
// CPedGroupIntelligence::ComputeDefaultTasks, flushes the
// pairs first; a stale task here would leak); `group` is
// dereferenced with no null check; the same ped in several
// pairs gets a separate fresh task per pair, of the kind
// its pair index dictates; a null membership leader is
// passed through to the follow task ctor as-is.
#include "PedGroupDefaultTaskAllocatorFollowAnyMeans.h"

#include "PedGroup.h" // CPedGroup layout (membership/intelligence)
#include "../Task/TaskComplexFollowLeaderAnyMeans.h"
#include "../Task/TaskComplexFollowLeaderInFormation.h" // ms_offsets
#include "../Task/TaskComplexWanderGang.h" // + CTaskComplexWander

#include <cstdlib>

void CPedGroupDefaultTaskAllocatorFollowAnyMeans::
    AllocateDefaultTasks(CPedGroup* group, CPed* ped) const {
    auto& pairs = group->m_intelligence.m_defaultPedTaskPairs;
    for (int32 i = 0; i < 7; i++) {
        if (pairs[i].m_pPed && (!ped || pairs[i].m_pPed == ped)) {
            const auto& offset =
                CTaskComplexFollowLeaderInFormation::ms_offsets
                    .m_offsets[i];
            pairs[i].m_pTask =
                new CTaskComplexFollowLeaderAnyMeans(
                    group, group->m_membership.m_pMembers[7],
                    CVector(offset.x, offset.y, 0.0f));
        }
    }
    if (pairs[7].m_pPed && (!ped || pairs[7].m_pPed == ped)) {
        pairs[7].m_pTask = new CTaskComplexWanderGang(
            4,
            static_cast<uint8>(static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 8.0f)),
            5000, true, CTaskComplexWander::ms_fTargetRadius);
    }
}
