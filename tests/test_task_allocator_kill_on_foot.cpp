// Host tests for CTaskAllocatorKillOnFoot
// (source/game/Task/TaskAllocatorKillOnFoot.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front, out-of-line), the
// not-yet-reversed CTaskAllocator base symbols are strong inert
// fakes living only here. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs (the SimpleNone/LookAbout
// vtables are weak externs in the .cpp and stay null here;
// built -fno-rtti like the locked target; vptrs are not
// asserted). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Peds/PedGroupIntelligence.h"
#include "game/Task/Formation.h"
#include "game/Task/TaskAllocatorKillOnFoot.h"
#include "game/Task/TaskComplexSequence.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

Raw g_target, g_group, g_intel, g_vehicle;
Raw g_peds[8];
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
CPed* Ped(int i) { return reinterpret_cast<CPed*>(g_peds[i].b); }
CPedGroupIntelligence* Intel() {
    return reinterpret_cast<CPedGroupIntelligence*>(g_intel.b);
}
void SetWeaponSlot(Raw& ped, int8 slot) {
    Put<int8>(ped.b, 0x8DC, slot);
}
const void* WeaponOf(Raw& ped, int8 slot) {
    return ped.b + 0x730 + slot * 0x20;
}
void SetTargetPos(float x, float y, float z) {
    Put<void*>(g_target.b, 0x18, nullptr);
    Put<float>(g_target.b, 0x08, x);
    Put<float>(g_target.b, 0x0C, y);
    Put<float>(g_target.b, 0x10, z);
}

// Fake current task: vtable slot 5 is GetTaskType.
int32 g_fakeTaskType = 0;
int32 FakeGetTaskType(const void*) { return g_fakeTaskType; }
void* g_fakeVTable[8] = {};
struct FakeTask {
    void* vptr;
    void* parent;
};
FakeTask g_fakeTask;

int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerLog[4];
void** g_registerRefLog[4];
void* g_cleanupLog[4];
void* g_leader = nullptr;
int g_getLeaderCalls = 0;
void* g_playerPeds[4] = {};
const void* g_meleeWeapons[8] = {};
int g_meleeCalls = 0;
int g_emptyCalls = 0, g_pointEmptyCalls = 0;
CPed* g_buildMembers[8] = {};
int g_buildCount = 0;
int g_removeCalls = 0;
bool g_gunFlag[8] = {}; // indexed by ped slot in g_peds
int g_extractCalls = 0;
int g_findCoverCalls = 0, g_distributeCalls = 0;
float g_coverPos[3] = {}, g_coverRadius = 0;
void* g_distributeList = nullptr;
float g_distributePos[3] = {};
void* g_getTaskResult[8] = {}; // per ped slot, else nullptr
int g_getTaskCalls = 0;
const void* g_getTaskPairs = nullptr;

// Sequence / subtask recording. AddTask appends the subtask
// pointer to the current sequence log (keyed by sequence ptr).
struct SeqLog {
    void* seq;
    void* tasks[4];
    int count;
};
SeqLog g_seqs[16];
int g_seqCount = 0;
int g_seqCtorCalls = 0, g_seqDtorCalls = 0;
struct SubLog {
    const char* kind;
    void* self;
    void* a;   // vehicle / target / currentPed
    int32 i0;  // door / groupID / duration / animID
    int32 i1;  // delay / competence / taskType
    bool b0, b1;
    float f0, f1;
    const char* name;
};
SubLog g_subs[32];
int g_subCount = 0;
std::size_t g_allocSizes[32];
int g_allocCalls = 0;
int g_simpleCtorCalls = 0, g_simpleDtorCalls = 0;

struct SetLog {
    void* ped;
    const void* seq;
    bool b0, b1;
    const void* none;
    const void* pairs;
    int32 slot;
};
SetLog g_eventSets[16];
int g_eventSetCalls = 0;
SetLog g_taskSets[16];
int g_taskSetCalls = 0;

int g_baseDtorCalls = 0, g_processGroupCalls = 0;
int g_isFinishedCalls = 0, g_abortCalls = 0;
int g_operatorDeleteCalls = 0;
void* g_operatorDeletePtr = nullptr;

