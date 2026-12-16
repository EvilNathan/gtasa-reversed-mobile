// CPedGroupDefaultTaskAllocatorStandStill::
// AllocateDefaultTasks 0x5ABEC0 (584 bytes), from the arm64
// disassembly of the locked target build. Reversed, NOT
// verified on device. GetType (weak 0x5B429C, returns 2) is
// inline in the header.
//
// TERAMATI: `this` is never read. The loop over the 8
// default pairs is fully unrolled (pair ped at group
// +0x378 + i*0x20, task slot at +0x8 from it, i.e.
// group->m_intelligence.m_defaultPedTaskPairs[i]). A pair
// is (re)allocated iff its ped is non-null and
// (ped == nullptr || pair ped == ped). Allocation is
// CTask::operator new(0x18) (PLT -> 0x5D7414) followed by
// CTaskComplex::CTaskComplex() (PLT -> 0x5D7500) and the
// CTaskComplexBeStill vtable store (GOT _ZTV19CTaskComplex
// BeStill + 0x10) — exactly `new CTaskComplexBeStill()`
// with its inline ctor; no other field is written.
//
// Quirks kept (TERAMATI): the previous task pointer in the
// slot is overwritten without being deleted (the caller,
// CPedGroupIntelligence::ComputeDefaultTasks, flushes the
// pairs first; a stale task here would leak); `group` is
// dereferenced with no null check; the same ped in several
// pairs gets a separate fresh task per pair.
#include "PedGroupDefaultTaskAllocatorStandStill.h"

#include "../Task/TaskComplexBeStill.h"

void CPedGroupDefaultTaskAllocatorStandStill::
    AllocateDefaultTasks(CPedGroup* group, CPed* ped) const {
    for (auto& pair :
         group->m_intelligence.m_defaultPedTaskPairs) {
        if (pair.m_pPed && (!ped || pair.m_pPed == ped))
            pair.m_pTask = new CTaskComplexBeStill();
    }
}
