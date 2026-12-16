// Host tests for
// CTaskComplexUseClosestFreeScriptedAttractorSprint
// (source/game/Task/
// TaskComplexUseClosestFreeScriptedAttractorSprint.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and
// live only here. No libc/libm/std::/global new/delete or
// vtable/typeinfo stubs for this class; the base-class
// typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexUseClosestFreeScriptedAttractorSprint.h"

extern uint8 useDataFence;

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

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

using Self = CTaskComplexUseClosestFreeScriptedAttractorSprint;

std::vector<std::size_t> g_allocSizes;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
bool g_baseCtorBool = true;
int g_taskDeleteCalls = 0;
int g_fenceCalls = 0, g_saveCalls = 0, g_errorCalls = 0;
int32 g_savedValue = 0, g_savedSize = 0;
int32 g_errorExpected = 0, g_errorActual = 0;

void Reset() {
    g_allocSizes.clear();
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseCtorBool = true;
    g_taskDeleteCalls = 0;
    g_fenceCalls = g_saveCalls = g_errorCalls = 0;
    g_savedValue = g_savedSize = 0;
    g_errorExpected = g_errorActual = 0;
    useDataFence = 0;
}
} // namespace

// --- globals ---------------------------------------------------
char baseTypeInfo[32] asm(
    "_ZTI43CTaskComplexUseClosestFreeScriptedAttractor");
uint8 useDataFence asm("UseDataFence") = 0;

// --- weak stubs (already reversed) ------------------------------
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xCC, size);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
// Base ctor as reversed: bool ignored, m_iMoveState = 4,
// parent/subtask null. The pad at 0x1C stays untouched.
__attribute__((weak)) void StubBaseCtor(void* self, bool b)
    asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb");
__attribute__((weak)) void StubBaseCtor(void* self, bool b) {
    ++g_baseCtorCalls;
    g_baseCtorBool = b;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, 4);
}
__attribute__((weak)) void StubBaseDtor(void*)
    asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorD2Ev");
__attribute__((weak)) void StubBaseDtor(void*) {
    ++g_baseDtorCalls;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    ++g_saveCalls;
    g_savedSize = size;
    g_savedValue = *static_cast<int32*>(data);
}
// Inherited vtable slots (bodies reversed elsewhere).
__attribute__((weak)) void* StubCreateNext(void*, void*)
    asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractor17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubCreateFirst(void*, void*)
    asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractor18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubControl(void*, void*)
    asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractor14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) {
    return false;
}
__attribute__((weak)) void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
__attribute__((weak)) void StubSetSubTask(void*, void*) {}
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                              const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                              const void*) {
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}

// --- strong stubs (not reversed yet) -----------------------------
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}

namespace {
struct WrongType : Self {
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor: base(false) then m_iMoveState overwritten to 7.
    // (Pad at 0x1C is untouched in the original Clone
    // disassembly, but the host compiler may zero padding,
    // so it is not asserted here.)
    Reset();
    {
        alignas(8) char raw[0x20];
        std::memset(raw, 0xCC, sizeof(raw));
        Self* task = ::new (raw) Self;
        CHECK(g_baseCtorCalls == 1 && g_baseCtorBool == false);
        CHECK(task->m_iMoveState == 7);
        CHECK(task->GetTaskType() == 262);
        task->~Self();
        CHECK(g_baseDtorCalls == 1);
    }

    // Clone always sprints, even from a mutated source
    // (quirk); deleting the clone runs base D2 + operator
    // delete exactly once (D0).
    Reset();
    {
        Self task;
        task.m_iMoveState = 99;
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        CHECK(static_cast<Self*>(clone)->m_iMoveState == 7);
        CHECK(clone->GetTaskType() == 262);
        const int dtorsBefore = g_baseDtorCalls;
        delete clone;
        CHECK(g_baseDtorCalls == dtorsBefore + 1);
        CHECK(g_taskDeleteCalls == 1);
    }

    // Serialize: saves 262, fence honoured, error only when
    // the virtual type differs from 262.
    Reset();
    {
        Self task;
        task.Serialize();
        CHECK(g_saveCalls == 1 && g_savedSize == 4);
        CHECK(g_savedValue == 262);
        CHECK(g_fenceCalls == 0 && g_errorCalls == 0);
        useDataFence = 1;
        task.Serialize();
        CHECK(g_fenceCalls == 1 && g_saveCalls == 2);
        WrongType wrong;
        wrong.Serialize();
        CHECK(g_savedValue == 999);
        CHECK(g_errorCalls == 1 && g_errorExpected == 262 &&
              g_errorActual == 999);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
