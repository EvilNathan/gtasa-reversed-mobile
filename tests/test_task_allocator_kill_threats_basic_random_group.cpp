// Host tests for CTaskAllocatorKillThreatsBasicRandomGroup
// (source/game/Task/
// TaskAllocatorKillThreatsBasicRandomGroup.cpp). Recording
// fakes for every external; all of them are already-reversed
// symbols, so the stubs are weak (attribute in front,
// out-of-line). No libc/libm/std::/new/delete or
// vtable/typeinfo stubs (the CTaskSimpleNone/LookAbout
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

#include "game/Task/TaskAllocatorKillThreatsBasicRandomGroup.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

Raw g_threat, g_intel, g_leader, g_player;
Raw g_members[8], g_closest[8];
CPed* Threat() { return reinterpret_cast<CPed*>(g_threat.b); }
CPedGroupIntelligence* Intel() {
    return reinterpret_cast<CPedGroupIntelligence*>(g_intel.b);
}

std::string g_order;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_baseCtorThreat = nullptr;
void* g_baseDtorThreat = nullptr;
int g_processGroupCalls = 0;
int g_operatorDeleteCalls = 0;
void* g_operatorDeletePtr = nullptr;
std::vector<int> g_flushOffsets;
void* g_pedsGroupResult = nullptr;
int g_getGroupIdCalls = 0;
int32 g_groupIdResult = 2;
int g_computeCalls = 0;
void* g_computeGroup = nullptr;
void* g_computeThreatGroup = nullptr;
void* g_memberLog[8] = {};
std::vector<const void*> g_meleeWeapons;
std::vector<const void*> g_weaponChecks;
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
struct SeekCover {
    void* self;
    bool byGroup;
    int32 groupId;
    void* ped;
};
std::vector<SeekCover> g_seekCovers;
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

void Reset() {
    g_order.clear();
    g_flushOffsets.clear();
    g_getGroupIdCalls = 0;
    g_computeCalls = 0;
    g_weaponChecks.clear();
    g_setEvents.clear();
    g_killGroups.clear();
    g_seekCovers.clear();
    g_killOnFoots.clear();
    g_looks.clear();
    g_addedTasks.clear();
    g_taskAllocSizes.clear();
    g_interesting.clear();
    for (auto& m : g_memberLog) m = nullptr;
}

// Weapon index 2 at ped+0x8DC: weapon at ped+0x730+2*0x20.
const void* WeaponOf(Raw& ped) { return ped.b + 0x770; }
void SetMelee(Raw& ped, bool melee) {
    Put<int8>(ped.b, 0x8DC, 2);
    if (melee) g_meleeWeapons.push_back(WeaponOf(ped));
}
using Self = CTaskAllocatorKillThreatsBasicRandomGroup;
} // namespace

