#include "TaskAllocatorKillThreatsBasic.h"

#include <cstdlib> // rand (libc, as in the original)

#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds
#include "../Peds/PedGroups.h" // CPedGroup layout, CPedGroups
#include "TaskComplexKillPedGroupOnFoot.h"
#include "TaskComplexKillPedOnFoot.h"
#include "TaskComplexSequence.h"
#include "TaskSimpleRunTimedAnim.h"

// Externals reached by asm label with the original mangled
// names (TERAMATI from PLT/GOT relocations); CPed/CEntity
// layouts are not needed beyond the noted raw offsets.
extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtPedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtPedIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
void ExtInterestingEventsAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
extern char gInterestingEvents[] asm("g_InterestingEvents");
// Inline-built CTaskSimpleNone / CTaskSimpleLookAbout get
// their vtable pointers from the original vtable symbols
// (address point +0x10), like the other task TUs.
__attribute__((weak)) extern char vtSimpleNone[]
    asm("_ZTV15CTaskSimpleNone");
__attribute__((weak)) extern char vtSimpleLookAbout[]
    asm("_ZTV20CTaskSimpleLookAbout");
} // extern "C"

namespace {
// Position floats of a ped (matrix+0x30, else ped+0x08).
const float* PedPos(const void* ped) {
    const void* matrix =
        *reinterpret_cast<void* const*>(static_cast<const uint8*>(ped) +
                                        0x18);
    const uint8* base =
        static_cast<const uint8*>(matrix != nullptr ? matrix : ped);
    return reinterpret_cast<const float*>(
        base + (matrix != nullptr ? 0x30 : 0x08));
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
} // namespace

// 0x669A78 (C1/C2)
CTaskAllocatorKillThreatsBasic::CTaskAllocatorKillThreatsBasic(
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

// 0x66ACF4 (D1/D2; D0 0x669AAC adds the pool operator delete,
// inlined in the original). m_pThreatPed is not nulled.
CTaskAllocatorKillThreatsBasic::~CTaskAllocatorKillThreatsBasic() {
    if (m_pThreatPed != nullptr)
        ExtCleanUpOldReference(
            m_pThreatPed,
            reinterpret_cast<void**>(&m_pThreatPed));
}

// 0x66AF00
int32 CTaskAllocatorKillThreatsBasic::GetType() const { return 9; }

// 0x669B2C. The CTaskTimer logic is inlined in the original;
// the repeated clock reads and the stopped-timer re-arm are
// replicated as read (TERAMATI). AllocateTasks is called
// virtually (slot 2) so subclasses dispatch correctly.
CTaskAllocator* CTaskAllocatorKillThreatsBasic::ProcessGroup(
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
    if (static_cast<uint32>(m_timer.m_iDuration) + start > now)
        return this;
    m_timer.m_iStartTime = static_cast<int32>(now);
    m_timer.m_iDuration = 5000;
    m_timer.m_bIsActive = 1;
    static_cast<CTaskAllocator*>(this)->AllocateTasks(intel);
    return this;
}

// 0x669E94 (static). Greedy closest-ped assignment: squared
// distances own[i] x threat[j] (FLT_MAX when either side is
// missing/dead, or the own ped is the player; the threat
// side has no player check), then 8 rounds picking the
// global minimum (strict <, so the first minimum wins ties
// and NaN distances are never picked), blanking its row and
// column. Finally the threat leader (else first living
// threat member 0..6; slot 7 is the leader) fills every
// still-null slot whose own member exists, with no
// alive/player check on that fill (quirks TERAMATI).
void CTaskAllocatorKillThreatsBasic::ComputeClosestPeds(
    CPedGroup& group, CPedGroup& threatGroup, CPed** closestPeds) {
    const float kMax = 3.4028234663852886e+38f; // FLT_MAX bits
    float dist[8][8];
    for (int32 i = 0; i < 8; i++) {
        closestPeds[i] = nullptr;
        for (int32 j = 0; j < 8; j++)
            dist[i][j] = kMax;
    }
    for (int32 i = 0; i < 8; i++) {
        CPed* ped = group.m_membership.GetMember(i);
        if (ped == nullptr || !ExtPedIsAlive(ped) ||
            ExtPedIsPlayer(ped))
            continue;
        const float* pos = PedPos(ped);
        for (int32 j = 0; j < 8; j++) {
            CPed* other = threatGroup.m_membership.GetMember(j);
            if (other == nullptr || !ExtPedIsAlive(other))
                continue;
            const float* otherPos = PedPos(other);
            const float dx = pos[0] - otherPos[0];
            const float dy = pos[1] - otherPos[1];
            const float dz = pos[2] - otherPos[2];
            dist[i][j] = dx * dx + dy * dy + dz * dz;
        }
    }
    for (int32 round = 0; round < 8; round++) {
        int32 bestOwn = -1;
        int32 bestThreat = -1;
        float bestDist = kMax;
        for (int32 i = 0; i < 8; i++) {
            bool improved = false;
            for (int32 j = 0; j < 8; j++) {
                if (dist[i][j] < bestDist) {
                    bestDist = dist[i][j];
                    bestThreat = j;
                    improved = true;
                }
            }
            if (improved)
                bestOwn = i;
        }
        if (bestOwn < 0 || bestThreat < 0)
            continue;
        for (int32 j = 0; j < 8; j++)
            dist[bestOwn][j] = kMax;
        for (int32 i = 0; i < 8; i++)
            dist[i][bestThreat] = kMax;
        closestPeds[bestOwn] =
            threatGroup.m_membership.GetMember(bestThreat);
    }
    CPed* fallback = threatGroup.m_membership.GetLeader();
    if (fallback == nullptr || !ExtPedIsAlive(fallback)) {
        fallback = nullptr;
        for (int32 j = 0; j < 7; j++) {
            CPed* other = threatGroup.m_membership.GetMember(j);
            if (other != nullptr && ExtPedIsAlive(other)) {
                fallback = other;
                break;
            }
        }
    }
    if (fallback == nullptr)
        return;
    for (int32 i = 0; i < 8; i++) {
        if (group.m_membership.GetMember(i) != nullptr &&
            closestPeds[i] == nullptr)
            closestPeds[i] = fallback;
    }
}

// 0x669BD8
void CTaskAllocatorKillThreatsBasic::AllocateTasks(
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
        ComputeClosestPeds(*group, *threatGroupById, closestPeds);
        for (int32 i = 0; i < 8; i++) {
            CPed* member = group->m_membership.GetMember(i);
            if (member == nullptr || ExtPedIsPlayer(member))
                continue;
            CTaskComplexKillPedGroupOnFoot killTask(groupId,
                                                    closestPeds[i]);
            NoneTaskShell noneTask;
            SetVTable(&noneTask, vtSimpleNone);
            intel->SetEventResponseTask(member, true, killTask,
                                        false, noneTask, -1);
        }
        ExtInterestingEventsAdd(
            gInterestingEvents, 24,
            group->m_membership.GetLeader());
    } else {
        for (int32 i = 0; i < 8; i++) {
            CPed* member = group->m_membership.GetMember(i);
            if (member == nullptr || ExtPedIsPlayer(member))
                continue;
            CTaskComplexSequence sequence;
            sequence.AddTask(new CTaskComplexKillPedOnFoot(
                m_pThreatPed, -1, 0, 0, 0, 1));
            // Duration 1000..1999 from rand() (float ops and
            // constants TERAMATI: (rand & 0xFFFF) / 65536 *
            // 1000, truncated, + 1000). Anim 9, task type 422,
            // name "LookAbout", vtable overwritten afterwards.
            const int32 duration =
                static_cast<int32>(
                    static_cast<float>(rand() & 0xFFFF) *
                    1.52587890625e-05f * 1000.0f) +
                1000;
            CTaskSimpleRunTimedAnim* lookAbout =
                new CTaskSimpleRunTimedAnim(
                    static_cast<AssocGroupId>(0),
                    static_cast<AnimationId>(9), 4.0f, -4.0f,
                    duration, 422, "LookAbout", false);
            SetVTable(lookAbout, vtSimpleLookAbout);
            sequence.AddTask(lookAbout);
            NoneTaskShell noneTask;
            SetVTable(&noneTask, vtSimpleNone);
            intel->SetEventResponseTask(member, true, sequence,
                                        false, noneTask, -1);
        }
        ExtInterestingEventsAdd(
            gInterestingEvents, 23,
            group->m_membership.GetLeader());
    }
}
