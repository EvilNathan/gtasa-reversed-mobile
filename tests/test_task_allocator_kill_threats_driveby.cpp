// Host tests for CTaskAllocatorKillThreatsDriveby
// (source/game/Task/TaskAllocatorKillThreatsDriveby.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), the not-yet-reversed base symbols are strong
// inert fakes living only here. No libc/libm/std::/new/delete
// or vtable/typeinfo stubs (the CTaskSimpleNone/LookAbout
// vtables are weak externs in the .cpp and stay null here;
// built -fno-rtti like the locked target).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskAllocatorKillThreatsDriveby.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + offset, sizeof(T));
    return v;
}

Raw g_threat, g_threatIntel, g_beInGroup, g_intel, g_leader,
    g_player, g_vehicle, g_otherDriver;
Raw g_members[8], g_closest[8];
CPed* Threat() { return reinterpret_cast<CPed*>(g_threat.b); }
CPedGroupIntelligence* Intel() {
    return reinterpret_cast<CPedGroupIntelligence*>(g_intel.b);
}

std::string g_order;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
std::vector<int> g_flushOffsets;
int g_findCalls = 0;
void* g_findResult = nullptr;
int g_computeCalls = 0;
void* g_computeGroup = nullptr;
void* g_computeThreatGroup = nullptr;
void* g_memberLog[8] = {};
struct SetEvent {
    void* member;
    bool primaryFlag;
    const void* primary;
    bool secondaryFlag;
    const void* secondary;
    int32 slot;
};
std::vector<SetEvent> g_setEvents;
struct KillGroup {
    void* self;
    int32 groupId;
    void* ped;
};
std::vector<KillGroup> g_killGroups;
struct DriveBy {
    void* self;
    void* target;
    const void* coords;
    float range;
    int32 frequency;
    int32 style;
    bool seatRHS;
};
std::vector<DriveBy> g_driveBys;
struct KillOnFoot {
    void* self;
    void* ped;
    int32 duration;
    uint32 a, b, c;
    int32 competence;
};
std::vector<KillOnFoot> g_killOnFoots;
struct LookAbout {
    void* self;
    int32 group, anim;
    float blend, blendOut;
    int32 duration, type;
    std::string name;
    bool hold;
};
std::vector<LookAbout> g_looks;
std::vector<void*> g_addedTasks;
std::vector<std::size_t> g_taskAllocSizes;
struct Interesting {
    void* self;
    int32 type;
    void* entity;
};
std::vector<Interesting> g_interesting;
int g_baseDtorCalls = 0, g_operatorDeleteCalls = 0;
void* g_operatorDeletePtr = nullptr;

void Reset() {
    g_order.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_flushOffsets.clear();
    g_findCalls = g_computeCalls = 0;
    g_setEvents.clear();
    g_killGroups.clear();
    g_driveBys.clear();
    g_killOnFoots.clear();
    g_looks.clear();
    g_addedTasks.clear();
    g_taskAllocSizes.clear();
    g_interesting.clear();
    for (auto& m : g_memberLog) m = nullptr;
}

void SetInVehicle(Raw& ped, bool inVehicle, void* driver) {
    Put<uint8>(ped.b, 0x585, inVehicle ? 1 : 0);
    Put<void*>(ped.b, 0x708, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x5A0, driver);
}
using Self = CTaskAllocatorKillThreatsDriveby;
} // namespace

// --- globals (weak: already reversed) ---------------------------
extern "C" {
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) alignas(8) unsigned char msGroups[8 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");
__attribute__((weak)) alignas(8) unsigned char interestingEvents[0x200]
    asm("g_InterestingEvents");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* e, void** r)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void** r) {
    ++g_registerCalls;
    g_registerEntity = e;
    g_registerRef = r;
}
__attribute__((weak)) void StubCleanup(void* e, void** r)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* e, void**) {
    ++g_cleanupCalls;
    g_cleanupEntity = e;
}
__attribute__((weak)) bool StubIsPlayer(const void* p)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* p) {
    return p == g_player.b;
}
__attribute__((weak)) void StubFlush(void* intel, void* pairs,
                                     void* ped)
    asm("_ZN21CPedGroupIntelligence10FlushTasksEP12CPedTaskPairP4CPed");