// --- globals (weak: already reversed) ---------------------------
extern "C" {
__attribute__((weak)) alignas(8) unsigned char msGroups[8 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");
__attribute__((weak)) alignas(8) unsigned char interestingEvents[0x200]
    asm("g_InterestingEvents");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubBasicCtor(void* self, void* threat)
    asm("_ZN30CTaskAllocatorKillThreatsBasicC2EP4CPed");
__attribute__((weak)) void StubBasicCtor(void* self, void* threat) {
    ++g_baseCtorCalls;
    g_baseCtorThreat = threat;
    Put<void*>(self, 0x8, threat);
    Put<int32>(self, 0x10, 0);
    Put<int32>(self, 0x14, 0);
    Put<uint8>(self, 0x18, 0);
    Put<uint8>(self, 0x19, 0);
}
__attribute__((weak)) void StubBasicDtor(void* self)
    asm("_ZN30CTaskAllocatorKillThreatsBasicD2Ev");
__attribute__((weak)) void StubBasicDtor(void* self) {
    ++g_baseDtorCalls;
    std::memcpy(&g_baseDtorThreat,
                static_cast<char*>(self) + 0x8, sizeof(void*));
}
__attribute__((weak)) void* StubBasicProcessGroup(void* self, void*)
    asm("_ZN30CTaskAllocatorKillThreatsBasic12ProcessGroup"
        "EP21CPedGroupIntelligence");
__attribute__((weak)) void* StubBasicProcessGroup(void* self, void*) {
    ++g_processGroupCalls;
    return self;
}
__attribute__((weak)) void StubAllocatorDtor(void*)
    asm("_ZN14CTaskAllocatorD2Ev");
__attribute__((weak)) void StubAllocatorDtor(void*) {}
__attribute__((weak)) bool StubIsFinished(void*, void*)
    asm("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence");
__attribute__((weak)) bool StubIsFinished(void*, void*) {
    return false;
}
__attribute__((weak)) void StubAbort(void*)
    asm("_ZN14CTaskAllocator5AbortEv");
__attribute__((weak)) void StubAbort(void*) {}
__attribute__((weak)) void StubOperatorDelete(void* ptr)
    asm("_ZN14CTaskAllocatordlEPv");
__attribute__((weak)) void StubOperatorDelete(void* ptr) {
    ++g_operatorDeleteCalls;
    g_operatorDeletePtr = ptr;
}
__attribute__((weak)) bool StubIsPlayer(const void* p)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* p) {
    return p == g_player.b;
}
__attribute__((weak)) bool StubIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) bool StubIsTypeMelee(const void* weapon) {
    g_weaponChecks.push_back(weapon);
    for (const void* w : g_meleeWeapons)
        if (w == weapon) return true;
    return false;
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
__attribute__((weak)) void* StubGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetPedsGroup(const void* ped) {
    assert(ped == g_threat.b);
    return g_pedsGroupResult;
}
__attribute__((weak)) int32 StubGetGroupId(void* group)
    asm("_ZN10CPedGroups10GetGroupIdEP9CPedGroup");
__attribute__((weak)) int32 StubGetGroupId(void* group) {
    ++g_getGroupIdCalls;
    assert(group == g_pedsGroupResult);
    return g_groupIdResult;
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
__attribute__((weak)) void StubComputeClosest(void* group,
                                              void* threatGroup,
                                              void** closest)
    asm("_ZN30CTaskAllocatorKillThreatsBasic18ComputeClosestPeds"
        "ER9CPedGroupS1_PP4CPed");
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
__attribute__((weak)) void StubSeekCoverGroupCtor(void* self,
                                                   int32 groupId)
    asm("_ZN36CTaskComplexSeekCoverUntilTargetDeadC1Ei");
__attribute__((weak)) void StubSeekCoverGroupCtor(void* self,
                                                   int32 groupId) {
    g_order += 'C';
    g_seekCovers.push_back({self, true, groupId, nullptr});
}
__attribute__((weak)) void StubSeekCoverPedCtor(void* self, void* ped)
    asm("_ZN36CTaskComplexSeekCoverUntilTargetDeadC1EP4CPed");
__attribute__((weak)) void StubSeekCoverPedCtor(void* self, void* ped) {
    g_order += 'C';
    g_seekCovers.push_back({self, false, -1, ped});
}
__attribute__((weak)) void StubSeekCoverDtor(void*)
    asm("_ZN36CTaskComplexSeekCoverUntilTargetDeadD1Ev");
__attribute__((weak)) void StubSeekCoverDtor(void*) { g_order += 'c'; }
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
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationId"
        "ffiiPKcb");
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
// eventually pulls the real CPedGroupIntelligence/... objects,
// and their strong definitions override every weak fake above
// (real FlushTasks then runs on the fake intel and no flush
// is recorded). The virtuals are never called (the shell
// vptr is overwritten with the CTaskSimpleNone vtable before
// use).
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

int main() {
    Put<void*>(g_intel.b, 0x0, msGroups + 0x4A0); // own group [1]

    // ctor: forwards to the base ctor; GetType 10
    Reset();
    alignas(8) unsigned char buf[sizeof(Self)];
    std::memset(buf, 0xAB, sizeof(buf));
    Self* a = new (buf) Self(Threat());
    assert(g_baseCtorCalls == 1 && g_baseCtorThreat == g_threat.b);
    assert(a->m_pThreatPed == Threat());
    assert(a->m_timer.m_iStartTime == 0);
    assert(a->m_timer.m_iDuration == 0);
    assert(a->m_timer.m_bIsActive == 0);
    assert(a->m_timer.m_bIsStopped == 0);
    // (timer pad untouched is the base ctor's quirk, pinned
    // by the KillThreatsBasic test; host codegen may scribble
    // the derived object's tail padding here)
    assert(a->GetType() == 10);

    // ProcessGroup is the inherited base one (vtable slot 3)
    Reset();
    CTaskAllocator* base = a;
    assert(base->ProcessGroup(Intel()) == base);
    assert(g_processGroupCalls == 1);

    // AllocateTasks with null threat: flush only
    Reset();
    a->m_pThreatPed = nullptr;
    a->AllocateTasks(Intel());
    assert(g_flushOffsets.size() == 2);
    assert(g_flushOffsets[0] == 0x18 && g_flushOffsets[1] == 0x118);
    assert(g_interesting.empty() && g_weaponChecks.empty());
    a->m_pThreatPed = Threat();

    // Group branch: threat in group 2, own group 1, threat
    // non-melee. member0 melee -> SeekCover(2), member1
    // non-melee -> KillGroup(2, closest[1]), member2 player
    // and the null members skipped.
    Reset();
    g_meleeWeapons.clear();
    SetMelee(g_members[0], true);
    SetMelee(g_members[1], false);
    SetMelee(g_threat, false);
    g_pedsGroupResult = msGroups + 2 * 0x4A0;
    g_groupIdResult = 2;
    g_memberLog[0] = g_members[0].b;
    g_memberLog[1] = g_members[1].b;
    g_memberLog[2] = g_player.b;
    a->AllocateTasks(Intel());
    assert(g_flushOffsets.size() == 2 && g_getGroupIdCalls == 1);
    assert(g_computeCalls == 1);
    assert(g_computeGroup == msGroups + 0x4A0);
    assert(g_computeThreatGroup == msGroups + 2 * 0x4A0);
    // weapon checks: member0, threat, member1 (threat not
    // re-read for the non-melee member)
    assert(g_weaponChecks.size() == 3);
    assert(g_weaponChecks[0] == WeaponOf(g_members[0]));
    assert(g_weaponChecks[1] == WeaponOf(g_threat));
    assert(g_weaponChecks[2] == WeaponOf(g_members[1]));
    assert(g_seekCovers.size() == 1);
    assert(g_seekCovers[0].byGroup && g_seekCovers[0].groupId == 2);
    assert(g_killGroups.size() == 1);
    assert(g_killGroups[0].groupId == 2);
    assert(g_killGroups[0].ped == g_closest[1].b);
    assert(g_setEvents.size() == 2);
    assert(g_setEvents[0].member == g_members[0].b);
    assert(g_setEvents[0].primary == g_seekCovers[0].self);
    assert(g_setEvents[1].member == g_members[1].b);
    assert(g_setEvents[1].primary == g_killGroups[0].self);
    for (const auto& e : g_setEvents) {
        assert(e.primaryFlag && !e.secondaryFlag && e.slot == -1);
        assert(e.secondary != nullptr && e.secondary != e.primary);
    }
    // SeekCover, None, Set, ~None, ~SeekCover, KillGroup,
    // None, Set, ~None, ~KillGroup
    assert(g_order == "CNSncKNSnk");
    assert(g_interesting.size() == 1);
    assert(g_interesting[0].self == interestingEvents);
    assert(g_interesting[0].type == 24);
    assert(g_interesting[0].entity == g_leader.b);

    // Group branch, threat melee too: melee member attacks
    Reset();
    g_meleeWeapons.clear();
    SetMelee(g_members[0], true);
    SetMelee(g_threat, true);
    g_memberLog[0] = g_members[0].b;
    a->AllocateTasks(Intel());
    assert(g_weaponChecks.size() == 2);
    assert(g_seekCovers.empty());
    assert(g_killGroups.size() == 1);
    assert(g_killGroups[0].ped == g_closest[0].b);
    assert(g_interesting.size() == 1 && g_interesting[0].type == 24);

    // Same group: returns after the flush + lookup
    Reset();
    g_groupIdResult = 1;
    g_memberLog[0] = g_members[0].b;
    a->AllocateTasks(Intel());
    assert(g_flushOffsets.size() == 2 && g_getGroupIdCalls == 1);
    assert(g_computeCalls == 0 && g_setEvents.empty());
    assert(g_interesting.empty() && g_weaponChecks.empty());
    g_groupIdResult = 2;

    // No-group branch: threat non-melee, member0 melee ->
    // SeekCover(threat), member1 non-melee -> kill sequence,
    // member2 player skipped.
    Reset();
    g_meleeWeapons.clear();
    SetMelee(g_members[0], true);
    SetMelee(g_members[1], false);
    SetMelee(g_threat, false);
    g_pedsGroupResult = nullptr;
    g_memberLog[0] = g_members[0].b;
    g_memberLog[1] = g_members[1].b;
    g_memberLog[2] = g_player.b;
    std::srand(12345);
    const int32 expectedDuration =
        static_cast<int32>(static_cast<float>(std::rand() & 0xFFFF) *
                           1.52587890625e-05f * 1000.0f) +
        1000;
    std::srand(12345);
    a->AllocateTasks(Intel());
    assert(g_computeCalls == 0 && g_getGroupIdCalls == 0);
    assert(g_weaponChecks.size() == 3);
    assert(g_seekCovers.size() == 1);
    assert(!g_seekCovers[0].byGroup);
    assert(g_seekCovers[0].ped == g_threat.b);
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
    assert(g_setEvents.size() == 2);
    assert(g_setEvents[0].member == g_members[0].b);
    assert(g_setEvents[1].member == g_members[1].b);
    // SeekCover, None, Set, ~None, ~SeekCover, Sequence,
    // KillOnFoot, Add, LookAbout, Add, None, Set, ~None,
    // ~Sequence
    assert(g_order == "CNSncQFALANSnq");
    assert(g_interesting.size() == 1);
    assert(g_interesting[0].type == 23);
    assert(g_interesting[0].entity == g_leader.b);
    std::free(g_killOnFoots[0].self);
    std::free(g_looks[0].self);

    // dtor: base D2 runs with the threat still set
    Reset();
    const int baseBefore = g_baseDtorCalls;
    a->~Self();
    assert(g_baseDtorCalls == baseBefore + 1);
    assert(g_baseDtorThreat == g_threat.b);

    // delete = D0 + CTaskAllocator::operator delete
    Reset();
    Self* b = new (buf) Self(nullptr);
    const int delBefore = g_operatorDeleteCalls;
    delete b;
    assert(g_operatorDeleteCalls == delBefore + 1);
    assert(g_operatorDeletePtr == buf);

    std::printf(
        "test_task_allocator_kill_threats_basic_random_group OK\n");
    return 0;
}
