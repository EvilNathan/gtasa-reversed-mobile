// Host tests for CTaskComplexWaitAtAttractor
// (source/game/Task/TaskComplexWaitAtAttractor.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the not-yet-reversed base class (CTaskComplex/CTaskSimple,
// weak inert in tests/collision_stubs.cpp) is strong and lives
// only here. No libc/libm/std:: or subtask vtable stubs (the
// inline-constructed stand-still vtable is a weak extern in
// the .cpp and stays null here); the base-class typeinfo is
// provided like the other task tests. Vtable pointers are not
// asserted.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexWaitAtAttractor.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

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

using Self = CTaskComplexWaitAtAttractor;

Raw g_ped, g_attractor, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_simpleCtorCalls = 0, g_taskDeleteCalls = 0;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPedAttractor* Attractor() {
    return reinterpret_cast<CPedAttractor*>(g_attractor.b);
}

void Reset() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_simpleCtorCalls = g_taskDeleteCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_attractor.b, 0, sizeof(g_attractor.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
}
} // namespace

// --- globals ---------------------------------------------------
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");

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
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}

// --- strong stubs (base not reversed yet) -----------------------
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
// Inherited vtable slots (bodies not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}

int main() {
    // Ctor / type / clone / delete.
    Reset();
    {
        Self task(Attractor(), 3);
        CHECK(g_complexCtorCalls == 1);
        CHECK(task.m_pAttractor == Attractor());
        CHECK(task.m_iSlot == 3);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 234);

        CTask* cloneBase = task.Clone();
        CHECK(cloneBase != nullptr);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x28);
        CHECK(g_complexCtorCalls == 2);
        Self* clone = static_cast<Self*>(cloneBase);
        CHECK(clone->m_pAttractor == Attractor());
        CHECK(clone->m_iSlot == 3);
        CHECK(clone->m_pSubTask == nullptr);
        CHECK(clone->GetTaskType() == 234);
        delete cloneBase;
        CHECK(g_complexDtorCalls == 1);
        CHECK(g_taskDeleteCalls == 1);
    }
    CHECK(g_complexDtorCalls == 2);

    // Negative slot (GetQueueSlot can return -1) is stored
    // verbatim; null attractor is accepted.
    Reset();
    {
        Self task(nullptr, -1);
        CHECK(task.m_pAttractor == nullptr);
        CHECK(task.m_iSlot == -1);
        CTask* cloneBase = task.Clone();
        Self* clone = static_cast<Self*>(cloneBase);
        CHECK(clone->m_pAttractor == nullptr);
        CHECK(clone->m_iSlot == -1);
        delete cloneBase;
    }

    // CreateFirstSubTask: fixed inline stand-still, ped /
    // attractor / slot ignored (quirk). Allocation is filled
    // with 0xCC first, so every field below was written.
    Reset();
    {
        Self task(Attractor(), 7);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(first != nullptr);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x28);
        CHECK(g_simpleCtorCalls == 1);
        CHECK(Get<int32>(first, 0x10) == 10000); // m_iDuration
        CHECK(Get<uint64>(first, 0x14) == 0);    // timer start/dur
        CHECK(Get<uint16>(first, 0x1C) == 0);    // timer flags
        // m_bForever/m_bTillStopped zeroed with one strh; the
        // padding +0x22..23 keeps the allocation contents.
        CHECK(Get<uint16>(first, 0x20) == 0);
        CHECK(Get<uint16>(first, 0x22) == 0xCCCC);
        CHECK(Get<float>(first, 0x24) == 8.0f); // idle blend
        CHECK(Get<void*>(first, 0x8) == nullptr);
        CTask::operator delete(first);
        CHECK(g_taskDeleteCalls == 1);

        // Same result with a null ped and different slot:
        // nothing about the wait depends on them.
        Self other(nullptr, -1);
        CTask* again = other.CreateFirstSubTask(nullptr);
        CHECK(again != nullptr);
        CHECK(Get<int32>(again, 0x10) == 10000);
        CHECK(Get<float>(again, 0x24) == 8.0f);
        CTask::operator delete(again);
    }

    // CreateNextSubTask always nullptr, even with a null ped.
    Reset();
    {
        Self task(Attractor(), 0);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(task.CreateNextSubTask(nullptr) == nullptr);
        CHECK(g_allocSizes.empty());
    }

    // ControlSubTask returns the current subtask verbatim.
    Reset();
    {
        Self task(Attractor(), 0);
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task.ControlSubTask(nullptr) ==
              reinterpret_cast<CTask*>(g_sub.b));
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
