// Host tests for CTaskComplexSeekCoverUntilTargetDead
// (source/game/Task/TaskComplexSeekCoverUntilTargetDead.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed base/StandStill/heading
// statics are strong and live only here. No
// libc/libm/std::/global new/delete stubs; the inline SeekEntity
// vtables are weak externs in the .cpp and stay null here, so
// those vtable pointers read as 0x10. The base-class typeinfo
// storage is provided like the other task tests. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "game/Task/TaskComplexSeekCoverUntilTargetDead.h"

namespace {
struct Raw {
    alignas(8) char b[0xA00];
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

Raw g_ped, g_target, g_cover, g_old, g_leader, g_group, g_sub;
Raw g_members[8], g_matrix;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbortable = true;
std::vector<bool> g_abortQueue;
int g_subAbortCalls = 0;
int32 g_subAbortPriority = -1;
void* g_subAbortPed = nullptr;

std::vector<std::size_t> g_allocSizes;
std::vector<std::pair<void*, void**>> g_registered, g_cleaned;
bool g_registerNulls = false, g_registerNullsOnce = false;
std::vector<void*> g_dead, g_aliveCalls, g_meleeWeapons;
std::vector<void*> g_weaponCalls;
void* g_groupPtr = nullptr;
void* g_leaderPtr = nullptr;
void* g_memberPtrs[8] = {};
const void* g_lastMembership = nullptr;
std::vector<int32> g_memberIndices;
int g_getGroupCalls = 0, g_getLeaderCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_sequencePtr = nullptr;
std::vector<std::pair<void*, void*>> g_added;
int g_turnCalls = 0;
void* g_turnEntity = nullptr;
float g_turnFrac = 0, g_turnTol = 0;
int g_standCalls = 0;
int32 g_standTime = 0;
bool g_standA = true, g_standB = true;
float g_standRadius = 0;

void ClearRecords() {
    g_allocSizes.clear();
    g_registered.clear();
    g_cleaned.clear();
    g_aliveCalls.clear();
    g_weaponCalls.clear();
    g_memberIndices.clear();
    g_lastMembership = nullptr;
    g_getGroupCalls = g_getLeaderCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_sequencePtr = nullptr;
    g_added.clear();
    g_turnCalls = 0;
    g_turnEntity = nullptr;
    g_standCalls = 0;
    g_subAbortCalls = 0;
    g_abortQueue.clear();
    g_registerNulls = g_registerNullsOnce = false;
}
void ResetFakes() {
    ClearRecords();
    g_dead.clear();
    g_meleeWeapons.clear();
    g_groupPtr = g_group.b;
    g_leaderPtr = nullptr;
    for (void*& p : g_memberPtrs)
        p = nullptr;
    g_subType = 999;
    g_subAbortable = true;
    for (Raw* r : {&g_ped, &g_target, &g_cover, &g_old, &g_leader,
                   &g_group, &g_sub, &g_matrix})
        std::memset(r->b, 0, sizeof(r->b));
    for (Raw& r : g_members)
        std::memset(r.b, 0, sizeof(r.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void* ped, int32 priority, const void*) {
            ++g_subAbortCalls;
            g_subAbortPed = ped;
            g_subAbortPriority = priority;
            if (!g_abortQueue.empty()) {
                bool result = g_abortQueue.front();
                g_abortQueue.erase(g_abortQueue.begin());
                return result;
            }
            return g_subAbortable;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
CPed* Cover() { return reinterpret_cast<CPed*>(g_cover.b); }
CPed* Member(int i) {
    return reinterpret_cast<CPed*>(g_members[i].b);
}
void SetPos(void* ped, float x, float y, float z) {
    Put<void*>(ped, 0x18, nullptr);
    Put<float>(ped, 0x08, x);
    Put<float>(ped, 0x0C, y);
    Put<float>(ped, 0x10, z);
}
using Task = CTaskComplexSeekCoverUntilTargetDead;
Task* MakeGroupTask(int32 groupId = 1) {
    auto* task = new Task(groupId);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    g_registered.emplace_back(entity, ref);
    if (g_registerNulls || g_registerNullsOnce)
        *ref = nullptr;
    g_registerNullsOnce = false;
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    g_cleaned.emplace_back(entity, ref);
}
__attribute__((weak)) bool StubIsAlive(const void* ped)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool StubIsAlive(const void* ped) {
    g_aliveCalls.push_back(const_cast<void*>(ped));
    for (void* dead : g_dead)
        if (dead == ped)
            return false;
    return true;
}
__attribute__((weak)) bool StubMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) bool StubMelee(const void* weapon) {
    g_weaponCalls.push_back(const_cast<void*>(weapon));
    for (void* melee : g_meleeWeapons)
        if (melee == weapon)
            return true;
    return false;
}
__attribute__((weak)) void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetPedsGroup(const void*) {
    ++g_getGroupCalls;
    return g_groupPtr;
}
__attribute__((weak)) void* StubGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(
    const void* membership) {
    ++g_getLeaderCalls;
    g_lastMembership = membership;
    return g_leaderPtr;
}
__attribute__((weak)) void* StubGetMember(const void* membership,
                                          int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
__attribute__((weak)) void* StubGetMember(
    const void* membership, int32 index) {
    g_lastMembership = membership;
    g_memberIndices.push_back(index);
    if (index < 0 || index > 7)
        return nullptr;
    return g_memberPtrs[index];
}
__attribute__((weak)) void StubSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void* self) {
    g_sequencePtr = self;
}
__attribute__((weak)) bool StubSequenceAdd(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) bool StubSequenceAdd(void* self,
                                            void* task) {
    g_added.emplace_back(self, task);
    return true;
}
__attribute__((weak)) void StubTurnCtor(void*, void* entity,
                                         float frac, float tol)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
__attribute__((weak)) void StubTurnCtor(void*, void* entity,
                                         float frac, float tol) {
    ++g_turnCalls;
    g_turnEntity = entity;
    g_turnFrac = frac;
    g_turnTol = tol;
}
__attribute__((weak, aligned(16))) char stubMsGroups[8 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubBaseAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubBaseAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    ++g_standCalls;
    g_standTime = time;
    g_standA = a;
    g_standB = b;
    g_standRadius = radius;
}
float stubHeadingFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.5f;
float stubHeadingTol
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.2f;
} // extern "C"

namespace {
struct Derived : Task {
    int firstCalls = 0;
    Derived() : Task(3) {}
    CTask* CreateFirstSubTask(CPed*) override {
        ++firstCalls;
        return nullptr;
    }
};
void CheckSequence(CTask* seq, CPed* cover, CPed* target) {
    assert(seq == g_sequencePtr);
    assert((g_allocSizes ==
            std::vector<std::size_t>{0x70, 0x68, 0x38, 0x28}));
    assert(g_added.size() == 3);
    for (auto& added : g_added)
        assert(added.first == seq);
    void* seek = g_added[0].second;
    // Weak vtables are null on host: pointer reads as 0x10.
    assert(Get<void*>(seek, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<void*>(seek, 0x18) == cover);
    assert(Get<int32>(seek, 0x20) == 50000);
    assert(Get<int32>(seek, 0x24) == 1000);
    assert(Get<float>(seek, 0x28) == 1.0f);
    assert(Get<float>(seek, 0x2C) == 2.0f);
    assert(Get<float>(seek, 0x30) == 0.0f);
    assert(Get<float>(seek, 0x34) == 2.0f);
    assert(Get<uint64>(seek, 0x38) == 0);
    assert(Get<uint16>(seek, 0x40) == 0);
    assert(Get<uint64>(seek, 0x44) == 0);
    assert(Get<uint16>(seek, 0x4C) == 0);
    assert(Get<void*>(seek, 0x50) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<float>(seek, 0x58) == 1.5f);
    assert(Get<float>(seek, 0x5C) == 3.14159265358979f);
    assert(Get<int32>(seek, 0x60) == 6);
    assert(Get<uint8>(seek, 0x64) == 0xA3); // poison high nibble
    assert(g_turnCalls == 1 && g_turnEntity == target);
    assert(g_turnFrac == 0.5f && g_turnTol == 0.2f);
    assert(g_added[1].second != seek);
    assert(g_standCalls == 1 && g_standTime == 2000);
    assert(!g_standA && !g_standB && g_standRadius == 8.0f);
}
} // namespace

int main() {
    // Ctors / dtor / GetTaskType. Poison 0xAB: pad at 0x1C
    // survives both ctors (quirk).
    ResetFakes();
    Task* task = new Task(7);
    assert(g_allocSizes == std::vector<std::size_t>{0x30});
    assert(task->m_iGroupId == 7);
    assert(!task->m_pTargetPed && !task->m_pCoverPed);
    assert(!task->m_pSubTask && !task->m_pParent);
    assert(Get<uint32>(task, 0x1C) == 0xABABABABu);
    assert(g_registered.empty());
    assert(task->GetTaskType() == 1034);
    task->m_pTargetPed = Target();
    task->m_pCoverPed = Cover();
    delete task;
    assert(g_cleaned.size() == 2);
    assert(g_cleaned[0].first == Target());
    assert(g_cleaned[1].first == Cover());
    assert(g_baseDtorCalls == 1);

    ResetFakes();
    task = new Task(Target());
    assert(task->m_iGroupId == -1);
    assert(task->m_pTargetPed == Target() && !task->m_pCoverPed);
    assert(g_registered.size() == 1);
    assert(g_registered[0].first == Target());
    assert(g_registered[0].second ==
           reinterpret_cast<void**>(&task->m_pTargetPed));
    delete task;
    ResetFakes();
    task = new Task(static_cast<CPed*>(nullptr));
    assert(g_registered.empty());
    delete task;
    assert(g_cleaned.empty());

    // Clone: group mode copies only the id; any negative id
    // clones as ped mode; cover never copied.
    ResetFakes();
    task = MakeGroupTask(5);
    task->m_pTargetPed = Target();
    task->m_pCoverPed = Cover();
    ClearRecords();
    Task* clone = static_cast<Task*>(task->Clone());
    assert(g_allocSizes == std::vector<std::size_t>{0x30});
    assert(clone->m_iGroupId == 5);
    assert(!clone->m_pTargetPed && !clone->m_pCoverPed);
    assert(g_registered.empty());
    delete clone;
    task->m_iGroupId = -5;
    ClearRecords();
    clone = static_cast<Task*>(task->Clone());
    assert(clone->m_iGroupId == -1);
    assert(clone->m_pTargetPed == Target());
    assert(!clone->m_pCoverPed);
    assert(g_registered.size() == 1);
    delete clone;
    delete task;

    // GetTargetPed, ped mode.
    ResetFakes();
    task = new Task(Target());
    assert(task->GetTargetPed() == Target());
    g_dead.push_back(Target());
    assert(!task->GetTargetPed());
    task->m_pTargetPed = nullptr;
    assert(!task->GetTargetPed());
    delete task;

    // GetTargetPed, group mode: leader first, then members
    // 0..6 (never 7), membership at ms_groups + id*0x4A0 + 0x10.
    ResetFakes();
    task = MakeGroupTask(2);
    g_leaderPtr = g_leader.b;
    assert(task->GetTargetPed() ==
           reinterpret_cast<CPed*>(g_leader.b));
    assert(g_memberIndices.empty());
    assert(g_lastMembership == stubMsGroups + 2 * 0x4A0 + 0x10);
    g_dead.push_back(g_leader.b);
    g_memberPtrs[1] = g_members[1].b;
    g_dead.push_back(g_members[1].b);
    g_memberPtrs[2] = g_members[2].b;
    g_memberPtrs[7] = g_members[7].b;
    ClearRecords();
    assert(task->GetTargetPed() == Member(2));
    assert((g_memberIndices == std::vector<int32>{0, 1, 2}));
    g_dead.push_back(g_members[2].b);
    ClearRecords();
    assert(!task->GetTargetPed());
    assert((g_memberIndices ==
            std::vector<int32>{0, 1, 2, 3, 4, 5, 6}));
    delete task;

    // GetCoverPed: no group, then nearest living non-melee
    // member; weapon checked before IsAlive; ties keep first.
    ResetFakes();
    task = MakeGroupTask();
    g_groupPtr = nullptr;
    assert(!task->GetCoverPed(Ped()));
    assert(g_memberIndices.empty());
    ResetFakes();
    SetPos(Ped(), 0, 0, 0);
    g_memberPtrs[0] = Ped(); // self, skipped
    g_memberPtrs[1] = Member(1); // melee, closest
    SetPos(Member(1), 1, 0, 0);
    g_meleeWeapons.push_back(g_members[1].b + 0x730);
    g_memberPtrs[2] = Member(2); // dead and melee
    SetPos(Member(2), 1, 0, 0);
    g_dead.push_back(Member(2));
    g_meleeWeapons.push_back(g_members[2].b + 0x730);
    g_memberPtrs[3] = Member(3); // alive, slot 2, distSq 25
    SetPos(Member(3), 3, 4, 0);
    Put<int8>(Member(3), 0x8DC, 2);
    g_memberPtrs[4] = Member(4); // alive, distSq 9
    SetPos(Member(4), 3, 0, 0);
    g_memberPtrs[5] = Member(5); // alive via matrix, distSq 4
    Put<void*>(Member(5), 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x30, 0);
    Put<float>(g_matrix.b, 0x34, 0);
    Put<float>(g_matrix.b, 0x38, 2);
    g_memberPtrs[7] = Member(7); // alive, distSq 4 tie
    SetPos(Member(7), 2, 0, 0);
    assert(task->GetCoverPed(Ped()) == Member(5));
    assert((g_memberIndices ==
            std::vector<int32>{0, 1, 2, 3, 4, 5, 6, 7}));
    // Melee members never reach IsAlive.
    for (void* alive : g_aliveCalls)
        assert(alive != Member(1) && alive != Member(2));
    bool sawSlot2Weapon = false;
    for (void* weapon : g_weaponCalls)
        if (weapon == g_members[3].b + 0x730 + 64)
            sawSlot2Weapon = true;
    assert(sawSlot2Weapon);
    delete task;

    // CreateFirstSubTask success: cleanup old refs, register
    // target+cover, build the sequence.
    ResetFakes();
    task = MakeGroupTask(1);
    task->m_pTargetPed = reinterpret_cast<CPed*>(g_old.b);
    task->m_pCoverPed = Cover();
    g_leaderPtr = Target();
    g_memberPtrs[0] = Cover();
    SetPos(Ped(), 0, 0, 0);
    SetPos(Cover(), 1, 0, 0);
    ClearRecords();
    CTask* seq = task->CreateFirstSubTask(Ped());
    assert(task->m_pTargetPed == Target());
    assert(task->m_pCoverPed == Cover());
    assert(g_cleaned.size() == 2);
    assert(g_cleaned[0].first == g_old.b);
    assert(g_cleaned[1].first == Cover());
    assert(g_registered.size() == 3);
    assert(g_registered[0].first == Target());
    assert(g_registered[1].first == Cover());
    assert(g_registered[2].first == Cover()); // seek entity ref
    CheckSequence(seq, Cover(), Target());
    delete task;

    // CreateFirstSubTask with only a target: nullptr, stored
    // unregistered (quirk), nothing allocated.
    ResetFakes();
    task = MakeGroupTask(1);
    g_leaderPtr = Target();
    ClearRecords();
    assert(!task->CreateFirstSubTask(Ped()));
    assert(task->m_pTargetPed == Target() && !task->m_pCoverPed);
    assert(g_registered.empty() && g_allocSizes.empty());
    delete task;

    // CreateFirstSubTask with only a cover ped (ped mode, dead
    // target): nullptr, cover stored unregistered.
    ResetFakes();
    task = new Task(Target());
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_dead.push_back(Target());
    g_memberPtrs[0] = Cover();
    SetPos(Ped(), 0, 0, 0);
    SetPos(Cover(), 1, 0, 0);
    ClearRecords();
    assert(!task->CreateFirstSubTask(Ped()));
    assert(!task->m_pTargetPed && task->m_pCoverPed == Cover());
    assert(g_registered.empty() && g_allocSizes.empty());
    assert(g_cleaned.size() == 1); // old target only
    delete task;

    // CreateNextSubTask: 203 finishes; otherwise virtual
    // CreateFirstSubTask.
    ResetFakes();
    task = MakeGroupTask(1);
    g_subType = 203;
    ClearRecords();
    assert(!task->CreateNextSubTask(Ped()));
    assert(g_allocSizes.empty());
    delete task;
    ResetFakes();
    Derived derived;
    derived.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 999;
    assert(!derived.CreateNextSubTask(Ped()));
    assert(derived.firstCalls == 1);

    // ControlSubTask: both alive keeps the subtask.
    ResetFakes();
    task = MakeGroupTask(1);
    task->m_pTargetPed = Target();
    task->m_pCoverPed = Cover();
    ClearRecords();
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_subAbortCalls == 0 && g_cleaned.empty());
    assert(g_registered.empty() && g_allocSizes.empty());
    delete task;

    // ControlSubTask: dead cover refilled from GetTargetPed
    // (quirk: cover becomes the leader), sequence rebuilt.
    ResetFakes();
    task = MakeGroupTask(1);
    task->m_pTargetPed = Target();
    task->m_pCoverPed = Cover();
    g_dead.push_back(Cover());
    g_leaderPtr = g_leader.b;
    ClearRecords();
    seq = task->ControlSubTask(Ped());
    assert(task->m_pCoverPed ==
           reinterpret_cast<CPed*>(g_leader.b));
    assert(g_cleaned.size() == 1 &&
           g_cleaned[0].first == Cover());
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
    assert(g_subAbortPed == Ped());
    CheckSequence(seq, reinterpret_cast<CPed*>(g_leader.b),
                  Target());
    delete task;

    // ControlSubTask: no target at all, abortable subtask ->
    // stand still -1, cover untouched.
    ResetFakes();
    task = new Task(Target());
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_pCoverPed = Cover();
    g_dead.push_back(Target());
    g_dead.push_back(Cover());
    ClearRecords();
    CTask* result = task->ControlSubTask(Ped());
    assert(result && result != task->m_pSubTask);
    assert(g_allocSizes == std::vector<std::size_t>{0x28});
    assert(g_standCalls == 1 && g_standTime == -1);
    assert(g_standRadius == 8.0f && !g_standA && !g_standB);
    assert(task->m_pCoverPed == Cover()); // never reached
    assert(g_cleaned.size() == 1);        // target only
    delete task;

    // ControlSubTask: no target, subtask not abortable, cover
    // alive -> keep subtask.
    ResetFakes();
    task = new Task(Target());
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_pCoverPed = Cover();
    g_dead.push_back(Target());
    g_subAbortable = false;
    ClearRecords();
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_subAbortCalls == 1 && g_allocSizes.empty());
    delete task;

    // ControlSubTask: no target and no cover refill; second
    // MakeAbortable decides stand-still vs keep.
    ResetFakes();
    task = MakeGroupTask(1);
    task->m_pTargetPed = Target(); // alive, but group is empty
    g_abortQueue = {true};
    ClearRecords();
    result = task->ControlSubTask(Ped());
    assert(result && result != task->m_pSubTask);
    assert(g_standTime == -1 && g_subAbortCalls == 1);
    assert(!task->m_pCoverPed);
    delete task;
    ResetFakes();
    task = MakeGroupTask(1);
    task->m_pTargetPed = Target();
    g_subAbortable = false;
    ClearRecords();
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_allocSizes.empty());
    delete task;

