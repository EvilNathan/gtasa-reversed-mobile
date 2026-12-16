// Host tests for CTaskAllocatorPlayerCommandAttack
// (source/game/Task/TaskAllocatorPlayerCommandAttack.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front, out-of-line),
// the not-yet-reversed FindPlayerPed is a strong inert fake
// living only here. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs (built -fno-rtti like the
// locked target; vptrs are not asserted). Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Peds/PedGroupIntelligence.h"
#include "game/Task/Formation.h"
#include "game/Task/TaskAllocatorPlayerCommandAttack.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

Raw g_target, g_player, g_group, g_intel, g_vehicle, g_assigned[2];
Raw g_peds[4];
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
CPed* Ped(int i) { return reinterpret_cast<CPed*>(g_peds[i].b); }
CPedGroupIntelligence* Intel() {
    return reinterpret_cast<CPedGroupIntelligence*>(g_intel.b);
}

char g_log[64];
int g_logLen = 0;
void Log(char c) { g_log[g_logLen++] = c; g_log[g_logLen] = 0; }

int g_findCalls = 0, g_findArg = 0;
int g_attackCtorCalls = 0, g_attackDtorCalls = 0;
void* g_attackTarget = nullptr;
int32 g_attackGroup = 0;
void* g_attackOriginator = nullptr;
int g_attackProcessCalls = 0;
int g_isFinishedCalls = 0;
bool g_isFinished = false;
int g_abortCalls = 0;
int g_operatorDeleteCalls = 0;
void* g_operatorDeletePtr = nullptr;

void* g_leader = nullptr;
int g_getLeaderCalls = 0;
bool g_leaderIsPlayer = false;
int g_emptyCalls = 0, g_buildCalls = 0, g_removeListenCalls = 0;
int g_removeAttackingCalls = 0, g_removeAttackingType = 0;
int g_buildOfTypeCalls = 0, g_buildOfTypeType = 0;
void* g_buildOfTypeSelf = nullptr;
int g_distributeCalls = 0;
CPed* g_buildMembers[4] = {};
int g_buildCount = 0;
int g_returnTargetCalls = 0;

int g_killOnFootCtorCalls = 0, g_killOnFootDtorCalls = 0;
int g_killOnFootAllocateCalls = 0;
void* g_killOnFootTarget = nullptr;
int32 g_killOnFootGroup = 0;
void* g_killOnFootIntel = nullptr;

struct SubLog {
    const char* kind;
    void* a;
    int32 i0, i1;
    bool b0, b1;
    float f0;
};
SubLog g_subs[16];
int g_subCount = 0;
std::size_t g_allocSizes[16];
int g_allocCalls = 0;
int g_seqCtorCalls = 0, g_seqDtorCalls = 0, g_addTaskCalls = 0;
struct SetLog {
    void* ped;
    const void* pairs;
    int32 slot;
    bool b;
};
SetLog g_taskSets[8];
int g_taskSetCalls = 0;

void Reset() {
    g_logLen = 0;
    g_log[0] = 0;
    g_findCalls = g_attackCtorCalls = g_attackDtorCalls = 0;
    g_attackProcessCalls = g_isFinishedCalls = g_abortCalls = 0;
    g_isFinished = false;
    g_getLeaderCalls = g_emptyCalls = g_buildCalls = 0;
    g_removeListenCalls = g_removeAttackingCalls = 0;
    g_buildOfTypeCalls = g_distributeCalls = 0;
    g_returnTargetCalls = 0;
    g_killOnFootCtorCalls = g_killOnFootDtorCalls = 0;
    g_killOnFootAllocateCalls = 0;
    g_subCount = g_allocCalls = 0;
    g_seqCtorCalls = g_seqDtorCalls = g_addTaskCalls = 0;
    g_taskSetCalls = 0;
    g_leader = nullptr;
    g_leaderIsPlayer = false;
    g_buildCount = 0;
    for (auto& m : g_buildMembers) m = nullptr;
    std::memset(g_intel.b, 0, 0x438);
    Put<void*>(g_intel.b, 0x00, g_group.b);
    for (auto& p : g_peds) std::memset(p.b, 0, sizeof(p.b));
}
using Self = CTaskAllocatorPlayerCommandAttack;
} // namespace