int PedSlot(const void* ped) {
    for (int i = 0; i < 8; ++i)
        if (g_peds[i].b == ped)
            return i;
    return -1;
}

void Reset() {
    g_registerCalls = g_cleanupCalls = 0;
    g_getLeaderCalls = g_meleeCalls = 0;
    g_emptyCalls = g_pointEmptyCalls = 0;
    g_removeCalls = g_extractCalls = 0;
    g_findCoverCalls = g_distributeCalls = 0;
    g_getTaskCalls = 0;
    g_seqCount = g_seqCtorCalls = g_seqDtorCalls = 0;
    g_subCount = g_allocCalls = 0;
    g_simpleCtorCalls = g_simpleDtorCalls = 0;
    g_eventSetCalls = g_taskSetCalls = 0;
    for (auto& p : g_playerPeds) p = nullptr;
    for (auto& w : g_meleeWeapons) w = nullptr;
    for (auto& m : g_buildMembers) m = nullptr;
    for (auto& f : g_gunFlag) f = false;
    for (auto& r : g_getTaskResult) r = nullptr;
    g_leader = nullptr;
    g_buildCount = 0;
    // intel: group pointer at +0x00
    std::memset(g_intel.b, 0, 0x438);
    Put<void*>(g_intel.b, 0x00, g_group.b);
    for (auto& p : g_peds) std::memset(p.b, 0, sizeof(p.b));
}
using Self = CTaskAllocatorKillOnFoot;
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    g_registerLog[g_registerCalls] = entity;
    g_registerRefLog[g_registerCalls] = ref;
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    (void)ref;
    g_cleanupLog[g_cleanupCalls++] = entity;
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
    for (void* p : g_playerPeds)
        if (p == ped)
            return true;
    return false;
}
__attribute__((weak)) bool StubIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) bool StubIsTypeMelee(const void* weapon) {
    ++g_meleeCalls;
    for (const void* w : g_meleeWeapons)
        if (w == weapon)
            return true;
    return false;
}
__attribute__((weak)) void StubPedListEmpty(void* self)
    asm("_ZN8CPedList5EmptyEv");
__attribute__((weak)) void StubPedListEmpty(void* self) {
    ++g_emptyCalls;
    Put<int32>(self, 0, 0);
    std::memset(static_cast<char*>(self) + 8, 0, 0xF0);
}
__attribute__((weak)) void StubPointListEmpty(void* self)
    asm("_ZN10CPointList5EmptyEv");
__attribute__((weak)) void StubPointListEmpty(void* self) {
    ++g_pointEmptyCalls;
    Put<int32>(self, 0, 0);
}
__attribute__((weak)) void StubBuildList(void* self,
                                         const void* membership)
    asm("_ZN8CPedList27BuildListFromGroup_NoLeaderE"
        "P19CPedGroupMembership");
__attribute__((weak)) void StubBuildList(void* self,
                                         const void* membership) {
    assert(membership == g_group.b + 0x10);
    Put<int32>(self, 0, g_buildCount);
    for (int i = 0; i < g_buildCount; ++i)
        Put<CPed*>(self, 8 + i * 8, g_buildMembers[i]);
}
__attribute__((weak)) void StubRemoveDontListen(void* self)
    asm("_ZN8CPedList32RemovePedsThatDontListenToPlayerEv");
__attribute__((weak)) void StubRemoveDontListen(void*) {
    ++g_removeCalls;
}
__attribute__((weak)) void StubExtract(void* self, void* source)
    asm("_ZN8CPedList19ExtractPedsWithGunsERS_");
__attribute__((weak)) void StubExtract(void* self, void* source) {
    // Mirrors the reversed semantics: gun peds move source->this.
    ++g_extractCalls;
    int32 srcCount, dstCount;
    std::memcpy(&srcCount, source, 4);
    std::memcpy(&dstCount, self, 4);
    int write = 0;
    for (int i = 0; i < srcCount; ++i) {
        CPed* ped;
        std::memcpy(&ped, static_cast<char*>(source) + 8 + i * 8, 8);
        if (g_gunFlag[PedSlot(ped)]) {
            Put<CPed*>(self, 8 + dstCount * 8, ped);
            ++dstCount;
        } else {
            Put<CPed*>(source, 8 + write * 8, ped);
            ++write;
        }
    }
    Put<int32>(self, 0, dstCount);
    Put<int32>(source, 0, write);
}
struct Vec3 { float x, y, z; }; // CVector by value
__attribute__((weak)) void StubFindCover(Vec3 pos, float radius)
    asm("_ZN10CFormation15FindCoverPointsE7CVectorf");
