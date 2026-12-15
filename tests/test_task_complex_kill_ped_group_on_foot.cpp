// Host tests for CTaskComplexKillPedGroupOnFoot
// (source/game/Task/TaskComplexKillPedGroupOnFoot.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std:: stubs (rand/malloc are the
// real ones); subtask vtables are weak externs in the .cpp
// and stay null here, so those vtable pointers read as
// 0x10. The base-class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexKillPedGroupOnFoot.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_leader, g_lockOn, g_target, g_sub, g_group,
    g_holder, g_wanted, g_matrix;
Raw g_memberRaw[8];
void* g_subVtable[16];
int g_subType = 1000;

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_simpleCtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;

int g_timedCalls = 0;
int32 g_timedGroup = -1, g_timedAnim = -1, g_timedTime = -1,
      g_timedType = -1;
float g_timedBlend = 0, g_timedSpeed = 0;
const char* g_timedName = nullptr;
bool g_timedFlag = true;

void* g_groupPtr = nullptr;
void* g_leaderPtr = nullptr;
void* g_members[8] = {};
const void* g_lastMembership = nullptr;
std::vector<const void*> g_dead, g_players;
std::vector<std::pair<const void*, const void*>> g_samePairs;

bool Contains(const std::vector<const void*>& v,
              const void* p) {
    for (const void* q : v) {
        if (q == p) {
            return true;
        }
    }
    return false;
}

void InitPed(Raw& raw, float x, float y, float z) {
    std::memset(raw.b, 0, sizeof(raw.b));
    Put<void*>(raw.b, 0x18, nullptr); // no matrix
    Put<float>(raw.b, 0x08, x);
    Put<float>(raw.b, 0x0C, y);
    Put<float>(raw.b, 0x10, z);
    Put<void*>(raw.b, 0x540, g_holder.b);
    Put<uint8>(raw.b, 0x548, 2);   // CharCreatedBy
    Put<float>(raw.b, 0x6AC, 100); // health
    Put<int32>(raw.b, 0x720, 0);   // ped type
    Put<void*>(raw.b, 0x8E0, nullptr);
}

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_simpleCtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = nullptr;
    g_timedCalls = 0;
    g_groupPtr = nullptr;
    g_leaderPtr = nullptr;
    for (void*& m : g_members) {
        m = nullptr;
    }
    g_lastMembership = nullptr;
    g_dead.clear();
    g_players.clear();
    g_samePairs.clear();
    std::memset(g_holder.b, 0, sizeof(g_holder.b));
    std::memset(g_wanted.b, 0, sizeof(g_wanted.b));
    Put<void*>(g_holder.b, 0, g_wanted.b);
    InitPed(g_ped, 0, 0, 0);
    InitPed(g_leader, 0, 0, 0);
    InitPed(g_lockOn, 1, 0, 0);
    InitPed(g_target, 5, 0, 0);
    for (Raw& m : g_memberRaw) {
        InitPed(m, 50, 0, 0);
    }
    for (void*& slot : g_subVtable) {
        slot = nullptr;
    }
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    Put<void*>(g_sub.b, 0, g_subVtable);
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
CPed* Member(int i) {
    return reinterpret_cast<CPed*>(g_memberRaw[i].b);
}
using Task = CTaskComplexKillPedGroupOnFoot;
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
__attribute__((weak)) uint32 g_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 7777;
alignas(16) char g_msGroups[0x4A0 * 8]
    asm("_ZN10CPedGroups9ms_groupsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void**) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
}
__attribute__((weak)) bool StubIsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool StubIsAlive(const void* ped) {
    return !Contains(g_dead, ped);
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    return Contains(g_players, ped);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_complexDtorCalls; }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubRunTimedAnim(void*, int32, int32, float, float, int32,
                      int32, const char*, bool)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId"
        "11AnimationIdffiiPKcb");
