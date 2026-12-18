// Host tests for CTaskAllocatorKillThreatsBasic
// (source/game/Task/TaskAllocatorKillThreatsBasic.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// definition), base/not-yet-reversed ones are strong and live
// only here. No libc/libm/std:: or global new/delete stubs,
// and no stub for this class's own vtable/typeinfo; base
// CTaskAllocator typeinfo storage and the inline-built
// CTaskSimpleNone/CTaskSimpleLookAbout vtable storage are
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskAllocatorKillThreatsBasic.h"

namespace {
struct Raw {
    alignas(8) char b[0x4A0];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_intel, g_group, g_threat, g_leader;
Raw g_peds[24];
std::vector<void*> g_alive, g_players;
void* g_pedsGroupResult = nullptr;
int32 g_groupIdResult = 0;
bool g_leaderOverride = false;
void* g_leaderResult = nullptr;

struct FlushCall { void* intel; int pairsOffset; void* ped; };
std::vector<FlushCall> g_flushes;
struct SetCall {
    void* member; bool b1; void* task; bool b2; void* none;
    int32 slot; void* noneVptr;
};
std::vector<SetCall> g_sets;
struct KillGroupCall { void* self; int32 groupId; void* ped; };
std::vector<KillGroupCall> g_killGroups;
struct KillCall {
    void* self; void* ped; int32 duration; uint32 ducking;
    uint32 timeToDuck; uint32 chance; int32 competence;
};
std::vector<KillCall> g_kills;
struct LookCall {
    void* self; int32 group; int32 anim; float blend;
    float blendOut; int32 duration; int32 type;
    std::string name; bool hold;
};
std::vector<LookCall> g_looks;
std::vector<void*> g_addedTasks;
std::vector<void*> g_addedVptrs;
struct InterestingCall { void* self; int32 type; void* entity; };
std::vector<InterestingCall> g_interesting;
std::vector<std::pair<void*, void*>> g_registers, g_cleanups;
std::vector<std::size_t> g_taskAllocSizes, g_allocAllocSizes;
std::vector<void*> g_taskDeletes, g_allocDeletes;
int g_killGroupDtors = 0, g_sequenceDtors = 0;

bool Contains(const std::vector<void*>& v, const void* p) {
    for (void* q : v)
        if (q == p)
            return true;
    return false;
}
CPed* Ped(int i) { return reinterpret_cast<CPed*>(g_peds[i].b); }
void SetPedPos(int i, float x, float y, float z) {
    Put<void*>(g_peds[i].b, 0x18, nullptr); // no matrix
    Put<float>(g_peds[i].b, 0x8, x);
    Put<float>(g_peds[i].b, 0xC, y);
    Put<float>(g_peds[i].b, 0x10, z);
    g_alive.push_back(g_peds[i].b);
}
// Members live at group+0x10 (membership) +0x8 (m_pMembers).
void SetMember(void* group, int i, void* ped) {
    Put<void*>(group, 0x18 + i * 8, ped);
}
CPedGroup* GroupOf(void* p) {
    return reinterpret_cast<CPedGroup*>(p);
}
CPedGroupIntelligence* Intel() {
    return reinterpret_cast<CPedGroupIntelligence*>(g_intel.b);
}

void ResetFakes() {
    g_flushes.clear(); g_sets.clear(); g_killGroups.clear();
    g_kills.clear(); g_looks.clear(); g_addedTasks.clear();
    g_addedVptrs.clear(); g_interesting.clear();
    g_registers.clear(); g_cleanups.clear();
    g_taskAllocSizes.clear(); g_allocAllocSizes.clear();
    g_taskDeletes.clear(); g_allocDeletes.clear();
    g_alive.clear(); g_players.clear();
    g_killGroupDtors = 0; g_sequenceDtors = 0;
    g_pedsGroupResult = nullptr; g_groupIdResult = 0;
    g_leaderOverride = false; g_leaderResult = nullptr;
    for (Raw* raw : {&g_intel, &g_group, &g_threat, &g_leader})
        std::memset(raw->b, 0, sizeof(raw->b));
    for (Raw& raw : g_peds)
        std::memset(raw.b, 0, sizeof(raw.b));
    Put<void*>(g_intel.b, 0, g_group.b); // m_pPedGroup
}
} // namespace

// --- base / inline-built storage (not this class's) ---------
extern "C" {
char taskAllocatorTypeInfo[32] asm("_ZTI14CTaskAllocator");
char vtSimpleNoneStorage[128] asm("_ZTV15CTaskSimpleNone");
char vtSimpleLookAboutStorage[128]
    asm("_ZTV20CTaskSimpleLookAbout");
char interestingEventsStorage[64] asm("g_InterestingEvents");
} // extern "C"

// --- weak stubs (already reversed) --------------------------
extern "C" {
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) char msGroups[8 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");

__attribute__((weak)) void StubRegister(void* e, void** r)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void** r) {
    g_registers.push_back({e, static_cast<void*>(r)});
}
__attribute__((weak)) void StubCleanUp(void* e, void** r)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void* e, void** r) {
    g_cleanups.push_back({e, static_cast<void*>(r)});
}
__attribute__((weak)) bool StubIsPlayer(const void* p)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* p) {
    return Contains(g_players, p);
}
__attribute__((weak)) bool StubIsAlive(const void* p)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool StubIsAlive(const void* p) {
    return Contains(g_alive, p);
}
__attribute__((weak)) void* StubGetMember(const void* m, int32 i)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
__attribute__((weak)) void* StubGetMember(const void* m, int32 i) {
    return Get<void*>(m, 0x8 + i * 8);
}
__attribute__((weak)) void* StubGetLeader(const void* m)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void* m) {
    if (g_leaderOverride)
        return g_leaderResult;
    return Get<void*>(m, 0x8 + 7 * 8);
}
__attribute__((weak)) void StubFlush(void* intel, void* pairs,
                                     void* ped)
    asm("_ZN21CPedGroupIntelligence10FlushTasksEP12CPedTaskPairP4CPed");