// Weak storage for the reversed globals the .cpp reads.
__attribute__((weak)) uint32 g_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) alignas(8) char g_destinationPeds[0xF8]
    asm("_ZN10CFormation17m_DestinationPedsE");

// --- strong inert fake (not yet reversed) -------------------
extern "C" {
void* FakeFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* FakeFindPlayerPed(int32 player) {
    Log('F');
    ++g_findCalls;
    g_findArg = player;
    return g_player.b;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubAttackCtor(void* self, void* target,
                                          int32 group, void* originator)
    asm("_ZN20CTaskAllocatorAttackC2EP4CPediS1_");
__attribute__((weak)) void StubAttackCtor(void* self, void* target,
                                          int32 group, void* originator) {
    Log('A');
    ++g_attackCtorCalls;
    g_attackTarget = target;
    g_attackGroup = group;
    g_attackOriginator = originator;
    // Mirror the reversed base ctor's stores (not its
    // reference registrations, covered by its own tests).
    Put<void*>(self, 0x08, target);
    Put<int32>(self, 0x10, group);
    Put<void*>(self, 0x18, originator);
    Put<int32>(self, 0x20, 0);
    Put<int32>(self, 0x24, 0);
    Put<uint8>(self, 0x28, 0);
    Put<uint8>(self, 0x29, 0);
}
__attribute__((weak)) void StubAttackDtor(void* self)
    asm("_ZN20CTaskAllocatorAttackD2Ev");
__attribute__((weak)) void StubAttackDtor(void*) {
    ++g_attackDtorCalls;
}
__attribute__((weak)) void* StubAttackProcess(void* self, void* intel)
    asm("_ZN20CTaskAllocatorAttack12ProcessGroupE"
        "P21CPedGroupIntelligence");
__attribute__((weak)) void* StubAttackProcess(void*, void* intel) {
    assert(intel == g_intel.b);
    ++g_attackProcessCalls;
    return nullptr; // ignored by the caller (quirk)
}
__attribute__((weak)) bool StubIsFinished(void* self, void* intel)
    asm("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence");
__attribute__((weak)) bool StubIsFinished(void*, void* intel) {
    assert(intel == g_intel.b);
    ++g_isFinishedCalls;
    return g_isFinished;
}
__attribute__((weak)) void StubAbort(void* self)
    asm("_ZN14CTaskAllocator5AbortEv");
__attribute__((weak)) void StubAbort(void*) { ++g_abortCalls; }
__attribute__((weak)) void StubOperatorDelete(void* ptr)
    asm("_ZN14CTaskAllocatordlEPv");
__attribute__((weak)) void StubOperatorDelete(void* ptr) {
    ++g_operatorDeleteCalls;
    g_operatorDeletePtr = ptr;
}
__attribute__((weak)) void* StubGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void* membership) {
    assert(membership == g_group.b + 0x10);
    ++g_getLeaderCalls;
    return g_leader;
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    return ped == g_leader && g_leaderIsPlayer;
}
__attribute__((weak)) void StubEmpty(void* self)
    asm("_ZN8CPedList5EmptyEv");
__attribute__((weak)) void StubEmpty(void* self) {
    Log('E');
    ++g_emptyCalls;
    Put<int32>(self, 0, 0);
}
__attribute__((weak)) void StubBuild(void* self, const void* membership)
    asm("_ZN8CPedList27BuildListFromGroup_NoLeaderE"
        "P19CPedGroupMembership");
__attribute__((weak)) void StubBuild(void* self,
                                     const void* membership) {
    Log('B');
    assert(membership == g_group.b + 0x10);
    ++g_buildCalls;
    Put<int32>(self, 0, g_buildCount);
    for (int i = 0; i < g_buildCount; ++i)
        Put<CPed*>(self, 8 + i * 8, g_buildMembers[i]);
}
__attribute__((weak)) void StubRemoveListen(void* self)
    asm("_ZN8CPedList32RemovePedsThatDontListenToPlayerEv");
__attribute__((weak)) void StubRemoveListen(void*) {
    Log('L');
    ++g_removeListenCalls;
}
__attribute__((weak)) void StubRemoveAttacking(void* self, int32 type)
    asm("_ZN8CPedList26RemovePedsAttackingPedTypeEi");
__attribute__((weak)) void StubRemoveAttacking(void*, int32 type) {
    Log('R');
    ++g_removeAttackingCalls;
    g_removeAttackingType = type;
}
__attribute__((weak)) void StubBuildOfType(void* self, int32 type)
    asm("_ZN8CPedList24BuildListOfPedsOfPedTypeEi");
__attribute__((weak)) void StubBuildOfType(void* self, int32 type) {
    Log('D');
    ++g_buildOfTypeCalls;
    g_buildOfTypeSelf = self;
    g_buildOfTypeType = type;
}
__attribute__((weak)) void StubDistribute(void* list)
    asm("_ZN10CFormation35DistributeDestinations_PedsToAttackE"
        "P8CPedList");
__attribute__((weak)) void StubDistribute(void* list) {
    Log('X');
    assert(list != g_destinationPeds);
    ++g_distributeCalls;
}
__attribute__((weak)) void StubReturnTarget(void* ped, void** out)
    asm("_ZN10CFormation21ReturnTargetPedForPedEP4CPedPS1_");
__attribute__((weak)) void StubReturnTarget(void* ped, void** out) {
    ++g_returnTargetCalls;
    *out = g_assigned[ped == g_peds[1].b ? 1 : 0].b;
}
__attribute__((weak)) void StubKillOnFootCtor(void* self, void* target,
                                              int32 group)
    asm("_ZN24CTaskAllocatorKillOnFootC1EP4CPedi");
__attribute__((weak)) void StubKillOnFootCtor(void*, void* target,
                                              int32 group) {
    Log('K');
    ++g_killOnFootCtorCalls;
    g_killOnFootTarget = target;
    g_killOnFootGroup = group;
}
__attribute__((weak)) void StubKillOnFootDtor(void* self)
    asm("_ZN24CTaskAllocatorKillOnFootD1Ev");
__attribute__((weak)) void StubKillOnFootDtor(void*) {
    ++g_killOnFootDtorCalls;
}
__attribute__((weak)) void StubKillOnFootAllocate(void* self, void* intel)
    asm("_ZN24CTaskAllocatorKillOnFoot13AllocateTasksE"
        "P21CPedGroupIntelligence");
__attribute__((weak)) void StubKillOnFootAllocate(void*, void* intel) {
    ++g_killOnFootAllocateCalls;
    g_killOnFootIntel = intel;
}
__attribute__((weak)) void StubSeqCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSeqCtor(void*) { ++g_seqCtorCalls; }
__attribute__((weak)) void StubSeqDtor(void* self)
    asm("_ZN20CTaskComplexSequenceD1Ev");
__attribute__((weak)) void StubSeqDtor(void*) { ++g_seqDtorCalls; }
__attribute__((weak)) bool StubAddTask(void* seq, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) bool StubAddTask(void*, void*) {
    ++g_addTaskCalls;
    return true;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes[g_allocCalls++] = size;
    void* p = std::calloc(1, size);
    assert(p != nullptr);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* ptr)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* ptr) { std::free(ptr); }
