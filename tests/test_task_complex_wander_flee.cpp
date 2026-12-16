// Host tests for CTaskComplexWanderFlee
// (source/game/Task/TaskComplexWanderFlee.cpp). Recording
// fakes for the already-reversed base symbols are weak
// (attribute in front of the out-of-line definition); the
// base typeinfo is a weak buffer (house pattern).
// No libc/libm/std::, global new/delete or vtable/typeinfo
// stubs. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game/Task/TaskComplexWanderFlee.h"

#define CHECK(x)                                                     \
    do {                                                             \
        if (!(x)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x);  \
            std::exit(1);                                            \
        }                                                            \
    } while (0)

namespace {
int g_ctorCalls = 0, g_dtorCalls = 0, g_controlCalls = 0;
int32 g_ctorMove = -1;
uint8 g_ctorDir = 0;
bool g_ctorSensibly = true;
float g_ctorRadius = -1.0f;
void* g_controlSelf = nullptr;
void* g_controlPed = nullptr;
char g_controlResult;
std::size_t g_allocSize = 0;
int g_allocCount = 0, g_freeCount = 0;

template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}

} // namespace

extern "C" {
__attribute__((weak)) char wanderTypeInfo[32]
    asm("_ZTI18CTaskComplexWander");
__attribute__((weak)) extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
} // extern "C"

__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius) {
    ++g_ctorCalls;
    g_ctorMove = moveState;
    g_ctorDir = dir;
    g_ctorSensibly = sensibly;
    g_ctorRadius = radius;
    Put<void*>(self, 0x08, nullptr); // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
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
    ++g_dtorCalls;
}
__attribute__((weak)) void* StubWanderControl(void* self,
                                               void* ped)
    asm("_ZN18CTaskComplexWander14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderControl(void* self,
                                               void* ped) {
    ++g_controlCalls;
    g_controlSelf = self;
    g_controlPed = ped;
    return &g_controlResult;
}
// Remaining base virtuals referenced by this class's vtable.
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
// Inherited vtable slots not overridden by the base:
// reversed ones weak, unmapped ones strong inert.
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return false; }
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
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

int main() {
    CHECK(sizeof(CTaskComplexWanderFlee) == 0x38);

    // Ctor: base gets (moveState, dir, false, ms_fTargetRadius).
    {
        CTaskComplexWanderFlee task(7, 3);
        CHECK(g_ctorCalls == 1);
        CHECK(g_ctorMove == 7 && g_ctorDir == 3);
        CHECK(!g_ctorSensibly);
        CHECK(g_ctorRadius == 0.5f);
        CHECK(task.m_iMoveState == 7 && task.m_iDir == 3);
        CHECK(task.m_targetRadius == 0.5f);
        CHECK(task.m_bWanderSensibly == 0);
        CHECK(task.GetWanderType() == 6);
        CHECK(task.GetTaskType() == 912);

        // ScanForStuff is empty, even with a null ped.
        task.ScanForStuff(nullptr);

        // ControlSubTask forwards this+ped to the base.
        auto* ped = reinterpret_cast<CPed*>(&g_controlResult);
        CTask* result = task.ControlSubTask(ped);
        CHECK(g_controlCalls == 1);
        CHECK(g_controlSelf == &task && g_controlPed == ped);
        CHECK(result ==
              reinterpret_cast<CTask*>(&g_controlResult));

        // Clone: fresh 0x38 allocation, move+dir copied,
        // sensibly/radius reset (quirk), nodes re-initialised.
        task.m_bWanderSensibly = 1;
        task.m_targetRadius = 9.0f;
        task.m_LastNode.Region = 0x1234;
        CTask* clone = task.Clone();
        CHECK(clone != nullptr && clone != &task);
        CHECK(g_allocCount == 1 && g_allocSize == 0x38);
        CHECK(g_ctorCalls == 2 && g_ctorMove == 7 &&
              g_ctorDir == 3 && !g_ctorSensibly &&
              g_ctorRadius == 0.5f);
        auto* flee = static_cast<CTaskComplexWanderFlee*>(clone);
        CHECK(flee->m_iMoveState == 7 && flee->m_iDir == 3);
        CHECK(flee->m_bWanderSensibly == 0);
        CHECK(flee->m_targetRadius == 0.5f);
        CHECK(flee->m_LastNode.Region == 0xFFFF);
        CHECK(flee->GetWanderType() == 6);
        const int dtorsBefore = g_dtorCalls;
        delete clone; // D0: base dtor chain + operator delete
        CHECK(g_dtorCalls == dtorsBefore + 1);
        CHECK(g_freeCount == 1);
    }
    // Stack task dtor ran the base dtor exactly once more.
    CHECK(g_dtorCalls == 2);

    std::printf("test_task_complex_wander_flee OK\n");
    return 0;
}