__attribute__((weak)) void StubFindCover(Vec3 pos, float radius) {
    ++g_findCoverCalls;
    g_coverPos[0] = pos.x; g_coverPos[1] = pos.y;
    g_coverPos[2] = pos.z;
    g_coverRadius = radius;
}
__attribute__((weak)) void StubDistribute(void* list, Vec3 pos)
    asm("_ZN10CFormation34DistributeDestinations_CoverPointsE"
        "P8CPedList7CVector");
__attribute__((weak)) void StubDistribute(void* list, Vec3 pos) {
    ++g_distributeCalls;
    g_distributeList = list;
    g_distributePos[0] = pos.x; g_distributePos[1] = pos.y;
    g_distributePos[2] = pos.z;
}
__attribute__((weak)) void* StubGetTask(const void* intel, void* ped,
                                        const void* pairs)
    asm("_ZNK21CPedGroupIntelligence7GetTaskEP4CPed"
        "PK12CPedTaskPair");
__attribute__((weak)) void* StubGetTask(const void* intel, void* ped,
                                        const void* pairs) {
    assert(intel == g_intel.b);
    ++g_getTaskCalls;
    g_getTaskPairs = pairs;
    const int slot = PedSlot(ped);
    return slot >= 0 ? g_getTaskResult[slot] : nullptr;
}
__attribute__((weak)) void StubSetEvent(void* intel, void* ped,
                                        bool b0, const void* seq,
                                        bool b1, const void* none,
                                        int32 slot)
    asm("_ZN21CPedGroupIntelligence20SetEventResponseTaskEP4CPed"
        "bRK5CTaskbS4_i");
__attribute__((weak)) void StubSetEvent(void* intel, void* ped,
                                        bool b0, const void* seq,
                                        bool b1, const void* none,
                                        int32 slot) {
    assert(intel == g_intel.b);
    g_eventSets[g_eventSetCalls++] = {ped, seq, b0, b1, none,
                                      nullptr, slot};
}
__attribute__((weak)) void StubSetTask(void* intel, void* ped,
                                       const void* seq,
                                       const void* pairs, int32 slot,
                                       bool b)
    asm("_ZN21CPedGroupIntelligence7SetTaskEP4CPedRK5CTask"
        "P12CPedTaskPairib");
__attribute__((weak)) void StubSetTask(void* intel, void* ped,
                                       const void* seq,
                                       const void* pairs, int32 slot,
                                       bool b) {
    assert(intel == g_intel.b);
    g_taskSets[g_taskSetCalls++] = {ped, seq, b, false, nullptr,
                                    pairs, slot};
}
__attribute__((weak)) void StubSeqCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSeqCtor(void* self) {
    ++g_seqCtorCalls;
    g_seqs[g_seqCount++] = {self, {}, 0};
}
__attribute__((weak)) void StubSeqDtor(void* self)
    asm("_ZN20CTaskComplexSequenceD1Ev");
