// Host tests for CTaskComplexSmartFleePoint
// (source/game/Task/TaskComplexSmartFleePoint.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here. No libc/libm/std::
// stubs (rand is driven via srand); subtask vtables are weak
// externs in the .cpp and stay null here, so those vtable
// pointers read as 0x10. The base-class typeinfo is provided
// like the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>
#include <vector>

#include "game/Task/TaskComplexSmartFleePoint.h"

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
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_matrix, g_intel, g_sub, g_primary;
void* g_subVtable[16];
void* g_primaryVtable[16];
int g_subType = 912;
int g_primaryType = 912;
bool g_abortResult = true;
int g_abortCalls = 0;
int32 g_abortPriority = -99;
int32 FakeSubType(const void*) { return g_subType; }
int32 FakePrimaryType(const void*) { return g_primaryType; }
bool FakeSubAbort(void*, void*, int32 priority, const void*) {
    ++g_abortCalls;
    g_abortPriority = priority;
    return g_abortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0;
int g_sequenceCtorCalls = 0;
std::vector<std::pair<void*, void*>> g_added;
int g_runAnimCalls = 0;
int32 g_runAnimArgs[2] = {};
float g_runAnimBlend = 0;
int g_tiredCalls = 0;
int32 g_tiredTime = -1;
int g_standStillCalls = 0;
float g_standStillBlend = 0;
int g_wanderCtorCalls = 0;
int32 g_wanderMoveState = -1;
int g_wanderDir = -1;
bool g_wanderSensibly = true;
float g_wanderRadius = 0;
int g_continueCalls = 0;
void* g_continueOther = nullptr;
uint16 g_heading = 0x123;
float g_headingArgs[2] = {};
int g_sayCalls = 0;
int g_sayPhrase = -1;
float g_sayVolume = 0;
int g_setDirCalls = 0;
int32 g_setDirValue = -1;
bool g_isLooking = false;
int g_isLookingCalls = 0;
int g_abortLookCalls = 0;
int32 g_abortLookTime = -1;
int g_lookAtCalls = 0;
const char* g_lookAtName = nullptr;
CVector g_lookAtVec;
int32 g_lookAtArgs[4] = {};
float g_lookAtBlend = 0;

void ResetFakes() {
    g_subType = 912;
    g_primaryType = 912;
    g_abortResult = true;
    g_abortCalls = 0;
    g_allocSizes.clear();
    g_complexCtorCalls = 0;
    g_sequenceCtorCalls = 0;
    g_added.clear();
    g_runAnimCalls = g_tiredCalls = g_standStillCalls = 0;
    g_wanderCtorCalls = 0;
    g_continueCalls = 0;
    g_heading = 0x123;
    g_sayCalls = 0;
    g_setDirCalls = 0;
    g_isLooking = false;
    g_isLookingCalls = 0;
    g_abortLookCalls = 0;
    g_lookAtCalls = 0;
    for (Raw* r : {&g_ped, &g_matrix, &g_intel, &g_sub, &g_primary})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    for (void*& slot : g_primaryVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_primaryVtable[5] =
        reinterpret_cast<void*>(&FakePrimaryType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_primary.b, 0, g_primaryVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_intel.b, 0x28, g_primary.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(10, 20, 0));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexSmartFleePoint;
Task* MakeTask(int32 fleeTime = 5000) {
    return new Task(CVector(0, 0, 0), true, 60.0f, fleeTime);
}
void SetPedPos(CVector pos) { Put<CVector>(g_matrix.b, 0x30, pos); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char ikChainMan[64] asm("g_ikChainMan");
int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1000;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
__attribute__((weak)) void StubContinue(void*, const void* other)
    asm("_ZN18CTaskComplexWander12ContinueFromERKS_");
__attribute__((weak)) void StubContinue(void*, const void* other) {
    ++g_continueCalls;
    g_continueOther = const_cast<void*>(other);
}
__attribute__((weak)) uint16 StubHeading(float x, float y)
    asm("_ZN8CGeneral24GetNodeHeadingFromVectorEff");
__attribute__((weak)) uint16 StubHeading(float x, float y) {
    g_headingArgs[0] = x;
    g_headingArgs[1] = y;
    return g_heading;
}
__attribute__((weak)) void StubSequenceCtor(void*)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void*) {
    ++g_sequenceCtorCalls;
}
__attribute__((weak)) void StubAddTask(void* seq, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) void StubAddTask(void* seq, void* task) {
    g_added.emplace_back(seq, task);
}
__attribute__((weak)) void StubWanderCtor(void*, int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void*, int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius) {
    ++g_wanderCtorCalls;
    g_wanderMoveState = moveState;
    g_wanderDir = dir;
    g_wanderSensibly = sensibly;
    g_wanderRadius = radius;
}
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                   float volume, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                   float volume, uint8, uint8,
                                   uint8) {
    ++g_sayCalls;
    g_sayPhrase = phrase;
    g_sayVolume = volume;
}
__attribute__((weak)) void StubSetDir(void*, int32 dir)
    asm("_ZN18CTaskComplexWander6SetDirEi");
__attribute__((weak)) void StubSetDir(void*, int32 dir) {
    ++g_setDirCalls;
    g_setDirValue = dir;
}
__attribute__((weak)) bool StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) bool StubIsLooking(void*, void*) {
    ++g_isLookingCalls;
    return g_isLooking;
}
__attribute__((weak)) void StubAbortLookAt(void*, void*, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubAbortLookAt(void*, void*,
                                           int32 time) {
    ++g_abortLookCalls;
    g_abortLookTime = time;
}
__attribute__((weak)) void StubLookAt(void*, const char* name, void*,
                                      void*, int32 a, int32 b,
                                      CVector* vec, uint8,
                                      float blend, int32 e, int32 f,
                                      uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, const char* name, void*,
                                      void*, int32 a, int32 b,
                                      CVector* vec, uint8,
                                      float blend, int32 e, int32 f,
                                      uint8) {
    ++g_lookAtCalls;
    g_lookAtName = name;
    g_lookAtVec = *vec;
    g_lookAtArgs[0] = a;
    g_lookAtArgs[1] = b;
    g_lookAtArgs[2] = e;
    g_lookAtArgs[3] = f;
    g_lookAtBlend = blend;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
// Inherited vtable slots (CTask/CTaskComplex not yet reversed).
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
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
void StubRunAnimCtor(void*, int32 group, int32 anim, float blend,
                     bool)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void*, int32 group, int32 anim, float blend,
                     bool) {
    ++g_runAnimCalls;
    g_runAnimArgs[0] = group;
    g_runAnimArgs[1] = anim;
    g_runAnimBlend = blend;
}
void StubTiredCtor(void*, int32 time) asm("_ZN16CTaskSimpleTiredC1Ei");
void StubTiredCtor(void*, int32 time) {
    ++g_tiredCalls;
    g_tiredTime = time;
}
void StubStandStillCtor(void*, int32, bool, bool, float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32, bool, bool, float blend) {
    ++g_standStillCalls;
    g_standStillBlend = blend;
}
} // extern "C"

int main() {
    ResetFakes();
    assert(Task::ms_fSafeDistance == 60.0f);
    assert(Task::ms_iFleeTime == 1000000);
    assert(Task::ms_iRecoveryTime == 2000);

    // Ctor: fields, move state 7, timer started, start pos and
    // padding left poisoned (quirk).
    Task* task = MakeTask();
    assert(task->GetTaskType() == 910);
    assert(task->m_vFleePos.x == 0 && task->m_bScream);
    assert(task->m_iFleeTime == 5000);
    assert(task->m_fSafeDistance == 60.0f);
    assert(task->m_iMoveState == 7);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_iStartTime == 1000);
    assert(task->m_timer.m_iDuration == 5000);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_iFleeDir == 0 && !task->m_bNewFleePoint);
    assert(Get<uint8>(task, 0x18) == 0xAB); // m_vStartPos untouched
    assert(Get<uint8>(task, 0x31) == 0xAB); // padding untouched
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x50);

    // Clone: same flee fields, fresh timer/dir, start untouched.
    task->m_iFleeDir = 9;
    task->m_bNewFleePoint = true;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_iFleeTime == 5000 && clone->m_bScream);
    assert(clone->m_iFleeDir == 0 && !clone->m_bNewFleePoint);
    assert(clone->m_timer.m_iStartTime == 1000);
    assert(Get<uint8>(clone, 0x18) == 0xAB);
    delete clone;

    // fleeTime -1: timer stays inactive.
    Task* noTimer = MakeTask(-1);
    assert(noTimer->m_timer.m_bIsActive == 0);
    assert(noTimer->m_timer.m_iDuration == 0);
    delete noTimer;

    // SetFleePosition: unchanged only flips scream.
    task->m_bNewFleePoint = false;
    task->SetFleePosition(CVector(0, 0, 0), 60.0f, false);
    assert(!task->m_bNewFleePoint && !task->m_bScream);
    task->SetFleePosition(CVector(1, 2, 3), 60.0f, true);
    assert(task->m_bNewFleePoint && task->m_bScream);
    assert(task->m_vFleePos.y == 2);
    task->SetFleePosition(CVector(1, 2, 3), 30.0f, true);
    assert(task->m_fSafeDistance == 30.0f);
    task->m_vFleePos = CVector(0, 0, 0);
    task->m_fSafeDistance = 60.0f;

    // ComputeFleeDir: ped - flee, truncated to a byte.
    assert(task->ComputeFleeDir(Ped()) == 0x23);
    assert(g_headingArgs[0] == 10 && g_headingArgs[1] == 20);

    // SetDefaultTaskWanderDir: only for a 912 primary task.
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->SetDefaultTaskWanderDir(Ped());
    assert(g_continueCalls == 1 && g_continueOther == g_sub.b);
    g_primaryType = 100;
    task->SetDefaultTaskWanderDir(Ped());
    assert(g_continueCalls == 1);
    Put<void*>(g_intel.b, 0x28, nullptr);
    task->SetDefaultTaskWanderDir(Ped());
    assert(g_continueCalls == 1);
    Put<void*>(g_intel.b, 0x28, g_primary.b);
    g_primaryType = 912;

    // MakeAbortable: priority 0 poisons flee time + timer.
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    assert(g_abortCalls == 1 && g_abortPriority == 1);
    assert(task->m_iFleeTime == 5000);
    task->m_timer.m_bIsStopped = 1;
    assert(task->MakeAbortable(Ped(), 0, nullptr));
    assert(task->m_iFleeTime == -1);
    assert(task->m_timer.m_iDuration == -1);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 1); // not cleared (quirk)
    task->m_iFleeTime = 5000;
    task->m_timer.m_bIsStopped = 0;

    // CreateSubTask 203: continue-from + stand still.
    ResetFakes();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    CTask* sub = task->CreateSubTask(203, Ped());
    assert(g_continueCalls == 1 && g_standStillCalls == 1);
    assert(Near(g_standStillBlend, 8.0f));
    assert(g_allocSizes.back() == 0x28);
    std::free(sub);

    // 244: only at move state 6; sequence of run-anim + tired.
    assert(task->CreateSubTask(244, Ped()) == nullptr);
    task->m_iMoveState = 6;
    sub = task->CreateSubTask(244, Ped());
    assert(sub != nullptr && g_sequenceCtorCalls == 1);
    assert(g_runAnimCalls == 1 && g_runAnimArgs[0] == 0 &&
           g_runAnimArgs[1] == 165 && Near(g_runAnimBlend, 4.0f));
    assert(g_tiredCalls == 1 && g_tiredTime == 2000);
    assert(g_added.size() == 2 && g_added[0].first == sub &&
           g_added[1].first == sub);
    std::free(g_added[0].second);
    std::free(g_added[1].second);
    std::free(sub);
    task->m_iMoveState = 7;

    // 714: inline leave-any-car.
    sub = task->CreateSubTask(714, Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(Get<int32>(sub, 0x18) == 0);
    assert(Get<int16>(sub, 0x1C) == 0x100);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
    std::free(sub);

    // 912: wander ctor + flee vtable; unknown type -> nullptr.
    task->m_iFleeDir = 4;
    sub = task->CreateSubTask(912, Ped());
    assert(g_allocSizes.back() == 0x38 && g_wanderCtorCalls == 1);
    assert(g_wanderMoveState == 7 && g_wanderDir == 4);
    assert(!g_wanderSensibly && Near(g_wanderRadius, 0.5f));
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
    std::free(sub);
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(task->CreateSubTask(999, Ped()) == nullptr);

    // CreateNextSubTask mappings.
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 203;
    task->m_iMoveState = 6;
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_sequenceCtorCalls == 2);
    std::free(g_added[2].second);
    std::free(g_added[3].second);
    std::free(sub);
    task->m_iMoveState = 7;
    g_subType = 244;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 714;
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && task->m_iFleeDir == 0x23);
    assert(g_wanderDir == 0x23);
    std::free(sub);
    g_subType = 100;
    assert(task->CreateNextSubTask(Ped()) == nullptr);

    // CreateFirstSubTask: on foot -> 912 + start pos recorded;
    // in vehicle with a vehicle ptr -> 714.
    SetPedPos(CVector(3, 4, 5));
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && task->m_vStartPos.x == 3 &&
           task->m_vStartPos.z == 5);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x585, 1);
    sub = task->CreateFirstSubTask(Ped()); // no vehicle: still 912
    assert(g_wanderCtorCalls == 4);
    std::free(sub);
    Put<void*>(g_ped.b, 0x708, g_primary.b);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x585, 0);
    Put<void*>(g_ped.b, 0x708, nullptr);

    // ControlSubTask, subtask not 912: abort look, keep subtask.
    ResetFakes();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 203;
    g_isLooking = true;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_abortLookCalls == 1 && g_abortLookTime == 250);
    g_isLooking = false;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_abortLookCalls == 1);

    // 912 + new flee point: scream, move state copied, timer
    // restarted, dir updated via SetDir only on change.
    g_subType = 912;
    task->m_bScream = true;
    task->m_bNewFleePoint = true;
    task->m_iFleeDir = 1;
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 0;
    timeInMilliseconds = 2000;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_sayCalls == 1 && g_sayPhrase == 347 &&
           Near(g_sayVolume, 0.1f));
    assert(Get<int32>(g_sub.b, 0x18) == 7);
    assert(!task->m_bNewFleePoint);
    assert(task->m_timer.m_iStartTime == 2000);
    assert(task->m_timer.m_iDuration == 5000);
    assert(task->m_iFleeDir == 0x23 && g_setDirCalls == 1 &&
           g_setDirValue == 0x23);
    task->m_bNewFleePoint = true;
    task->ControlSubTask(Ped());
    assert(g_setDirCalls == 1); // same dir: no SetDir

    // Timer out of time -> stand still (203 path).
    task->m_bScream = false;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 1000;
    timeInMilliseconds = 1000; // start+duration <= now
    sub = task->ControlSubTask(Ped());
    assert(sub != task->m_pSubTask && g_standStillCalls == 1);
    std::free(sub);

    // Stopped timer restarts from now instead of expiring.
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    SetPedPos(CVector(0, 0, 0)); // at flee pos: within safe dist
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 1000);

    // Inactive timer: distance decides. Far from both flee and
    // start -> stand still; far from flee but near start -> keep.
    task->m_timer.m_bIsActive = 0;
    task->m_vStartPos = CVector(0, 0, 0);
    SetPedPos(CVector(100, 0, 0));
    sub = task->ControlSubTask(Ped());
    assert(sub != task->m_pSubTask && g_standStillCalls == 2);
    std::free(sub);
    task->m_vStartPos = CVector(100, 0, 0);
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    SetPedPos(CVector(10, 20, 0));

    // Move state 6: occasional look at the flee point. Find
    // seeds for a low and a high roll using libc rand itself.
    task->m_iMoveState = 6;
    task->m_timer.m_bIsActive = 0;
    task->m_vStartPos = CVector(10, 20, 0);
    unsigned lowSeed = 0, highSeed = 0;
    for (unsigned seed = 1; seed < 100000 && (!lowSeed || !highSeed);
         ++seed) {
        std::srand(seed);
        const int32 roll = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 100.0f);
        if (roll <= 5 && !lowSeed)
            lowSeed = seed;
        if (roll > 5 && !highSeed)
            highSeed = seed;
    }
    assert(lowSeed && highSeed);
    std::srand(lowSeed);
    task->ControlSubTask(Ped());
    assert(g_lookAtCalls == 1);
    assert(std::strcmp(g_lookAtName, "TaskSmartFleePoint") == 0);
    assert(g_lookAtArgs[0] == 2000 && g_lookAtArgs[1] == -1 &&
           g_lookAtArgs[2] == 500 && g_lookAtArgs[3] == 3);
    assert(Near(g_lookAtBlend, 0.25f));
    std::srand(highSeed);
    task->ControlSubTask(Ped());
    assert(g_lookAtCalls == 1);
    g_isLooking = true;
    std::srand(lowSeed);
    task->ControlSubTask(Ped());
    assert(g_lookAtCalls == 1); // already looking: no roll/look
    task->m_iMoveState = 7;

    delete task;
    std::printf("test_task_complex_smart_flee_point: OK\n");
    return 0;
}
