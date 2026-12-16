// Host tests for CTaskComplexBeCop
// (source/game/Task/TaskComplexBeCop.cpp). Recording fakes
// for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed base (CTask/
// CTaskComplex) is strong and lives only here. No
// libc/libm/std:: or vtable/typeinfo stubs for this class
// (base typeinfo is weak). Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexBeCop.h"

#define CHECK(x)                                                     \
    do {                                                             \
        if (!(x)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x);  \
            std::exit(1);                                            \
        }                                                            \
    } while (0)

namespace {
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
// Fake m_pTaskToPerform: raw object with a hand-built
// vtable (slot 1 deleting dtor, slot 2 Clone).
alignas(8) char g_sub[0x70];
void* g_subVtable[16];
void* g_cloneSentinel = reinterpret_cast<void*>(0xC10E);
int g_subCloneCalls = 0, g_subDeleteCalls = 0;
int g_seq = 0, g_cloneSeq = 0, g_allocSeq = 0;
void* FakeSubClone(const void*) {
    ++g_subCloneCalls;
    g_cloneSeq = ++g_seq;
    return g_cloneSentinel;
}
void FakeSubDelete(void*) { ++g_subDeleteCalls; }

std::size_t g_allocSize = 0;
int g_allocCalls = 0, g_freeCalls = 0;
int g_wanderCtorCalls = 0;
int32 g_wanderMoveState = -1;
uint8 g_wanderDir = 0;
bool g_wanderSensibly = false;
float g_wanderRadius = 0;
int g_wanderCopDtorCalls = 0;

void Reset() {
    std::memset(g_sub, 0, sizeof(g_sub));
    for (void*& s : g_subVtable)
        s = nullptr;
    g_subVtable[1] = reinterpret_cast<void*>(&FakeSubDelete);
    g_subVtable[2] = reinterpret_cast<void*>(&FakeSubClone);
    Put<void*>(g_sub, 0, g_subVtable);
    g_subCloneCalls = g_subDeleteCalls = 0;
    g_seq = g_cloneSeq = g_allocSeq = 0;
    g_allocSize = 0;
    g_allocCalls = g_freeCalls = 0;
    g_wanderCtorCalls = 0;
    g_wanderCopDtorCalls = 0;
}
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub); }
} // namespace

extern "C" {
__attribute__((weak)) char wanderCopTypeInfo[32]
    asm("_ZTI21CTaskComplexWanderCop");
// Weak-inert base vtable: the inline WanderCop ctor stores
// it before the BeCop vptr replaces it; never dispatched
// through here.
__attribute__((weak)) char wanderCopVtable[256]
    asm("_ZTV21CTaskComplexWanderCop");
__attribute__((weak)) extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
} // extern "C"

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
    g_wanderMoveState = moveState;
    g_wanderDir = dir;
    g_wanderSensibly = sensibly;
    g_wanderRadius = radius;
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, moveState);
    Put<uint8>(self, 0x1C, dir);
    Put<float>(self, 0x20, radius);
    Put<uint16>(self, 0x24, 0xFFFF);
    Put<uint16>(self, 0x28, 0xFFFF);
    Put<int32>(self, 0x2C, 0);
    Put<uint8>(self, 0x30, sensibly ? 1 : 0);
}
__attribute__((weak)) void StubWanderCopDtor(void*)
    asm("_ZN21CTaskComplexWanderCopD2Ev");