__attribute__((weak)) void StubLeaveCar(void* self, void* vehicle,
                                        int32 door, int32 delay,
                                        bool sensible, bool force)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle, int32 door,
                                        int32 delay, bool sensible,
                                        bool force) {
    g_subs[g_subCount++] = {"leave", vehicle, door, delay,
                            sensible, force, 0.0f};
}
__attribute__((weak)) void StubKillPed(void* self, void* target,
                                       int32 duration, uint32 ducking,
                                       uint32 timeToDuck,
                                       uint32 duckChance,
                                       int32 competence)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKillPed(void*, void* target,
                                       int32 duration, uint32 ducking,
                                       uint32 timeToDuck,
                                       uint32 duckChance,
                                       int32 competence) {
    assert(ducking == 0 && timeToDuck == 0 && duckChance == 0);
    g_subs[g_subCount++] = {"kill", target, duration, competence,
                            false, false, 0.0f};
}
__attribute__((weak)) void StubStandStill(void* self, int32 duration,
                                          bool forever, bool tillStopped,
                                          float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStill(void*, int32 duration,
                                          bool forever, bool tillStopped,
                                          float blend) {
    g_subs[g_subCount++] = {"stand", nullptr, duration, 0,
                            forever, tillStopped, blend};
}
__attribute__((weak)) void StubSetTask(void* intel, void* ped,
                                       const void* seq,
                                       const void* pairs, int32 slot,
                                       bool b)
    asm("_ZN21CPedGroupIntelligence7SetTaskEP4CPedRK5CTask"
        "P12CPedTaskPairib");
__attribute__((weak)) void StubSetTask(void* intel, void* ped,
                                       const void*, const void* pairs,
                                       int32 slot, bool b) {
    assert(intel == g_intel.b);
    g_taskSets[g_taskSetCalls++] = {ped, pairs, slot, b};
}
} // extern "C"