__attribute__((weak)) void StubSeqDtor(void*) { ++g_seqDtorCalls; }
__attribute__((weak)) bool StubAddTask(void* seq, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) bool StubAddTask(void* seq, void* task) {
    for (int i = g_seqCount - 1; i >= 0; --i)
        if (g_seqs[i].seq == seq) {
            g_seqs[i].tasks[g_seqs[i].count++] = task;
            return true;
        }
    assert(false);
    return false;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes[g_allocCalls++] = size;
    void* p = std::calloc(1, size);
    assert(p != nullptr);
    return p;
}
// Reversed class-specific pool delete (exception-cleanup path
// of the new expressions; never called in these tests).
__attribute__((weak)) void StubTaskDelete(void* ptr)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* ptr) {
    std::free(ptr);
}
__attribute__((weak)) void StubLeaveCar(void* self, void* vehicle,
                                        int32 door, int32 delay,
                                        bool sensible, bool force)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void* self, void* vehicle,
                                        int32 door, int32 delay,
                                        bool sensible, bool force) {
    g_subs[g_subCount++] = {"leave", self, vehicle, door, delay,
                            sensible, force, 0, 0, nullptr};
}
__attribute__((weak)) void StubKillGroup(void* self, int32 groupID,
                                         void* currentPed)
    asm("_ZN30CTaskComplexKillPedGroupOnFootC1EiP4CPed");
__attribute__((weak)) void StubKillGroup(void* self, int32 groupID,
                                         void* currentPed) {
    g_subs[g_subCount++] = {"killgroup", self, currentPed, groupID,
                            0, false, false, 0, 0, nullptr};
}
__attribute__((weak)) void StubKillPed(void* self, void* target,
                                       int32 duration, uint32 ducking,
                                       uint32 timeToDuck,
                                       uint32 duckChance,
                                       int32 competence)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKillPed(void* self, void* target,
                                       int32 duration, uint32 ducking,
                                       uint32 timeToDuck,
                                       uint32 duckChance,
                                       int32 competence) {
    assert(ducking == 0 && timeToDuck == 0 && duckChance == 0);
    g_subs[g_subCount++] = {"kill", self, target, duration,
                            competence, false, false, 0, 0, nullptr};
}
__attribute__((weak)) void StubRunTimedAnim(
    void* self, int32 group, int32 anim, float blend, float out,
    int32 duration, int32 taskType, const char* name, bool hold)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationId"
        "ffiiPKcb");
__attribute__((weak)) void StubRunTimedAnim(
    void* self, int32 group, int32 anim, float blend, float out,
    int32 duration, int32 taskType, const char* name, bool hold) {
    assert(group == 0);
    // duration is recorded in the pointer slot a.
    g_subs[g_subCount++] = {
        "look", self,
        reinterpret_cast<void*>(static_cast<std::intptr_t>(duration)),
        anim, taskType, hold, false, blend, out, name};
}
__attribute__((weak)) void StubSimpleC2(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubSimpleC2(void*) {
    ++g_simpleCtorCalls;
}
__attribute__((weak)) void StubSimpleD2(void* self)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubSimpleD2(void*) {
    ++g_simpleDtorCalls;
}
} // extern "C"

