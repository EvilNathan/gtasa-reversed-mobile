// Host tests for CTaskComplexWanderMedic
// (source/game/Task/TaskComplexWanderMedic.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed CTaskComplex base slots
// are strong fakes (they override the weak inert stubs in
// collision_stubs.cpp). No libc/libm/std:: or vtable/typeinfo
// stubs for this class (base typeinfo is weak).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexWanderMedic.h"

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

Raw g_taskBuf;
int g_wanderCtorCalls = 0, g_wanderDtorCalls = 0;
int32 g_ctorMoveState = -1;
uint8 g_ctorDir = 0;
bool g_ctorSensibly = false;
float g_ctorRadius = -1.0f;
std::size_t g_allocSize = 0;
int g_allocCount = 0, g_freeCount = 0;

extern "C" {
__attribute__((weak)) char wanderTypeInfo[32]
    asm("_ZTI18CTaskComplexWander");
// Matches the real static (0.5) so this weak stub can yield
// to the strong definition when linked into the full suite;
// that the ctor/Clone read the static rather than a literal
// is TERAMATI from the GOT load in Clone, not pinned here.
__attribute__((weak)) float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
} // extern "C"

void Reset() {
    std::memset(g_taskBuf.b, 0, sizeof(g_taskBuf.b));
    g_wanderCtorCalls = g_wanderDtorCalls = 0;
    g_ctorMoveState = -1;
    g_ctorDir = 0;
    g_ctorSensibly = false;
    g_ctorRadius = -1.0f;
    g_allocSize = 0;
    g_allocCount = g_freeCount = 0;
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
    g_ctorMoveState = moveState;
    g_ctorDir = dir;
    g_ctorSensibly = sensibly;
    g_ctorRadius = radius;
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
    // Ctor: pure Wander base with radius ms_fTargetRadius,
    // sensibly passed through both ways, no own fields.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderMedic(4, 3, true);
        CHECK(g_wanderCtorCalls == 1);
        CHECK(g_ctorMoveState == 4 && g_ctorDir == 3);
        CHECK(g_ctorSensibly == true);
        CHECK(g_ctorRadius == 0.5f);
        CHECK(task->m_iMoveState == 4 && task->m_iDir == 3);
        CHECK(task->m_targetRadius == 0.5f);
        CHECK(task->m_bWanderSensibly == 1);
        CHECK(task->m_LastNode.Region == 0xFFFF);
        CHECK(task->m_NextNode.Region == 0xFFFF);
        CHECK(task->GetWanderType() == 2);
        CHECK(task->GetWanderType() ==
              CTaskComplexWander::WANDER_TYPE_MEDIC);
        CHECK(task->GetTaskType() == 912);
        task->~CTaskComplexWanderMedic();
        CHECK(g_wanderDtorCalls == 1);
    }
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderMedic(6, 7, false);
        CHECK(g_ctorSensibly == false);
        CHECK(task->m_bWanderSensibly == 0);
        task->~CTaskComplexWanderMedic();
    }

    // Clone: 0x38 alloc, move/dir/sensibly copied, nodes and
    // radius fresh (radius back to the static, quirk).
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderMedic(6, 7, false);
        task->m_LastNode = CNodeAddress(1, 2);
        task->m_NextNode = CNodeAddress(3, 4);
        task->m_targetRadius = 9.0f;
        task->m_lastUpdateDirFrameCount = 12345;
        CTask* clone = task->Clone();
        CHECK(g_allocCount == 1 && g_allocSize == 0x38);
        CHECK(g_wanderCtorCalls == 2);
        CHECK(g_ctorMoveState == 6 && g_ctorDir == 7);
        CHECK(g_ctorSensibly == false);
        CHECK(g_ctorRadius == 0.5f);
        auto* c = static_cast<CTaskComplexWanderMedic*>(clone);
        CHECK(c->m_iMoveState == 6 && c->m_iDir == 7);
        CHECK(c->m_bWanderSensibly == 0);
        CHECK(c->m_targetRadius == 0.5f);
        CHECK(c->m_LastNode.Region == 0xFFFF);
        CHECK(c->m_NextNode.Region == 0xFFFF);
        CHECK(c->m_lastUpdateDirFrameCount == 0);
        CHECK(c->GetWanderType() == 2);
        delete clone;
        CHECK(g_freeCount == 1 && g_wanderDtorCalls == 1);
        task->~CTaskComplexWanderMedic();
        CHECK(g_wanderDtorCalls == 2);
    }

    // Clone with sensibly set copies the bit.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderMedic(4, 1, true);
        CTask* clone = task->Clone();
        CHECK(g_ctorSensibly == true);
        auto* c = static_cast<CTaskComplexWanderMedic*>(clone);
        CHECK(c->m_bWanderSensibly == 1);
        delete clone;
        task->~CTaskComplexWanderMedic();
    }

    // ScanForStuff is empty: nullptr ped is fine and no field
    // changes.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderMedic(4, 5, true);
        task->m_NextNode = CNodeAddress(3, 4);
        task->m_targetRadius = 9.0f;
        task->ScanForStuff(nullptr);
        CHECK(task->m_iMoveState == 4 && task->m_iDir == 5);
        CHECK(task->m_targetRadius == 9.0f);
        CHECK(task->m_NextNode.Region == 3);
        CHECK(task->m_NextNode.Index == 4);
        task->~CTaskComplexWanderMedic();
    }

    std::printf("test_task_complex_wander_medic OK\n");
    return 0;
}
