// Host tests for CTaskComplexUseScriptedAttractor
// (source/game/Task/TaskComplexUseScriptedAttractor.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), base-class stubs are strong
// because tests/collision_stubs.cpp carries weak inert
// ones. No libc/libm/std:: or subtask vtable stubs (the
// inline-constructed CTaskComplexUseSequence vtable is a
// weak extern in the .cpp and stays null here); the
// base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexUseScriptedAttractor.h"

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

using Self = CTaskComplexUseScriptedAttractor;

Raw g_ped, g_attractor, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_taskDeleteCalls = 0;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPedAttractor* Attractor() {
    return reinterpret_cast<CPedAttractor*>(g_attractor.b);
}
} // namespace

// --- globals ---------------------------------------------------
// Strong definitions override the weak inert ones in
// tests/collision_stubs.cpp.
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
alignas(8) char msEffects[64 * 0x40]
    asm("_ZN18CScripted2dEffects10ms_effectsE");
int32 msEffectSequenceTaskIDs[64]
    asm("_ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE");
alignas(8) char msTaskSequence[64 * 0x70]
    asm("_ZN14CTaskSequences15ms_taskSequenceE");

namespace {
int32 RefCount(int32 id) {
    return Get<int32>(msTaskSequence, id * 0x70 + 0x6C);
}
void SetEffect(const void* effect) {
    Put<const void*>(g_attractor.b, 0x8, effect);
}
void Reset() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_taskDeleteCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_attractor.b, 0, sizeof(g_attractor.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(msEffects, 0, sizeof(msEffects));
    std::memset(msTaskSequence, 0, sizeof(msTaskSequence));
    for (int i = 0; i < 64; ++i)
        msEffectSequenceTaskIDs[i] = 1000 + i;
}
} // namespace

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
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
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

int main() {
    // Ctor / type / clone / delete / next / control.
    Reset();
    {
        Self task(Attractor());
        CHECK(g_complexCtorCalls == 1);
        CHECK(task.m_pPedAttractor == Attractor());
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 249);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        CHECK(static_cast<Self*>(clone)->m_pPedAttractor ==
              Attractor());
        delete clone;
        CHECK(g_complexDtorCalls == 1);
        CHECK(g_taskDeleteCalls == 1);
    }
    CHECK(g_complexDtorCalls == 2);

    // CreateFirst hit at slot 0: UseSequence subtask with
    // m_id from ms_effectSequenceTaskIDs, progress 0/-1/0,
    // refcount of that sequence bumped only.
    Reset();
    {
        msEffectSequenceTaskIDs[0] = 7;
        Put<int32>(msTaskSequence, 7 * 0x70 + 0x6C, 41);
        SetEffect(msEffects);
        Self task(Attractor());
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        CHECK(Get<void*>(sub, 0x8) == nullptr);
        CHECK(Get<void*>(sub, 0x10) == nullptr);
        CHECK(Get<int32>(sub, 0x18) == 7);
        CHECK(Get<int32>(sub, 0x1C) == 0);
        CHECK(Get<int32>(sub, 0x20) == -1);
        CHECK(Get<int32>(sub, 0x24) == 0);
        CHECK(RefCount(7) == 42);
        CHECK(RefCount(0) == 0);
        CHECK(RefCount(8) == 0);
        std::free(sub);
    }

    // Hit at the last slot (63) with task id 63 and id 0.
    Reset();
    {
        msEffectSequenceTaskIDs[63] = 63;
        msEffectSequenceTaskIDs[1] = 0;
        SetEffect(msEffects + 63 * 0x40);
        Self task(Attractor());
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK(Get<int32>(sub, 0x18) == 63);
        CHECK(RefCount(63) == 1);
        std::free(sub);
        SetEffect(msEffects + 0x40);
        sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK(Get<int32>(sub, 0x18) == 0);
        CHECK(RefCount(0) == 1);
        std::free(sub);
    }

    // Misses: between slots, one past the end, before the
    // array, and a null effect all return nullptr with no
    // allocation and no refcount change.
    const void* misses[] = {
        msEffects + 0x20,
        msEffects + 64 * 0x40,
        msEffects - 0x40,
        nullptr,
    };
    for (const void* effect : misses) {
        Reset();
        SetEffect(effect);
        Self task(Attractor());
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_allocSizes.empty());
        for (int i = 0; i < 64; ++i)
            CHECK(RefCount(i) == 0);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
