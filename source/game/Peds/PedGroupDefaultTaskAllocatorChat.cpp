// CPedGroupDefaultTaskAllocatorChat::AllocateDefaultTasks
// 0x5AC108 (1052 bytes), from the arm64 disassembly of the
// locked target build. Reversed, NOT verified on device.
// GetType (weak 0x5B42A4, returns 3) is inline in the header.
//
// TERAMATI: `this` is never read. Present members are the
// non-null entries of group->m_membership.m_pMembers[0..7]
// (group+0x18..0x50, leader slot 7 included, no special
// case); their indices are compacted into a local list and
// `count` is how many there are. All 8 stack
// CTaskComplexSequences (stride 0x70) are constructed and
// destroyed (reverse order) even when count == 0, but only
// sequences[idx] for a present member idx is ever filled.
//
// Per present member (in index-list order):
//   AddTask(new CTaskComplexGoToPointAndStandStill(4,
//       member position, ms_fTargetRadius,
//       ms_fSlowDownDistance, false, false))   (new 0x38)
//   AddTask(new CTaskSimpleAchieveHeading(
//       member m_fCurrentHeading (+0x6C4),
//       ms_fHeadingChangeRateFrac,
//       ms_fHeadingTolerance))                 (new 0x20)
//   m_iRepeatMode = 1 (REPEAT_FOREVER, +0x60)
// Member position is the inline CEntity::GetPosition
// pattern: matrix (+0x18) translation at matrix+0x30 when
// a matrix exists, else the simple transform at ped+0x8;
// the original passes a pointer straight into the ped
// (TERAMATI), so a reference is passed here, not a copy.
// CPed is reached by raw offset to avoid including Ped.h
// (its stand-in chain clashes with the task headers).
//
// Then `count` chat rounds. Each round calls rand() twice
// (speaker first, duration second):
//   speaker  = trunc((rand() & 0xFFFF) * 1/65536 * count)
//   duration = 3000 + trunc((rand() & 0xFFFF) * 1/65536
//                           * 3000.0f)   (3000..5999)
// (constants 1.52587890625e-05f at 0x71354C and 3000.0f at
// 0x73B3FC, TERAMATI). Every present member's sequence gets
// one more task per round: the member at position
// `speaker` in the compacted index list gets
// new CTaskSimpleChat(duration) (new 0x40, inline ctor:
// RunTimedAnim(0, 12, 4.0f, -4.0f, duration, 416, "Chat",
// false) + vtable store), every other present member gets
// new CTaskSimpleStandStill(duration, false, false, 8.0f)
// (new 0x28). The countdown that picks the speaker is
// decremented past zero, so exactly one member chats per
// round (TERAMATI).
//
// Finally, for each present member idx: if `ped` is null
// or equals the default pair's ped
// (group->m_intelligence.m_defaultPedTaskPairs[idx], group
// +0x378 + idx*0x20), the pair's task slot is overwritten
// with sequences[idx].Clone() (vtable slot 2 in the
// original; the qualified call below names the same target
// directly, TERAMATI from the Sequence vtable layout).
//
// Quirks kept (TERAMATI): the ped filter applies only to
// the final Clone store — sequences, tasks and rand()
// calls happen for every present member regardless, and a
// filtered-out sequence is simply destroyed; membership
// decides who gets a sequence but the pair at the same
// index decides the store, so a pair whose ped is null or
// a different ped still receives the clone when `ped` is
// null (or matches that pair ped); the previous task
// pointer is overwritten without being deleted; with
// count > 6 a sequence is offered more than its 8 AddTask
// slots (2 + count), so the excess chat/stand-still tasks
// are deleted by AddTask itself; `group` and the
// CTask::operator new results are dereferenced unchecked.
#include "PedGroupDefaultTaskAllocatorChat.h"

#include "../Task/TaskComplexGoToPointAndStandStill.h"
#include "../Task/TaskComplexSequence.h"
#include "../Task/TaskSimpleAchieveHeading.h"
#include "../Task/TaskSimpleChat.h"
#include "../Task/TaskSimpleStandStill.h"

#include <cstdlib>

namespace {
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}
} // namespace

void CPedGroupDefaultTaskAllocatorChat::AllocateDefaultTasks(
    CPedGroup* group, CPed* ped) const {
    int32 indices[8];
    int32 count = 0;
    for (int32 i = 0; i < 8; i++) {
        if (group->m_membership.m_pMembers[i])
            indices[count++] = i;
    }

    CTaskComplexSequence sequences[8];

    if (count > 0) {
        for (int32 k = 0; k < count; k++) {
            const int32 idx = indices[k];
            const CPed* member =
                group->m_membership.m_pMembers[idx];
            const void* matrix = At<const void*>(member, 0x18);
            const CVector& position =
                matrix ? At<CVector>(matrix, 0x30)
                       : At<CVector>(member, 0x8);
            sequences[idx].AddTask(
                new CTaskComplexGoToPointAndStandStill(
                    4, position,
                    CTaskComplexGoToPointAndStandStill::
                        ms_fTargetRadius,
                    CTaskComplexGoToPointAndStandStill::
                        ms_fSlowDownDistance,
                    false, false));
            sequences[idx].AddTask(
                new CTaskSimpleAchieveHeading(
                    At<float>(member, 0x6C4),
                    CTaskSimpleAchieveHeading::
                        ms_fHeadingChangeRateFrac,
                    CTaskSimpleAchieveHeading::
                        ms_fHeadingTolerance));
            sequences[idx].m_iRepeatMode =
                CTaskComplexSequence::REPEAT_FOREVER;
        }
    }

    if (count >= 1) {
        for (int32 round = 0; round < count; round++) {
            const int32 speakerRand = std::rand();
            const int32 durationRand = std::rand();
            const int32 duration =
                static_cast<int32>(
                    static_cast<float>(durationRand & 0xFFFF) *
                    1.52587890625e-05f * 3000.0f) +
                3000;
            int32 speaker = static_cast<int32>(
                static_cast<float>(speakerRand & 0xFFFF) *
                1.52587890625e-05f *
                static_cast<float>(count));
            for (int32 k = 0; k < count; k++) {
                const int32 idx = indices[k];
                if (speaker != 0) {
                    sequences[idx].AddTask(
                        new CTaskSimpleStandStill(duration,
                                                  false, false,
                                                  8.0f));
                } else {
                    sequences[idx].AddTask(
                        new CTaskSimpleChat(duration));
                }
                speaker--;
            }
        }

        auto& pairs =
            group->m_intelligence.m_defaultPedTaskPairs;
        for (int32 k = 0; k < count; k++) {
            const int32 idx = indices[k];
            if (!ped || pairs[idx].m_pPed == ped) {
                pairs[idx].m_pTask =
                    sequences[idx]
                        .CTaskComplexSequence::Clone();
            }
        }
    }
}
