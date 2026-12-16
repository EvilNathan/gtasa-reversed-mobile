// Host tests for CTaskSimpleDuckToggle
// (source/game/Task/TaskSimpleDuckToggle.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), base / not-yet-reversed ones with weak
// inert stubs in collision_stubs.cpp are strong. No
// libc/libm/std:: or vtable/typeinfo stubs for this
// class: malloc/free are real.
// Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleDuckToggle.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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

Raw g_ped, g_intel, g_duckPrimary, g_duckSecondary, g_simplestTask,
    g_useGun;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_getDuckCalls = 0;
bool g_getDuckArgs[16] = {};
void* g_duckPrimaryResult = nullptr;
void* g_duckSecondaryResult = nullptr;
int g_simplestCalls = 0;
void* g_simplestManager = nullptr;
void* g_simplestResult = nullptr;
int g_useGunCalls = 0, g_clearAnimCalls = 0;
void* g_useGunResult = nullptr;
void* g_clearAnimThis = nullptr;
void* g_clearAnimPed = nullptr;
int g_duckCtorCalls = 0;
void* g_duckCtorThis = nullptr;
int g_duckCtorControl = -1, g_duckCtorLength = -1,
    g_duckCtorShot = 0;
int g_setSecondaryCalls = 0, g_setSecondarySlot = -1;
void* g_setSecondaryManager = nullptr;
void* g_setSecondaryTask = nullptr;
int g_abortOtherCalls = 0;
void* g_abortOtherThis[4] = {};
void* g_abortOtherPed = nullptr;
int g_setControlCalls = 0, g_setControlArg = -1;
void* g_setControlThis = nullptr;
bool g_setControlResult = true;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<char> g_save;

// Fake task vtable: slot 5 GetTaskType (type at +0x10),
// slot 7 MakeAbortable (recorded).
int g_makeAbortableCalls = 0, g_makeAbortablePriority = -99;
void* g_makeAbortableThis = nullptr;
void* g_makeAbortablePed = nullptr;
const void* g_makeAbortableEvent = nullptr;
int32 FakeGetTaskType(const void* self) {
    return Get<int32>(self, 0x10);
}
bool FakeMakeAbortable(void* self, void* ped, int32 priority,
                       const void* event) {
    ++g_makeAbortableCalls;
    g_makeAbortableThis = self;
    g_makeAbortablePed = ped;
    g_makeAbortablePriority = priority;
    g_makeAbortableEvent = event;
    return true;
}
void* g_fakeVtable[16] = {};
void MakeFakeTask(Raw& raw, int32 type) {
    std::memset(raw.b, 0, sizeof(raw.b));
    g_fakeVtable[5] =
        reinterpret_cast<void*>(&FakeGetTaskType);
    g_fakeVtable[7] =
        reinterpret_cast<void*>(&FakeMakeAbortable);
    Put<void*>(raw.b, 0, g_fakeVtable);
    Put<int32>(raw.b, 0x10, type);
}

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_getDuckCalls = 0;
    g_duckPrimaryResult = g_duckSecondaryResult = nullptr;
    g_simplestCalls = 0;
    g_simplestManager = nullptr;
    g_simplestResult = nullptr;
    g_useGunCalls = g_clearAnimCalls = 0;
    g_useGunResult = nullptr;
    g_clearAnimThis = g_clearAnimPed = nullptr;
    g_duckCtorCalls = 0;
    g_duckCtorThis = nullptr;
    g_duckCtorControl = g_duckCtorLength = -1;
    g_duckCtorShot = 0;
    g_setSecondaryCalls = 0;
    g_setSecondarySlot = -1;
    g_setSecondaryManager = g_setSecondaryTask = nullptr;
    g_abortOtherCalls = 0;
    g_abortOtherPed = nullptr;
    g_setControlCalls = 0;
    g_setControlArg = -1;
    g_setControlThis = nullptr;
    g_setControlResult = true;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_save.clear();
    g_makeAbortableCalls = 0;
    g_makeAbortablePriority = -99;
    g_makeAbortableThis = g_makeAbortablePed = nullptr;
    g_makeAbortableEvent = nullptr;
    for (Raw* r : {&g_ped, &g_intel, &g_useGun})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    MakeFakeTask(g_duckPrimary, 415);
    MakeFakeTask(g_duckSecondary, 415);
    MakeFakeTask(g_simplestTask, 415);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleDuckToggle;
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_save.data() + index * 4, 4);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubGetTaskDuck(const void* intel,
                                            bool secondaryOnly)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
