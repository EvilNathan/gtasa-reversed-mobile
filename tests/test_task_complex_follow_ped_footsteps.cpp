// Host tests for CTaskComplexFollowPedFootsteps
// (source/game/Task/TaskComplexFollowPedFootsteps.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong (they also have weak
// inert stubs in tests/collision_stubs.cpp) and live only
// here. No libc/libm/std::/global new/delete or vtable stubs
// (the inline-constructed vtables are weak externs in the
// .cpp and stay null here, so those vtable pointers read as
// 0x10); the base class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexFollowPedFootsteps.h"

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
    void Clear() { std::memset(b, 0, sizeof(b)); }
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

Raw g_ped, g_leader, g_sub, g_intel, g_simplest;
void* g_subVtable[16];
int g_subType = 203;
bool g_subAbort = true;
int g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes, g_routeAllocSizes;
int g_registerCalls = 0, g_cleanUpCalls = 0, g_routeDeleteCalls = 0;
int g_standStillCalls = 0, g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
int g_hitHeadCalls = 0, g_goToCalls = 0, g_goToMoveState = -1;
CVector g_goToTarget{};
float g_goToRadius = 0;
bool g_goToA = true, g_goToB = true;
bool g_alive = true, g_los = false;
int g_losCalls = 0;
CVector g_losFrom{}, g_losTo{};
bool g_losFlags[7] = {};
int g_simplestCalls = 0;
bool g_isGoTo = false;
int g_normaliseCalls = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_routeAllocSizes.clear();
    g_registerCalls = g_cleanUpCalls = g_routeDeleteCalls = 0;
    g_standStillCalls = g_hitHeadCalls = g_goToCalls = 0;
    g_standStillTime = -1;
    g_goToMoveState = -1;
    g_alive = true;
    g_los = false;
    g_losCalls = 0;
    g_simplestCalls = 0;
    g_isGoTo = false;
    g_normaliseCalls = 0;
    g_subType = 203;
    g_subAbort = true;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
}

void SetPos(Raw& e, float x, float y, float z) {
    Put<void*>(e.b, 0x18, nullptr);
    Put<float>(e.b, 0x8, x);
    Put<float>(e.b, 0xC, y);
    Put<float>(e.b, 0x10, z);
}

void SetupWorld() {
    g_ped.Clear();
    g_leader.Clear();
    g_sub.Clear();
    g_intel.Clear();
    g_simplest.Clear();
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    SetPos(g_ped, 0, 0, 0);
    SetPos(g_leader, 10, 0, 0);
}