__attribute__((weak)) void StubFlush(void* intel, void* pairs,
                                     void* ped) {
    assert(intel == g_intel.b && ped == nullptr);
    g_flushOffsets.push_back(
        static_cast<int>(static_cast<char*>(pairs) - g_intel.b));
}
__attribute__((weak)) void StubSetEvent(void* intel, void* member,
                                        bool pf, const void* primary,
                                        bool sf,
                                        const void* secondary,
                                        int32 slot)
    asm("_ZN21CPedGroupIntelligence20SetEventResponseTaskEP4CPedbRK5CTaskbS4_i");
__attribute__((weak)) void StubSetEvent(void* intel, void* member,
                                        bool pf, const void* primary,
                                        bool sf,
                                        const void* secondary,
                                        int32 slot) {
    assert(intel == g_intel.b);
    g_order += 'S';
    g_setEvents.push_back({member, pf, primary, sf, secondary, slot});
}
__attribute__((weak)) void* StubGetMember(const void* membership,
                                          int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
__attribute__((weak)) void* StubGetMember(const void* membership,
                                          int32 index) {
    // own group is ms_groups[1], membership at +0x10
    assert(membership == msGroups + 0x4A0 + 0x10);
    assert(index >= 0 && index < 8);
    return g_memberLog[index];
}
__attribute__((weak)) void* StubGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void* membership) {
    assert(membership == msGroups + 0x4A0 + 0x10);
    return g_leader.b;
}
__attribute__((weak)) void* StubFindTask(const void* mgr, int32 slot,
                                         int32 type)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
__attribute__((weak)) void* StubFindTask(const void* mgr, int32 slot,
                                         int32 type) {
    ++g_findCalls;
    assert(mgr == g_threatIntel.b + 0x8);
    assert(slot == 3 && type == 243);
    return g_findResult;
}
__attribute__((weak)) void StubComputeClosest(void* group,
                                              void* threatGroup,
                                              void** closest)
    asm("_ZN30CTaskAllocatorKillThreatsBasic18ComputeClosestPedsER9CPedGroupS1_PP4CPed");
__attribute__((weak)) void StubComputeClosest(void* group,
                                              void* threatGroup,
                                              void** closest) {
    ++g_computeCalls;
    g_computeGroup = group;
    g_computeThreatGroup = threatGroup;
    for (int i = 0; i < 8; i++) closest[i] = g_closest[i].b;
}
__attribute__((weak)) void StubKillGroupCtor(void* self, int32 groupId,
                                              void* ped)
    asm("_ZN30CTaskComplexKillPedGroupOnFootC1EiP4CPed");
__attribute__((weak)) void StubKillGroupCtor(void* self, int32 groupId,
                                              void* ped) {
    g_order += 'K';
    g_killGroups.push_back({self, groupId, ped});
}
__attribute__((weak)) void StubKillGroupDtor(void*)
    asm("_ZN30CTaskComplexKillPedGroupOnFootD1Ev");
__attribute__((weak)) void StubKillGroupDtor(void*) { g_order += 'k'; }
__attribute__((weak)) void StubDriveByCtor(void* self, void* target,
                                            const void* coords,
                                            float range, int8 frequency,
                                            int8 style, bool seatRHS)
    asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab");
__attribute__((weak)) void StubDriveByCtor(void* self, void* target,
                                            const void* coords,
                                            float range, int8 frequency,
                                            int8 style, bool seatRHS) {
    g_order += 'D';
    g_driveBys.push_back(
        {self, target, coords, range, frequency, style, seatRHS});
}
__attribute__((weak)) void StubDriveByDtor(void*)
    asm("_ZN22CTaskSimpleGangDriveByD1Ev");
__attribute__((weak)) void StubDriveByDtor(void*) { g_order += 'd'; }
__attribute__((weak)) void StubSequenceCtor(void*)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void*) { g_order += 'Q'; }
__attribute__((weak)) void StubSequenceDtor(void*)
    asm("_ZN20CTaskComplexSequenceD1Ev");
