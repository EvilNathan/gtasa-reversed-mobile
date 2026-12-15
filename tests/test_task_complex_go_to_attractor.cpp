// Host tests for CTaskComplexGoToAttractor
// (source/game/Task/TaskComplexGoToAttractor.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the rest are strong and live only here
// (base-class stubs are strong because
// tests/collision_stubs.cpp carries weak inert ones). No
// libc/libm/std:: or subtask vtable stubs (the inline-
// constructed subtask vtables are weak externs in the .cpp
// and stay null here); the base-class typeinfo is provided
// like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexGoToAttractor.h"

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
    alignas(8) char b[0x1000];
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

using Self = CTaskComplexGoToAttractor;

Raw g_ped, g_matrix, g_attractor, g_sub, g_manager, g_head;
void* g_attractorVtable[4];
void* g_subVtable[16];
int32 g_attractorType = 1;
int g_getTypeCalls = 0;
int g_abortCalls = 0;
void* g_abortPed = nullptr;
int32 g_abortPriority = -1;
const void* g_abortEvent = nullptr;
bool g_abortResult = true;

int32 FakeGetType(const void*) {
    ++g_getTypeCalls;
    return g_attractorType;
}
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_abortCalls;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return g_abortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_taskDeleteCalls = 0, g_sequenceCtorCalls = 0;
int g_broadcastCalls = 0, g_headCalls = 0, g_findZCalls = 0;
int g_standStillCalls = 0, g_animCtorCalls = 0;
void* g_broadcastManager = nullptr;
void* g_broadcastPed = nullptr;
void* g_broadcastAttractor = nullptr;
void* g_headReturn = nullptr;
CVector* g_findZPos = nullptr;
float g_findZZ = 99.0f;
void* g_addedTo[4] = {};
void* g_addedTask[4] = {};
int g_addCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0.0f;
bool g_animHold = true;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPedAttractor* Attractor() {
    return reinterpret_cast<CPedAttractor*>(g_attractor.b);
}

void Reset() {
    g_allocSizes.clear();
    g_getTypeCalls = g_abortCalls = 0;
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_taskDeleteCalls = g_sequenceCtorCalls = 0;
    g_broadcastCalls = g_headCalls = g_findZCalls = 0;
    g_standStillCalls = g_animCtorCalls = g_addCalls = 0;
    g_attractorType = 1;
    g_abortResult = true;
    g_headReturn = nullptr;
    g_findZPos = nullptr;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_attractor.b, 0, sizeof(g_attractor.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_attractorVtable, 0, sizeof(g_attractorVtable));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_attractorVtable[0] = reinterpret_cast<void*>(&FakeGetType);
    Put<void*>(g_attractor.b, 0, g_attractorVtable);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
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
__attribute__((weak)) void StubSequenceCtor(void*)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void*) {
    ++g_sequenceCtorCalls;
}
__attribute__((weak)) bool StubAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) bool StubAddTask(void* self, void* task) {
    if (g_addCalls < 4) {
        g_addedTo[g_addCalls] = self;
        g_addedTask[g_addCalls] = task;
    }
    ++g_addCalls;
    return true;
}
__attribute__((weak)) bool StubBroadcast(void* manager, void* ped,
                                         void* attractor)
    asm("_ZN20CPedAttractorManager16BroadcastArrivalEP4CPed"
        "P13CPedAttractor");
__attribute__((weak)) bool StubBroadcast(void* manager, void* ped,
                                         void* attractor) {
    ++g_broadcastCalls;
    g_broadcastManager = manager;
    g_broadcastPed = ped;
    g_broadcastAttractor = attractor;
    return true;
}
__attribute__((weak)) void* StubHead(const void*)
    asm("_ZNK13CPedAttractor14GetHeadOfQueueEv");
__attribute__((weak)) void* StubHead(const void*) {
    ++g_headCalls;
    return g_headReturn;
}
__attribute__((weak)) void StubAnimCtor(void*, bool hold)
    asm("_ZN15CTaskSimpleAnimC2Eb");
__attribute__((weak)) void StubAnimCtor(void*, bool hold) {
    ++g_animCtorCalls;
    g_animHold = hold;
}