__attribute__((weak)) void StubFlush(void* intel, void* pairs,
                                     void* ped) {
    g_flushes.push_back(
        {intel,
         static_cast<int>(static_cast<char*>(pairs) -
                          static_cast<char*>(intel)),
         ped});
}
__attribute__((weak)) void StubSetEvent(void* intel, void* member,
                                        bool b1, const void* task,
                                        bool b2, const void* none,
                                        int32 slot)
    asm("_ZN21CPedGroupIntelligence20SetEventResponseTaskEP4CPedbRK5CTaskbS4_i");
__attribute__((weak)) void StubSetEvent(void*, void* member,
                                        bool b1, const void* task,
                                        bool b2, const void* none,
                                        int32 slot) {
    g_sets.push_back({member, b1, const_cast<void*>(task), b2,
                      const_cast<void*>(none), slot,
                      Get<void*>(none, 0)});
}
__attribute__((weak)) void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetPedsGroup(const void*) {
    return g_pedsGroupResult;
}
__attribute__((weak)) int32 StubGetGroupId(void*)
    asm("_ZN10CPedGroups10GetGroupIdEP9CPedGroup");
__attribute__((weak)) int32 StubGetGroupId(void*) {
    return g_groupIdResult;
}
__attribute__((weak)) void StubKillGroupCtor(void* self,
                                             int32 groupId,
                                             void* ped)
    asm("_ZN30CTaskComplexKillPedGroupOnFootC1EiP4CPed");
__attribute__((weak)) void StubKillGroupCtor(void* self,
                                             int32 groupId,
                                             void* ped) {
    g_killGroups.push_back({self, groupId, ped});
}
__attribute__((weak)) void StubKillGroupDtor(void*)
    asm("_ZN30CTaskComplexKillPedGroupOnFootD1Ev");
__attribute__((weak)) void StubKillGroupDtor(void*) {
    g_killGroupDtors++;
}
__attribute__((weak)) void StubSequenceCtor(void*)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void*) {}
__attribute__((weak)) void StubSequenceDtor(void*)
    asm("_ZN20CTaskComplexSequenceD1Ev");