void StubRunTimedAnim(void*, int32 group, int32 anim,
                      float blend, float speed, int32 time,
                      int32 type, const char* name, bool flag) {
    ++g_timedCalls;
    g_timedGroup = group;
    g_timedAnim = anim;
    g_timedBlend = blend;
    g_timedSpeed = speed;
    g_timedTime = time;
    g_timedType = type;
    g_timedName = name;
    g_timedFlag = flag;
}
void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* StubGetPedsGroup(const void*) { return g_groupPtr; }
bool StubAreInSameGroup(const void*, const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
bool StubAreInSameGroup(const void* a, const void* b) {
    for (const auto& pair : g_samePairs) {
        if (pair.first == a && pair.second == b) {
            return true;
        }
    }
    return false;
}
void* StubGetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* StubGetLeader(const void* membership) {
    assert(membership ==
           static_cast<const char*>(g_group.b) + 0x10);
    return g_leaderPtr;
}
void* StubGetMember(const void*, int32)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
void* StubGetMember(const void* membership, int32 index) {
    g_lastMembership = membership;
    assert(index >= 0 && index < 8);
    return g_members[index];
}
// Inherited vtable slots of CTaskComplex/CTask.
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

int main() {
    // Ctor / dtor / Clone / GetTaskType. Allocation poison
    // 0xAB: padding at 0x1C survives the ctor (quirk).
    ResetFakes();
    Task* task = new Task(3, Target());
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
    assert(task->m_iGroupID == 3);
    assert(task->m_pCurrentPed == Target());
    assert(Get<uint32>(task, 0x1C) == 0xABABABABu);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_target.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pCurrentPed));
    assert(task->GetTaskType() == 1015);

    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x28);
    auto* cloneTask = static_cast<Task*>(clone);
    assert(cloneTask->m_iGroupID == 3);
    assert(cloneTask->m_pCurrentPed == Target());
    assert(g_registerCalls == 2);
    delete cloneTask;
    assert(g_cleanupCalls == 1 && g_deleteCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2 && g_deleteCalls == 2);
    assert(g_complexDtorCalls == 2);

    ResetFakes();
    task = new Task(-1, nullptr);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0); // null target: no cleanup

    // CreateSubTask types.
    ResetFakes();
    g_timeMs = 4242;
    task = new Task(0, Target());
    g_registerCalls = 0;
    CTask* sub = task->CreateSubTask(200, Ped());
    assert(g_allocSizes.back() == 0x10);
    assert(g_simpleCtorCalls == 1);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t{0x10}));
    std::free(sub);

    std::srand(42);
    const int32 expectedTime =
        static_cast<int32>(static_cast<float>(std::rand() &
                                              0xFFFF) *
                           1.52587890625e-05f * 1000.0f) +
        3000;
    std::srand(42);
    sub = task->CreateSubTask(422, Ped());
    assert(g_allocSizes.back() == 0x40);
    assert(g_timedCalls == 1 && g_timedGroup == 0 &&
           g_timedAnim == 9 && g_timedBlend == 4.0f &&
           g_timedSpeed == -4.0f && g_timedTime == expectedTime &&
           g_timedType == 422 && !g_timedFlag);
    assert(std::strcmp(g_timedName, "LookAbout") == 0);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t{0x10}));
    std::free(sub);

    sub = task->CreateSubTask(1000, Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t{0x10}));
    // Poison 0xAB & 0x8B | 0x04, then bit3 cleared: 0x87.
    assert(Get<uint8>(sub, 0x18) == 0x87);
    assert(Get<void*>(sub, 0x20) == g_target.b);
    assert(Get<uint64>(sub, 0x28) == 0);
    assert(Get<uint32>(sub, 0x30) == 0);
    assert(Get<uint8>(sub, 0x34) == 1); // competence
    assert(Get<uint8>(sub, 0x35) == 0xAB); // untouched
    assert(Get<uint32>(sub, 0x38) == 4242); // start time
    assert(Get<int32>(sub, 0x3C) == -1);    // duration
    assert(Get<uint64>(sub, 0x40) == 0);
    assert(Get<uint16>(sub, 0x48) == 0);
    assert(Get<uint8>(sub, 0x4A) == 0xAB); // untouched
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) +
               0x20));
    std::free(sub);

    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    delete task;

    // ComputeNearestLivingGroupPed: plain scan (leader
    // search on, so no fallback). Group 2 membership ptr.
    ResetFakes();
    task = new Task(2, nullptr);
    InitPed(g_memberRaw[0], 1, 0, 0);
    g_dead.push_back(g_memberRaw[0].b); // dead, nearest
    InitPed(g_memberRaw[1], 2, 0, 0);
    Put<float>(g_memberRaw[1].b, 0x6AC, 0); // health 0
    InitPed(g_memberRaw[2], 3, 0, 0);
    g_samePairs.emplace_back(g_memberRaw[2].b, g_ped.b);
    InitPed(g_memberRaw[3], 10, 0, 0); // far
    InitPed(g_memberRaw[4], 3, 4, 0);  // distSq 25
    g_members[0] = g_memberRaw[0].b;
    g_members[1] = g_memberRaw[1].b;
    g_members[2] = g_memberRaw[2].b;
    g_members[3] = g_memberRaw[3].b;
    g_members[4] = g_memberRaw[4].b;
    g_members[5] = g_ped.b; // self
    assert(task->ComputeNearestLivingGroupPed(*Ped(), true) ==
           Member(4));
    assert(g_lastMembership == g_msGroups + 2 * 0x4A0 + 0x10);

    // Matrix position wins over the placeable position.
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<float>(g_matrix.b, 0x30, 1);
    Put<void*>(g_memberRaw[3].b, 0x18, g_matrix.b);
    assert(task->ComputeNearestLivingGroupPed(*Ped(), true) ==
           Member(3));
    Put<void*>(g_memberRaw[3].b, 0x18, nullptr);

    // Nobody eligible: nullptr without a fallback.
    for (void*& m : g_members) {
        m = nullptr;
    }
    assert(task->ComputeNearestLivingGroupPed(*Ped(), true) ==
           nullptr);
    delete task;

    // Fallback: leader's lock-on ped is excluded from the
    // scan but returned when the scan finds nobody.
    ResetFakes();
    task = new Task(0, nullptr);
    g_groupPtr = g_group.b;
    g_leaderPtr = g_leader.b;
    Put<void*>(g_leader.b, 0x8E0, g_lockOn.b);
    Put<uint8>(g_lockOn.b, 0x5A, 3); // entity type ped
    InitPed(g_memberRaw[0], 6, 0, 0);
    g_members[0] = g_lockOn.b; // nearest, but fallback
    g_members[1] = g_memberRaw[0].b;
    assert(task->ComputeNearestLivingGroupPed(*Ped(), false) ==
           Member(0));
    g_members[1] = nullptr;
    assert(task->ComputeNearestLivingGroupPed(*Ped(), false) ==
           reinterpret_cast<CPed*>(g_lockOn.b));

    // Lock-on not a ped: recurse on the leader. Member 0 is
    // nearest the leader (fallback, excluded), member 1 is
    // picked for ped; without member 1 the fallback returns.
    Put<uint8>(g_lockOn.b, 0x5A, 1);
    InitPed(g_leader, 100, 0, 0);
    Put<void*>(g_leader.b, 0x8E0, g_lockOn.b);
    InitPed(g_memberRaw[0], 101, 0, 0);
    InitPed(g_memberRaw[1], 6, 0, 0);
    g_members[0] = g_memberRaw[0].b;
    g_members[1] = g_memberRaw[1].b;
    assert(task->ComputeNearestLivingGroupPed(*Ped(), false) ==
           Member(1));
    g_members[1] = nullptr;
    assert(task->ComputeNearestLivingGroupPed(*Ped(), false) ==
           Member(0));

    // Leader is ped itself / no group: no fallback.
    g_leaderPtr = g_ped.b;
    g_members[0] = nullptr;
    assert(task->ComputeNearestLivingGroupPed(*Ped(), false) ==
           nullptr);
    g_groupPtr = nullptr;
    g_leaderPtr = g_leader.b;
    assert(task->ComputeNearestLivingGroupPed(*Ped(), false) ==
           nullptr);
    delete task;

    // Player gate: wanted player member nearest, ped
    // script-created and not a cop -> rejected, and the
    // farther member still wins (bestDist not tightened).
    ResetFakes();
    task = new Task(0, nullptr);
    InitPed(g_memberRaw[0], 1, 0, 0);
    InitPed(g_memberRaw[1], 6, 0, 0);
    g_members[0] = g_memberRaw[0].b;
    g_members[1] = g_memberRaw[1].b;
    g_players.push_back(g_memberRaw[0].b);
    Put<uint8>(g_wanted.b, 0x18, 1);
    Put<uint8>(g_ped.b, 0x548, 1); // CharCreatedBy script
    assert(task->ComputeNearestLivingGroupPed(*Ped(), true) ==
           Member(1));
    Put<uint8>(g_ped.b, 0x548, 2); // not script-created
    assert(task->ComputeNearestLivingGroupPed(*Ped(), true) ==
           Member(0));
    Put<uint8>(g_ped.b, 0x548, 1);
    Put<int32>(g_ped.b, 0x720, 6); // cop
    assert(task->ComputeNearestLivingGroupPed(*Ped(), true) ==
           Member(0));
    Put<int32>(g_ped.b, 0x720, 0);
    Put<uint8>(g_wanted.b, 0x18, 0); // not wanted
    assert(task->ComputeNearestLivingGroupPed(*Ped(), true) ==
           Member(0));
    delete task;

    // CreateFirstSubTask: preset target in ped's group ->
    // 200; otherwise 1000 on the preset target.
    ResetFakes();
    task = new Task(0, Target());
    g_samePairs.emplace_back(g_ped.b, g_target.b);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x10);
    std::free(sub);
    g_samePairs.clear();
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(Get<void*>(sub, 0x20) == g_target.b);
    std::free(sub);
    delete task;

    // CreateFirstSubTask: no preset target, scan finds one
    // (registered, 1000) or nobody (200).
    ResetFakes();
    task = new Task(0, nullptr);
    InitPed(g_memberRaw[0], 4, 0, 0);
    g_members[0] = g_memberRaw[0].b;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(task->m_pCurrentPed == Member(0));
    assert(g_registerEntity == g_memberRaw[0].b);
    std::free(sub);
    delete task;

    ResetFakes();
    task = new Task(0, nullptr);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x10);
    assert(task->m_pCurrentPed == nullptr);
    std::free(sub);
    delete task;

    // CreateNextSubTask: finished 200/422/other ends the
    // task; old target cleaned up and nulled first.
    for (int32 finished : {200, 422, 999}) {
        ResetFakes();
        task = new Task(0, Target());
        SetSub(task, finished);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_cleanupCalls == 1);
        assert(g_cleanupEntity == g_target.b);
        assert(task->m_pCurrentPed == nullptr);
        delete task;
    }

    // Finished 1000: next member -> 1000, none -> 422.
    ResetFakes();
    task = new Task(0, Target());
    SetSub(task, 1000);
    InitPed(g_memberRaw[0], 4, 0, 0);
    g_members[0] = g_memberRaw[0].b;
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(task->m_pCurrentPed == Member(0));
    // Register: ctor, CreateNext, inline 1000 ctor again.
    assert(g_cleanupCalls == 1 && g_registerCalls == 3);
    std::free(sub);
    // ControlSubTask returns the subtask unchanged.
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    delete task;

    ResetFakes();
    task = new Task(0, Target());
    SetSub(task, 1000);
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x40);
    assert(task->m_pCurrentPed == nullptr);
    std::free(sub);
    delete task;

    std::printf("test_task_complex_kill_ped_group_on_foot OK\n");
    return 0;
}