__attribute__((weak)) void StubSequenceDtor(void*) { g_order += 'q'; }
__attribute__((weak)) bool StubAddTask(void*, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) bool StubAddTask(void*, void* task) {
    g_order += 'A';
    g_addedTasks.push_back(task);
    return true;
}
__attribute__((weak)) void StubKillOnFootCtor(void* self, void* ped,
                                               int32 duration, uint32 a,
                                               uint32 b, uint32 c,
                                               int32 competence)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKillOnFootCtor(void* self, void* ped,
                                               int32 duration, uint32 a,
                                               uint32 b, uint32 c,
                                               int32 competence) {
    g_order += 'F';
    g_killOnFoots.push_back(
        {self, ped, duration, a, b, c, competence});
}
__attribute__((weak)) void StubLookCtor(void* self, int32 group,
                                         int32 anim, float blend,
                                         float blendOut, int32 duration,
                                         int32 type, const char* name,
                                         bool hold)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");
__attribute__((weak)) void StubLookCtor(void* self, int32 group,
                                         int32 anim, float blend,
                                         float blendOut, int32 duration,
                                         int32 type, const char* name,
                                         bool hold) {
    g_order += 'L';
    g_looks.push_back({self, group, anim, blend, blendOut, duration,
                       type, name ? name : "", hold});
}
__attribute__((weak)) void StubSimpleCtor(void*)
    asm("_ZN11CTaskSimpleC1Ev");
__attribute__((weak)) void StubSimpleCtor(void*) { g_order += 'N'; }
__attribute__((weak)) void StubSimpleDtor(void*)
    asm("_ZN11CTaskSimpleD1Ev");