// --- strong inert fakes (base not yet reversed) -----------------
extern "C" {
void FakeBaseDtor(void* self) asm("_ZN14CTaskAllocatorD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
void* FakeProcessGroup(void* self, void* intel)
    asm("_ZN14CTaskAllocator12ProcessGroupEP21CPedGroupIntelligence");
void* FakeProcessGroup(void*, void*) {
    ++g_processGroupCalls;
    return nullptr;
}
bool FakeIsFinished(void* self, void* intel)
    asm("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence");
bool FakeIsFinished(void*, void*) {
    ++g_isFinishedCalls;
    return false;
}
void FakeAbort(void* self) asm("_ZN14CTaskAllocator5AbortEv");
void FakeAbort(void*) { ++g_abortCalls; }
void FakeOperatorDelete(void* ptr) asm("_ZN14CTaskAllocatordlEPv");
void FakeOperatorDelete(void* ptr) {
    ++g_operatorDeleteCalls;
    g_operatorDeletePtr = ptr;
}
} // extern "C"

int main() {
    g_fakeVTable[5] =
        reinterpret_cast<void*>(&FakeGetTaskType);
    g_fakeTask = {g_fakeVTable, nullptr};

    // ctor: fields, padding untouched, register with member
    // address; GetType 4; dtor cleanup + base dtor.
    Reset();
    alignas(8) unsigned char buf[sizeof(Self)];
    std::memset(buf, 0xAB, sizeof(buf));
    Self* a = new (buf) Self(Target(), -1);
    assert(a->m_pTarget == Target());
    assert(a->m_GroupTargetID == -1);
    assert(buf[0x14] == 0xAB && buf[0x17] == 0xAB); // padding quirk
    assert(g_registerCalls == 1);
    assert(g_registerLog[0] == g_target.b);
    assert(g_registerRefLog[0] ==
           reinterpret_cast<void**>(&a->m_pTarget));
    assert(a->GetType() == 4);
    const int baseBefore = g_baseDtorCalls;
    a->~Self();
    assert(g_cleanupCalls == 1 && g_cleanupLog[0] == g_target.b);
    assert(g_baseDtorCalls == baseBefore + 1);

    // Armed target, single-target: leader is player (Remove
    // called, GetLeader twice), gun ped in vehicle gets
    // leave+kill(competence 2)+look-about via event response,
    // melee ped gets kill(competence 1) via SetTask.
    Reset();
    SetTargetPos(10.0f, 20.0f, 30.0f);
    SetWeaponSlot(g_target, 1); // non-melee (not in melee list)
    g_leader = g_peds[7].b;
    g_playerPeds[0] = g_peds[7].b;
    g_buildMembers[0] = Ped(0); // gun, in vehicle
    g_buildMembers[1] = Ped(1); // melee
    g_buildCount = 2;
    g_gunFlag[0] = true;
    Put<uint8>(g_peds[0].b, 0x585, 1);
    Put<void*>(g_peds[0].b, 0x708, g_vehicle.b);
    a = new (buf) Self(Target(), -1);
    std::srand(123);
    const int32 expectedDuration =
        static_cast<int32>(static_cast<float>(std::rand() & 0xFFFF) *
                           1.52587890625e-05f * 1000.0f) +
        1000;
    std::srand(123);
    a->AllocateTasks(Intel());
    assert(g_emptyCalls == 2 && g_pointEmptyCalls == 1);
    assert(g_getLeaderCalls == 2 && g_removeCalls == 1);
    assert(g_extractCalls == 1);
    assert(g_findCoverCalls == 1 && g_coverRadius == 30.0f);
    assert(g_coverPos[0] == 10.0f && g_coverPos[2] == 30.0f);
    assert(g_distributeCalls == 1 && g_distributePos[1] == 20.0f);
    assert(g_getTaskPairs == g_intel.b + 0x18);
    // gun loop: one event set, sequence leave/kill/look
    assert(g_eventSetCalls == 1);
    assert(g_eventSets[0].ped == g_peds[0].b);
    assert(g_eventSets[0].b0 && !g_eventSets[0].b1);
    assert(g_eventSets[0].slot == -1);
    assert(g_simpleCtorCalls == 1 && g_simpleDtorCalls == 1);
    assert(g_seqs[0].count == 3);
    assert(g_subs[0].kind[0] == 'l' && g_subs[0].a == g_vehicle.b);
    assert(g_subs[0].i0 == 0 && g_subs[0].i1 == 0);
    assert(g_subs[0].b0 && !g_subs[0].b1);
    assert(std::strcmp(g_subs[1].kind, "kill") == 0);
    assert(g_subs[1].a == g_target.b && g_subs[1].i0 == -1);
    assert(g_subs[1].i1 == 2); // competence, gun loop
    assert(std::strcmp(g_subs[2].kind, "look") == 0);
    assert(g_subs[2].i0 == 9 && g_subs[2].i1 == 422);
    assert(g_subs[2].f0 == 4.0f && g_subs[2].f1 == -4.0f);
    assert(!g_subs[2].b0);
    assert(std::strcmp(g_subs[2].name, "LookAbout") == 0);
    assert(reinterpret_cast<std::intptr_t>(g_subs[2].a) ==
           expectedDuration);
    // allocation sizes: leave 0x50, kill 0x50, look 0x40
    assert(g_allocSizes[0] == 0x50 && g_allocSizes[1] == 0x50);
    assert(g_allocSizes[2] == 0x40);
    // second loop: melee ped, kill competence 1, SetTask args
    assert(g_taskSetCalls == 1);
    assert(g_taskSets[0].ped == g_peds[1].b);
    assert(g_taskSets[0].pairs == g_intel.b + 0x18);
    assert(g_taskSets[0].slot == -1 && !g_taskSets[0].b0);
    assert(g_seqs[1].count == 1);
    assert(std::strcmp(g_subs[3].kind, "kill") == 0);
    assert(g_subs[3].i1 == 1); // competence, second loop
    assert(g_seqCtorCalls == 2 && g_seqDtorCalls == 2);
    a->~Self();

    // Group target: kill-group task in both loops, no
    // look-about; leader not player -> no Remove.
    Reset();
    SetTargetPos(1.0f, 2.0f, 3.0f);
    SetWeaponSlot(g_target, 0);
    g_leader = g_peds[7].b; // not in player list
    g_buildMembers[0] = Ped(0);
    g_buildMembers[1] = Ped(1);
    g_buildCount = 2;
    g_gunFlag[0] = true;
    a = new (buf) Self(Target(), 3);
    a->AllocateTasks(Intel());
    assert(g_removeCalls == 0);
    assert(g_eventSetCalls == 1 && g_taskSetCalls == 1);
    assert(g_subCount == 2);
    assert(std::strcmp(g_subs[0].kind, "killgroup") == 0);
    assert(g_subs[0].i0 == 3 && g_subs[0].a == g_target.b);
    assert(std::strcmp(g_subs[1].kind, "killgroup") == 0);
    assert(g_allocSizes[0] == 0x28 && g_allocSizes[1] == 0x28);
    a->~Self();

    // Melee target weapon: no extract/cover, everyone in the
    // second loop. Fighting peds skipped (mask types + 0x44D /
    // 0x5DE); non-fighting task types processed.
    Reset();
    SetWeaponSlot(g_target, 2);
    g_meleeWeapons[0] = WeaponOf(g_target, 2);
    for (int i = 0; i < 5; ++i)
        g_buildMembers[i] = Ped(i);
    g_buildCount = 5;
    const int32 types[5] = {0x3FC, 0x3FD, 0x44D, 0x5DE, 1000};
    // Per-ped type needs distinct fake tasks; reuse one fake
    // and flip the type between peds is impossible in one call,
    // so run one ped at a time.
    a = new (buf) Self(Target(), -1);
    for (int i = 0; i < 5; ++i) {
        const int setsBefore = g_taskSetCalls;
        g_buildCount = 1;
        g_buildMembers[0] = Ped(i);
        g_fakeTaskType = types[i];
        g_getTaskResult[i] = &g_fakeTask;
        a->AllocateTasks(Intel());
        const bool fighting =
            (i == 0 || i == 2 || i == 3); // 0x3FD bit1 clear
        assert(g_taskSetCalls == setsBefore + (fighting ? 0 : 1));
        g_getTaskResult[i] = nullptr;
    }
    assert(g_extractCalls == 0 && g_findCoverCalls == 0);
    assert(g_eventSetCalls == 0);
    a->~Self();

    // Null target: no register, second loop still builds kill
    // tasks against the null target (quirk); no leader -> the
    // second GetLeader/IsPlayer are not reached.
    Reset();
    g_buildMembers[0] = Ped(0);
    g_buildCount = 1;
    a = new (buf) Self(nullptr, -1);
    assert(g_registerCalls == 0);
    a->AllocateTasks(Intel());
    assert(g_getLeaderCalls == 1 && g_removeCalls == 0);
    assert(g_extractCalls == 0 && g_eventSetCalls == 0);
    assert(g_taskSetCalls == 1);
    assert(std::strcmp(g_subs[0].kind, "kill") == 0);
    assert(g_subs[0].a == nullptr);
    const int cleanupBefore = g_cleanupCalls;
    a->~Self();
    assert(g_cleanupCalls == cleanupBefore);

    // delete: D0 = dtor + CTaskAllocator::operator delete.
    Reset();
    a = new (buf) Self(Target(), 0);
    const int delBefore = g_operatorDeleteCalls;
    delete a;
    assert(g_cleanupCalls == 1);
    assert(g_operatorDeleteCalls == delBefore + 1);
    assert(g_operatorDeletePtr == buf);

    std::printf("test_task_allocator_kill_on_foot OK\n");
    return 0;
}
