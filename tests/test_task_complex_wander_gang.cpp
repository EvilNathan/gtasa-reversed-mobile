// Host tests for CTaskComplexWanderGang
// (source/game/Task/TaskComplexWanderGang.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the not-yet-reversed CTaskComplex base slots are strong
// fakes (they override the weak inert stubs in
// collision_stubs.cpp). No libc/libm/std:: or vtable/typeinfo
// stubs for this class (base typeinfo is weak). Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

#include "game/Task/TaskComplexWanderGang.h"

#define CHECK(x)                                                     \
    do {                                                             \
        if (!(x)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x);  \
            std::exit(1);                                            \
        }                                                            \
    } while (0)

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_ped, g_matrix, g_taskBuf, g_nodes;
int g_wanderCtorCalls = 0, g_wanderDtorCalls = 0;
std::size_t g_allocSize = 0;
int g_allocCount = 0, g_freeCount = 0;

extern "C" {
extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) char wanderTypeInfo[32]
    asm("_ZTI18CTaskComplexWander");
// Big enough for pNodes at +0x1008 (72 pointers).
__attribute__((weak)) char thePathsStub[0x2000] asm("ThePaths");
} // extern "C"

void Reset() {
    for (Raw* r : {&g_ped, &g_matrix, &g_taskBuf, &g_nodes})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(thePathsStub, 0, sizeof(thePathsStub));
    timerNow = 1000;
    g_wanderCtorCalls = g_wanderDtorCalls = 0;
    g_allocSize = 0;
    g_allocCount = g_freeCount = 0;
    // Ped at origin via matrix.
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTaskComplexWanderGangTail& Tail(CTaskComplexWanderGang* task) {
    return *reinterpret_cast<CTaskComplexWanderGangTail*>(task);
}
// Node (region, index) at world coors (multiples of 0.125).
void SetNode(uint16 region, uint16 index, float x, float y,
             float z) {
    Put<void*>(thePathsStub, 0x1008 + region * 8, g_nodes.b);
    char* node = g_nodes.b + index * 0x28;
    Put<int16>(node, 0x10, static_cast<int16>(x * 8));
    Put<int16>(node, 0x12, static_cast<int16>(y * 8));
    Put<int16>(node, 0x14, static_cast<int16>(z * 8));
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius) {
    ++g_wanderCtorCalls;
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, moveState);
    Put<uint8>(self, 0x1C, dir);
    Put<float>(self, 0x20, radius);
    Put<uint16>(self, 0x24, 0xFFFF);
    Put<uint16>(self, 0x28, 0xFFFF);
    Put<int32>(self, 0x2C, 0);
    Put<uint8>(self, 0x30, sensibly ? 1 : 0);
}
__attribute__((weak)) void StubWanderDtor(void*)
    asm("_ZN18CTaskComplexWanderD2Ev");
__attribute__((weak)) void StubWanderDtor(void*) {
    ++g_wanderDtorCalls;
}
__attribute__((weak)) int32 StubWanderTaskType(const void*)
    asm("_ZNK18CTaskComplexWander11GetTaskTypeEv");
