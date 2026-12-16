// Host tests for CTaskSimpleDuckWhileShotsWhizzing
// (source/game/Task/TaskSimpleDuckWhileShotsWhizzing.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), base / not-yet-reversed ones
// with weak inert stubs in collision_stubs.cpp are strong.
// No libc/libm/std:: or global new/delete stubs, and no
// vtable/typeinfo stub for this class (the base-class
// typeinfo is weak like the other task tests).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleDuckWhileShotsWhizzing.h"

namespace {
using Task = CTaskSimpleDuckWhileShotsWhizzing;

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

Raw g_ped, g_clump, g_duckAnim, g_moveAnim, g_blendedAnim;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_baseCtorControl = -1, g_baseCtorLength = -1;
int g_baseCtorCounter = 0;
int g_baseAbortCalls = 0, g_baseAbortPriority = -99;
const void* g_baseAbortPed = nullptr;
const void* g_baseAbortEvent = nullptr;
bool g_baseAbortResult = false;
int g_baseProcessCalls = 0;
const void* g_baseProcessPed = nullptr;
void* g_animAtBaseProcess = nullptr;
bool g_baseProcessResult = false;
int g_deleteDuckCbCalls = 0;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr;
float g_blendDelta = 0.0f;
void* g_blendResult = nullptr;
int g_finishCalls = 0, g_deleteCbCalls = 0;
void* g_finishAnims[4] = {};
void* g_finishFn = nullptr;
void* g_finishData = nullptr;
void* g_deleteCbAnim = nullptr;
void* g_deleteCbFn = nullptr;
void* g_deleteCbData = nullptr;
int g_fenceCalls = 0;
int g_serializeError[2] = {-1, -1};
std::vector<char> g_saved;
std::string g_saveLog; // 'F' fence, 'S' save, in order
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;

void ResetFakes() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseCtorControl = g_baseCtorLength = -1;
    g_baseCtorCounter = 0;
    g_baseAbortCalls = 0;
    g_baseAbortPriority = -99;
    g_baseAbortPed = g_baseAbortEvent = nullptr;
    g_baseAbortResult = false;
    g_baseProcessCalls = 0;
    g_baseProcessPed = nullptr;
    g_animAtBaseProcess = nullptr;
    g_baseProcessResult = false;
    g_deleteDuckCbCalls = 0;
    g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendDelta = 0.0f;
    g_blendResult = nullptr;
    g_finishCalls = g_deleteCbCalls = 0;
    std::memset(g_finishAnims, 0, sizeof(g_finishAnims));
    g_finishFn = g_finishData = nullptr;
    g_deleteCbAnim = g_deleteCbFn = g_deleteCbData = nullptr;
    g_fenceCalls = 0;
    g_serializeError[0] = g_serializeError[1] = -1;
    g_saved.clear();
    g_saveLog.clear();
    g_allocSizes.clear();
    g_deleteCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    Put<void*>(g_ped.b, 0x20, g_clump.b); // clump
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CAnimBlendAssociation* Anim(Raw& raw) {
    return reinterpret_cast<CAnimBlendAssociation*>(raw.b);
}
constexpr uint64 kDuckFlag = uint64(1) << 26;

// Fake CEvent: only vtable slot 2 (type) is populated, so
// any other slot/field read by the code under test crashes.
int32 g_eventType = 0x31;
int g_eventTypeCalls = 0;
int32 EventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}
void* g_eventVtable[16] = {};
Raw g_event;
const CEvent* MakeEvent(int32 type) {
    g_eventType = type;
    g_eventTypeCalls = 0;
    std::memset(g_event.b, 0, sizeof(g_event.b));
    std::memset(g_eventVtable, 0, sizeof(g_eventVtable));
    g_eventVtable[2] = reinterpret_cast<void*>(&EventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
    return reinterpret_cast<const CEvent*>(g_event.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
// Reversed definition in Core/Timer.cpp: weak here.
__attribute__((weak)) uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1000;
// Not defined in the repo yet (weak inert in
// collision_stubs): strong here.
uint8 useDataFence asm("UseDataFence") = 0;
__attribute__((weak)) char baseTypeInfo[32]
    asm("_ZTI15CTaskSimpleDuck");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// Mimics the real base ctor's field writes, except
// m_vecMoveCommand.x is poisoned so the derived ctor's
// explicit zeroing (matching the original) is observable;
// the pad bytes at 0x36..0x37 are left untouched.
__attribute__((weak)) void StubDuckCtor(void* self,
                                        uint8 controlType,
                                        uint16 lengthOfDuck,
                                        int16 shotWhizzingCounter)
    asm("_ZN15CTaskSimpleDuckC2Ehts");
__attribute__((weak)) void StubDuckCtor(
    void* self, uint8 controlType, uint16 lengthOfDuck,
    int16 shotWhizzingCounter) {
    ++g_baseCtorCalls;
    g_baseCtorControl = controlType;
    g_baseCtorLength = lengthOfDuck;
    g_baseCtorCounter = shotWhizzingCounter;
    Put<void*>(self, 0x8, nullptr); // m_pParent
    Put<uint32>(self, 0x10, timerMs);
    Put<uint16>(self, 0x14, lengthOfDuck);
    Put<int16>(self, 0x16, shotWhizzingCounter);
    Put<void*>(self, 0x18, nullptr);
    Put<void*>(self, 0x20, nullptr);
    Put<uint8>(self, 0x28, 0); // finished
    Put<uint8>(self, 0x29, 0); // aborting
    Put<uint8>(self, 0x2A, 1); // need duck flag
    Put<uint8>(self, 0x2B, 1); // in control
    Put<float>(self, 0x2C, 123.0f); // move x (poison)
    Put<float>(self, 0x30, 0.0f);   // move y
    Put<uint8>(self, 0x34, controlType);
    Put<uint8>(self, 0x35, 0xFF);
}
__attribute__((weak)) void StubDuckDtor(void*)
    asm("_ZN15CTaskSimpleDuckD2Ev");
__attribute__((weak)) void StubDuckDtor(void*) {
    ++g_baseDtorCalls;
}
__attribute__((weak)) bool StubDuckMakeAbortable(
    void*, void* ped, int32 priority, const void* event)
    asm("_ZN15CTaskSimpleDuck13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubDuckMakeAbortable(
    void*, void* ped, int32 priority, const void* event) {
    ++g_baseAbortCalls;
    g_baseAbortPed = ped;
    g_baseAbortPriority = priority;
    g_baseAbortEvent = event;
    return g_baseAbortResult;
}
__attribute__((weak)) bool StubDuckProcessPed(void* self,
                                               void* ped)
    asm("_ZN15CTaskSimpleDuck10ProcessPedEP4CPed");
__attribute__((weak)) bool StubDuckProcessPed(void* self,
                                               void* ped) {
    ++g_baseProcessCalls;
    g_baseProcessPed = ped;
    g_animAtBaseProcess = Get<void*>(self, 0x18);
    return g_baseProcessResult;
}
__attribute__((weak)) void StubDeleteDuckAnimCB(void*, void*)
    asm("_ZN15CTaskSimpleDuck16DeleteDuckAnimCBEP21"
        "CAnimBlendAssociationPv");
__attribute__((weak)) void StubDeleteDuckAnimCB(void*, void*) {
    ++g_deleteDuckCbCalls;
}
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                                int32 group,
                                                int32 anim,
                                                float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                                int32 group,
                                                int32 anim,
                                                float delta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    return g_blendResult;
}
__attribute__((weak)) void StubSetFinishCallback(void* anim,
                                                  void* fn,
                                                  void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* anim,
                                                  void* fn,
                                                  void* data) {
    if (g_finishCalls < 4)
        g_finishAnims[g_finishCalls] = anim;
    ++g_finishCalls;
    g_finishFn = fn;
    g_finishData = data;
}
__attribute__((weak)) void StubSetDeleteCallback(void* anim,
                                                  void* fn,
                                                  void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCallback(void* anim,
                                                  void* fn,
                                                  void* data) {
    ++g_deleteCbCalls;
    g_deleteCbAnim = anim;
    g_deleteCbFn = fn;
    g_deleteCbData = data;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    g_saveLog += 'S';
    const char* p = static_cast<const char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() {
    ++g_fenceCalls;
    g_saveLog += 'F';
}
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

namespace {
// Serialize dispatches GetTaskType virtually; counting
// subclasses pin the call count and the error path.
struct CountingTask : Task {
    mutable int typeCalls = 0;
    explicit CountingTask(uint16 length) : Task(length) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 311;
    }
};
struct BadTask : Task {
    mutable int typeCalls = 0;
    explicit BadTask(uint16 length) : Task(length) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor: base (0, length, -1), defaults, pad untouched.
    ResetFakes();
    timerMs = 5000;
    {
        Task* task = new Task(3000);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x38);
        assert(g_baseCtorCalls == 1);
        assert(g_baseCtorControl == 0);
        assert(g_baseCtorLength == 3000);
        assert(g_baseCtorCounter == -1);
        assert(task->m_pParent == nullptr);
        assert(task->m_nStartTime == 5000);
        assert(task->m_nLengthOfDuck == 3000);
        assert(task->m_nShotWhizzingCounter == -1);
        assert(!task->m_pDuckAnim && !task->m_pMoveAnim);
        assert(!task->m_bIsFinished && !task->m_bIsAborting);
        assert(task->m_bNeedToSetDuckFlag);
        assert(task->m_bIsInControl);
        assert(task->m_vecMoveCommand.x == 0.0f); // not poison
        assert(task->m_vecMoveCommand.y == 0.0f);
        assert(task->m_nDuckControlType == 0);
        assert(task->m_nCountDownFrames == 0xFF);
        assert(Get<uint8>(task, 0x36) == 0xAB);
        assert(Get<uint8>(task, 0x37) == 0xAB);
        assert(task->GetTaskType() == 311);
        delete task;
        assert(g_baseDtorCalls == 1);
        assert(g_deleteCalls == 1);
    }

    // Clone keeps only the length; everything else resets.
    ResetFakes();
    timerMs = 6000;
    {
        Task task(1111);
        task.m_nLengthOfDuck = 4321;
        task.m_nDuckControlType = 9;
        task.m_nShotWhizzingCounter = 77;
        task.m_pDuckAnim = Anim(g_duckAnim);
        task.m_bIsFinished = true;
        timerMs = 7000;
        CTask* cloneBase = task.Clone();
        Task* clone = static_cast<Task*>(cloneBase);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x38);
        assert(g_baseCtorCalls == 2);
        assert(g_baseCtorControl == 0);
        assert(g_baseCtorLength == 4321);
        assert(g_baseCtorCounter == -1);
        assert(clone->m_nLengthOfDuck == 4321);
        assert(clone->m_nStartTime == 7000);
        assert(clone->m_nDuckControlType == 0);
        assert(clone->m_nShotWhizzingCounter == -1);
        assert(!clone->m_pDuckAnim && !clone->m_pMoveAnim);
        assert(!clone->m_bIsFinished);
        assert(Get<uint8>(clone, 0x36) == 0xAB);
        delete cloneBase;
        assert(g_baseDtorCalls == 1); // clone only, task alive
    }
    assert(g_baseDtorCalls == 2);

    // MakeAbortable event path: both anims detached, flag
    // cleared, need-flag and aborting state untouched.
    ResetFakes();
    {
        Task task(2000);
        task.m_pDuckAnim = Anim(g_duckAnim);
        task.m_pMoveAnim = Anim(g_moveAnim);
        task.m_bNeedToSetDuckFlag = false;
        task.m_bIsAborting = true;
        Put<uint64>(g_ped.b, 0x584, kDuckFlag | 0x5);
        const CEvent* event = MakeEvent(0x31);
        bool result = task.MakeAbortable(Ped(), 1, event);
        assert(result);
        assert(g_eventTypeCalls == 1);
        assert(g_baseAbortCalls == 0);
        assert(g_finishCalls == 2);
        assert(g_finishAnims[0] == g_duckAnim.b);
        assert(g_finishAnims[1] == g_moveAnim.b);
        assert(g_finishFn ==
               reinterpret_cast<void*>(&StubDefaultAnimCB));
        assert(g_finishData == nullptr);
        assert(!task.m_pDuckAnim && !task.m_pMoveAnim);
        assert(Get<uint64>(g_ped.b, 0x584) == 0x5);
        assert(!task.m_bNeedToSetDuckFlag); // not set (quirk)
        assert(task.m_bIsAborting);         // untouched
        assert(!task.m_bIsFinished);
    }

    // Event path with duck anim only; any priority but 2.
    for (int32 priority : {0, 7, -1}) {
        ResetFakes();
        Task task(2000);
        task.m_pDuckAnim = Anim(g_duckAnim);
        Put<uint64>(g_ped.b, 0x584, kDuckFlag);
        bool result =
            task.MakeAbortable(Ped(), priority, MakeEvent(0x31));
        assert(result);
        assert(g_finishCalls == 1);
        assert(!task.m_pDuckAnim);
        assert(Get<uint64>(g_ped.b, 0x584) == 0);
        assert(g_baseAbortCalls == 0);
    }

    // Event path without a duck anim: false, nothing
    // touched — move anim kept, flag kept, no delegation.
    ResetFakes();
    {
        Task task(2000);
        task.m_pMoveAnim = Anim(g_moveAnim);
        Put<uint64>(g_ped.b, 0x584, kDuckFlag | 0x5);
        bool result =
            task.MakeAbortable(Ped(), 1, MakeEvent(0x31));
        assert(!result);
        assert(g_finishCalls == 0);
        assert(task.m_pMoveAnim == Anim(g_moveAnim));
        assert(Get<uint64>(g_ped.b, 0x584) ==
               (kDuckFlag | 0x5));
        assert(g_baseAbortCalls == 0);
    }

    // Priority 2 delegates even for a 0x31 event, and the
    // event type is not even queried.
    ResetFakes();
    {
        Task task(2000);
        task.m_pDuckAnim = Anim(g_duckAnim);
        const CEvent* event = MakeEvent(0x31);
        g_baseAbortResult = true;
        bool result = task.MakeAbortable(Ped(), 2, event);
        assert(result);
        assert(g_eventTypeCalls == 0);
        assert(g_baseAbortCalls == 1);
        assert(g_baseAbortPed == g_ped.b);
        assert(g_baseAbortPriority == 2);
        assert(g_baseAbortEvent == event);
        assert(g_finishCalls == 0);
        assert(task.m_pDuckAnim == Anim(g_duckAnim));
    }

    // Null event and other event types delegate, with the
    // base result propagated both ways.
    for (bool baseResult : {false, true}) {
        ResetFakes();
        Task task(2000);
        g_baseAbortResult = baseResult;
        bool result = task.MakeAbortable(Ped(), 1, nullptr);
        assert(result == baseResult);
        assert(g_baseAbortCalls == 1);
        assert(g_baseAbortEvent == nullptr);

        ResetFakes();
        g_baseAbortResult = baseResult;
        const CEvent* event = MakeEvent(0x30);
        result = task.MakeAbortable(Ped(), 0, event);
        assert(result == baseResult);
        assert(g_eventTypeCalls == 1);
        assert(g_baseAbortCalls == 1);
        assert(g_baseAbortPriority == 0);
        assert(g_baseAbortEvent == event);
        assert(g_finishCalls == 0);
    }

    // ProcessPed with a duck anim: straight to the base.
    ResetFakes();
    {
        Task task(2000);
        task.m_pDuckAnim = Anim(g_duckAnim);
        g_baseProcessResult = true;
        bool result = task.ProcessPed(Ped());
        assert(result);
        assert(g_blendCalls == 0);
        assert(g_deleteCbCalls == 0);
        assert(g_baseProcessCalls == 1);
        assert(g_baseProcessPed == g_ped.b);
        assert(g_animAtBaseProcess == g_duckAnim.b);
    }

    // ProcessPed without one: blend 0x8D group 0 delta 4,
    // delete callback registered, then the base runs with
    // the anim already installed.
    ResetFakes();
    {
        Task task(2000);
        g_blendResult = g_blendedAnim.b;
        g_baseProcessResult = false;
        bool result = task.ProcessPed(Ped());
        assert(!result);
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 0);
        assert(g_blendAnim == 0x8D);
        assert(g_blendDelta == 4.0f);
        assert(task.m_pDuckAnim == Anim(g_blendedAnim));
        assert(g_deleteCbCalls == 1);
        assert(g_deleteCbAnim == g_blendedAnim.b);
        assert(g_deleteCbFn != nullptr);
        assert(g_deleteCbFn !=
               reinterpret_cast<void*>(&StubDefaultAnimCB));
        assert(g_deleteCbData == &task);
        assert(g_deleteDuckCbCalls == 0); // only registered
        assert(g_baseProcessCalls == 1);
        assert(g_animAtBaseProcess == g_blendedAnim.b);
    }

    // Blend returning null still registers the callback
    // (quirk) and still delegates.
    ResetFakes();
    {
        Task task(2000);
        g_blendResult = nullptr;
        g_baseProcessResult = true;
        bool result = task.ProcessPed(Ped());
        assert(result);
        assert(!task.m_pDuckAnim);
        assert(g_deleteCbCalls == 1);
        assert(g_deleteCbAnim == nullptr);
        assert(g_deleteCbData == &task);
        assert(g_baseProcessCalls == 1);
        assert(g_animAtBaseProcess == nullptr);
    }

    // Serialize: type then length, fence before each save.
    ResetFakes();
    useDataFence = 0;
    {
        CountingTask task(4321);
        task.Serialize();
        assert(task.typeCalls == 2);
        assert(g_fenceCalls == 0);
        assert(g_saveLog == "SS");
        assert(g_saved.size() == 4 + 2);
        assert(Get<int32>(g_saved.data(), 0) == 311);
        assert(Get<uint16>(g_saved.data(), 4) == 4321);
        assert(g_serializeError[0] == -1);
    }
    ResetFakes();
    useDataFence = 1;
    {
        Task task(1234);
        task.Serialize();
        assert(g_fenceCalls == 2);
        assert(g_saveLog == "FSFS");
        assert(g_saved.size() == 4 + 2);
        assert(Get<int32>(g_saved.data(), 0) == 311);
        assert(Get<uint16>(g_saved.data(), 4) == 1234);
    }
    useDataFence = 0;

    // Serialize with a foreign task type: only the type is
    // saved, then ClassSerializeError(311, actual).
    ResetFakes();
    {
        BadTask task(4321);
        task.Serialize();
        assert(task.typeCalls == 3);
        assert(g_saveLog == "S");
        assert(g_saved.size() == 4);
        assert(Get<int32>(g_saved.data(), 0) == 999);
        assert(g_serializeError[0] == 311);
        assert(g_serializeError[1] == 999);
    }

    std::printf(
        "test_task_simple_duck_while_shots_whizzing: OK\n");
    return 0;
}