    // ControlSubTask: RegisterReference nulling the refilled
    // target sends it down the no-target path (quirk).
    ResetFakes();
    task = MakeGroupTask(1);
    g_leaderPtr = g_leader.b;
    g_registerNulls = true;
    ClearRecords();
    g_registerNulls = true;
    result = task->ControlSubTask(Ped());
    assert(!task->m_pTargetPed);
    assert(g_standTime == -1);
    delete task;

    // ControlSubTask: target nulled by registration, subtask
    // first refuses then accepts, cover refilled -> sequence
    // turning to face a null target (quirk).
    ResetFakes();
    task = MakeGroupTask(1);
    task->m_pCoverPed = Cover();
    g_dead.push_back(Cover());
    g_leaderPtr = g_leader.b;
    g_abortQueue = {false, true};
    ClearRecords();
    g_registerNullsOnce = true;
    g_abortQueue = {false, true};
    seq = task->ControlSubTask(Ped());
    assert(!task->m_pTargetPed);
    assert(task->m_pCoverPed ==
           reinterpret_cast<CPed*>(g_leader.b));
    assert(g_subAbortCalls == 2);
    CheckSequence(seq, reinterpret_cast<CPed*>(g_leader.b),
                  nullptr);
    delete task;

    std::printf("all CTaskComplexSeekCoverUntilTargetDead "
                "tests passed\n");
    return 0;
}
