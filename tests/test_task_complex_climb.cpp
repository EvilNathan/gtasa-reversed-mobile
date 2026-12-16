// Host tests for CTaskComplexClimb
// (source/game/Task/TaskComplexClimb.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition),
// the CTaskComplex base slots and the unmapped save helpers
// are strong fakes (they override the weak inert stubs in
// collision_stubs.cpp). No libc/libm/std:: or vtable/typeinfo
// stubs for this class (base typeinfo is weak); malloc/free
// are the real libc ones. No vptr is asserted. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexClimb.h"

#define CHECK(x)                                                     \
    do {                                                             \
        if (!(x)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x);  \
            std::exit(1);                                            \
        }                                                            \
    } while (0)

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

Raw g_taskBuf;
std::vector<std::size_t> g_allocSizes;
int g_taskDeleteCalls = 0;
int g_jumpCtorCalls = 0;
int32 g_jumpCtorArg = -99;
int g_jumpDtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
std::vector<char> g_save;

void ResetFakes() {
    g_allocSizes.clear();
    g_taskDeleteCalls = 0;
    g_jumpCtorCalls = 0;
    g_jumpCtorArg = -99;
    g_jumpDtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = -1;
    g_save.clear();
    std::memset(g_taskBuf.b, 0xAA, sizeof(g_taskBuf.b));
}
using Task = CTaskComplexClimb;

// Pins Serialize's repeated virtual GetTaskType calls:
// each call returns the next value.
struct OddTypeTask : Task {
    mutable int calls = 0;
    int32 GetTaskType() const override {
        return 999 - calls++;
    }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
__attribute__((weak)) char jumpTypeInfo[32]
    asm("_ZTI16CTaskComplexJump");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// Mirrors the reversed ctor's field writes (base fields,
// m_nForceClimb, m_bUsePlayerLaunchForce=false; the padding
// 0x1D..0x1F is left alone).
__attribute__((weak)) void StubJumpCtor(void* self, int32 arg)
    asm("_ZN16CTaskComplexJumpC2Ei");
__attribute__((weak)) void StubJumpCtor(void* self, int32 arg) {
    ++g_jumpCtorCalls;
    g_jumpCtorArg = arg;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, arg);
    Put<uint8>(self, 0x1C, 0);
}
__attribute__((weak)) void StubJumpDtor(void*)
    asm("_ZN16CTaskComplexJumpD2Ev");
__attribute__((weak)) void StubJumpDtor(void*) {
    ++g_jumpDtorCalls;
}
__attribute__((weak)) bool StubJumpAbort(void*, void*, int32,
                                         const void*)
    asm("_ZN16CTaskComplexJump13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubJumpAbort(void*, void*, int32,
                                         const void*) {
    return false;
}
__attribute__((weak)) void* StubJumpNext(void*, void*)
    asm("_ZN16CTaskComplexJump17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubJumpNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubJumpFirst(void*, void*)
    asm("_ZN16CTaskComplexJump18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubJumpFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubJumpControl(void*, void*)
    asm("_ZN16CTaskComplexJump14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubJumpControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong fakes (base slots / unmapped save helpers) ----------
extern "C" {
void* FakeGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* FakeGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool FakeIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool FakeIsSimple(const void*) { return false; }
void FakeSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void FakeSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void FakeFence() asm("_Z12AddDataFencev");
void FakeFence() { ++g_fenceCalls; }
void FakeSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void FakeSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    // Ctor: inline CTaskComplexJump(1), nothing else; the
    // base padding stays poisoned (quirk).
    ResetFakes();
    {
        auto* task = ::new (g_taskBuf.b) Task();
        CHECK(g_jumpCtorCalls == 1 && g_jumpCtorArg == 1);
        CHECK(task->m_pParent == nullptr);
        CHECK(task->m_pSubTask == nullptr);
        CHECK(task->m_nForceClimb == 1);
        CHECK(task->m_bUsePlayerLaunchForce == false);
        CHECK(Get<uint8>(task, 0x1D) == 0xAA);
        CHECK(Get<uint8>(task, 0x1E) == 0xAA);
        CHECK(Get<uint8>(task, 0x1F) == 0xAA);
        CHECK(task->GetTaskType() == 267);
        const CTask* base = task;
        CHECK(base->GetTaskType() == 267);
        CHECK(!task->IsSimpleTask());
        task->~Task();
        CHECK(g_jumpDtorCalls == 1);
        CHECK(g_taskDeleteCalls == 0);
    }

    // Clone: a fresh task, not a copy — modified force flag,
    // launch flag, parent and subtask are all dropped
    // (quirk). Deleting it runs the base dtor and
    // CTask::operator delete (the D0 path).
    ResetFakes();
    {
        auto* task = ::new (g_taskBuf.b) Task();
        task->m_nForceClimb = -1;
        task->m_bUsePlayerLaunchForce = true;
        task->m_pParent = reinterpret_cast<CTask*>(g_taskBuf.b);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_taskBuf.b);
        CTask* cloned = task->Clone();
        CHECK(cloned != nullptr && cloned != task);
        CHECK(g_allocSizes.size() == 1 &&
              g_allocSizes[0] == 0x20);
        CHECK(g_jumpCtorCalls == 2 && g_jumpCtorArg == 1);
        auto* clone = static_cast<Task*>(cloned);
        CHECK(clone->GetTaskType() == 267);
        CHECK(clone->m_nForceClimb == 1);
        CHECK(clone->m_bUsePlayerLaunchForce == false);
        CHECK(clone->m_pParent == nullptr);
        CHECK(clone->m_pSubTask == nullptr);
        delete cloned;
        CHECK(g_jumpDtorCalls == 1);
        CHECK(g_taskDeleteCalls == 1);
        task->~Task();
        CHECK(g_jumpDtorCalls == 2);
    }

    // Serialize: only the type, fence honoured, and
    // m_nForceClimb is not saved even when modified (quirk).
    ResetFakes();
    {
        Task task;
        task.m_nForceClimb = -1;
        task.Serialize();
        CHECK(g_fenceCalls == 0 && g_serializeErrors == 0);
        CHECK(g_save.size() == sizeof(int32));
        int32 saved;
        std::memcpy(&saved, g_save.data(), sizeof(saved));
        CHECK(saved == 267);

        g_save.clear();
        useDataFence = 1;
        task.Serialize();
        CHECK(g_fenceCalls == 1 && g_serializeErrors == 0);
        CHECK(g_save.size() == sizeof(int32));
        std::memcpy(&saved, g_save.data(), sizeof(saved));
        CHECK(saved == 267);
        useDataFence = 0;
    }
    ResetFakes();
    {
        // Virtual GetTaskType is called three times on the
        // error path: saved value, compare, error argument.
        OddTypeTask task;
        task.Serialize();
        int32 saved;
        std::memcpy(&saved, g_save.data(), sizeof(saved));
        CHECK(saved == 999);
        CHECK(task.calls == 3);
        CHECK(g_serializeErrors == 1);
        CHECK(g_errorExpected == 267 && g_errorActual == 997);
    }

    std::printf("all tests passed\n");
    return 0;
}