__attribute__((weak)) void StubSimpleDtor(void*) { g_order += 'n'; }
// The NoneTaskShell vtable in the .cpp references the
// CTaskSimple base ctor/dtor (C2/D2, the ones actually called
// for the shell) and the inherited CTask/CTaskSimple
// virtuals. Without stubs for them the linker pulls
// Task.cpp.o out of gtarev, whose dependency cascade
// eventually pulls the real CEntity/CPedGroupIntelligence/...
// objects, and their strong definitions override every weak
// fake above (real RegisterReference/FlushTasks then run on
// the fake peds: segfault / no flush recorded). The virtuals
// are never called (the shell vptr is overwritten with the
// CTaskSimpleNone vtable before use).
__attribute__((weak)) void StubSimpleCtor2(void*)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubSimpleCtor2(void*) { g_order += 'N'; }
__attribute__((weak)) void StubSimpleDtor2(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubSimpleDtor2(void*) { g_order += 'n'; }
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
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_taskAllocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
__attribute__((weak)) void StubInterestingAdd(void* self, int32 type,
                                               void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
__attribute__((weak)) void StubInterestingAdd(void* self, int32 type,
                                               void* entity) {
    g_interesting.push_back({self, type, entity});
}
} // extern "C"

// --- strong inert fakes (base, not yet reversed) ----------------
extern "C" {
void FakeBaseDtor(void*) asm("_ZN14CTaskAllocatorD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
bool FakeIsFinished(void*, void*)
    asm("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence");
bool FakeIsFinished(void*, void*) { return false; }
void FakeAbort(void*) asm("_ZN14CTaskAllocator5AbortEv");
void FakeAbort(void*) {}
void FakeOperatorDelete(void* ptr) asm("_ZN14CTaskAllocatordlEPv");
void FakeOperatorDelete(void* ptr) {
    ++g_operatorDeleteCalls;
    g_operatorDeletePtr = ptr;
}
} // extern "C"

int main() {
    Put<void*>(g_intel.b, 0x0, msGroups + 0x4A0); // own group [1]
    Put<void*>(g_threat.b, 0x538, g_threatIntel.b);

    // ctor: fields, timer zeroed, pad untouched, register once
    Reset();
    alignas(8) unsigned char buf[sizeof(Self)];
    std::memset(buf, 0xAB, sizeof(buf));
    Self* a = new (buf) Self(Threat());
    assert(a->m_pThreatPed == Threat());
    assert(a->m_timer.m_iStartTime == 0);
    assert(a->m_timer.m_iDuration == 0);
    assert(a->m_timer.m_bIsActive == 0);
    assert(a->m_timer.m_bIsStopped == 0);
    for (int off = 0x1A; off < 0x20; off++) assert(buf[off] == 0xAB);
    assert(g_registerCalls == 1 && g_registerEntity == g_threat.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&a->m_pThreatPed));
    assert(a->GetType() == 11);

    // ProcessGroup (threat nulled: AllocateTasks only flushes).
    // Inactive: allocates immediately, timer = now + 5000.
    a->m_pThreatPed = nullptr;
    Reset();
    timerNow = 10000;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_flushOffsets.size() == 2);
    assert(g_flushOffsets[0] == 0x18 && g_flushOffsets[1] == 0x118);
    assert(a->m_timer.m_iStartTime == 10000);
    assert(a->m_timer.m_iDuration == 5000);
    assert(a->m_timer.m_bIsActive == 1);
    // not expired: no allocation; boundary == allocates
    Reset();
    timerNow = 14999;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_flushOffsets.empty());
    timerNow = 15000;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_flushOffsets.size() == 2);
    assert(a->m_timer.m_iStartTime == 15000);
    // active + stopped: re-armed at now, no allocation (quirk)
    Reset();
    a->m_timer.m_bIsStopped = 1;
    timerNow = 20000;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_flushOffsets.empty());
    assert(a->m_timer.m_bIsStopped == 0);
    assert(a->m_timer.m_iStartTime == 20000);
    // stopped + duration 0: re-armed timer is already expired
    a->m_timer.m_bIsStopped = 1;
    a->m_timer.m_iDuration = 0;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_flushOffsets.size() == 2);
    assert(a->m_timer.m_iDuration == 5000);
    // inactive + stopped: duration reset to 0, allocates,
    // stopped cleared
    Reset();
    a->m_timer.m_bIsActive = 0;
    a->m_timer.m_bIsStopped = 1;
    timerNow = 30000;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_flushOffsets.size() == 2);
    assert(a->m_timer.m_bIsStopped == 0);
    assert(a->m_timer.m_iStartTime == 30000);

    // AllocateTasks with null threat: flush only
    Reset();
    a->AllocateTasks(Intel());
    assert(g_flushOffsets.size() == 2);
    assert(g_findCalls == 0 && g_interesting.empty());

    // Group branch: threat in group 2, own group 1.
    // member0 on foot, member1 vehicle passenger, member2
    // driver (skipped), member3 player (skipped), rest null.
    a->m_pThreatPed = Threat();
    Reset();
    Put<int32>(g_beInGroup.b, 0x18, 2);
    g_findResult = g_beInGroup.b;
    SetInVehicle(g_members[0], false, nullptr);
    SetInVehicle(g_members[1], true, g_otherDriver.b);
    g_memberLog[0] = g_members[0].b;
    g_memberLog[1] = g_members[1].b;
    g_memberLog[2] = g_members[2].b;
    SetInVehicle(g_members[2], true, g_members[2].b);
    g_memberLog[3] = g_player.b;
    a->AllocateTasks(Intel());
    assert(g_flushOffsets.size() == 2 && g_findCalls == 1);
    assert(g_computeCalls == 1);
    assert(g_computeGroup == msGroups + 0x4A0);
    assert(g_computeThreatGroup == msGroups + 2 * 0x4A0);
    assert(g_killGroups.size() == 1);
    assert(g_killGroups[0].groupId == 2);
    assert(g_killGroups[0].ped == g_closest[0].b);
    assert(g_driveBys.size() == 1);
    assert(g_driveBys[0].target == g_closest[1].b);
    assert(g_driveBys[0].coords == nullptr);
    assert(g_driveBys[0].range == 60.0f);
    assert(g_driveBys[0].frequency == 90);
    assert(g_driveBys[0].style == 8);
    assert(g_driveBys[0].seatRHS == false);
    assert(g_setEvents.size() == 2);
    assert(g_setEvents[0].member == g_members[0].b);
    assert(g_setEvents[0].primary == g_killGroups[0].self);
    assert(g_setEvents[1].member == g_members[1].b);
    assert(g_setEvents[1].primary == g_driveBys[0].self);
    for (const auto& e : g_setEvents) {
        assert(e.primaryFlag && !e.secondaryFlag && e.slot == -1);
        assert(e.secondary != nullptr && e.secondary != e.primary);
    }
    // ctor/set/dtor order: KillGroup, None, Set, ~None,
    // ~KillGroup, DriveBy, None, Set, ~None, ~DriveBy
    assert(g_order == "KNSnkDNSnd");
    assert(g_interesting.size() == 1);
    assert(g_interesting[0].self == interestingEvents);
    assert(g_interesting[0].type == 24);
    assert(g_interesting[0].entity == g_leader.b);

    // Same group: returns after the flush + lookup
    Reset();
    Put<int32>(g_beInGroup.b, 0x18, 1);
    a->AllocateTasks(Intel());
    assert(g_flushOffsets.size() == 2 && g_findCalls == 1);
    assert(g_computeCalls == 0 && g_setEvents.empty());
    assert(g_interesting.empty());

    // No-group branch: member0 on foot (sequence), member1
    // vehicle passenger (driveby at threat), member2 driver
    // and member3 player skipped.
    Reset();
    g_findResult = nullptr;
    g_memberLog[0] = g_members[0].b;
    g_memberLog[1] = g_members[1].b;
    g_memberLog[2] = g_members[2].b;
    g_memberLog[3] = g_player.b;
    std::srand(12345);
    const int32 expectedDuration =
        static_cast<int32>(static_cast<float>(std::rand() & 0xFFFF) *
                           1.52587890625e-05f * 1000.0f) +
        1000;
    std::srand(12345);
    a->AllocateTasks(Intel());
    assert(g_computeCalls == 0);
    assert(g_taskAllocSizes.size() == 2);
    assert(g_taskAllocSizes[0] == 0x50);
    assert(g_taskAllocSizes[1] == 0x40);
    assert(g_killOnFoots.size() == 1);
    assert(g_killOnFoots[0].ped == g_threat.b);
    assert(g_killOnFoots[0].duration == -1);
    assert(g_killOnFoots[0].a == 0 && g_killOnFoots[0].b == 0 &&
           g_killOnFoots[0].c == 0);
    assert(g_killOnFoots[0].competence == 1);
    assert(g_looks.size() == 1);
    assert(g_looks[0].group == 0 && g_looks[0].anim == 9);
    assert(g_looks[0].blend == 4.0f && g_looks[0].blendOut == -4.0f);
    assert(g_looks[0].duration == expectedDuration);
    assert(g_looks[0].type == 422);
    assert(g_looks[0].name == "LookAbout" && !g_looks[0].hold);
    assert(g_addedTasks.size() == 2);
    assert(g_addedTasks[0] == g_killOnFoots[0].self);
    assert(g_addedTasks[1] == g_looks[0].self);
    assert(g_driveBys.size() == 1);
    assert(g_driveBys[0].target == g_threat.b);
    assert(g_setEvents.size() == 2);
    assert(g_setEvents[0].member == g_members[0].b);
    assert(g_setEvents[1].member == g_members[1].b);
    assert(g_setEvents[1].primary == g_driveBys[0].self);
    // Sequence, KillOnFoot, Add, LookAbout, Add, None, Set,
    // ~None, ~Sequence, DriveBy, None, Set, ~None, ~DriveBy
    assert(g_order == "QFALANSnqDNSnd");
    assert(g_interesting.size() == 1);
    assert(g_interesting[0].type == 23);
    assert(g_interesting[0].entity == g_leader.b);
    std::free(g_killOnFoots[0].self);
    std::free(g_looks[0].self);

    // dtor: cleanup once, member not nulled, base dtor runs
    Reset();
    const int baseBefore = g_baseDtorCalls;
    a->~Self();
    assert(g_cleanupCalls == 1 && g_cleanupEntity == g_threat.b);
    assert(a->m_pThreatPed == Threat());
    assert(g_baseDtorCalls == baseBefore + 1);

    // null threat: no register/cleanup; delete = D0 +
    // CTaskAllocator::operator delete
    Reset();
    Self* b = new (buf) Self(nullptr);
    assert(g_registerCalls == 0);
    const int delBefore = g_operatorDeleteCalls;
    delete b;
    assert(g_cleanupCalls == 0);
    assert(g_operatorDeleteCalls == delBefore + 1);
    assert(g_operatorDeletePtr == buf);

    std::printf("test_task_allocator_kill_threats_driveby OK\n");
    return 0;
}