__attribute__((weak)) void StubWanderCopDtor(void* self) {
    ++g_wanderCopDtorCalls;
    // Reversed base body: delete m_pTaskToPerform (+0x38)
    // through its deleting destructor (slot 1).
    void* task = nullptr;
    std::memcpy(&task, static_cast<char*>(self) + 0x38,
                sizeof(task));
    if (task) {
        void** vtable = *static_cast<void***>(task);
        reinterpret_cast<void (*)(void*)>(vtable[1])(task);
    }
}
__attribute__((weak)) void* StubWanderCopNext(void*, void*)
    asm("_ZN21CTaskComplexWanderCop17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderCopNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubWanderCopFirst(void*, void*)
    asm("_ZN21CTaskComplexWanderCop18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderCopFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubWanderCopControl(void*, void*)
    asm("_ZN21CTaskComplexWanderCop14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderCopControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) int32 StubWanderCopType(const void*)
    asm("_ZNK21CTaskComplexWanderCop13GetWanderTypeEv");
__attribute__((weak)) int32 StubWanderCopType(const void*) {
    return 1;
}
__attribute__((weak)) void StubWanderCopScan(void*, void*)
    asm("_ZN21CTaskComplexWanderCop12ScanForStuffEP4CPed");
__attribute__((weak)) void StubWanderCopScan(void*, void*) {}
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
} // extern "C"

// --- strong fakes (base not yet reversed) -----------------------
extern "C" {
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    ++g_allocCalls;
    g_allocSize = size;
    g_allocSeq = ++g_seq;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose untouched bytes
    return p;
}
void FakeTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* p) {
    ++g_freeCalls;
    std::free(p);
}
void FakeSerialize(void*) asm("_ZN5CTask9SerializeEv");
void FakeSerialize(void*) {}
void FakeStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void FakeStopTimer(void*, const void*) {}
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
    // Ctor: wander base (sensibly, radius 0.5), cop fields
    // zeroed including both timer durations (quirk vs
    // WanderCop), padding untouched, dir truncated.
    Reset();
    alignas(8) char buf[0x70];
    std::memset(buf, 0xAB, sizeof(buf));
    auto* cop = ::new (buf) CTaskComplexBeCop(4, 0x107, Sub());
    CHECK(g_wanderCtorCalls == 1);
    CHECK(g_wanderMoveState == 4 && g_wanderDir == 7);
    CHECK(g_wanderSensibly && g_wanderRadius == 0.5f);
    CHECK(cop->m_iMoveState == 4 && cop->m_iDir == 7);
    CHECK(cop->m_targetRadius == 0.5f);
    CHECK(cop->m_pSubTask == nullptr);
    CHECK(cop->m_pTaskToPerform == Sub());
    CHECK(cop->m_timer.m_iStartTime == 0);
    CHECK(cop->m_timer.m_iDuration == 0); // zeroed here
    CHECK(cop->m_timer.m_bIsActive == 0);
    CHECK(cop->m_timer.m_bIsStopped == 0);
    CHECK(cop->m_iMinNextCriminalScanTime == 0);
    CHECK(cop->m_iMinNextCrimeScanTime == 0);
    CHECK(cop->m_pLastPed == nullptr);
    CHECK(cop->m_pursuitWaitTimer.m_iStartTime == 0);
    CHECK(cop->m_pursuitWaitTimer.m_iDuration == 0);
    CHECK(cop->m_pursuitWaitTimer.m_bIsActive == 0);
    CHECK(cop->m_pursuitWaitTimer.m_bIsStopped == 0);
    // Padding quirk (0x4A/0x54/0x6A/0x6C untouched in the
    // original) is not asserted: host compilers may
    // coalesce the neighbouring zero stores over it.
    CHECK(cop->GetTaskType() == 1104);
    CHECK(cop->GetWanderType() == 1); // inherited slot

    // Clone: task-to-perform cloned BEFORE allocating,
    // fresh state otherwise (radius/subtask/timers/scans/
    // last ped do not carry over).
    cop->m_pSubTask = Sub();
    cop->m_targetRadius = 9.0f;
    cop->m_timer.m_iDuration = 123;
    cop->m_iMinNextCrimeScanTime = 999;
    cop->m_pLastPed = reinterpret_cast<CPed*>(g_sub);
    auto* clone = static_cast<CTaskComplexBeCop*>(cop->Clone());
    CHECK(g_subCloneCalls == 1);
    CHECK(g_allocCalls == 1 && g_allocSize == 0x70);
    CHECK(g_cloneSeq < g_allocSeq); // clone first (quirk)
    CHECK(clone->m_iMoveState == 4 && clone->m_iDir == 7);
    CHECK(clone->m_targetRadius == 0.5f);
    CHECK(clone->m_pSubTask == nullptr);
    CHECK(clone->m_pTaskToPerform ==
          reinterpret_cast<CTask*>(g_cloneSentinel));
    CHECK(clone->m_timer.m_iDuration == 0);
    CHECK(clone->m_pursuitWaitTimer.m_iDuration == 0);
    CHECK(clone->m_iMinNextCrimeScanTime == 0);
    CHECK(clone->m_pLastPed == nullptr);
    CHECK(clone->GetTaskType() == 1104);
    clone->m_pTaskToPerform = nullptr; // sentinel, not owned
    delete clone;
    CHECK(g_freeCalls == 1);

    // Clone with no task to perform: no clone call.
    Reset();
    cop->m_pTaskToPerform = nullptr;
    clone = static_cast<CTaskComplexBeCop*>(cop->Clone());
    CHECK(g_subCloneCalls == 0);
    CHECK(clone->m_pTaskToPerform == nullptr);
    delete clone;
    cop->~CTaskComplexBeCop();

    // Deleting destructor: deletes m_pTaskToPerform via
    // its deleting dtor, runs the WanderCop base dtor and
    // frees through CTask::operator delete.
    Reset();
    auto* heap = new CTaskComplexBeCop(4, 0, Sub());
    CTask* asTask = heap;
    delete asTask;
    CHECK(g_subDeleteCalls == 1);
    CHECK(g_wanderCopDtorCalls == 1);
    CHECK(g_freeCalls == 1);

    // Null task to perform: dtor skips the delete.
    Reset();
    heap = new CTaskComplexBeCop(4, 0, nullptr);
    delete heap;
    CHECK(g_subDeleteCalls == 0);
    CHECK(g_wanderCopDtorCalls == 1);
    CHECK(g_freeCalls == 1);

    std::printf("all ok\n");
    return 0;
}
