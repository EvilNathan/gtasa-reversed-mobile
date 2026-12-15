// Host tests for CTaskComplexGetUpAndStandStill
// (source/game/Task/TaskComplexGetUpAndStandStill.cpp).
// Recording fakes for every external; the stub for the
// already-reversed _SaveDataToWorkBuffer is weak
// (attribute in front of the out-of-line definition), the
// rest are strong and live only here. No libc/libm/std::
// stubs (malloc/free are the real ones) and no stub for
// this class's own vtable/typeinfo; the GetUp subtask
// vtable is a weak extern in the .cpp and stays null
// here, so that vtable pointer reads as 0x10. The
// base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexGetUpAndStandStill.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

Raw g_ped, g_sub;
void* g_subVtable[16];
int g_subType = 205;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0;
int g_taskComplexCtorCalls = 0, g_taskComplexDtorCalls = 0;
int g_standStillCalls = 0;
void* g_standStillSelf = nullptr;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = -1.0f;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save;

void ResetFakes() {
    g_subType = 205;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = 0;
    g_taskComplexCtorCalls = g_taskComplexDtorCalls = 0;
    g_standStillCalls = 0;
    g_standStillSelf = nullptr;
    g_standStillTime = -1;
    g_standStillA = g_standStillB = true;
    g_standStillRadius = -1.0f;
    g_fenceCalls = g_serializeErrors = 0;
    g_serializeErrorArgs[0] = g_serializeErrorArgs[1] = 0;
    g_save.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexGetUpAndStandStill;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void CheckGetUp(CTask* sub) {
    assert(sub != nullptr);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<uint8>(sub, 0x10) == 0); // m_bHasPedGotUp
    assert(Get<uint8>(sub, 0x11) == 0); // m_bIsFinished
    assert(Get<uint8>(sub, 0x12) == 0xAB); // untouched
    assert(Get<void*>(sub, 0x18) == nullptr); // m_pAnim
}
void CheckStandStill(CTask* sub) {
    assert(sub != nullptr);
    assert(g_standStillCalls == 1);
    assert(g_standStillSelf == sub);
    assert(g_standStillTime == 0);
    assert(!g_standStillA && !g_standStillB);
    assert(g_standStillRadius == 8.0f);
    // The external ctor stub writes nothing, so the
    // poisoned allocation shows through.
    assert(Get<uint8>(sub, 0x10) == 0xAB);
}
} // namespace

// --- globals ------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stub (already reversed) ---------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (not yet reversed) ------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison untouched bytes
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_taskComplexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_taskComplexDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubStandStillCtor(void* self, int32 time, bool a,
                        bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void* self, int32 time, bool a,
                        bool b, float radius) {
    ++g_standStillCalls;
    g_standStillSelf = self;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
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
// Pins Serialize's repeated GetTaskType calls and the
// error path (expected 206, actual from a third call).
struct WrongTypeTask : Task {
    mutable int typeCalls = 0;
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType / dtor.
    ResetFakes();
    {
        Task* task = new Task();
        assert(task->GetTaskType() == 206);
        assert(task->m_pParent == nullptr);
        assert(task->m_pSubTask == nullptr);
        assert(g_taskComplexCtorCalls == 1);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task);
        assert(clone->GetTaskType() == 206);
        assert(clone->m_pSubTask == nullptr);
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[0] == 0x18 &&
               g_allocSizes[1] == 0x18);
        delete clone;
        delete task;
        assert(g_taskComplexDtorCalls == 2);
    }

    // CreateFirstSubTask / CreateSubTask / ControlSubTask.
    ResetFakes();
    {
        Task task;
        assert(task.ControlSubTask(Ped()) == nullptr);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CheckGetUp(sub);
        assert(g_allocSizes.back() == 0x20);
        assert(g_taskSimpleCtorCalls == 1);
        std::free(sub);

        sub = task.CreateSubTask(205);
        CheckGetUp(sub);
        assert(g_allocSizes.back() == 0x20);
        std::free(sub);

        sub = task.CreateSubTask(203);
        CheckStandStill(sub);
        assert(g_allocSizes.back() == 0x28);
        std::free(sub);

        const std::size_t allocs = g_allocSizes.size();
        assert(task.CreateSubTask(206) == nullptr);
        assert(task.CreateSubTask(0) == nullptr);
        assert(task.CreateSubTask(-1) == nullptr);
        assert(g_allocSizes.size() == allocs);

        SetSub(&task);
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
    }

    // CreateNextSubTask: only GetUp + m_bHasPedGotUp
    // continues to stand-still.
    ResetFakes();
    {
        Task task;
        SetSub(&task);
        g_subType = 205;
        Put<uint8>(g_sub.b, 0x10, 0); // not got up: ends
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        assert(g_standStillCalls == 0);

        Put<uint8>(g_sub.b, 0x10, 1); // got up: stand still
        CTask* sub = task.CreateNextSubTask(Ped());
        CheckStandStill(sub);
        assert(g_allocSizes.back() == 0x28);
        std::free(sub);

        // Any non-zero byte counts (raw byte test).
        ResetFakes();
        Task task2;
        SetSub(&task2);
        g_subType = 205;
        Put<uint8>(g_sub.b, 0x10, 0x80);
        sub = task2.CreateNextSubTask(Ped());
        CheckStandStill(sub);
        std::free(sub);

        // m_bIsFinished (+0x11) alone does not continue.
        ResetFakes();
        Task task3;
        SetSub(&task3);
        g_subType = 205;
        Put<uint8>(g_sub.b, 0x10, 0);
        Put<uint8>(g_sub.b, 0x11, 1);
        assert(task3.CreateNextSubTask(Ped()) == nullptr);

        // Non-GetUp subtasks end the task even with the
        // byte set (including stand-still itself, 203).
        for (int32 type : {203, 206, 0, -1}) {
            ResetFakes();
            Task t;
            SetSub(&t);
            g_subType = type;
            Put<uint8>(g_sub.b, 0x10, 1);
            assert(t.CreateNextSubTask(Ped()) == nullptr);
            assert(g_standStillCalls == 0);
        }
    }

    // Serialize: only the type, fence honoured.
    ResetFakes();
    {
        Task task;
        useDataFence = 0;
        task.Serialize();
        assert(g_fenceCalls == 0);
        assert(g_save.size() == 4);
        assert(Get<int32>(g_save.data(), 0) == 206);
        assert(g_serializeErrors == 0);

        ResetFakes();
        useDataFence = 1;
        task.Serialize();
        assert(g_fenceCalls == 1);
        assert(g_save.size() == 4);
        assert(Get<int32>(g_save.data(), 0) == 206);
        assert(g_serializeErrors == 0);
        useDataFence = 0;
    }

    // Serialize error path: type saved first, then
    // ClassSerializeError(206, actual); GetTaskType is
    // called three times in total.
    ResetFakes();
    {
        WrongTypeTask task;
        task.Serialize();
        assert(task.typeCalls == 3);
        assert(g_save.size() == 4);
        assert(Get<int32>(g_save.data(), 0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 206);
        assert(g_serializeErrorArgs[1] == 999);
    }

    std::printf("all tests passed\n");
    return 0;
}
