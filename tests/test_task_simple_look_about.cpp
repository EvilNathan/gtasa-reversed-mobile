// Host tests for CTaskSimpleLookAbout
// (source/game/Task/TaskSimpleLookAbout.cpp, linked with the
// already-reversed CTaskSimpleRunTimedAnim.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// base/not-yet-reversed ones are strong and live only here
// (several have weak inert stubs in tests/collision_stubs.cpp,
// so the strong definitions here win). No libc/libm/std::
// stubs and no stub for this class's own vtable/typeinfo; the
// base class CTaskSimpleAnim vtable/typeinfo storage is
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleLookAbout.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

using Task = CTaskSimpleLookAbout;

Raw g_ped, g_anim;
std::vector<std::size_t> g_taskAllocSizes;
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<CallbackCall> g_finishCalls;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save;

extern "C" {
extern uint8 useDataFence asm("UseDataFence");
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"

void ResetFakes() {
    g_taskAllocSizes.clear();
    g_finishCalls.clear();
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_anim.b, 0, sizeof(g_anim.b));
    useDataFence = 0;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
uint8 Flags(Task* task) { return Get<uint8>(task, 0x18); }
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
__attribute__((weak)) void* StubBlendAnimation(void*, int32,
                                               int32, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void*, int32,
                                               int32, float) {
    return nullptr;
}
__attribute__((weak)) void* StubGetAssociation(void*, uint32)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void*, uint32) {
    return nullptr;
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
__attribute__((weak)) void StubSetDeleteCallback(void*, void*,
                                                 void*)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCallback(void*, void*,
                                                 void*) {}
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
void StubTaskSimpleCtor(void* self) { Put<void*>(self, 0x8, nullptr); }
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
bool StubAnimMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void*, void*, int32, const void*) {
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
// Foreign task type via override, m_iTaskType still 422.
struct BadTask : Task {
    BadTask() : Task(100) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Inline ctor: poisoned 0x40 allocation, flag bits 3..7
    // survive (0xAB & 0xF8 = 0xA8), hold bit2 cleared, fixed
    // group 0 / anim 9 / blends 4.0f,-4.0f / type 422, timer
    // zeroed, tail pad untouched.
    ResetFakes();
    Task* task = new Task(5000);
    assert(g_taskAllocSizes.size() == 1 &&
           g_taskAllocSizes[0] == 0x40);
    assert(Flags(task) == 0xA8);
    assert(task->m_animGroup == 0 && task->m_animID == 9);
    assert(task->m_fBlendDelta == 4.0f);
    assert(task->m_fBlendOutDelta == -4.0f);
    assert(task->m_iDuration == 5000);
    assert(task->m_iTaskType == 422);
    assert(task->GetTaskType() == 422); // inherited
    assert(task->m_timer.m_iStartTime == 0 &&
           task->m_timer.m_iDuration == 0 &&
           task->m_timer.m_bIsActive == 0 &&
           task->m_timer.m_bIsStopped == 0);
    assert(Get<void*>(task, 0x10) == nullptr); // m_pAnim
    assert(Get<uint16>(task, 0x3E) == 0xABAB); // tail pad

    // IsInterruptable: always false, ped ignored (even null).
    assert(!task->IsInterruptable(Ped()));
    assert(!task->IsInterruptable(nullptr));

    // Clone carries ONLY the duration: mutated group/anim/
    // blends/type/hold all reset (quirk).
    task->m_animGroup = static_cast<AssocGroupId>(47);
    task->m_animID = static_cast<AnimationId>(239);
    task->m_fBlendDelta = 1.0f;
    task->m_fBlendOutDelta = -1.0f;
    task->m_iTaskType = 402;
    Put<uint8>(task, 0x18, static_cast<uint8>(Flags(task) | 0x4));
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(clone->m_iDuration == 5000);
    assert(clone->m_animGroup == 0 && clone->m_animID == 9);
    assert(clone->m_fBlendDelta == 4.0f &&
           clone->m_fBlendOutDelta == -4.0f);
    assert(clone->m_iTaskType == 422 &&
           clone->GetTaskType() == 422);
    assert(Flags(clone) == 0xA8);
    assert(!clone->IsInterruptable(Ped()));
    delete clone;
    delete task;

    // Negative duration passes through untouched.
    ResetFakes();
    task = new Task(-1234);
    assert(task->m_iDuration == -1234);
    clone = static_cast<Task*>(task->Clone());
    assert(clone->m_iDuration == -1234);
    delete clone;

    // Serialize: [422, duration], one fence per save when
    // enabled; group/anim/blends are NOT saved (unlike base).
    g_save.clear();
    useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 2);
    assert(g_save.size() == 8);
    assert(Get<int32>(g_save.data(), 0) == 422);
    assert(Get<int32>(g_save.data(), 4) == -1234);
    assert(g_serializeErrors == 0);
    delete task;

    // Serialize with m_iTaskType mutated away from 422: only
    // the type word is saved, error is (422, actual).
    ResetFakes();
    task = new Task(5000);
    task->m_iTaskType = 402;
    task->Serialize();
    assert(g_fenceCalls == 0); // fence disabled
    assert(g_save.size() == 4 &&
           Get<int32>(g_save.data(), 0) == 402);
    assert(g_serializeErrors == 1 &&
           g_serializeErrorArgs[0] == 422 &&
           g_serializeErrorArgs[1] == 402);
    delete task;

    // Serialize with an overridden GetTaskType (m_iTaskType
    // still 422): the virtual result decides, error (422, 999).
    ResetFakes();
    BadTask* bad = new BadTask();
    assert(bad->m_iTaskType == 422);
    bad->Serialize();
    assert(g_save.size() == 4 &&
           Get<int32>(g_save.data(), 0) == 999);
    assert(g_serializeErrors == 1 &&
           g_serializeErrorArgs[0] == 422 &&
           g_serializeErrorArgs[1] == 999);
    delete bad;

    // Destructor (implicit, base cleanup): finish callback
    // reset to default, assoc flag bit2 set, blend-out forced
    // to -1 (hold=false).
    ResetFakes();
    task = new Task(5000);
    Put<void*>(task, 0x10, g_anim.b); // m_pAnim
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    delete task;
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].assoc == g_anim.b &&
           g_finishCalls[0].callback ==
               static_cast<void*>(defaultAnimCB) &&
           g_finishCalls[0].data == nullptr);
    assert(Get<uint16>(g_anim.b, 0x46) & 4);
    assert(Get<float>(g_anim.b, 0x34) == -1.0f);

    std::printf("test_task_simple_look_about OK\n");
    return 0;
}
