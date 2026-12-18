#include "TaskAllocatorKillThreatsBasicRandomGroup.h"

#include <cstdlib> // rand (libc, as in the original)

#include "../Peds/PedGroups.h" // CPedGroup layout, CPedGroups
#include "TaskComplexKillPedGroupOnFoot.h"
#include "TaskComplexKillPedOnFoot.h"
#include "TaskComplexSeekCoverUntilTargetDead.h"
#include "TaskComplexSequence.h"
#include "TaskSimpleRunTimedAnim.h"

// Externals reached by asm label with the original mangled
// names (TERAMATI from PLT/GOT relocations); CPed layout is
// not needed beyond the noted raw offsets. This TU is the
// key-function TU (AllocateTasks is the first non-inline
// virtual), so it emits the vtable plus the weak inline
// D0/GetType, matching the locked build's symbol set. The
// generated D0 calls the base D2 and the pool operator
// delete instead of inlining both (vptr store to the base
// vtable, CleanUpOldReference, pool free stride 0x30) —
// same observable effect (INFERENSI from the reversed base
// bodies), different codegen from the locked build.
extern "C" {
bool ExtPedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtWeaponIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
void ExtRunTimedAnimCtor(void* self, int32 animGroup, int32 animId,
                         float blend, float blendOut, int32 duration,
                         int32 taskType, const char* taskName,
                         bool holdLastFrame)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationId"
        "ffiiPKcb");
void ExtInterestingEventsAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
extern char gInterestingEvents[] asm("g_InterestingEvents");
// Inline-built CTaskSimpleNone / CTaskSimpleLookAbout get
// their vtable pointers from the original vtable symbols
// (address point +0x10), like the other task TUs. Weak:
// host tests link with these null instead of stubbing the
// vtables.
__attribute__((weak)) extern char vtSimpleNone[]
    asm("_ZTV15CTaskSimpleNone");
__attribute__((weak)) extern char vtSimpleLookAbout[]
    asm("_ZTV20CTaskSimpleLookAbout");
} // extern "C"

namespace {

void SetVTable(void* obj, char* vtable) {
    *reinterpret_cast<void**>(obj) = vtable + 0x10;
}

// Stack CTaskSimpleNone is built as CTaskSimple with the
// vtable overwritten (quirk TERAMATI); CTaskSimple is
// abstract, so a same-size concrete shell stands in — its
// vptr is overwritten before any use, dtor is the base's.
struct NoneTaskShell : CTaskSimple {
    CTask* Clone() const override { return nullptr; }
    int32 GetTaskType() const override { return 200; }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
    bool ProcessPed(CPed*) override { return false; }
};

// Inlined CPed::GetWeapon (TERAMATI): signed-byte weapon
// index at ped+0x8DC into the 0x20-stride weapon array at
// ped+0x730, no range check.
bool WeaponIsMelee(const void* ped) {
    const uint8* base = static_cast<const uint8*>(ped);
    const int32 index = static_cast<int8>(base[0x8DC]);
    return ExtWeaponIsTypeMelee(base + 0x730 + index * 0x20);
}

// Stack CTaskSimpleNone as the secondary task (built as
// CTaskSimple with the vtable pointer overwritten, quirk
// TERAMATI).
void GiveTask(CPedGroupIntelligence* intel, CPed* member,
              const CTask& primary) {
    NoneTaskShell noneTask;
    SetVTable(&noneTask, vtSimpleNone);
    intel->SetEventResponseTask(member, true, primary, false,
                                noneTask, -1);
}

} // namespace

// 0x66A38C. Like the base AllocateTasks, except a melee
// member facing a non-melee threat ped seeks cover until
// the threat is dead instead of attacking (TERAMATI). The
// threat weapon is re-read per melee member; a non-melee
// member never triggers that read (short-circuit order
// TERAMATI).
void CTaskAllocatorKillThreatsBasicRandomGroup::AllocateTasks(
    CPedGroupIntelligence* intel) {
    intel->FlushTasks(intel->m_pedTaskPairs, nullptr);
    intel->FlushTasks(intel->m_secondaryPedTaskPairs, nullptr);
    if (m_pThreatPed == nullptr)
        return;
    CPedGroup* group = intel->m_pPedGroup;
    CPedGroup* threatGroup = CPedGroups::GetPedsGroup(m_pThreatPed);
    if (threatGroup != nullptr) {
        const int32 groupId = CPedGroups::GetGroupId(threatGroup);
        // No range check on groupId, and the recomputed array
        // element (not threatGroup) is what gets passed on.
        CPedGroup* threatGroupById = &CPedGroups::ms_groups[groupId];
        if (threatGroupById == group)
            return;
        CPed* closestPeds[8];
        CTaskAllocatorKillThreatsBasic::ComputeClosestPeds(
            *group, *threatGroupById, closestPeds);
        for (int32 i = 0; i < 8; i++) {
            CPed* member = group->m_membership.GetMember(i);
            if (member == nullptr || ExtPedIsPlayer(member))
                continue;
            if (WeaponIsMelee(member) &&
                !WeaponIsMelee(m_pThreatPed)) {
                CTaskComplexSeekCoverUntilTargetDead task(groupId);
                GiveTask(intel, member, task);
            } else {
                CTaskComplexKillPedGroupOnFoot task(groupId,
                                                    closestPeds[i]);
                GiveTask(intel, member, task);
            }
        }
        ExtInterestingEventsAdd(
            gInterestingEvents, 24,
            group->m_membership.GetLeader());
    } else {
        for (int32 i = 0; i < 8; i++) {
            CPed* member = group->m_membership.GetMember(i);
            if (member == nullptr || ExtPedIsPlayer(member))
                continue;
            if (WeaponIsMelee(member) &&
                !WeaponIsMelee(m_pThreatPed)) {
                CTaskComplexSeekCoverUntilTargetDead task(
                    m_pThreatPed);
                GiveTask(intel, member, task);
                continue;
            }
            CTaskComplexSequence sequence;
            sequence.AddTask(new CTaskComplexKillPedOnFoot(
                m_pThreatPed, -1, 0, 0, 0, 1));
            // Allocation precedes rand() (TERAMATI). Duration
            // 1000..1999 from rand() (float ops and constants
            // TERAMATI: (rand & 0xFFFF) / 65536 * 1000,
            // truncated, + 1000). Anim 9, task type 422, name
            // "LookAbout", vtable overwritten afterwards.
            void* mem = CTask::operator new(0x40);
            const int32 duration =
                static_cast<int32>(
                    static_cast<float>(rand() & 0xFFFF) *
                    1.52587890625e-05f * 1000.0f) +
                1000;
            // C2 via asm label: placement new is hidden by
            // CTask::operator new, and C2 is what the original
            // calls (TERAMATI).
            ExtRunTimedAnimCtor(mem, 0, 9, 4.0f, -4.0f, duration,
                                422, "LookAbout", false);
            CTaskSimpleRunTimedAnim* lookAbout =
                static_cast<CTaskSimpleRunTimedAnim*>(mem);
            SetVTable(lookAbout, vtSimpleLookAbout);
            sequence.AddTask(lookAbout);
            GiveTask(intel, member, sequence);
        }
        ExtInterestingEventsAdd(
            gInterestingEvents, 23,
            group->m_membership.GetLeader());
    }
}
