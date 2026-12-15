// Host tests for CTaskComplexWaitForDryWeather
// (source/game/Task/TaskComplexWaitForDryWeather.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the not-yet-reversed bases
// (weak inert stubs exist in tests/collision_stubs.cpp)
// and the rest are strong. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs (malloc/free are the
// real ones; compile with -fno-rtti); the inline
// StandStill vtable is a weak extern in the .cpp and stays
// null here, so its vptr is not asserted. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <new>

#include "game/Task/TaskComplexWaitForDryWeather.h"

namespace {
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

using Self = CTaskComplexWaitForDryWeather;

int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_simpleCtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
uint8 g_saved[64];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

void ResetRecords() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_simpleCtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
}
} // namespace

// --- data globals the .cpp reaches by asm label (strong) -------
extern "C" {
float g_rain asm("_ZN8CWeather4RainE") = 0.0f;
uint8 g_useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs: already reversed in the ledger ----------------
extern "C" __attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
extern "C" __attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
extern "C" __attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}

// --- strong stubs (bases / unmapped) ---------------------------
extern "C" {
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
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
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize error path needs a lying GetTaskType.
class BadTask : public Self {
public:
    int32 GetTaskType() const override { return 999; }
};

// CreateNextSubTask must dispatch virtually to
// CreateFirstSubTask (tail call through vtable slot 11).
class DispatchTask : public Self {
public:
    int firstCalls = 0;
    CPed* firstPed = nullptr;
    CTask* sentinel = nullptr;
    CTask* CreateFirstSubTask(CPed* ped) override {
        ++firstCalls;
        firstPed = ped;
        return sentinel;
    }
};

void CheckStandStill(CTask* task) {
    assert(task != nullptr);
    assert(g_lastAllocSize == 0x28);
    assert(Get<int32>(task, 0x10) == 1000);
    for (int i = 0x14; i < 0x1E; ++i)
        assert(Get<uint8>(task, i) == 0);
    assert(Get<uint8>(task, 0x1E) == 0xAB); // untouched (quirk)
    assert(Get<uint8>(task, 0x1F) == 0xAB); // untouched (quirk)
    assert(Get<uint16>(task, 0x20) == 0); // both bool bytes
    assert(Get<uint8>(task, 0x22) == 0xAB); // untouched (quirk)
    assert(Get<uint8>(task, 0x23) == 0xAB); // untouched (quirk)
    assert(Get<float>(task, 0x24) == 8.0f);
}
} // namespace

int main() {
    g_rain = 0.0f;
    g_useDataFence = 0;
    ResetRecords();
    CPed* ped = reinterpret_cast<CPed*>(static_cast<uintptr_t>(0x1234));

    // Ctor: base ctor only, type 236, no subtask yet.
    alignas(8) char raw[0x18];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self();
    assert(g_baseCtorCalls == 1);
    assert(task->m_pParent == nullptr);
    assert(task->m_pSubTask == nullptr);
    assert(task->GetTaskType() == 236);
    assert(task->ControlSubTask(ped) == nullptr);
    CTask* fakeSub = reinterpret_cast<CTask*>(
        static_cast<uintptr_t>(0x5678));
    task->m_pSubTask = fakeSub;
    assert(task->ControlSubTask(ped) == fakeSub);
    assert(task->ControlSubTask(nullptr) == fakeSub);
    task->m_pSubTask = nullptr;

    // CreateFirstSubTask: inline StandStill(1000, false,
    // false, 8.0f) regardless of the rain; ped unused.
    ResetRecords();
    g_rain = 0.0f;
    CTask* sub = task->CreateFirstSubTask(nullptr);
    assert(g_taskNewCalls == 1 && g_simpleCtorCalls == 1);
    CheckStandStill(sub);
    std::free(sub);

    // CreateNextSubTask below the threshold (and NaN):
    // nullptr, nothing allocated.
    for (float rain : {0.0f, 0.19f, -1.0f,
                       std::numeric_limits<float>::quiet_NaN()}) {
        ResetRecords();
        g_rain = rain;
        assert(task->CreateNextSubTask(ped) == nullptr);
        assert(g_taskNewCalls == 0 && g_simpleCtorCalls == 0);
    }

    // At/above the threshold (equality included, quirk):
    // another StandStill slice.
    for (float rain : {0.2f, 0.21f, 1.0f}) {
        ResetRecords();
        g_rain = rain;
        sub = task->CreateNextSubTask(ped);
        assert(g_taskNewCalls == 1 && g_simpleCtorCalls == 1);
        CheckStandStill(sub);
        std::free(sub);
    }

    // The >= path dispatches virtually to
    // CreateFirstSubTask with the ped forwarded; the <
    // path does not call it.
    {
        DispatchTask dispatch;
        dispatch.sentinel = fakeSub;
        g_rain = 0.5f;
        assert(dispatch.CreateNextSubTask(ped) == fakeSub);
        assert(dispatch.firstCalls == 1);
        assert(dispatch.firstPed == ped);
        g_rain = 0.1f;
        assert(dispatch.CreateNextSubTask(ped) == nullptr);
        assert(dispatch.firstCalls == 1);
    }

    // Clone: fresh 0x18 object, subtask/parent not copied;
    // delete runs the base dtor + operator delete.
    task->m_pSubTask = fakeSub;
    ResetRecords();
    CTask* cloneRaw = task->Clone();
    assert(g_lastAllocSize == 0x18 && g_baseCtorCalls == 1);
    auto* clone = static_cast<Self*>(cloneRaw);
    assert(clone != task);
    assert(clone->GetTaskType() == 236);
    assert(clone->m_pSubTask == nullptr);
    assert(clone->m_pParent == nullptr);
    delete clone;
    assert(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);
    task->m_pSubTask = nullptr;

    // Serialize: only the task type, one fence when enabled.
    ResetRecords();
    g_useDataFence = 1;
    task->Serialize();
    assert(g_savedLen == 4 && g_fenceCalls == 1);
    assert(Get<int32>(g_saved, 0) == 236);
    assert(g_errorCalls == 0);
    ResetRecords();
    g_useDataFence = 0;
    task->Serialize();
    assert(g_savedLen == 4 && g_fenceCalls == 0);
    assert(Get<int32>(g_saved, 0) == 236);

    // A lying GetTaskType writes only the type and errors
    // with (236, actual).
    {
        BadTask bad;
        ResetRecords();
        bad.Serialize();
        assert(g_savedLen == 4);
        assert(Get<int32>(g_saved, 0) == 999);
        assert(g_errorCalls == 1);
        assert(g_errorExpected == 236 && g_errorActual == 999);
    }

    // Dtor: base dtor only.
    ResetRecords();
    task->~Self();
    assert(g_baseDtorCalls == 1);

    std::printf("test_task_complex_wait_for_dry_weather OK\n");
    return 0;
}