using Task = CTaskComplexFollowPedFootsteps;
Task* MakeTask() {
    auto* task =
        new Task(reinterpret_cast<CPed*>(g_leader.b));
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void FreeTask(CTask* task) { std::free(task); }
void SetRoute(Task* task, const std::vector<CVector>& points) {
    task->m_pPointRoute->m_iRouteSize =
        static_cast<int32>(points.size());
    for (std::size_t i = 0; i < points.size(); ++i)
        task->m_pPointRoute->m_routePoints[i] = points[i];
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
int32 staticCounterStuckCount
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 100;
float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") = 0.5f;
// Weak: the real definition lives in gtarev (Timer) and wins
// at integration; standalone it provides the storage.
__attribute__((weak)) int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) bool StubIsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool StubIsAlive(const void*) {
    return g_alive;
}
__attribute__((weak)) bool StubLineOfSight(const CVector& from,
                                           const CVector& to, bool a,
                                           bool b, bool c, bool d,
                                           bool e, bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool StubLineOfSight(const CVector& from,
                                           const CVector& to, bool a,
                                           bool b, bool c, bool d,
                                           bool e, bool f, bool g) {
    ++g_losCalls;
    g_losFrom = from;
    g_losTo = to;
    g_losFlags[0] = a; g_losFlags[1] = b; g_losFlags[2] = c;
    g_losFlags[3] = d; g_losFlags[4] = e; g_losFlags[5] = f;
    g_losFlags[6] = g;
    return g_los;
}
__attribute__((weak)) void* StubSimplest(const void* manager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
__attribute__((weak)) void* StubSimplest(const void* manager) {
    ++g_simplestCalls;
    CHECK(manager == g_intel.b + 8);
    return g_simplest.b;
}
__attribute__((weak)) void StubNormalise(void* vec)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* vec) {
    ++g_normaliseCalls;
    auto* v = static_cast<CVector*>(vec);
    float mag = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    }
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void* StubPointRouteNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void* StubPointRouteNew(std::size_t size) {
    g_routeAllocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubPointRouteDelete(void* p) asm("_ZN11CPointRoutedlEPv");
void StubPointRouteDelete(void* p) {
    ++g_routeDeleteCalls;
    std::free(p);
}
void StubStandStill(void*, int32 time, bool a, bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
void StubHitHead(void*) asm("_ZN18CTaskSimpleHitHeadC1Ev");
void StubHitHead(void*) { ++g_hitHeadCalls; }
void StubGoToPoint(void*, int32 moveState, const CVector& target,
                   float radius, bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoToPoint(void*, int32 moveState, const CVector& target,
                   float radius, bool a, bool b) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToA = a;
    g_goToB = b;
}
bool StubIsGoTo(const void*) asm("_ZN5CTask10IsGoToTaskEPKS_");
bool StubIsGoTo(const void*) { return g_isGoTo; }
} // extern "C"

int main() {
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);

    // Ctor fields, registration, route allocation.
    ResetFakes();
    SetupWorld();
    timeInMilliseconds = 4242;
    {
        Task task(reinterpret_cast<CPed*>(g_leader.b));
        CHECK(task.GetTaskType() == 936);
        CHECK(task.m_pPedToFollow ==
              reinterpret_cast<CPed*>(g_leader.b));
        CHECK(task.m_iLastPointTime == 4242);
        CHECK(task.m_iLastLosTime == 0);
        CHECK(task.m_iMoveState == 4);
        CHECK(task.m_bLineOfSightClear == 0);
        CHECK(task.m_pPointRoute != nullptr);
        CHECK(task.m_pPointRoute->m_iRouteSize == 0);
        CHECK(g_registerCalls == 1);
        CHECK(g_routeAllocSizes.size() == 1 &&
              g_routeAllocSizes[0] == 0x64);
    }
    CHECK(g_cleanUpCalls == 1);
    CHECK(g_routeDeleteCalls == 1);
    {
        Task task(nullptr);
        CHECK(g_registerCalls == 1); // null ped: no register
        CHECK(task.m_pPointRoute->m_iRouteSize == 0);
    }
    CHECK(g_cleanUpCalls == 1); // null ped: no cleanup
    CHECK(g_routeDeleteCalls == 2);

    // Ctor clears only bit0 of the flags byte (quirk).
    ResetFakes();
    SetupWorld();
    {
        alignas(8) char buf[0x38];
        std::memset(buf, 0xAB, sizeof(buf));
        auto* task = ::new (buf)
            Task(reinterpret_cast<CPed*>(g_leader.b));
        CHECK(Get<uint8>(buf, 0x32) == 0xAA);
        CHECK(Get<uint8>(buf, 0x33) == 0xAB);
        task->~Task();
    }

    // Clone is a fresh ctor with only the ped copied.
    ResetFakes();
    SetupWorld();
    timeInMilliseconds = 5000;
    {
        auto* task = MakeTask();
        task->m_iMoveState = 6;
        task->m_iLastPointTime = 1;
        task->m_iLastLosTime = 2;
        SetRoute(task, {{1, 2, 3}});
        auto* clone = static_cast<Task*>(task->Clone());
        CHECK(g_allocSizes.back() == 0x38);
        CHECK(clone->m_pPedToFollow == task->m_pPedToFollow);
        CHECK(clone->m_iMoveState == 4);
        CHECK(clone->m_iLastPointTime == 5000);
        CHECK(clone->m_iLastLosTime == 0);
        CHECK(clone->m_pPointRoute->m_iRouteSize == 0);
        CHECK(g_registerCalls == 2);
        delete clone;
        delete task;
    }

    // MakeAbortable forwards to the subtask untouched.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        const CEvent* event =
            reinterpret_cast<const CEvent*>(g_simplest.b);
        g_subAbort = false;
        CHECK(!task->MakeAbortable(Ped(), 3, event));
        CHECK(g_subAbortPriority == 3);
        CHECK(g_subAbortEvent == event);
        delete task;
    }

    // CreateSubTask dispatch.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        CTask* sub = task->CreateSubTask(203, Ped());
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(g_standStillCalls == 1 && g_standStillTime == 10000);
        CHECK(!g_standStillA && !g_standStillB);
        CHECK(g_standStillRadius == 8.0f);
        FreeTask(sub);
        sub = task->CreateSubTask(500, Ped());
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(g_hitHeadCalls == 1);
        FreeTask(sub);
        SetRoute(task, {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}});
        task->m_iMoveState = 6;
        sub = task->CreateSubTask(900, Ped());
        CHECK(g_allocSizes.back() == 0x38);
        CHECK(g_goToMoveState == 6);
        CHECK(g_goToTarget.x == 1 && g_goToTarget.y == 2 &&
              g_goToTarget.z == 3);
        CHECK(g_goToRadius == 0.01f && !g_goToA && !g_goToB);
        CHECK(task->m_pPointRoute->m_iRouteSize == 2);
        CHECK(task->m_pPointRoute->m_routePoints[0].x == 4);
        CHECK(task->m_pPointRoute->m_routePoints[1].x == 7);
        FreeTask(sub);
        // No size guard: popping an empty route goes to -1.
        SetRoute(task, {});
        sub = task->CreateSubTask(900, Ped());
        CHECK(task->m_pPointRoute->m_iRouteSize == -1);
        FreeTask(sub);
        sub = task->CreateSubTask(907, Ped());
        CHECK(g_allocSizes.back() == 0x60);
        CHECK(Get<void*>(sub, 0) ==
              reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
        CHECK(Get<void*>(sub, 0x18) == g_leader.b);
        CHECK(Get<int32>(sub, 0x20) == 50000);
        CHECK(Get<int32>(sub, 0x24) == 1000);
        CHECK(Get<float>(sub, 0x28) == 1.0f);
        CHECK(Get<float>(sub, 0x2C) == 2.0f);
        CHECK(Get<float>(sub, 0x30) == 0.0f);
        CHECK(Get<float>(sub, 0x34) == 2.0f);
        CHECK(Get<void*>(sub, 0x38) == nullptr);
        CHECK(Get<int16>(sub, 0x40) == 0);
        CHECK(Get<int16>(sub, 0x4C) == 0);
        CHECK(Get<void*>(sub, 0x50) ==
              reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
        CHECK(Get<int32>(sub, 0x58) == 6);
        CHECK(Get<uint8>(sub, 0x5C) == 0xA3); // garbage high nibble
        FreeTask(sub);
        Put<uint8>(g_leader.b, 0x585, 1); // leader in vehicle
        sub = task->CreateSubTask(907, Ped());
        CHECK(Get<float>(sub, 0x28) == 4.0f);
        FreeTask(sub);
        CHECK(task->CreateSubTask(1302, Ped()) == nullptr);
        CHECK(task->CreateSubTask(999, Ped()) == nullptr);
        delete task;
    }
    {
        Task task(nullptr);
        CHECK(task.CreateSubTask(203, Ped()) == nullptr);
    }

    // CreateFirstSubTask: squared distance vs 1.4 (quirk).
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        SetPos(g_leader, 1, 0, 0); // distSq 1 <= 1.4
        CTask* sub = task->CreateFirstSubTask(Ped());
        CHECK(g_standStillCalls == 1);
        FreeTask(sub);
        SetPos(g_leader, 1.3f, 0, 0); // distSq 1.69 > 1.4
        sub = task->CreateFirstSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x60);
        FreeTask(sub);
        task->m_pPedToFollow = nullptr;
        CHECK(task->CreateFirstSubTask(Ped()) == nullptr);
        delete task;
    }

    // CreateNextSubTask dispatch.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        g_subType = 200;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        g_subType = 999;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        g_subType = 500;
        CTask* sub = task->CreateNextSubTask(Ped());
        CHECK(g_standStillCalls == 1);
        FreeTask(sub);
        g_subType = 203;
        sub = task->CreateNextSubTask(Ped()); // empty route
        CHECK(g_standStillCalls == 2);
        FreeTask(sub);
        SetRoute(task, {{1, 0, 0}});
        sub = task->CreateNextSubTask(Ped());
        CHECK(g_goToCalls == 1);
        FreeTask(sub);
        g_subType = 900; // route now empty
        sub = task->CreateNextSubTask(Ped());
        CHECK(g_standStillCalls == 3);
        FreeTask(sub);
        g_subType = 907;
        SetPos(g_leader, 10, 0, 0);
        sub = task->CreateNextSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x60);
        FreeTask(sub);
        SetPos(g_leader, 1, 0, 0);
        sub = task->CreateNextSubTask(Ped());
        CHECK(g_standStillCalls == 4);
        FreeTask(sub);
        task->m_pPedToFollow = nullptr;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }

    // ControlSubTask: dead leader aborts to finished (1302).
    ResetFakes();
    SetupWorld();
    timeInMilliseconds = 100000;
    {
        auto* task = MakeTask();
        g_alive = false;
        CHECK(task->ControlSubTask(Ped()) == nullptr);
        CHECK(g_subAbortPriority == 1 && g_subAbortEvent == nullptr);
        g_subAbort = false;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }
    // ControlSubTask: seek subtask is left alone.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        g_subType = 907;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }
    // ControlSubTask: leader in vehicle -> seek; stuck -> hit head.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        Put<uint8>(g_leader.b, 0x585, 1);
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x60);
        FreeTask(sub);
        Put<uint8>(g_leader.b, 0x585, 0);
        Put<int32>(g_intel.b, 0x414, 101);
        sub = task->ControlSubTask(Ped());
        CHECK(g_hitHeadCalls == 1);
        FreeTask(sub);
        delete task;
    }
    // ControlSubTask: LOS refresh, close leader, clear sight.
    ResetFakes();
    SetupWorld();
    timeInMilliseconds = 100000;
    {
        auto* task = MakeTask();
        g_subType = 900;
        SetPos(g_leader, 1, 0, 0);
        SetRoute(task, {{9, 9, 9}});
        g_los = true;
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_losCalls == 1);
        CHECK(g_losFrom.x == 0 && g_losTo.x == 1);
        CHECK(g_losFlags[0] && !g_losFlags[1] && !g_losFlags[2] &&
              g_losFlags[3] && !g_losFlags[4] && !g_losFlags[5] &&
              !g_losFlags[6]);
        CHECK(task->m_iLastLosTime == 100000);
        CHECK(task->m_bLineOfSightClear == 1);
        CHECK(task->m_pPointRoute->m_iRouteSize == 0);
        CHECK(g_standStillCalls == 1);
        FreeTask(sub);
        // Within the LOS interval there is no re-check; blocked
        // sight and a close leader keep the current subtask.
        task->m_bLineOfSightClear = 0;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_losCalls == 1);
        delete task;
    }
    // ControlSubTask: far leader and high leader -> seek.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        task->m_iLastLosTime = timeInMilliseconds;
        SetPos(g_leader, 9, 0, 0); // distSq 81 > 64
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x60);
        FreeTask(sub);
        SetPos(g_leader, 0, 0, 3); // 2d dist 0, dz 3
        sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x60);
        FreeTask(sub);
        delete task;
    }
    // ControlSubTask: point recording and move state 6.
    ResetFakes();
    SetupWorld();
    timeInMilliseconds = 100000;
    {
        auto* task = MakeTask();
        g_subType = 900;
        task->m_iLastLosTime = timeInMilliseconds;
        task->m_iLastPointTime = timeInMilliseconds - 200;
        SetPos(g_leader, 5, 0, 0);
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task->m_pPointRoute->m_iRouteSize == 1);
        CHECK(task->m_pPointRoute->m_routePoints[0].x == 5);
        CHECK(task->m_iLastPointTime == timeInMilliseconds);
        CHECK(task->m_iMoveState == 6); // total 25 > 12.25
        CHECK(Get<int32>(g_sub.b, 0x10) == 6);
        delete task;
    }
    // ControlSubTask: interval not elapsed, stand still with a
    // route longer than one point -> go to point.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        task->m_iLastLosTime = timeInMilliseconds;
        task->m_iLastPointTime = timeInMilliseconds;
        SetPos(g_leader, 5, 0, 0);
        SetRoute(task, {{1, 0, 0}, {2, 0, 0}});
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_goToCalls == 1 && g_goToTarget.x == 1);
        FreeTask(sub);
        SetRoute(task, {{1, 0, 0}});
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }
    // ControlSubTask: clear sight resets the route to the
    // leader and retargets the simplest go-to task.
    ResetFakes();
    SetupWorld();
    timeInMilliseconds = 100000;
    {
        auto* task = MakeTask();
        task->m_iLastLosTime = timeInMilliseconds;
        task->m_bLineOfSightClear = 1;
        SetPos(g_leader, 5, 0, 0);
        SetRoute(task, {{1, 0, 0}, {2, 0, 0}, {3, 0, 0}});
        g_isGoTo = true;
        Put<float>(g_simplest.b, 0x14, 9);
        Put<uint8>(g_simplest.b, 0x24, 0xFF);
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task->m_pPointRoute->m_iRouteSize == 1);
        CHECK(task->m_pPointRoute->m_routePoints[0].x == 5);
        // Set to timer-332 in the clear-sight branch, then the
        // recording check (332 >= 166) stamps it with timer
        // before finding the leader already recorded.
        CHECK(task->m_iLastPointTime == timeInMilliseconds);
        CHECK(g_simplestCalls == 2);
        CHECK(Get<float>(g_simplest.b, 0x14) == 5);
        CHECK(Get<float>(g_simplest.b, 0x20) == 0.5f);
        CHECK(Get<uint8>(g_simplest.b, 0x24) == 0xF0);
        CHECK(task->m_iMoveState == 6);
        delete task;
    }
    // ControlSubTask: collinear points collapse, turns append,
    // near-duplicates are skipped.
    ResetFakes();
    SetupWorld();
    timeInMilliseconds = 100000;
    {
        auto* task = MakeTask();
        task->m_iLastLosTime = timeInMilliseconds;
        task->m_iLastPointTime = timeInMilliseconds - 200;
        SetRoute(task, {{0, 0, 0}, {1, 0, 0}});
        SetPos(g_leader, 2, 0, 0);
        task->ControlSubTask(Ped());
        CHECK(g_normaliseCalls == 2);
        CHECK(task->m_pPointRoute->m_iRouteSize == 2);
        CHECK(task->m_pPointRoute->m_routePoints[1].x == 2);
        task->m_iLastPointTime = timeInMilliseconds - 200;
        SetRoute(task, {{0, 0, 0}, {1, 0, 0}});
        SetPos(g_leader, 1, 1, 0);
        task->ControlSubTask(Ped());
        CHECK(task->m_pPointRoute->m_iRouteSize == 3);
        CHECK(task->m_pPointRoute->m_routePoints[2].y == 1);
        task->m_iLastPointTime = timeInMilliseconds - 200;
        SetRoute(task, {{5, 0, 0}});
        SetPos(g_leader, 5.1f, 0, 0);
        task->ControlSubTask(Ped());
        CHECK(task->m_pPointRoute->m_iRouteSize == 1);
        delete task;
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
