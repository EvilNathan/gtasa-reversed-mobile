// Host tests for CTaskComplexFleePoint
// (source/game/Task/TaskComplexFleePoint.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition), the
// rest are strong and live only here (CTaskSimpleGoToPoint and
// CTaskSimpleGoTo::ms_fTargetRadius have weak inert stubs in
// collision_stubs.cpp, so they must be strong here). No
// libc/libm/std:: stubs (rand is driven via srand); the
// leave-any-car vtable is a weak extern in the .cpp and stays
// null here, so that vtable pointer reads as 0x10. The
// base-class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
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

#include "game/Task/TaskComplexFleePoint.h"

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

Raw g_ped, g_matrix, g_sub;
void* g_subVtable[16];
int g_subType = 900;
int g_subTypeCalls = 0;
bool g_abortResult = true;
int g_abortCalls = 0;
int32 g_abortPriority = -99;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(void*, void*, int32 priority, const void*) {
    ++g_abortCalls;
    g_abortPriority = priority;
    return g_abortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0;
int g_normaliseCalls = 0;
CVector g_normaliseArg;
int g_sequenceCtorCalls = 0;
std::vector<std::pair<void*, void*>> g_added;
int g_runAnimCalls = 0;
int32 g_runAnimArgs[2] = {};
float g_runAnimBlend = 0;
int g_tiredCalls = 0;
int32 g_tiredTime = -1;
int g_goToCalls = 0;
int32 g_goToMoveState = -1;
CVector g_goToTarget;
float g_goToRadius = 0;
int g_goToStandStillCalls = 0;
CVector g_goToStandStillTarget;
float g_goToStandStillRadius = 0;
float g_goToStandStillSlowDown = 0;
int g_sayCalls = 0;
int g_sayPhrase = -1;
float g_sayVolume = 0;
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
    g_subType = 900;
    g_subTypeCalls = 0;
    g_abortResult = true;
    g_abortCalls = 0;
    g_allocSizes.clear();
    g_complexCtorCalls = 0;
    g_normaliseCalls = 0;
    g_sequenceCtorCalls = 0;
    g_added.clear();
    g_runAnimCalls = g_tiredCalls = 0;
    g_goToCalls = g_goToStandStillCalls = 0;
    g_sayCalls = 0;
    g_isLooking = false;
    g_isLookingCalls = 0;
    g_abortLookCalls = 0;
    g_lookAtCalls = 0;
    for (Raw* r : {&g_ped, &g_matrix, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(10, 0, 5));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexFleePoint;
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
__attribute__((weak)) extern const float goToStandStillRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE") =
        0.5f;
__attribute__((weak)) extern const float goToStandStillSlowDown
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE") =
        2.0f;
__attribute__((weak)) void StubNormalise(CVector* vec)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* vec) {
    ++g_normaliseCalls;
    g_normaliseArg = *vec;
    const float mag = std::sqrt(vec->x * vec->x + vec->y * vec->y +
                                vec->z * vec->z);
    if (mag > 0) {
        vec->x /= mag;
        vec->y /= mag;
        vec->z /= mag;
    }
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
__attribute__((weak)) void StubGoToStandStillCtor(
    void*, int32, const CVector& target, float radius,
    float slowDown, bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
__attribute__((weak)) void StubGoToStandStillCtor(
    void*, int32, const CVector& target, float radius,
    float slowDown, bool, bool) {
    ++g_goToStandStillCalls;
    g_goToStandStillTarget = target;
    g_goToStandStillRadius = radius;
    g_goToStandStillSlowDown = slowDown;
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

// --- strong stubs (not yet reversed / weak inert elsewhere) -----
extern "C" {
extern const float goToRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") = 0.5f;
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
void StubGoToCtor(void*, int32 moveState, const CVector& target,
                  float radius, bool, bool)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoToCtor(void*, int32 moveState, const CVector& target,
                  float radius, bool, bool) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
}
} // extern "C"

int main() {
    ResetFakes();
    assert(Task::ms_fSafeDistance == 60.0f);
    assert(Task::ms_iFleeTime == 1000000);
    assert(Near(Task::ms_fThetaRange, 0.33f));
    assert(Task::ms_fMinDist == 3.0f && Task::ms_fMaxDist == 6.0f);
    assert(Task::ms_iRecoveryTime == 2000);

    // Ctor: fields, timer started, target pos and padding left
    // poisoned (quirk).
    Task* task = MakeTask();
    assert(task->GetTaskType() == 908);
    assert(task->m_vFleePos.x == 0 && task->m_bScream);
    assert(task->m_iFleeTime == 5000);
    assert(task->m_fSafeDistance == 60.0f);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_iStartTime == 1000);
    assert(task->m_timer.m_iDuration == 5000);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(!task->m_bNewFleePoint);
    assert(Get<uint8>(task, 0x24) == 0xAB); // m_vTargetPos untouched
    assert(Get<uint8>(task, 0x46) == 0xAB); // padding untouched
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x48);

    // Clone: same flee fields, fresh timer, target untouched.
    task->m_bNewFleePoint = true;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_iFleeTime == 5000 && clone->m_bScream);
    assert(!clone->m_bNewFleePoint);
    assert(clone->m_timer.m_iStartTime == 1000);
    assert(Get<uint8>(clone, 0x24) == 0xAB);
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
    task->m_bNewFleePoint = false;

    // ComputeTargetPoint: dir = ped - flee (z forced 0),
    // normalised; target 3..6 from the ped, z = ped z. With
    // dir (1,0) the quirk y equals the x offset.
    std::srand(42);
    task->ComputeTargetPoint(Ped());
    assert(g_normaliseCalls == 1);
    assert(g_normaliseArg.x == 10 && g_normaliseArg.y == 0 &&
           g_normaliseArg.z == 0);
    assert(task->m_vTargetPos.z == 5.0f);
    const float offX = task->m_vTargetPos.x - 10.0f;
    const float offY = task->m_vTargetPos.y - 0.0f;
    assert(Near(offX, offY)); // cos*dx - sin*dy with dy = 0
    assert(offX > 2.8f && offX < 6.0f);
    // No matrix: position read from ped+0x8.
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<CVector>(g_ped.b, 0x8, CVector(0, 10, 1));
    std::srand(42);
    task->ComputeTargetPoint(Ped());
    assert(g_normaliseArg.x == 0 && g_normaliseArg.y == 10);
    assert(task->m_vTargetPos.z == 1.0f);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    SetPedPos(CVector(10, 0, 5));

    // MakeAbortable: priority 0 poisons flee time + timer.
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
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

    // CreateSubTask 244: unconditional tired sequence.
    ResetFakes();
    CTask* sub = task->CreateSubTask(244);
    assert(sub != nullptr && g_sequenceCtorCalls == 1);
    assert(g_runAnimCalls == 1 && g_runAnimArgs[0] == 0 &&
           g_runAnimArgs[1] == 165 && Near(g_runAnimBlend, 4.0f));
    assert(g_tiredCalls == 1 && g_tiredTime == 2000);
    assert(g_added.size() == 2 && g_added[0].first == sub &&
           g_added[1].first == sub);
    std::free(g_added[0].second);
    std::free(g_added[1].second);
    std::free(sub);

    // 714: inline leave-any-car, int16 field 1 (not 0x100).
    sub = task->CreateSubTask(714);
    assert(g_allocSizes.back() == 0x20);
    assert(Get<int32>(sub, 0x18) == 0);
    assert(Get<int16>(sub, 0x1C) == 1);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
    std::free(sub);

    // 900 / 903: go-to ctors with move state 7 and the target.
    task->m_vTargetPos = CVector(7, 8, 9);
    sub = task->CreateSubTask(900);
    assert(g_allocSizes.back() == 0x38 && g_goToCalls == 1);
    assert(g_goToMoveState == 7 && g_goToTarget.x == 7 &&
           Near(g_goToRadius, 0.5f));
    std::free(sub);
    sub = task->CreateSubTask(903);
    assert(g_allocSizes.back() == 0x38 &&
           g_goToStandStillCalls == 1);
    assert(g_goToStandStillTarget.y == 8 &&
           Near(g_goToStandStillRadius, 0.5f) &&
           Near(g_goToStandStillSlowDown, 2.0f));
    std::free(sub);
    assert(task->CreateSubTask(999) == nullptr);

    // CreateFirstSubTask: on foot -> fresh target + 900; in
    // vehicle with a vehicle ptr -> 714 without a target.
    std::srand(7);
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_goToCalls == 2);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x585, 1);
    sub = task->CreateFirstSubTask(Ped()); // no vehicle: still 900
    assert(g_goToCalls == 3);
    std::free(sub);
    Put<void*>(g_ped.b, 0x708, g_sub.b);
    const int normaliseBefore = g_normaliseCalls;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(g_normaliseCalls == normaliseBefore);
    std::free(sub);
    Put<uint8>(g_ped.b, 0x585, 0);
    Put<void*>(g_ped.b, 0x708, nullptr);

    // CreateNextSubTask mappings; GetTaskType called twice.
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 903;
    g_subTypeCalls = 0;
    sub = task->CreateNextSubTask(Ped());
    assert(g_subTypeCalls == 2);
    assert(sub != nullptr && g_sequenceCtorCalls == 2);
    std::free(g_added[2].second);
    std::free(g_added[3].second);
    std::free(sub);
    // 900 near the flee point -> 900 again; far -> 903.
    g_subType = 900;
    task->m_fSafeDistance = 60.0f;
    std::srand(7);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_goToCalls == 4);
    std::free(sub);
    task->m_fSafeDistance = 1.0f;
    std::srand(7);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_goToStandStillCalls == 2);
    std::free(sub);
    task->m_fSafeDistance = 60.0f;
    // 714 -> fresh target + 900; anything else -> nullptr.
    g_subType = 714;
    std::srand(7);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_goToCalls == 5);
    std::free(sub);
    g_subType = 244;
    assert(task->CreateNextSubTask(Ped()) == nullptr);

    // ControlSubTask, subtask neither 900 nor 903: abort look,
    // keep subtask, no look-at roll.
    ResetFakes();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 244;
    g_isLooking = true;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_abortLookCalls == 1 && g_abortLookTime == 250);
    assert(g_subTypeCalls == 2); // 900 check, then 903 check
    g_isLooking = false;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_abortLookCalls == 1 && g_lookAtCalls == 0);

    // 903 + new flee point: scream, timer restarted even when
    // inactive, result is CreateFirstSubTask's 900.
    g_subType = 903;
    task->m_bScream = true;
    task->m_bNewFleePoint = true;
    task->m_timer.m_bIsActive = 0;
    timeInMilliseconds = 2000;
    std::srand(7);
    sub = task->ControlSubTask(Ped());
    assert(sub != task->m_pSubTask && g_goToCalls == 1);
    assert(g_sayCalls == 1 && g_sayPhrase == 347 &&
           Near(g_sayVolume, 0.1f));
    assert(!task->m_bNewFleePoint);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_iStartTime == 2000);
    assert(task->m_timer.m_iDuration == 5000);
    std::free(sub);

    // 900, timer running: keep subtask. Timer out of time ->
    // tired sequence.
    g_subType = 900;
    g_subTypeCalls = 0;
    task->m_bScream = false;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(g_subTypeCalls == 1); // short-circuits the 903 check
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 1000;
    timeInMilliseconds = 1000; // start+duration <= now
    sub = task->ControlSubTask(Ped());
    assert(sub != task->m_pSubTask && g_sequenceCtorCalls == 1);
    std::free(g_added[0].second);
    std::free(g_added[1].second);
    std::free(sub);

    // Stopped timer restarts from now instead of expiring;
    // inactive timer keeps the subtask.
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 1000);
    task->m_timer.m_bIsActive = 0;
    task->m_timer.m_iStartTime = 0;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);

    // Look-at roll on the 900/903 path: low roll looks at the
    // flee point, high roll and already-looking do not.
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
    g_lookAtCalls = 0;
    g_isLooking = false;
    std::srand(lowSeed);
    task->ControlSubTask(Ped());
    assert(g_lookAtCalls == 1);
    assert(std::strcmp(g_lookAtName, "TaskFleePoint") == 0);
    assert(g_lookAtArgs[0] == 2000 && g_lookAtArgs[1] == -1 &&
           g_lookAtArgs[2] == 500 && g_lookAtArgs[3] == 3);
    assert(Near(g_lookAtBlend, 0.25f));
    assert(g_lookAtVec.x == task->m_vFleePos.x);
    std::srand(highSeed);
    task->ControlSubTask(Ped());
    assert(g_lookAtCalls == 1);
    g_isLooking = true;
    std::srand(lowSeed);
    task->ControlSubTask(Ped());
    assert(g_lookAtCalls == 1);

    delete task;
    std::printf("test_task_complex_flee_point: OK\n");
    return 0;
}