// --- strong stubs (not reversed yet) ----------------------------
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void* StubManager() asm("_Z22GetPedAttractorManagerv");
void* StubManager() { return g_manager.b; }
void StubFindZ(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void StubFindZ(CVector* pos) {
    ++g_findZCalls;
    g_findZPos = pos;
    pos->z = g_findZZ;
}
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}

int main() {
    // Ctor / type / clone / delete.
    Reset();
    {
        Self task(Attractor(), CVector(1.0f, 2.0f, 3.0f), 0.5f,
                  7.0f, 3, 4);
        CHECK(g_complexCtorCalls == 1);
        CHECK(task.m_pAttractor == Attractor());
        CHECK(task.m_vAttractPos.x == 1.0f);
        CHECK(task.m_vAttractPos.y == 2.0f);
        CHECK(task.m_vAttractPos.z == 3.0f);
        CHECK(task.m_fAttractHeading == 0.5f);
        CHECK(task.m_fAttractTime == 7.0f);
        CHECK(task.m_iSlot == 3);
        CHECK(task.m_iMoveState == 4);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 915);

        CTask* cloneBase = task.Clone();
        CHECK(cloneBase != nullptr);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x40);
        Self* clone = static_cast<Self*>(cloneBase);
        CHECK(clone->m_pAttractor == Attractor());
        CHECK(clone->m_vAttractPos.z == 3.0f);
        CHECK(clone->m_fAttractHeading == 0.5f);
        CHECK(clone->m_fAttractTime == 7.0f);
        CHECK(clone->m_iSlot == 3);
        CHECK(clone->m_iMoveState == 4);
        delete cloneBase;
        CHECK(g_complexDtorCalls == 1);
        CHECK(g_taskDeleteCalls == 1);
    }
    CHECK(g_complexDtorCalls == 2);

    // MakeAbortable forwards; ControlSubTask returns subtask.
    Reset();
    {
        Self task(Attractor(), CVector(), 0.0f, 0.0f, 0, 4);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        const CEvent* event =
            reinterpret_cast<const CEvent*>(g_head.b);
        bool aborted = task.MakeAbortable(Ped(), 5, event);
        CHECK(aborted);
        CHECK(g_abortCalls == 1);
        CHECK(g_abortPed == Ped());
        CHECK(g_abortPriority == 5);
        CHECK(g_abortEvent == event);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
    }

    // CreateNextSubTask: broadcast, flag handling, nullptr.
    Reset();
    {
        Self task(Attractor(), CVector(), 0.0f, 0.0f, 0, 4);
        // Flag clear: head never queried.
        Put<uint64>(g_ped.b, 0x58C, uint64(0xAB));
        CTask* next = task.CreateNextSubTask(Ped());
        CHECK(next == nullptr);
        CHECK(g_broadcastCalls == 1);
        CHECK(g_broadcastManager == g_manager.b);
        CHECK(g_broadcastPed == Ped());
        CHECK(g_broadcastAttractor == Attractor());
        CHECK(g_headCalls == 0);
        CHECK(Get<uint64>(g_ped.b, 0x58C) == uint64(0xAB));

        // Flag set, ped not head: bit cleared, rest kept.
        Put<uint64>(g_ped.b, 0x58C,
                    (uint64(1) << 21) | uint64(0xAB));
        g_headReturn = g_head.b;
        next = task.CreateNextSubTask(Ped());
        CHECK(next == nullptr);
        CHECK(g_headCalls == 1);
        CHECK(Get<uint64>(g_ped.b, 0x58C) == uint64(0xAB));

        // Flag set, ped is head: bit kept.
        Put<uint64>(g_ped.b, 0x58C,
                    (uint64(1) << 21) | uint64(0xAB));
        g_headReturn = g_ped.b;
        next = task.CreateNextSubTask(Ped());
        CHECK(next == nullptr);
        CHECK(Get<uint64>(g_ped.b, 0x58C) ==
              ((uint64(1) << 21) | uint64(0xAB)));
    }

    // CreateFirstSubTask, walk path (attractor type != 4).
    Reset();
    {
        Self task(Attractor(), CVector(10.0f, 20.0f, 30.0f),
                  1.25f, 7.0f, 3, 4);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(first != nullptr);
        CHECK(g_getTypeCalls == 1);
        CHECK(g_findZCalls == 0);
        CHECK(g_allocSizes.size() == 3);
        CHECK(g_allocSizes[0] == 0x70);
        CHECK(g_allocSizes[1] == 0x38);
        CHECK(g_allocSizes[2] == 0x90);
        CHECK(g_sequenceCtorCalls == 1);
        CHECK(g_addCalls == 2);
        CHECK(g_addedTo[0] == first);
        CHECK(g_addedTo[1] == first);

        void* goTo = g_addedTask[0];
        CHECK(Get<int32>(goTo, 0x18) == 4);
        CHECK(Get<float>(goTo, 0x1C) == 10.0f);
        CHECK(Get<float>(goTo, 0x20) == 20.0f);
        CHECK(Get<float>(goTo, 0x24) == 30.0f);
        CHECK(Get<float>(goTo, 0x28) == 0.5f);
        CHECK(Get<float>(goTo, 0x2C) == 2.0f);
        // 0xCC allocation byte & 0xE4, then new-target bit.
        CHECK(Get<uint8>(goTo, 0x30) == 0xC4);

        void* slide = g_addedTask[1];
        CHECK(g_animCtorCalls == 1);
        CHECK(!g_animHold);
        CHECK(Get<uint64>(slide, 0x54) == 0);
        CHECK(Get<uint16>(slide, 0x5C) == 0);
        CHECK(Get<float>(slide, 0x74) == 10.0f);
        CHECK(Get<float>(slide, 0x78) == 20.0f);
        CHECK(Get<float>(slide, 0x7C) == 30.0f);
        CHECK(Get<float>(slide, 0x80) == 1.25f);
        CHECK(Get<float>(slide, 0x84) == 0.5f);
        // 0xCC & 0xFC | 1.
        CHECK(Get<uint8>(slide, 0x88) == 0xCD);
        std::free(goTo);
        std::free(slide);
        std::free(first);
    }

    // Attractor type 4 forces move state 6.
    Reset();
    g_attractorType = 4;
    {
        Self task(Attractor(), CVector(1.0f, 2.0f, 3.0f), 0.0f,
                  0.0f, 0, 4);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(g_addCalls == 2);
        CHECK(Get<int32>(g_addedTask[0], 0x18) == 6);
        std::free(g_addedTask[0]);
        std::free(g_addedTask[1]);
        std::free(first);
    }

    // Teleport path with matrix.
    Reset();
    {
        Self task(Attractor(), CVector(10.0f, 20.0f, 30.0f),
                  1.25f, 7.0f, 3, 4);
        Put<uint64>(g_ped.b, 0x58C, uint64(1) << 21);
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(first != nullptr);
        CHECK(g_getTypeCalls == 1);
        CHECK(g_findZCalls == 1);
        CHECK(g_findZPos == &task.m_vAttractPos);
        CHECK(task.m_vAttractPos.z == 99.0f);
        CHECK(Get<float>(g_matrix.b, 0x30) == 10.0f);
        CHECK(Get<float>(g_matrix.b, 0x34) == 20.0f);
        CHECK(Get<float>(g_matrix.b, 0x38) == 99.0f);
        CHECK(Get<float>(g_ped.b, 0x8) == 0.0f);
        CHECK(Get<float>(g_ped.b, 0x6C4) == 1.25f);
        CHECK(Get<float>(g_ped.b, 0x6C8) == 1.25f);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x28);
        CHECK(g_standStillCalls == 1);
        CHECK(g_standStillTime == 0);
        CHECK(!g_standStillA);
        CHECK(!g_standStillB);
        CHECK(g_standStillRadius == 8.0f);
        std::free(first);
    }

    // Teleport path without matrix: inline position written.
    Reset();
    {
        Self task(Attractor(), CVector(10.0f, 20.0f, 30.0f),
                  1.25f, 7.0f, 3, 4);
        Put<uint64>(g_ped.b, 0x58C, uint64(1) << 21);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(Get<float>(g_ped.b, 0x8) == 10.0f);
        CHECK(Get<float>(g_ped.b, 0xC) == 20.0f);
        CHECK(Get<float>(g_ped.b, 0x10) == 99.0f);
        std::free(first);
    }

    if (g_failures == 0)
        std::printf("PASS\n");
    return g_failures == 0 ? 0 : 1;
}
