#include "TaskAllocatorKillThreatsDriveby.h"

#include <cstdlib> // rand (libc, as in the original)

#include "../Core/Timer.h"     // CTimer::m_snTimeInMilliseconds
#include "../Peds/PedGroups.h" // CPedGroup layout, CPedGroups
#include "TaskComplexKillPedGroupOnFoot.h"
#include "TaskComplexKillPedOnFoot.h"
#include "TaskComplexSequence.h"
#include "TaskSimpleGangDriveBy.h"
#include "TaskSimpleRunTimedAnim.h"

// Externals reached by asm label with the original mangled
// names (TERAMATI from PLT/GOT relocations). Ped raw offsets:
// +0x538 ped intelligence (task manager at +0x08 inside it),
// +0x585 bit0 in-vehicle, +0x708 vehicle (driver at +0x5A0).
extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtPedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindTaskByType(const void* taskManager, int32 slot,
                        int32 type)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
void ExtComputeClosestPeds(void* group, void* threatGroup,
                           void** closestPeds)
    asm("_ZN30CTaskAllocatorKillThreatsBasic18ComputeClosestPeds"
        "ER9CPedGroupS1_PP4CPed");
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
// (address point +0x10). Weak: host tests link with these
// null instead of stubbing the vtables.
__attribute__((weak)) extern char vtSimpleNone[]
    asm("_ZTV15CTaskSimpleNone");
__attribute__((weak)) extern char vtSimpleLookAbout[]
    asm("_ZTV20CTaskSimpleLookAbout");
} // extern "C"

namespace {

template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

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

// In a vehicle and not its driver (no vehicle null check,
// quirk TERAMATI). Returns false for on-foot members and for
// drivers, who are skipped by the caller only in the second
// case — hence the tri-state via the out parameter.
bool InVehicle(const void* ped) {
    return (At<uint8>(ped, 0x585) & 1) != 0;
}
bool IsDriver(const void* ped) {
    return At<const void*>(At<const void*>(ped, 0x708), 0x5A0) ==
           ped;
}

// Stack GangDriveBy (60.0 range, 90, style 8, not seatRHS)
// plus stack CTaskSimpleNone as the secondary task.
void GiveDriveBy(CPedGroupIntelligence* intel, CPed* member,
                 void* target) {
    CTaskSimpleGangDriveBy driveBy(
        static_cast<CEntity*>(target), nullptr, 60.0f, 90, 8,
        false);
    NoneTaskShell noneTask;
    SetVTable(&noneTask, vtSimpleNone);
    intel->SetEventResponseTask(member, true, driveBy, false,
                                noneTask, -1);
}

} // namespace

// 0x66A740 (C1/C2)
CTaskAllocatorKillThreatsDriveby::CTaskAllocatorKillThreatsDriveby(
    CPed* pThreatPed)
    : m_pThreatPed(pThreatPed) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pThreatPed != nullptr)
        ExtRegisterReference(
            m_pThreatPed,
            reinterpret_cast<void**>(&m_pThreatPed));
}

// 0x66A774 (D1/D2; D0 0x66A79C adds the pool free, inlined
// in the original). m_pThreatPed is not nulled.
CTaskAllocatorKillThreatsDriveby::
    ~CTaskAllocatorKillThreatsDriveby() {
    if (m_pThreatPed != nullptr)
        ExtCleanUpOldReference(
            m_pThreatPed,
            reinterpret_cast<void**>(&m_pThreatPed));
}

// 0x66AF08
int32 CTaskAllocatorKillThreatsDriveby::GetType() const {
    return 11;
}

