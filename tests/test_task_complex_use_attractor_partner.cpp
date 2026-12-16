// Host tests for CTaskComplexUseAttractorPartner
// (source/game/Task/TaskComplexUseAttractorPartner.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the not-yet-reversed base symbols are
// strong so they win over the weak inert stubs in
// tests/collision_stubs.cpp. No libc/libm/std::/global
// new/delete or vtable stubs for this class; the base
// class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexUseAttractorPartner.h"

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

using Self = CTaskComplexUseAttractorPartner;

CScriptedEffectPair g_pair;
std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_taskDeleteCalls = 0, g_useSequenceCtorCalls = 0;
int32 g_useSequenceId = -999;

void Reset() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_taskDeleteCalls = g_useSequenceCtorCalls = 0;
    g_useSequenceId = -999;
    std::memset(&g_pair, 0, sizeof(g_pair));
    // Distinct values per field so a swapped selection
    // (waiting vs partner, side 1 vs side 2) fails.
    g_pair.m_iWaitingTask1 = 11;
    g_pair.m_iWaitingTask2 = 22;
    g_pair.m_iPartnerTask1 = 33;
    g_pair.m_iPartnerTask2 = 44;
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
// CTaskComplexUseSequence ctor (reversed): records the id
// and writes the fields its real body writes (m_id +0x18,
// m_iProgress1 0, m_iProgress2 -1, m_iRepeatProgress 0);
// the refcount bump lives in that class, not here.
__attribute__((weak)) void StubUseSequenceCtor(void* self,
                                               int32 id)
    asm("_ZN23CTaskComplexUseSequenceC1Ei");
__attribute__((weak)) void StubUseSequenceCtor(void* self,
                                               int32 id) {
    ++g_useSequenceCtorCalls;
    g_useSequenceId = id;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, id);
    Put<int32>(self, 0x1C, 0);
    Put<int32>(self, 0x20, -1);
    Put<int32>(self, 0x24, 0);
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
    // Ctor / type / clone copies both fields, padding kept.
    Reset();
    {
        Self task(true, &g_pair);
        CHECK(g_complexCtorCalls == 1);
        CHECK(task.m_bIsLeader);
        CHECK(task.m_pCurrentPair == &g_pair);
        CHECK(task.GetTaskType() == 247);
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        auto* c = static_cast<Self*>(clone);
        CHECK(c->m_bIsLeader);
        CHECK(c->m_pCurrentPair == &g_pair);
        CHECK(c->m_pParent == nullptr && c->m_pSubTask == nullptr);
        // Padding +0x19..+0x1F never written (alloc was 0xCC).
        for (int i = 0x19; i < 0x20; ++i)
            CHECK(Get<uint8>(clone, i) == 0xCC);
        delete clone;
        CHECK(g_taskDeleteCalls == 1);
        CHECK(g_complexDtorCalls == 1); // clone's base dtor
    }
    CHECK(g_complexDtorCalls == 2); // + task's own

    // Non-leader clone keeps false / null pair.
    Reset();
    {
        Self task(false, nullptr);
        CHECK(!task.m_bIsLeader && task.m_pCurrentPair == nullptr);
        auto* c = static_cast<Self*>(task.Clone());
        CHECK(!c->m_bIsLeader && c->m_pCurrentPair == nullptr);
        delete c;
    }

    // CreateFirstSubTask: leader -> partner task 1,
    // partner -> partner task 2, as CTaskComplexUseSequence
    // (crossed vs the waiting-task numbering, TERAMATI).
    Reset();
    {
        Self leader(true, &g_pair);
        CTask* sub = leader.CreateFirstSubTask(nullptr);
        CHECK(sub != nullptr);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        CHECK(g_useSequenceCtorCalls == 1 && g_useSequenceId == 33);
        CHECK(Get<int32>(sub, 0x18) == 33);
        CHECK(Get<int32>(sub, 0x1C) == 0);
        CHECK(Get<int32>(sub, 0x20) == -1);
        CHECK(Get<int32>(sub, 0x24) == 0);
        std::free(sub);

        Self partner(false, &g_pair);
        sub = partner.CreateFirstSubTask(nullptr);
        CHECK(g_useSequenceCtorCalls == 2 && g_useSequenceId == 44);
        CHECK(Get<int32>(sub, 0x18) == 44);
        std::free(sub);
    }

    // CreateNextSubTask always nullptr; ControlSubTask
    // returns m_pSubTask unchanged (even when null).
    Reset();
    {
        Self task(true, &g_pair);
        CHECK(task.CreateNextSubTask(nullptr) == nullptr);
        CHECK(task.ControlSubTask(nullptr) == nullptr);
        CTask* sentinel = reinterpret_cast<CTask*>(0x1234);
        task.m_pSubTask = sentinel;
        CHECK(task.ControlSubTask(nullptr) == sentinel);
        CHECK(task.CreateNextSubTask(nullptr) == nullptr);
        task.m_pSubTask = nullptr;
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
