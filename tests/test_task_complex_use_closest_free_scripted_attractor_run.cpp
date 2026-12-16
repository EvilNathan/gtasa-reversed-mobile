// Host tests for
// CTaskComplexUseClosestFreeScriptedAttractorRun
// (source/game/Task/
// TaskComplexUseClosestFreeScriptedAttractorRun.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable/typeinfo
// stubs for this class; the base class typeinfos are
// provided inert like the other task tests. The vptr is
// never asserted. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexUseClosestFreeScriptedAttractorRun.h"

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
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}

using Self = CTaskComplexUseClosestFreeScriptedAttractorRun;

std::vector<std::size_t> g_allocSizes;
int g_parentCtorCalls = 0, g_parentDtorCalls = 0;
bool g_parentCtorArg = true;
int g_taskDeleteCalls = 0;
int g_fenceCalls = 0, g_saveCalls = 0, g_errorCalls = 0;
int32 g_savedValue = 0, g_savedSize = 0;
int32 g_errorExpected = 0, g_errorActual = 0;

void Reset() {
    g_allocSizes.clear();
    g_parentCtorCalls = g_parentDtorCalls = 0;
    g_parentCtorArg = true;
    g_taskDeleteCalls = 0;
    g_fenceCalls = g_saveCalls = g_errorCalls = 0;
    g_savedValue = g_savedSize = 0;
    g_errorExpected = g_errorActual = 0;
    useDataFence = 0;
}
} // namespace

// --- globals ---------------------------------------------------
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char parentTypeInfo[32]
    asm("_ZTI43CTaskComplexUseClosestFreeScriptedAttractor");
uint8 useDataFence asm("UseDataFence") = 0;

// --- weak stubs (already reversed) ------------------------------
// Parent ctor: bool ignored, m_iMoveState starts at 4
// (its own quirk, pinned by the parent test).
__attribute__((weak)) void StubParentCtor(void* self, bool arg)
    asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb");
__attribute__((weak)) void StubParentCtor(void* self, bool arg) {
    ++g_parentCtorCalls;
    g_parentCtorArg = arg;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, 4);
}
__attribute__((weak)) void StubParentDtor(void*)
    asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorD2Ev");
__attribute__((weak)) void StubParentDtor(void*) {
    ++g_parentDtorCalls;
}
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
__attribute__((weak)) void* StubControl(void* self, void*) {
    return *reinterpret_cast<void**>(
        static_cast<char*>(self) + 0x10);
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    ++g_saveCalls;
    g_savedSize = size;
    g_savedValue = *static_cast<int32*>(data);
}

// --- strong stubs (not reversed yet) ----------------------------
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xCC, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
// Inherited vtable slots (bodies not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return *reinterpret_cast<void* const*>(
        static_cast<const char*>(self) + 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}

namespace {
struct WrongType : Self {
    mutable int typeCalls = 0;
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor: parent C2(false), then m_iMoveState = 6.
    Reset();
    {
        Self task;
        CHECK(g_parentCtorCalls == 1);
        CHECK(g_parentCtorArg == false);
        CHECK(task.m_iMoveState == 6);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 261);
    }
    CHECK(g_parentDtorCalls == 1);

    // Clone: fresh 0x20 copy; `this` never read, so a
    // changed move state and the subtask are not copied.
    Reset();
    {
        Self task;
        task.m_iMoveState = 99;
        task.m_pSubTask =
            reinterpret_cast<CTask*>(static_cast<void*>(&task));
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 &&
              g_allocSizes[0] == 0x20);
        CHECK(g_parentCtorArg == false);
        CHECK(static_cast<Self*>(clone)->m_iMoveState == 6);
        CHECK(static_cast<Self*>(clone)->m_pSubTask ==
              nullptr);
        CHECK(clone->GetTaskType() == 261);
        delete clone; // D0: parent D2 + CTask::operator delete
        CHECK(g_taskDeleteCalls == 1);
        CHECK(g_parentDtorCalls == 1);
    }

    // Serialize: saves the task type, fence honoured, error
    // only when the virtual type differs from 261 (and the
    // error path calls GetTaskType a third time).
    Reset();
    {
        Self task;
        task.Serialize();
        CHECK(g_saveCalls == 1 && g_savedSize == 4);
        CHECK(g_savedValue == 261);
        CHECK(g_fenceCalls == 0 && g_errorCalls == 0);
        useDataFence = 1;
        task.Serialize();
        CHECK(g_fenceCalls == 1 && g_saveCalls == 2);
        WrongType wrong;
        wrong.Serialize();
        CHECK(g_savedValue == 999);
        CHECK(wrong.typeCalls == 3);
        CHECK(g_errorCalls == 1 && g_errorExpected == 261 &&
              g_errorActual == 999);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