// 0x66A81C. The CTaskTimer logic is inlined in the original;
// the repeated clock reads and the stopped-timer re-arm are
// replicated as read (TERAMATI). AllocateTasks is called
// virtually (slot 2) so subclasses dispatch correctly, and
// its (void) result is discarded; this is always returned.
CTaskAllocator* CTaskAllocatorKillThreatsDriveby::ProcessGroup(
    CPedGroupIntelligence* intel) {
    uint32 start;
    uint32 now;
    if (m_timer.m_bIsActive != 0) {
        if (m_timer.m_bIsStopped != 0) {
            now = CTimer::m_snTimeInMilliseconds;
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = static_cast<int32>(now);
            start = now;
        } else {
            start = static_cast<uint32>(m_timer.m_iStartTime);
            now = CTimer::m_snTimeInMilliseconds;
        }
    } else {
        now = CTimer::m_snTimeInMilliseconds;
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(now);
        m_timer.m_iDuration = 0;
        if (m_timer.m_bIsStopped != 0) {
            now = CTimer::m_snTimeInMilliseconds;
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = static_cast<int32>(now);
            start = now;
        } else {
            start = static_cast<uint32>(m_timer.m_iStartTime);
            now = CTimer::m_snTimeInMilliseconds;
        }
    }
    // Unsigned expiry compare (quirk TERAMATI).
    if (static_cast<uint32>(m_timer.m_iDuration) + start > now)
        return this;
    m_timer.m_iStartTime = static_cast<int32>(now);
    m_timer.m_iDuration = 5000;
    m_timer.m_bIsActive = 1;
    static_cast<CTaskAllocator*>(this)->AllocateTasks(intel);
    return this;
}

// 0x66A8C8
void CTaskAllocatorKillThreatsDriveby::AllocateTasks(
    CPedGroupIntelligence* intel) {
    intel->FlushTasks(intel->m_pedTaskPairs, nullptr);
    intel->FlushTasks(intel->m_secondaryPedTaskPairs, nullptr);
    if (m_pThreatPed == nullptr)
        return;
    CPedGroup* group = intel->m_pPedGroup;
    // Threat's BeInGroup task (slot 3, type 243); its group
    // id at +0x18 indexes ms_groups with no range check, and
    // the recomputed element is what is compared/passed on
    // (quirks TERAMATI).
    const void* pedIntelligence =
        At<const void*>(m_pThreatPed, 0x538);
    const void* beInGroup = ExtFindTaskByType(
        static_cast<const uint8*>(pedIntelligence) + 0x8, 3, 243);
    if (beInGroup != nullptr) {
        const int32 groupId = At<int32>(beInGroup, 0x18);
        CPedGroup* threatGroup = &CPedGroups::ms_groups[groupId];
        if (threatGroup == group)
            return;
        CPed* closestPeds[8];
        ExtComputeClosestPeds(
            group, threatGroup,
            reinterpret_cast<void**>(closestPeds));
        for (int32 i = 0; i < 8; i++) {
            CPed* member = group->m_membership.GetMember(i);
            if (member == nullptr || ExtPedIsPlayer(member))
                continue;
            if (!InVehicle(member)) {
                CTaskComplexKillPedGroupOnFoot killTask(
                    groupId, closestPeds[i]);
                NoneTaskShell noneTask;
                SetVTable(&noneTask, vtSimpleNone);
                intel->SetEventResponseTask(
                    member, true, killTask, false, noneTask, -1);
            } else if (!IsDriver(member)) {
                GiveDriveBy(intel, member, closestPeds[i]);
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
            if (!InVehicle(member)) {
                CTaskComplexSequence sequence;
                sequence.AddTask(new CTaskComplexKillPedOnFoot(
                    m_pThreatPed, -1, 0, 0, 0, 1));
                // Allocation precedes rand() (TERAMATI).
                // Duration 1000..1999: (rand & 0xFFFF) / 65536
                // * 1000, truncated, + 1000 (float constants
                // TERAMATI). Anim 9, task type 422, name
                // "LookAbout", vtable overwritten afterwards.
                void* mem = CTask::operator new(0x40);
                const int32 duration =
                    static_cast<int32>(
                        static_cast<float>(rand() & 0xFFFF) *
                        1.52587890625e-05f * 1000.0f) +
                    1000;
                // C2 via asm label: placement new is hidden by
                // CTask::operator new, and C2 is what the
                // original calls (TERAMATI).
                ExtRunTimedAnimCtor(mem, 0, 9, 4.0f, -4.0f,
                                    duration, 422, "LookAbout",
                                    false);
                CTaskSimpleRunTimedAnim* lookAbout =
                    static_cast<CTaskSimpleRunTimedAnim*>(mem);
                SetVTable(lookAbout, vtSimpleLookAbout);
                sequence.AddTask(lookAbout);
                NoneTaskShell noneTask;
                SetVTable(&noneTask, vtSimpleNone);
                intel->SetEventResponseTask(
                    member, true, sequence, false, noneTask, -1);
            } else if (!IsDriver(member)) {
                GiveDriveBy(intel, member, m_pThreatPed);
            }
        }
        ExtInterestingEventsAdd(
            gInterestingEvents, 23,
            group->m_membership.GetLeader());
    }
}