int main() {
    alignas(8) unsigned char buf[sizeof(Self)];

    // Ctor: FindPlayerPed(-1) first, then the base ctor with
    // the player as originator; padding untouched; type 6.
    Reset();
    std::memset(buf, 0xAB, sizeof(buf));
    Self* a = new (buf) Self(Target(), 7, 12);
    assert(std::strcmp(g_log, "FA") == 0);
    assert(g_findCalls == 1 && g_findArg == -1);
    assert(g_attackCtorCalls == 1);
    assert(g_attackTarget == g_target.b && g_attackGroup == 7);
    assert(g_attackOriginator == g_player.b);
    assert(a->m_pTarget == Target() && a->m_GroupTargetID == 7);
    assert(a->m_pOriginator ==
           reinterpret_cast<CPed*>(g_player.b));
    assert(a->m_PedTypeToAttack == 12);
    assert(a->GetPedTypeToAttack() == 12);
    assert(a->GetType() == 6);
    assert(a->m_NextUpdateTimer.m_iStartTime == 0);
    assert(a->m_NextUpdateTimer.m_iDuration == 0);
    assert(a->m_NextUpdateTimer.m_bIsActive == 0);
    assert(buf[0x14] == 0xAB && buf[0x2A] == 0xAB &&
           buf[0x2B] == 0xAB); // padding quirks
    a->~Self();
    assert(g_attackDtorCalls == 1);

    // Negative ped type with a target: stack KillOnFoot,
    // timer armed (stopped left as-is), list only emptied.
    Reset();
    g_timeMs = 5000;
    a = new (buf) Self(Target(), 7, -1);
    a->m_NextUpdateTimer.m_bIsStopped = 1;
    Reset();
    a->AllocateTasks(Intel());
    assert(std::strcmp(g_log, "EK") == 0);
    assert(g_emptyCalls == 1 && g_buildCalls == 0);
    assert(g_killOnFootCtorCalls == 1);
    assert(g_killOnFootTarget == g_target.b);
    assert(g_killOnFootGroup == 7);
    assert(g_killOnFootAllocateCalls == 1);
    assert(g_killOnFootIntel == g_intel.b);
    assert(g_killOnFootDtorCalls == 1);
    assert(a->m_NextUpdateTimer.m_iStartTime == 5000);
    assert(a->m_NextUpdateTimer.m_iDuration == 3000);
    assert(a->m_NextUpdateTimer.m_bIsActive == 1);
    assert(a->m_NextUpdateTimer.m_bIsStopped == 1);
    a->~Self();

    // Negative ped type, null target: early return, timer
    // untouched, but the list was still emptied (quirk).
    Reset();
    a = new (buf) Self(nullptr, -1, -5);
    a->m_NextUpdateTimer.m_iStartTime = 111;
    Reset();
    a->AllocateTasks(Intel());
    assert(g_emptyCalls == 1);
    assert(g_killOnFootCtorCalls == 0);
    assert(a->m_NextUpdateTimer.m_iStartTime == 111);
    assert(a->m_NextUpdateTimer.m_bIsActive == 0);
    a->~Self();

    // Ped type >= 0: leader is the player (GetLeader twice,
    // RemovePedsThatDontListenToPlayer), attacking peds of
    // the type removed, destination peds built on the global
    // list, distribution, then per-member sequences.
    Reset();
    g_timeMs = 9000;
    a = new (buf) Self(Target(), -1, 3);
    Reset();
    g_leader = g_peds[3].b;
    g_leaderIsPlayer = true;
    g_buildMembers[0] = Ped(0); // in vehicle
    g_buildMembers[1] = Ped(1);
    g_buildCount = 2;
    Put<uint8>(g_peds[0].b, 0x585, 1);
    Put<void*>(g_peds[0].b, 0x708, g_vehicle.b);
    a->AllocateTasks(Intel());
    assert(std::strcmp(g_log, "EBLRDX") == 0);
    assert(g_getLeaderCalls == 2 && g_removeListenCalls == 1);
    assert(g_removeAttackingCalls == 1);
    assert(g_removeAttackingType == 3);
    assert(g_buildOfTypeCalls == 1 && g_buildOfTypeType == 3);
    assert(g_buildOfTypeSelf == g_destinationPeds);
    assert(g_distributeCalls == 1);
    assert(a->m_NextUpdateTimer.m_iStartTime == 9000);
    assert(a->m_NextUpdateTimer.m_iDuration == 3000);
    assert(a->m_NextUpdateTimer.m_bIsActive == 1);
    assert(g_seqCtorCalls == 2 && g_seqDtorCalls == 2);
    assert(g_addTaskCalls == 5);
    assert(g_returnTargetCalls == 2);
    assert(std::strcmp(g_subs[0].kind, "leave") == 0);
    assert(g_subs[0].a == g_vehicle.b);
    assert(g_subs[0].i0 == 0 && g_subs[0].i1 == 0);
    assert(g_subs[0].b0 && !g_subs[0].b1);
    assert(std::strcmp(g_subs[1].kind, "kill") == 0);
    assert(g_subs[1].a == g_assigned[0].b);
    assert(g_subs[1].i0 == -1 && g_subs[1].i1 == 2);
    assert(std::strcmp(g_subs[2].kind, "stand") == 0);
    assert(g_subs[2].i0 == 999999);
    assert(g_subs[2].b0 && !g_subs[2].b1);
    assert(g_subs[2].f0 == 8.0f);
    assert(std::strcmp(g_subs[3].kind, "kill") == 0);
    assert(g_subs[3].a == g_assigned[1].b);
    assert(std::strcmp(g_subs[4].kind, "stand") == 0);
    assert(g_allocSizes[0] == 0x50 && g_allocSizes[1] == 0x50);
    assert(g_allocSizes[2] == 0x28 && g_allocSizes[3] == 0x50);
    assert(g_allocSizes[4] == 0x28);
    assert(g_taskSetCalls == 2);
    assert(g_taskSets[0].ped == g_peds[0].b);
    assert(g_taskSets[1].ped == g_peds[1].b);
    assert(g_taskSets[0].pairs == g_intel.b + 0x18);
    assert(g_taskSets[0].slot == -1 && !g_taskSets[0].b);
    a->~Self();

    // Ped type >= 0, no leader, no members: destination list
    // and distribution still run, no sequences.
    Reset();
    a = new (buf) Self(Target(), -1, 0);
    Reset();
    a->AllocateTasks(Intel());
    assert(std::strcmp(g_log, "EBRDX") == 0);
    assert(g_getLeaderCalls == 1 && g_removeListenCalls == 0);
    assert(g_seqCtorCalls == 0 && g_taskSetCalls == 0);
    a->~Self();

    // ProcessGroup: base call (return ignored) + virtual
    // IsFinished decides nullptr vs this.
    Reset();
    a = new (buf) Self(Target(), -1, 3);
    Reset();
    g_isFinished = false;
    assert(a->ProcessGroup(Intel()) ==
           static_cast<CTaskAllocator*>(a));
    assert(g_attackProcessCalls == 1 && g_isFinishedCalls == 1);
    g_isFinished = true;
    assert(a->ProcessGroup(Intel()) == nullptr);
    assert(g_attackProcessCalls == 2 && g_isFinishedCalls == 2);
    a->~Self();

    // delete: D0 = base dtor + CTaskAllocator::operator delete.
    Reset();
    a = new (buf) Self(Target(), 0, 1);
    Reset();
    delete a;
    assert(g_attackDtorCalls == 1);
    assert(g_operatorDeleteCalls == 1);
    assert(g_operatorDeletePtr == buf);

    std::printf("test_task_allocator_player_command_attack OK\n");
    return 0;
}
