// See header. This TU is the key-function TU
// (AllocateDefaultTasks is the first non-inline virtual), so
// it emits the vtable plus the weak inline GetType, matching
// the locked build's symbol set. Externals are all already
// reversed: CTask::operator new (Task.cpp), the
// CTaskComplexFollowLeaderInFormation /
// CTaskComplexWanderGang ctors and
// CTaskComplexWander::ms_fTargetRadius (0.5f @ 0x760A48).
// Only ms_offsets is not defined in the repo yet (see
// header). Allocation uses ::new(mem) on an explicit
// CTask::operator new call, as in the original: a plain new
// expression would add a null check the locked build does
// not have (the ctor runs on the result unchecked, quirk
// TERAMATI).

#include "PedGroupDefaultTaskAllocatorFollowLimited.h"

#include "PedGroup.h" // CPedGroup, membership, intelligence pairs
#include "../Task/TaskComplexFollowLeaderInFormation.h"
#include "../Task/TaskComplexWanderGang.h" // + CTaskComplexWander

#include <cstdlib>
#include <new>

// 0x5ABD98
void CPedGroupDefaultTaskAllocatorFollowLimited::
    AllocateDefaultTasks(CPedGroup* group, CPed* ped) const {
    CPedTaskPair* pairs =
        group->m_intelligence.m_defaultPedTaskPairs;
    for (int32 i = 0; i < 7; i++) {
        if (!pairs[i].m_pPed || (ped && pairs[i].m_pPed != ped))
            continue;
        void* mem = CTask::operator new(
            sizeof(CTaskComplexFollowLeaderInFormation)); // 0x40
        const auto& offset =
            CTaskComplexFollowLeaderInFormation::ms_offsets
                .m_offsets[i];
        CVector vec(offset.x, offset.y, 0.0f);
        pairs[i].m_pTask = ::new (mem)
            CTaskComplexFollowLeaderInFormation(
                group, group->m_membership.m_pMembers[7], vec,
                10.0f);
    }
    if (pairs[7].m_pPed && (!ped || pairs[7].m_pPed == ped)) {
        void* mem = CTask::operator new(
            sizeof(CTaskComplexWanderGang)); // 0x48
        // fcvtzs #3: trunc(frac16 * 8), direction 0..7.
        uint8 direction = static_cast<uint8>(static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 8.0f));
        pairs[7].m_pTask = ::new (mem) CTaskComplexWanderGang(
            4, direction, 5000, true,
            CTaskComplexWander::ms_fTargetRadius);
    }
}