__attribute__((weak)) void StubSequenceDtor(void*) {
    g_sequenceDtors++;
    for (void* task : g_addedTasks)
        std::free(task);
    g_addedTasks.clear();
}
__attribute__((weak)) bool StubAddTask(void*, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) bool StubAddTask(void*, void* task) {
    g_addedTasks.push_back(task);
    g_addedVptrs.push_back(Get<void*>(task, 0));
    return true;
}
__attribute__((weak)) void StubKillCtor(void* self, void* ped,
                                        int32 duration,
                                        uint32 ducking,
                                        uint32 timeToDuck,
                                        uint32 chance,
                                        int32 competence)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKillCtor(void* self, void* ped,
                                        int32 duration,
                                        uint32 ducking,
                                        uint32 timeToDuck,
                                        uint32 chance,
                                        int32 competence) {
    g_kills.push_back({self, ped, duration, ducking, timeToDuck,
                       chance, competence});
}
__attribute__((weak)) void StubLookCtor(void* self, int32 group,
                                        int32 anim, float blend,
                                        float blendOut,
                                        int32 duration, int32 type,
                                        const char* name, bool hold)
    asm("_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffiiPKcb");
__attribute__((weak)) void StubLookCtor(void* self, int32 group,
                                        int32 anim, float blend,
                                        float blendOut,
                                        int32 duration, int32 type,
                                        const char* name, bool hold) {
    g_looks.push_back({self, group, anim, blend, blendOut,
                       duration, type, name ? name : "", hold});
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_taskAllocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    g_taskDeletes.push_back(p);
    std::free(p);
}
// The NoneTaskShell vtable in the .cpp references the
// CTaskSimple base ctor/dtor (C2/D2, not the C1/D1 stubbed
// below) and the inherited CTask/CTaskSimple virtuals.
// Without stubs for them the linker pulls Task.cpp.o out of
// gtarev, whose dependency cascade eventually pulls the real
// CEntity/CPedGroupIntelligence/... objects, and their strong
// definitions override every weak fake above (real
// RegisterReference/FlushTasks then run on the fake peds:
// segfault / no flush recorded). These inert weak stubs keep
// the cascade out; none is called (the shell vptr is
// overwritten with the CTaskSimpleNone vtable before use).
__attribute__((weak)) void StubSimpleCtor2(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubSimpleCtor2(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
__attribute__((weak)) void StubSimpleDtor2(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubSimpleDtor2(void*) {}
__attribute__((weak)) void StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
__attribute__((weak)) void StubSetPedPosition(void*, void*) {}
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void*) {
    return nullptr;
}
__attribute__((weak)) bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimpleTask(const void*) {
    return true;
}
__attribute__((weak)) void StubTaskSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubTaskSerialize(void*) {}
__attribute__((weak)) void StubTaskStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubTaskStopTimer(void*, const void*) {}
} // extern "C"

// --- strong stubs (base / not yet reversed) -----------------
extern "C" {
void StubAllocatorDtor(void*) asm("_ZN14CTaskAllocatorD2Ev");
void StubAllocatorDtor(void*) {}
bool StubIsFinished(void*, void*)
    asm("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence");
bool StubIsFinished(void*, void*) { return false; }
void StubAbort(void*) asm("_ZN14CTaskAllocator5AbortEv");
void StubAbort(void*) {}
void* StubAllocatorNew(std::size_t size)
    asm("_ZN14CTaskAllocatornwEm");
void* StubAllocatorNew(std::size_t size) {
    g_allocAllocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubAllocatorDelete(void* p) asm("_ZN14CTaskAllocatordlEPv");
void StubAllocatorDelete(void* p) {
    g_allocDeletes.push_back(p);
    std::free(p);
}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC1Ev");
void StubSimpleCtor(void* self) { Put<void*>(self, 0x8, nullptr); }
void StubSimpleDtor(void*) asm("_ZN11CTaskSimpleD1Ev");
void StubSimpleDtor(void*) {}
void StubInterestingAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void* self, int32 type, void* entity) {
    g_interesting.push_back({self, type, entity});
}
} // extern "C"

using Allocator = CTaskAllocatorKillThreatsBasic;

int main() {
    // Ctor: threat stored + registered, timer zeroed, pad
    // bytes 0x1A..0x1F keep the poison; type 9.
    ResetFakes();
    Allocator* alloc = new Allocator(Ped(0));
    assert(g_allocAllocSizes.size() == 1 &&
           g_allocAllocSizes[0] == 0x20);
    assert(alloc->m_pThreatPed == Ped(0));
    assert(alloc->m_timer.m_iStartTime == 0);
    assert(alloc->m_timer.m_iDuration == 0);
    assert(alloc->m_timer.m_bIsActive == 0);
    assert(alloc->m_timer.m_bIsStopped == 0);
    for (int off = 0x1A; off < 0x20; off++)
        assert(Get<uint8>(alloc, off) == 0xAB);
    assert(g_registers.size() == 1 &&
           g_registers[0].first == Ped(0) &&
           g_registers[0].second == &alloc->m_pThreatPed);
    assert(alloc->GetType() == 9);
    void* allocPtr = alloc;
    delete alloc; // D0: cleanup + pool operator delete
    assert(g_cleanups.size() == 1 &&
           g_cleanups[0].first == Ped(0));
    assert(g_allocDeletes.size() == 1 &&
           g_allocDeletes[0] == allocPtr);

    // Null threat: no register/cleanup.
    ResetFakes();
    alloc = new Allocator(nullptr);
    assert(g_registers.empty());
    delete alloc;
    assert(g_cleanups.empty());

    // ProcessGroup timer paths (AllocateTasks with a null
    // threat still flushes twice, which is how allocation is
    // observed here).
    ResetFakes();
    alloc = new Allocator(nullptr);
    timerNow = 1000; // inactive -> allocate, arm 5000
    assert(alloc->ProcessGroup(Intel()) == alloc);
    assert(g_flushes.size() == 2);
    assert(alloc->m_timer.m_iStartTime == 1000);
    assert(alloc->m_timer.m_iDuration == 5000);
    assert(alloc->m_timer.m_bIsActive == 1);
    timerNow = 2000; // inside the window -> no allocate
    assert(alloc->ProcessGroup(Intel()) == alloc);
    assert(g_flushes.size() == 2);
    timerNow = 6000; // start + duration == now -> allocate
    alloc->ProcessGroup(Intel());
    assert(g_flushes.size() == 4);
    assert(alloc->m_timer.m_iStartTime == 6000);
    // Stopped with a duration: re-armed in place, no
    // allocate (duration + now > now), stopped cleared.
    alloc->m_timer.m_bIsStopped = 1;
    timerNow = 7000;
    alloc->ProcessGroup(Intel());
    assert(g_flushes.size() == 4);
    assert(alloc->m_timer.m_iStartTime == 7000);
    assert(alloc->m_timer.m_bIsStopped == 0);
    assert(alloc->m_timer.m_iDuration == 5000);
    // Stopped with zero duration -> allocate.
    alloc->m_timer.m_bIsStopped = 1;
    alloc->m_timer.m_iDuration = 0;
    alloc->ProcessGroup(Intel());
    assert(g_flushes.size() == 6);
    assert(alloc->m_timer.m_iDuration == 5000);
    // Inactive + stopped: stale duration discarded, allocate.
    alloc->m_timer.m_bIsActive = 0;
    alloc->m_timer.m_bIsStopped = 1;
    alloc->m_timer.m_iDuration = 9999;
    timerNow = 8000;
    alloc->ProcessGroup(Intel());
    assert(g_flushes.size() == 8);
    assert(alloc->m_timer.m_iStartTime == 8000);
    assert(alloc->m_timer.m_bIsStopped == 0);
    assert(alloc->m_timer.m_bIsActive == 1);
    delete alloc;

    // ComputeClosestPeds: greedy global-minimum assignment.
    ResetFakes();
    SetPedPos(0, 0, 0, 0);   // own 0
    SetPedPos(1, 10, 0, 0);  // own 1
    SetPedPos(2, 9, 0, 0);   // threat 0
    SetPedPos(3, 0.5f, 0, 0); // threat 1
    SetMember(g_group.b, 0, Ped(0));
    SetMember(g_group.b, 1, Ped(1));
    SetMember(g_threat.b, 0, Ped(2));
    SetMember(g_threat.b, 1, Ped(3));
    CPed* closest[8];
    Allocator::ComputeClosestPeds(*GroupOf(g_group.b),
                                  *GroupOf(g_threat.b), closest);
    assert(closest[0] == Ped(3));
    assert(closest[1] == Ped(2));
    for (int i = 2; i < 8; i++)
        assert(closest[i] == nullptr);

    // Tie: first threat wins. Matrix position is used when
    // present (ped+0x8 is a decoy far away).
    ResetFakes();
    SetPedPos(0, 0, 0, 0);
    SetPedPos(2, 1, 0, 0);
    SetPedPos(3, -1, 0, 0);
    SetMember(g_group.b, 0, Ped(0));
    SetMember(g_threat.b, 0, Ped(2));
    SetMember(g_threat.b, 1, Ped(3));
    Allocator::ComputeClosestPeds(*GroupOf(g_group.b),
                                  *GroupOf(g_threat.b), closest);
    assert(closest[0] == Ped(2));
    ResetFakes();
    SetPedPos(0, 100, 0, 0); // decoy placement position
    Put<void*>(g_peds[0].b, 0x18, g_leader.b); // matrix
    Put<float>(g_leader.b, 0x30, 0.0f);
    Put<float>(g_leader.b, 0x34, 0.0f);
    Put<float>(g_leader.b, 0x38, 0.0f);
    SetPedPos(2, 1, 0, 0);
    SetPedPos(3, 50, 0, 0);
    SetMember(g_group.b, 0, Ped(0));
    SetMember(g_threat.b, 0, Ped(2));
    SetMember(g_threat.b, 1, Ped(3));
    Allocator::ComputeClosestPeds(*GroupOf(g_group.b),
                                  *GroupOf(g_threat.b), closest);
    assert(closest[0] == Ped(2));

    // Fallback: only the threat leader alive; one own member
    // is assigned it greedily, the other (dead own member,
    // excluded from distances) is filled by the fallback.
    ResetFakes();
    SetPedPos(0, 0, 0, 0);   // own 0 alive
    SetPedPos(1, 5, 0, 0);   // own 1, made dead below
    g_alive.pop_back();
    SetPedPos(2, 1, 0, 0);   // threat leader (slot 7)
    SetMember(g_group.b, 0, Ped(0));
    SetMember(g_group.b, 1, Ped(1));
    SetMember(g_threat.b, 7, Ped(2));
    Allocator::ComputeClosestPeds(*GroupOf(g_group.b),
                                  *GroupOf(g_threat.b), closest);
    assert(closest[0] == Ped(2));
    assert(closest[1] == Ped(2)); // fallback fill, dead own ped
    assert(closest[2] == nullptr); // no own member -> no fill

    // Player own ped excluded from distances but fallback-
    // filled; player threat ped is assignable (no check).
    ResetFakes();
    SetPedPos(0, 0, 0, 0);
    g_players.push_back(g_peds[0].b);
    SetPedPos(2, 1, 0, 0);
    g_players.push_back(g_peds[2].b);
    SetMember(g_group.b, 0, Ped(0));
    SetMember(g_threat.b, 0, Ped(2));
    Allocator::ComputeClosestPeds(*GroupOf(g_group.b),
                                  *GroupOf(g_threat.b), closest);
    assert(closest[0] == Ped(2)); // via fallback, not distance

    // No fallback: leader null, members 0..6 dead, member 7
    // alive but never scanned for the fallback; own member
    // dead so no greedy assignment either.
    ResetFakes();
    SetPedPos(0, 0, 0, 0);
    g_alive.pop_back(); // own 0 dead
    SetPedPos(2, 1, 0, 0); // threat slot 7 alive
    SetMember(g_group.b, 0, Ped(0));
    SetMember(g_threat.b, 7, Ped(2));
    g_leaderOverride = true;
    g_leaderResult = nullptr;
    Allocator::ComputeClosestPeds(*GroupOf(g_group.b),
                                  *GroupOf(g_threat.b), closest);
    assert(closest[0] == nullptr);

    // AllocateTasks, threat in another group (id 2): the
    // ms_groups[2] element is the threat group, members get
    // KillPedGroupOnFoot tasks, player skipped, event 24.
    ResetFakes();
    std::memset(msGroups, 0, sizeof(msGroups));
    char* threatGroup = msGroups + 2 * 0x4A0;
    SetPedPos(0, 0, 0, 0);  // own 0
    SetPedPos(1, 10, 0, 0); // own 1 (player)
    g_players.push_back(g_peds[1].b);
    SetPedPos(2, 1, 0, 0);  // threat 0
    SetPedPos(3, 9, 0, 0);  // threat 1
    SetMember(g_group.b, 0, Ped(0));
    SetMember(g_group.b, 1, Ped(1));
    SetMember(g_group.b, 7, g_leader.b);
    g_alive.push_back(g_leader.b);
    SetPedPos(4, 100, 0, 0); // leader ped position far away
    std::memcpy(g_leader.b, g_peds[4].b, 0x40);
    SetMember(threatGroup, 0, Ped(2));
    SetMember(threatGroup, 1, Ped(3));
    g_pedsGroupResult = g_threat.b; // != ms_groups[2], on purpose
    g_groupIdResult = 2;
    alloc = new Allocator(Ped(5));
    alloc->AllocateTasks(Intel());
    assert(g_flushes.size() == 2);
    assert(g_flushes[0].pairsOffset == 0x18);
    assert(g_flushes[1].pairsOffset == 0x118);
    assert(g_flushes[0].ped == nullptr);
    // Own 0 and the leader (slot 7) get tasks; player skipped.
    assert(g_sets.size() == 2);
    assert(g_sets[0].member == Ped(0));
    assert(g_sets[0].b1 && !g_sets[0].b2 && g_sets[0].slot == -1);
    assert(g_sets[0].noneVptr ==
           static_cast<void*>(vtSimpleNoneStorage + 0x10));
    assert(g_killGroups.size() == 2);
    assert(g_killGroups[0].groupId == 2);
    assert(g_killGroups[0].ped == Ped(2)); // closest to own 0
    assert(g_killGroupDtors == 2);
    assert(g_interesting.size() == 1);
    assert(g_interesting[0].type == 24);
    assert(g_interesting[0].entity == g_leader.b);
    delete alloc;

    // Same group: flush only, then return.
    ResetFakes();
    Put<void*>(g_intel.b, 0, threatGroup);
    g_pedsGroupResult = g_threat.b;
    g_groupIdResult = 2;
    alloc = new Allocator(Ped(5));
    alloc->AllocateTasks(Intel());
    assert(g_flushes.size() == 2 && g_sets.empty());
    assert(g_interesting.empty());
    delete alloc;

    // Null threat: flush only.
    ResetFakes();
    alloc = new Allocator(nullptr);
    alloc->AllocateTasks(Intel());
    assert(g_flushes.size() == 2 && g_sets.empty());
    delete alloc;

    // AllocateTasks, threat groupless: sequence of
    // KillPedOnFoot + LookAbout per non-player member,
    // event 23. Duration from rand() is pinned via srand.
    ResetFakes();
    SetPedPos(0, 0, 0, 0);
    SetMember(g_group.b, 0, Ped(0));
    SetMember(g_group.b, 7, g_leader.b);
    g_pedsGroupResult = nullptr;
    std::srand(123);
    const int32 expectedDuration =
        static_cast<int32>(static_cast<float>(std::rand() & 0xFFFF) *
                           1.52587890625e-05f * 1000.0f) +
        1000;
    std::srand(123);
    alloc = new Allocator(Ped(5));
    // Leader slot 7 is also a member here; make it the player
    // so exactly one sequence is built.
    g_players.push_back(g_leader.b);
    alloc->AllocateTasks(Intel());
    assert(g_sets.size() == 1 && g_sets[0].member == Ped(0));
    assert(g_sets[0].b1 && !g_sets[0].b2 && g_sets[0].slot == -1);
    assert(g_sets[0].noneVptr ==
           static_cast<void*>(vtSimpleNoneStorage + 0x10));
    assert(g_taskAllocSizes.size() == 2);
    assert(g_taskAllocSizes[0] == 0x50);
    assert(g_taskAllocSizes[1] == 0x40);
    assert(g_kills.size() == 1);
    assert(g_kills[0].ped == Ped(5));
    assert(g_kills[0].duration == -1 && g_kills[0].ducking == 0);
    assert(g_kills[0].timeToDuck == 0 && g_kills[0].chance == 0);
    assert(g_kills[0].competence == 1);
    assert(g_looks.size() == 1);
    assert(g_looks[0].group == 0 && g_looks[0].anim == 9);
    assert(g_looks[0].blend == 4.0f && g_looks[0].blendOut == -4.0f);
    assert(g_looks[0].duration == expectedDuration);
    assert(g_looks[0].type == 422);
    assert(g_looks[0].name == "LookAbout");
    assert(!g_looks[0].hold);
    // LookAbout vtable was overwritten before AddTask.
    assert(g_addedVptrs.size() == 2);
    assert(g_addedVptrs[1] ==
           static_cast<void*>(vtSimpleLookAboutStorage + 0x10));
    assert(g_sequenceDtors == 1);
    assert(g_interesting.size() == 1);
    assert(g_interesting[0].type == 23);
    assert(g_interesting[0].entity == g_leader.b);
    delete alloc;

    std::printf("test_task_allocator_kill_threats_basic OK\n");
    return 0;
}
