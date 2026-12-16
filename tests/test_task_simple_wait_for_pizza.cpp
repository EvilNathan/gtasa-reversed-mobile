// Host tests for CTaskSimpleWaitForPizza
// (source/game/Task/TaskSimpleWaitForPizza.cpp). The ped
// is never dereferenced; the clock is the stubbed
// CTimer::m_snTimeInMilliseconds global. Stubs for
// already-reversed symbols are weak (attribute in front
// of the out-of-line definition); the not-yet-reversed
// CTaskSimple base stubs (weak inert stubs exist in
// tests/collision_stubs.cpp) and the other unmapped
// externals are strong. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for this class (the
// base-class typeinfo data is provided like the other
// task tests). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskSimpleWaitForPizza.h"

namespace {
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

using Self = CTaskSimpleWaitForPizza;

int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
uint8 g_saved[64];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

void ResetRecords() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_errorExpected = g_errorActual = -1;
}
} // namespace

// --- data globals the .cpp reaches by asm label (strong) --
extern "C" {
uint8 g_useDataFence asm("UseDataFence") = 0;
int32 g_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
char g_taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs: already reversed in the ledger -----------
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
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
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*) {}
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}

// --- strong stubs (unmapped / base) -----------------------
extern "C" {
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    void* null = nullptr;
    std::memcpy(static_cast<char*>(self) + 0x8, &null,
                sizeof(null)); // m_pParent
}
void StubSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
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
    mutable int typeCalls = 0;
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    g_useDataFence = 0;
    ResetRecords();

    // Ctor: base ctor runs, timer zeroed (tail padding
    // untouched, quirk), type 239, wait 2000,
    // MakeAbortable always true.
    alignas(8) char raw[0x20];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self();
    assert(g_baseCtorCalls == 1);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(raw, 0x1A) == 0xAB);
    assert(task->GetTaskType() == 239);
    assert(Self::ms_iPizzaWaitTime == 2000);
    assert(task->MakeAbortable(nullptr, 0, nullptr));
    assert(task->MakeAbortable(nullptr, -5, nullptr));

    // First ProcessPed arms the timer (ped ignored, even
    // nullptr) and keeps waiting; it finishes exactly at
    // start+2000, not before.
    g_timerMs = 10000;
    assert(!task->ProcessPed(nullptr));
    assert(task->m_timer.m_iStartTime == 10000);
    assert(task->m_timer.m_iDuration == 2000);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 0);
    g_timerMs = 11999;
    assert(!task->ProcessPed(nullptr));
    g_timerMs = 12000;
    assert(task->ProcessPed(nullptr));
    // Still finished afterwards; timer not re-armed.
    g_timerMs = 99999;
    assert(task->ProcessPed(nullptr));
    assert(task->m_timer.m_iStartTime == 10000);

    // Stopped timer resumes from now (quirk): the old
    // start is discarded, stopped cleared, and the wait
    // runs a full duration from the resume point.
    task->m_timer.m_bIsStopped = 1;
    g_timerMs = 200000;
    assert(!task->ProcessPed(nullptr));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 200000);
    assert(task->m_timer.m_iDuration == 2000);
    g_timerMs = 201999;
    assert(!task->ProcessPed(nullptr));
    g_timerMs = 202000;
    assert(task->ProcessPed(nullptr));

    // Inactive-but-stopped: armed, then immediately
    // re-armed by the stopped branch in the same call
    // (quirk); stopped ends cleared.
    task->m_timer.m_bIsActive = 0;
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 1;
    task->m_timer.m_iDuration = 5;
    g_timerMs = 300000;
    assert(!task->ProcessPed(nullptr));
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 300000);
    assert(task->m_timer.m_iDuration == 2000);

    // Zero/negative duration finishes at once (unsigned
    // compare, quirk).
    task->m_timer.m_iDuration = 0;
    assert(task->ProcessPed(nullptr));
    task->m_timer.m_iDuration = -1;
    task->m_timer.m_iStartTime = g_timerMs;
    assert(task->ProcessPed(nullptr));

    // Deadline wraps at 2^32: start near the wrap with a
    // 2000 ms duration is not finished just after the
    // clock wraps past zero, only at the wrapped
    // deadline.
    task->m_timer.m_iStartTime = -1000; // 2^32-1000
    task->m_timer.m_iDuration = 2000;
    g_timerMs = 999;
    assert(!task->ProcessPed(nullptr));
    g_timerMs = 1000;
    assert(task->ProcessPed(nullptr));

    // Clone: 0x20 alloc, timer reset instead of copied
    // (quirk); deleting it runs base dtor + operator
    // delete.
    ResetRecords();
    CTask* clone = task->Clone();
    assert(clone != nullptr && clone != task);
    assert(g_taskNewCalls == 1 && g_lastAllocSize == 0x20);
    assert(g_baseCtorCalls == 1);
    Self* cloneSelf = static_cast<Self*>(clone);
    assert(cloneSelf->m_timer.m_iStartTime == 0);
    assert(cloneSelf->m_timer.m_iDuration == 0);
    assert(cloneSelf->m_timer.m_bIsActive == 0);
    assert(cloneSelf->m_timer.m_bIsStopped == 0);
    assert(clone->GetTaskType() == 239);
    delete clone;
    assert(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);

    // Serialize: only the type int is saved (the timer
    // is not, quirk), fence honoured.
    ResetRecords();
    task->Serialize();
    assert(g_fenceCalls == 0 && g_errorCalls == 0);
    assert(g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 239);
    ResetRecords();
    g_useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 1 && g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 239);
    g_useDataFence = 0;

    // Serialize with a lying GetTaskType: the wrong type
    // is saved, then ClassSerializeError(239, 999) after a
    // third GetTaskType call.
    ResetRecords();
    alignas(8) char badRaw[sizeof(BadTask)];
    BadTask* bad = ::new (badRaw) BadTask();
    bad->Serialize();
    assert(g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 999);
    assert(g_errorCalls == 1);
    assert(g_errorExpected == 239 && g_errorActual == 999);
    assert(bad->typeCalls == 3);
    bad->~BadTask();

    // Explicit dtor runs the base dtor once.
    ResetRecords();
    task->~Self();
    assert(g_baseDtorCalls == 1);

    std::printf("test_task_simple_wait_for_pizza: OK\n");
    return 0;
}
