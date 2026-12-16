// Host tests for CTaskSimpleRunTimedAnim
// (source/game/Task/TaskSimpleRunTimedAnim.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), base/not-yet-
// reversed ones are strong and live only here (several have weak
// inert stubs in tests/collision_stubs.cpp, so the strong
// definitions here win). No libc/libm/std:: stubs and no stub
// for this class's own vtable/typeinfo; the base class
// CTaskSimpleAnim vtable/typeinfo storage is provided like the
// other task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleRunTimedAnim.h"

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

using Task = CTaskSimpleRunTimedAnim;

Raw g_ped, g_anim, g_found;
void* g_blendResult = nullptr;
void* g_foundResult = nullptr;
bool g_abortClearsAnim = false;
bool g_abortSetsFinished = false;

std::vector<std::size_t> g_taskAllocSizes;
struct BlendCall {
    void* clump;
    int32 group;
    int32 anim;
    float blend;
};
std::vector<BlendCall> g_blends;
struct AssocQuery {
    void* clump;
    uint32 anim;
};
std::vector<AssocQuery> g_assocQueries;
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<CallbackCall> g_finishCalls, g_deleteCalls;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save;
void* g_abortArgs[3] = {};
int32 g_abortPriority = -1;
int g_abortCalls = 0;

extern "C" {
extern uint8 useDataFence asm("UseDataFence");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"

void ResetFakes() {
    g_taskAllocSizes.clear();
    g_blends.clear();
    g_assocQueries.clear();
    g_finishCalls.clear();
    g_deleteCalls.clear();
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_abortCalls = 0;
    g_abortPriority = -1;
    g_abortClearsAnim = false;
    g_abortSetsFinished = false;
    for (Raw* raw : {&g_ped, &g_anim, &g_found})
        std::memset(raw->b, 0, sizeof(raw->b));
    Put<void*>(g_ped.b, 0x20, g_ped.b + 0x800); // clump
    g_blendResult = g_anim.b;
    g_foundResult = nullptr;
    useDataFence = 0;
    timerMs = 100000;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
Task* MakeTask(bool hold = false) {
    return new Task(static_cast<AssocGroupId>(47),
                    static_cast<AnimationId>(239), 4.0f, -4.0f, 5000,
                    hold);
}
uint8 Flags(Task* task) { return Get<uint8>(task, 0x18); }
void SetFlags(Task* task, uint8 flags) {
    Put<uint8>(task, 0x18, flags);
}
void* AnimOf(Task* task) { return Get<void*>(task, 0x10); }
void SetAnim(Task* task, void* anim) { Put<void*>(task, 0x10, anim); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleAnimTypeInfo[32] asm("_ZTI15CTaskSimpleAnim");
char taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
uint8 useDataFenceStorage asm("UseDataFence");
uint32 timerMsStorage asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend) {
    g_blends.push_back({clump, group, anim, blend});
    return g_blendResult;
}
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 anim) {
    g_assocQueries.push_back({clump, anim});
    return g_foundResult;
}
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void StubSetDeleteCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_deleteCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_taskAllocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
bool StubAnimMakeAbortable(void* self, void* ped, int32 priority,
                           const void* event)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void* self, void* ped, int32 priority,
                           const void* event) {
    ++g_abortCalls;
    g_abortArgs[0] = self;
    g_abortArgs[1] = ped;
    g_abortArgs[2] = const_cast<void*>(event);
    g_abortPriority = priority;
    if (g_abortClearsAnim)
        Put<void*>(self, 0x10, nullptr);
    if (g_abortSetsFinished)
        Put<uint8>(self, 0x18,
                   static_cast<uint8>(Get<uint8>(self, 0x18) | 1));
    return true;
}
void StubFinishRunAnimCB(void*, void*)
    asm("_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv");
void StubFinishRunAnimCB(void*, void*) {}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