__attribute__((weak)) void* StubGetTaskDuck(const void* intel,
                                            bool secondaryOnly) {
    assert(intel == g_intel.b);
    g_getDuckArgs[g_getDuckCalls++] = secondaryOnly;
    return secondaryOnly ? g_duckSecondaryResult
                         : g_duckPrimaryResult;
}
__attribute__((weak)) void* StubGetTaskUseGun(const void* intel)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
__attribute__((weak)) void* StubGetTaskUseGun(const void* intel) {
    assert(intel == g_intel.b);
    ++g_useGunCalls;
    return g_useGunResult;
}
__attribute__((weak)) void StubClearAnim(void* self, void* ped)
    asm("_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed");
__attribute__((weak)) void StubClearAnim(void* self, void* ped) {
    ++g_clearAnimCalls;
    g_clearAnimThis = self;
    g_clearAnimPed = ped;
}
__attribute__((weak)) void* StubGetSimplest(const void* manager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
__attribute__((weak)) void* StubGetSimplest(const void* manager) {
    ++g_simplestCalls;
    g_simplestManager = const_cast<void*>(manager);
    return g_simplestResult;
}
__attribute__((weak)) void StubSetSecondary(void* manager,
                                            void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void* manager,
                                            void* task,
                                            int32 slot) {
    ++g_setSecondaryCalls;
    g_setSecondaryManager = manager;
    g_setSecondaryTask = task;
    g_setSecondarySlot = slot;
}
__attribute__((weak)) void* StubDuckCtor(void* self, uint8 control,
                                         uint16 length, int16 shot)
    asm("_ZN15CTaskSimpleDuckC1Ehts");
__attribute__((weak)) void* StubDuckCtor(void* self, uint8 control,
                                         uint16 length,
                                         int16 shot) {
    ++g_duckCtorCalls;
    g_duckCtorThis = self;
    g_duckCtorControl = control;
    g_duckCtorLength = length;
    g_duckCtorShot = shot;
    Put<uint8>(self, 0x34, control);
    return self;
}
__attribute__((weak)) bool StubAbortOther(void* self, void* ped)
    asm("_ZN15CTaskSimpleDuck23AbortBecauseOfOtherDuckEP4CPed");
__attribute__((weak)) bool StubAbortOther(void* self, void* ped) {
    g_abortOtherThis[g_abortOtherCalls++] = self;
    g_abortOtherPed = ped;
    return true;
}
__attribute__((weak)) bool StubSetControl(void* self, uint8 control)
    asm("_ZN15CTaskSimpleDuck14SetControlTypeEh");
__attribute__((weak)) bool StubSetControl(void* self,
                                          uint8 control) {
    ++g_setControlCalls;
    g_setControlThis = self;
    g_setControlArg = control;
    return g_setControlResult;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize must dispatch GetTaskType virtually (3 calls)
// and take the ClassSerializeError path for a foreign type.
struct WrongType : Task {
    mutable int typeCalls = 0;
    WrongType() : Task(1) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType / MakeAbortable.
    ResetFakes();
    {
        Task* task = new Task(Task::TOGGLE_DUCK_AUTO);
        assert(task->GetTaskType() == 1306);
        assert(task->m_nToggleType == -1);
        assert(task->m_pParent == nullptr);
        for (int i : {0x14, 0x15, 0x16, 0x17})
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        assert(g_baseCtorCalls == 1);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_nToggleType == -1);
        assert(Get<uint8>(clone, 0x14) == 0xAB);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x18);
        for (int32 priority : {-1, 0, 1, 2})
            assert(task->MakeAbortable(Ped(), priority, nullptr));
        delete clone;
        delete task;
        assert(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }
    // Ctor stores any int verbatim.
    {
        Task task(12345);
        assert(task.m_nToggleType == 12345);
    }

    // Serialize: type id then toggle type, fence per value.
    ResetFakes();
    useDataFence = 1;
    {
        Task task(Task::TOGGLE_DUCK_ON);
        task.Serialize();
        assert(g_save.size() == 8);
        assert(SavedInt(0) == 1306 && SavedInt(1) == 1);
        assert(g_fenceCalls == 2 && g_serializeErrors == 0);
    }
    useDataFence = 0;
    ResetFakes();
    {
        WrongType task;
        task.Serialize();
        assert(task.typeCalls == 3);
        assert(g_save.size() == 4 && SavedInt(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_errorExpected == 1306 && g_errorActual == 999);
    }

    // Out-of-range toggle types: no-op, still true.
    for (int32 toggle : {-2, 2, 99}) {
        ResetFakes();
        g_duckPrimaryResult = g_duckPrimary.b;
        g_useGunResult = g_useGun.b;
        Task task(toggle);
        assert(task.ProcessPed(Ped()));
        assert(g_getDuckCalls == 0 && g_simplestCalls == 0);
        assert(g_useGunCalls == 0 && g_duckCtorCalls == 0);
    }

    // OFF/AUTO with a primary duck: abort it (priority 0),
    // then clear the use-gun anim. GetTaskDuck and
    // GetTaskUseGun are each called twice (quirk).
    for (int32 toggle : {0, -1}) {
        ResetFakes();
        g_duckPrimaryResult = g_duckPrimary.b;
        g_useGunResult = g_useGun.b;
        Task task(toggle);
        assert(task.ProcessPed(Ped()));
        assert(g_getDuckCalls == 2);
        assert(!g_getDuckArgs[0] && !g_getDuckArgs[1]);
        assert(g_makeAbortableCalls == 1);
        assert(g_makeAbortableThis == g_duckPrimary.b);
        assert(g_makeAbortablePed == g_ped.b);
        assert(g_makeAbortablePriority == 0);
        assert(g_makeAbortableEvent == nullptr);
        assert(g_useGunCalls == 2 && g_clearAnimCalls == 1);
        assert(g_clearAnimThis == g_useGun.b);
        assert(g_clearAnimPed == g_ped.b);
        assert(g_simplestCalls == 0 && g_duckCtorCalls == 0);
    }
    // Same, but no use-gun task: checked once, no clear.
    ResetFakes();
    g_duckPrimaryResult = g_duckPrimary.b;
    {
        Task task(Task::TOGGLE_DUCK_OFF);
        assert(task.ProcessPed(Ped()));
        assert(g_useGunCalls == 1 && g_clearAnimCalls == 0);
    }

    // OFF with no primary duck: nothing else happens (in
    // particular the use-gun anim is NOT cleared).
    ResetFakes();
    g_useGunResult = g_useGun.b;
    {
        Task task(Task::TOGGLE_DUCK_OFF);
        assert(task.ProcessPed(Ped()));
        assert(g_getDuckCalls == 1 && !g_getDuckArgs[0]);
        assert(g_useGunCalls == 0 && g_simplestCalls == 0);
        assert(g_duckCtorCalls == 0);
    }

    // AUTO with no primary duck falls into the ON path:
    // simplest task is a duck (type 415, fetched 3 times),
    // no secondary duck -> abort simplest with priority 1
    // and install CTaskSimpleDuck(4, 0, -1) in slot 1.
    // The use-gun anim is not cleared on this path.
    ResetFakes();
    g_simplestResult = g_simplestTask.b;
    g_useGunResult = g_useGun.b;
    {
        Task task(Task::TOGGLE_DUCK_AUTO);
        assert(task.ProcessPed(Ped()));
        assert(g_getDuckCalls == 2);
        assert(!g_getDuckArgs[0] && g_getDuckArgs[1]);
        assert(g_simplestCalls == 3);
        assert(g_simplestManager == g_intel.b + 8);
        assert(g_makeAbortableCalls == 1);
        assert(g_makeAbortableThis == g_simplestTask.b);
        assert(g_makeAbortablePriority == 1);
        assert(g_duckCtorCalls == 1);
        assert(g_duckCtorControl == 4 && g_duckCtorLength == 0);
        assert(g_duckCtorShot == -1);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
        assert(g_setSecondaryCalls == 1);
        assert(g_setSecondaryManager == g_intel.b + 8);
        assert(g_setSecondaryTask == g_duckCtorThis);
        assert(g_setSecondarySlot == 1);
        assert(Get<uint8>(g_setSecondaryTask, 0x34) == 4);
        assert(g_useGunCalls == 0 && g_clearAnimCalls == 0);
        std::free(g_setSecondaryTask);
    }

    // ON, no simplest task, no secondary duck: install
    // without any MakeAbortable.
    ResetFakes();
    {
        Task task(Task::TOGGLE_DUCK_ON);
        assert(task.ProcessPed(Ped()));
        assert(g_getDuckCalls == 1 && g_getDuckArgs[0]);
        assert(g_simplestCalls == 1);
        assert(g_makeAbortableCalls == 0);
        assert(g_duckCtorCalls == 1 && g_setSecondaryCalls == 1);
        std::free(g_setSecondaryTask);
    }

    // ON, simplest task is not a duck (fetched twice) and
    // the secondary duck already has control type 4:
    // do nothing at all.
    ResetFakes();
    MakeFakeTask(g_simplestTask, 999);
    g_simplestResult = g_simplestTask.b;
    Put<uint8>(g_duckSecondary.b, 0x34, 4);
    g_duckSecondaryResult = g_duckSecondary.b;
    {
        Task task(Task::TOGGLE_DUCK_ON);
        assert(task.ProcessPed(Ped()));
        assert(g_simplestCalls == 2);
        assert(g_getDuckCalls == 2);
        assert(g_getDuckArgs[0] && g_getDuckArgs[1]);
        assert(g_abortOtherCalls == 0 && g_setControlCalls == 0);
        assert(g_duckCtorCalls == 0 && g_setSecondaryCalls == 0);
        assert(g_makeAbortableCalls == 0);
    }

    // ON, secondary duck control type != 4 and
    // SetControlType(4) succeeds: abort the simplest duck
    // task via AbortBecauseOfOtherDuck, no install.
    ResetFakes();
    g_simplestResult = g_simplestTask.b;
    Put<uint8>(g_duckSecondary.b, 0x34, 2);
    g_duckSecondaryResult = g_duckSecondary.b;
    g_setControlResult = true;
    {
        Task task(Task::TOGGLE_DUCK_ON);
        assert(task.ProcessPed(Ped()));
        assert(g_getDuckCalls == 3);
        assert(g_abortOtherCalls == 1);
        assert(g_abortOtherThis[0] == g_simplestTask.b);
        assert(g_abortOtherPed == g_ped.b);
        assert(g_setControlCalls == 1);
        assert(g_setControlThis == g_duckSecondary.b);
        assert(g_setControlArg == 4);
        assert(g_duckCtorCalls == 0 && g_setSecondaryCalls == 0);
    }

    // ON, SetControlType(4) fails: also abort the
    // secondary duck and install a fresh one.
    ResetFakes();
    g_simplestResult = g_simplestTask.b;
    Put<uint8>(g_duckSecondary.b, 0x34, 2);
    g_duckSecondaryResult = g_duckSecondary.b;
    g_setControlResult = false;
    {
        Task task(Task::TOGGLE_DUCK_ON);
        assert(task.ProcessPed(Ped()));
        assert(g_getDuckCalls == 4);
        assert(g_abortOtherCalls == 2);
        assert(g_abortOtherThis[0] == g_simplestTask.b);
        assert(g_abortOtherThis[1] == g_duckSecondary.b);
        assert(g_setControlCalls == 1);
        assert(g_duckCtorCalls == 1 && g_setSecondaryCalls == 1);
        assert(g_setSecondarySlot == 1);
        std::free(g_setSecondaryTask);
    }

    // ON, no simplest task but a secondary duck whose
    // SetControlType fails: only the secondary is aborted.
    ResetFakes();
    Put<uint8>(g_duckSecondary.b, 0x34, 0);
    g_duckSecondaryResult = g_duckSecondary.b;
    g_setControlResult = false;
    {
        Task task(Task::TOGGLE_DUCK_ON);
        assert(task.ProcessPed(Ped()));
        assert(g_simplestCalls == 1);
        assert(g_abortOtherCalls == 1);
        assert(g_abortOtherThis[0] == g_duckSecondary.b);
        assert(g_duckCtorCalls == 1 && g_setSecondaryCalls == 1);
        std::free(g_setSecondaryTask);
    }

    std::printf("test_task_simple_duck_toggle: OK\n");
    return 0;
}