__attribute__((weak)) int32 StubWanderTaskType(const void*) {
    return 912;
}
__attribute__((weak)) void* StubWanderNext(void*, void*)
    asm("_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubWanderFirst(void*, void*)
    asm("_ZN18CTaskComplexWander18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubWanderControl(void*, void*)
    asm("_ZN18CTaskComplexWander14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void StubUpdateDir(void*, const void*)
    asm("_ZN18CTaskComplexWander9UpdateDirEPK4CPed");
__attribute__((weak)) void StubUpdateDir(void*, const void*) {}
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                          uint8, void*, void*,
                                          uint8&)
    asm("_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh");
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                          uint8, void*, void*,
                                          uint8&) {}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSize = size;
    ++g_allocCount;
    return std::malloc(size);
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_freeCount;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong fakes (base not yet reversed) -----------------------
extern "C" {
void FakeSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void FakeSetSubTask(void*, void*) {}
bool FakeComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool FakeComplexAbort(void*, void*, int32, const void*) {
    return false;
}
void* FakeGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* FakeGetSubTask(const void*) { return nullptr; }
bool FakeIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool FakeIsSimple(const void*) { return false; }
} // extern "C"

int main() {
    // Ctor: base fields, min time stored, timer started at
    // now with that duration, pad bytes untouched (quirk).
    Reset();
    std::memset(g_taskBuf.b, 0xAA, 0x48);
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderGang(4, 3, 5000, true, 0.05f);
        CHECK(g_wanderCtorCalls == 1);
        CHECK(task->m_iMoveState == 4 && task->m_iDir == 3);
        CHECK(task->m_targetRadius == 0.05f);
        CHECK(task->m_bWanderSensibly == 1);
        CHECK(Tail(task).m_minWanderTime == 5000);
        CHECK(Tail(task).m_timer.m_iStartTime == 1000);
        CHECK(Tail(task).m_timer.m_iDuration == 5000);
        CHECK(Tail(task).m_timer.m_bIsActive == 1);
        CHECK(Tail(task).m_timer.m_bIsStopped == 0);
        CHECK(Get<uint8>(task, 0x3E) == 0xAA);
        CHECK(Get<uint8>(task, 0x3F) == 0xAA);
        CHECK(Get<uint8>(task, 0x44) == 0xAA);
        CHECK(Get<uint8>(task, 0x47) == 0xAA);
        CHECK(task->GetWanderType() == 4);
        task->ScanForStuff(Ped()); // empty, must not crash
        task->~CTaskComplexWanderGang();
        CHECK(g_wanderDtorCalls == 1);
    }

    // Clone: move/dir/sensibly/min time copied, radius back
    // to 0.5, nodes reset, timer restarted (quirks).
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderGang(6, 7, 30000, false, 9.0f);
        task->m_NextNode = CNodeAddress(1, 2);
        timerNow = 7777;
        CTask* clone = task->Clone();
        CHECK(g_allocCount == 1 && g_allocSize == 0x48);
        auto* c = static_cast<CTaskComplexWanderGang*>(clone);
        CHECK(c->m_iMoveState == 6 && c->m_iDir == 7);
        CHECK(c->m_bWanderSensibly == 0);
        CHECK(c->m_targetRadius == 0.5f);
        CHECK(c->m_NextNode.Region == 0xFFFF);
        CHECK(Tail(c).m_minWanderTime == 30000);
        CHECK(Tail(c).m_timer.m_iStartTime == 7777);
        CHECK(Tail(c).m_timer.m_iDuration == 30000);
        CHECK(Tail(c).m_timer.m_bIsActive == 1);
        CHECK(c->GetWanderType() == 4);
        delete clone;
        CHECK(g_freeCount == 1 && g_wanderDtorCalls == 1);
        task->~CTaskComplexWanderGang();
    }

    // CanJoinGang: inactive, running, exact expiry (<=),
    // stopped resume, unsigned wrap.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderGang(4, 0, 5000, true, 0.5f);
        timerNow = 5999;
        CHECK(task->CanJoinGang() == 0);
        timerNow = 6000; // start 1000 + 5000 <= now
        CHECK(task->CanJoinGang() == 1);
        Tail(task).m_timer.m_bIsActive = 0;
        CHECK(task->CanJoinGang() == 0);
        Tail(task).m_timer.m_bIsActive = 2; // any nonzero
        Tail(task).m_timer.m_bIsStopped = 1;
        timerNow = 20000;
        CHECK(task->CanJoinGang() == 0); // resumed at 20000
        CHECK(Tail(task).m_timer.m_bIsStopped == 0);
        CHECK(Tail(task).m_timer.m_iStartTime == 20000);
        timerNow = 25000;
        CHECK(task->CanJoinGang() == 1);
        // Unsigned compare across the 2^32 wrap.
        Tail(task).m_timer.m_iStartTime =
            static_cast<int32>(0xFFFFF000u);
        Tail(task).m_timer.m_iDuration = 0x2000;
        timerNow = 0x0FFF; // expiry 0x1000 not reached
        CHECK(task->CanJoinGang() == 0);
        timerNow = 0x1000;
        CHECK(task->CanJoinGang() == 1);
        task->~CTaskComplexWanderGang();
    }

    // GetDistanceSqToNode: no usable node, one node, nearer
    // of two, null region array, no-matrix ped position.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderGang(4, 0, 5000, true, 0.5f);
        CHECK(task->GetDistanceSqToNode(Ped()) == 999999.0f);
        SetNode(1, 2, 3.0f, 4.0f, 0.0f);
        task->m_NextNode = CNodeAddress(1, 2);
        CHECK(task->GetDistanceSqToNode(Ped()) == 25.0f);
        SetNode(1, 3, 1.0f, 0.0f, 2.0f);
        task->m_LastNode = CNodeAddress(1, 3);
        CHECK(task->GetDistanceSqToNode(Ped()) == 5.0f);
        // Region with no node array counts as unusable.
        task->m_LastNode = CNodeAddress(2, 0);
        CHECK(task->GetDistanceSqToNode(Ped()) == 25.0f);
        task->m_NextNode = CNodeAddress(0xFFFF, 9);
        CHECK(task->GetDistanceSqToNode(Ped()) == 999999.0f);
        // No matrix: position read from ped+0x08.
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<CVector>(g_ped.b, 0x08, CVector(3.0f, 4.0f, 1.0f));
        task->m_NextNode = CNodeAddress(1, 2);
        CHECK(task->GetDistanceSqToNode(Ped()) == 1.0f);
        task->~CTaskComplexWanderGang();
    }

    std::printf("test_task_complex_wander_gang OK\n");
    return 0;
}