namespace {
struct BadTask : Task {
    BadTask()
        : Task(static_cast<AssocGroupId>(0),
               static_cast<AnimationId>(1), 1.0f, -1.0f, 100,
               false) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Short ctor: poisoned allocation, flag bits 3..7 survive
    // (0xAB & 0xF8 = 0xA8), bit2 = hold, bits 0/1 cleared; type
    // 402; timer zeroed; pad bytes untouched.
    ResetFakes();
    Task* task = MakeTask(true);
    assert(g_taskAllocSizes.size() == 1 &&
           g_taskAllocSizes[0] == 0x40);
    assert(Flags(task) == 0xAC); // 1010 1100
    assert(task->m_animGroup == 47 && task->m_animID == 239);
    assert(task->m_fBlendDelta == 4.0f);
    assert(task->m_fBlendOutDelta == -4.0f);
    assert(task->m_iDuration == 5000);
    assert(task->m_timer.m_iStartTime == 0 &&
           task->m_timer.m_iDuration == 0 &&
           task->m_timer.m_bIsActive == 0 &&
           task->m_timer.m_bIsStopped == 0);
    assert(task->m_iTaskType == 402);
    assert(task->GetTaskType() == 402);
    assert(AnimOf(task) == nullptr);
    assert(Get<uint16>(task, 0x3A) == 0xABAB); // timer pad
    assert(Get<uint16>(task, 0x3E) == 0xABAB); // tail pad
    delete task;

    // Long ctor: custom type truncated to uint16, name never
    // read (nullptr is fine), hold=false clears bit2.
    ResetFakes();
    task = new Task(static_cast<AssocGroupId>(0),
                    static_cast<AnimationId>(9), 4.0f, -4.0f, 1000,
                    0x10000 + 422, nullptr, false);
    assert(Flags(task) == 0xA8);
    assert(task->m_iTaskType == 422);
    assert(task->GetTaskType() == 422);
    assert(task->m_iDuration == 1000);

    // Clone carries group/anim/blends/duration/hold but the
    // custom task type resets to 402 (quirk).
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(clone->m_animGroup == 0 && clone->m_animID == 9);
    assert(clone->m_fBlendDelta == 4.0f &&
           clone->m_fBlendOutDelta == -4.0f);
    assert(clone->m_iDuration == 1000);
    assert(clone->m_iTaskType == 402); // quirk
    assert(Flags(clone) == 0xA8);
    delete clone;
    delete task;

    // StartAnim: blends group/anim, delete callback armed, timer
    // completely untouched (quirk vs ProcessPed's inline start).
    ResetFakes();
    task = MakeTask();
    task->m_timer.m_iStartTime = 111;
    task->m_timer.m_iDuration = 222;
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 1;
    task->StartAnim(Ped());
    assert(g_blends.size() == 1);
    assert(g_blends[0].clump == g_ped.b + 0x800);
    assert(g_blends[0].group == 47 && g_blends[0].anim == 239);
    assert(g_blends[0].blend == 4.0f);
    assert(AnimOf(task) == g_anim.b);
    assert(g_deleteCalls.size() == 1);
    assert(g_deleteCalls[0].assoc == g_anim.b);
    assert(g_deleteCalls[0].callback ==
           reinterpret_cast<void*>(&CTaskSimpleAnim::FinishRunAnimCB));
    assert(g_deleteCalls[0].data == task);
    assert(task->m_timer.m_iStartTime == 111 &&
           task->m_timer.m_iDuration == 222 &&
           task->m_timer.m_bIsActive == 1 &&
           task->m_timer.m_bIsStopped == 1);
    delete task;

    // StartAnim with a null blend result: callback still armed
    // on nullptr (no null check, quirk).
    ResetFakes();
    g_blendResult = nullptr;
    task = MakeTask();
    task->StartAnim(Ped());
    assert(AnimOf(task) == nullptr);
    assert(g_deleteCalls.size() == 1 &&
           g_deleteCalls[0].assoc == nullptr);
    delete task;

    // ProcessPed finished: immediate true, nothing queried.
    ResetFakes();
    task = MakeTask();
    SetFlags(task, Flags(task) | 0x1);
    assert(task->ProcessPed(Ped()));
    assert(g_assocQueries.empty() && g_blends.empty());
    delete task;

    // ProcessPed with anim running, timer inactive: false.
    ResetFakes();
    task = MakeTask();
    SetAnim(task, g_anim.b);
    assert(!task->ProcessPed(Ped()));
    assert(g_assocQueries.empty() && g_blends.empty());
    delete task;

    // No anim but an association for m_animID already exists:
    // false, no blend, timer not armed.
    ResetFakes();
    g_foundResult = g_found.b;
    task = MakeTask();
    assert(!task->ProcessPed(Ped()));
    assert(g_assocQueries.size() == 1);
    assert(g_assocQueries[0].clump == g_ped.b + 0x800);
    assert(g_assocQueries[0].anim == 239);
    assert(g_blends.empty());
    assert(task->m_timer.m_bIsActive == 0);
    delete task;

    // No anim, no association: inline start arms the timer
    // (start=now, duration=m_iDuration) but leaves m_bIsStopped
    // as it was (quirk), blends, arms delete callback.
    ResetFakes();
    task = MakeTask();
    task->m_timer.m_bIsStopped = 1; // inactive but stopped
    assert(!task->ProcessPed(Ped()));
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 5000);
    assert(task->m_timer.m_bIsStopped == 1); // quirk
    assert(g_blends.size() == 1 && AnimOf(task) == g_anim.b);
    assert(g_deleteCalls.size() == 1 &&
           g_deleteCalls[0].data == task);
    delete task;

    // Timer active, not expired: no abort, anim check runs.
    ResetFakes();
    task = MakeTask();
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 99000;
    task->m_timer.m_iDuration = 5000;
    assert(!task->ProcessPed(Ped()));
    assert(g_abortCalls == 0);
    delete task;

    // Timer stopped: start reset to now, stopped cleared, expiry
    // measured from the reset.
    ResetFakes();
    task = MakeTask();
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 1;
    task->m_timer.m_iDuration = 5000;
    assert(!task->ProcessPed(Ped()));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(g_abortCalls == 0);
    delete task;

    // Timer expired exactly at start+duration == now (<=):
    // virtual MakeAbortable(ped, 0, nullptr), result ignored,
    // anim still set so return is m_bIsFinished (false here).
    ResetFakes();
    task = MakeTask();
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 95000;
    task->m_timer.m_iDuration = 5000;
    assert(!task->ProcessPed(Ped()));
    assert(g_abortCalls == 1 && g_abortArgs[0] == task &&
           g_abortArgs[1] == g_ped.b && g_abortArgs[2] == nullptr &&
           g_abortPriority == 0);
    assert(g_blends.empty());
    delete task;

    // Expired and MakeAbortable finished the task: true.
    ResetFakes();
    g_abortSetsFinished = true;
    task = MakeTask();
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 90000;
    task->m_timer.m_iDuration = 5000;
    assert(task->ProcessPed(Ped()));
    assert(g_abortCalls == 1);
    delete task;

    // Expired and MakeAbortable cleared the anim: the anim check
    // restarts it in the same call and re-arms the timer (quirk).
    ResetFakes();
    g_abortClearsAnim = true;
    task = MakeTask();
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 90000;
    task->m_timer.m_iDuration = 5000;
    assert(!task->ProcessPed(Ped()));
    assert(g_abortCalls == 1 && g_blends.size() == 1);
    assert(AnimOf(task) == g_anim.b);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 5000);
    delete task;

    // Unsigned wrap: start+duration wraps to exactly now, still
    // expired.
    ResetFakes();
    timerMs = 0x10;
    task = MakeTask();
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = static_cast<int32>(0xFFFFFFF0u);
    task->m_timer.m_iDuration = 0x20;
    assert(!task->ProcessPed(Ped()));
    assert(g_abortCalls == 1);
    delete task;

    // Serialize: type, group, anim, blend, blend-out (duration
    // and hold are NOT saved); one fence per save when enabled.
    ResetFakes();
    task = new Task(static_cast<AssocGroupId>(47),
                    static_cast<AnimationId>(239), 2.5f, -2.5f, 5000,
                    422, "LookAbout", true);
    useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 5);
    assert(g_save.size() == 20);
    assert(Get<int32>(g_save.data(), 0) == 422);
    assert(Get<int32>(g_save.data(), 4) == 47);
    assert(Get<int32>(g_save.data(), 8) == 239);
    assert(Get<float>(g_save.data(), 12) == 2.5f);
    assert(Get<float>(g_save.data(), 16) == -2.5f);
    delete task;

    // Serialize with a foreign (overridden) task type: error
    // (m_iTaskType, GetTaskType()), only the type word saved.
    ResetFakes();
    BadTask* bad = new BadTask();
    bad->Serialize();
    assert(g_serializeErrors == 1);
    assert(g_serializeErrorArgs[0] == 402 &&
           g_serializeErrorArgs[1] == 999);
    assert(g_save.size() == 4 && Get<int32>(g_save.data(), 0) == 999);
    delete bad;

    // Destructor (implicit, base cleanup): finish callback reset
    // to default, assoc flag bit2 set, blend-out forced to -1
    // when not holding the last frame.
    ResetFakes();
    task = MakeTask(false);
    SetAnim(task, g_anim.b);
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    delete task;
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].callback ==
               static_cast<void*>(defaultAnimCB) &&
           g_finishCalls[0].data == nullptr);
    assert(Get<uint16>(g_anim.b, 0x46) & 4);
    assert(Get<float>(g_anim.b, 0x34) == -1.0f);

    std::printf("test_task_simple_run_timed_anim OK\n");
    return 0;
}
