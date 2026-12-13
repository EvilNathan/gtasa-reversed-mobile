// Host tests for CTaskComplexFollowPointRoute
// (source/game/Task/TaskComplexFollowPointRoute.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front), the
// rest are strong and live only here. No libc/libm/std::
// stubs. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexFollowPointRoute.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_matrix, g_intel, g_event, g_entity, g_sub, g_parent;
void* g_subVtable[16];
void* g_eventVtable[4];
int g_subType = 900;
int g_parentType = 508;
bool g_subAbort = true;
int g_subAbortCalls = 0;
int g_eventType = 0;
bool g_blocking = false;
bool g_goingForDoor = false;
int g_leaveCar = 0, g_standStill = 0, g_fine = 0, g_setRatio = 0;
int32 g_standStillTime = 0;
float g_lastRatio = 0.0f, g_fineRatio = 0.0f;
CVector g_finePoint;
std::vector<std::size_t> g_allocSizes;
int g_fence = 0, g_serializeError = 0;
std::vector<uint8> g_saveBytes, g_loadBytes;
std::size_t g_loadPos = 0;

int32 FakeSubType(const void*) { return g_subType; }
int32 FakeParentType(const void*) { return g_parentType; }
bool FakeSubAbort(const void*, void*, int32, const void*) {
    ++g_subAbortCalls;
    return g_subAbort;
}
int32 FakeEventType(const void*) { return g_eventType; }

void ResetFakes() {
    g_subType = 900;
    g_parentType = 508;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_eventType = 0;
    g_blocking = false;
    g_goingForDoor = false;
    g_leaveCar = g_standStill = g_fine = g_setRatio = 0;
    g_allocSizes.clear();
    g_fence = g_serializeError = 0;
    g_saveBytes.clear();
    g_loadBytes.clear();
    g_loadPos = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_parent.b, 0, sizeof(g_parent.b));
    std::memset(g_event.b, 0, sizeof(g_event.b));
    std::memset(g_entity.b, 0, sizeof(g_entity.b));
    std::memset(g_intel.b, 0, sizeof(g_intel.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_sub.b, 0, g_subVtable);
    static void* parentVtable[16];
    for (void*& slot : parentVtable)
        slot = nullptr;
    parentVtable[5] = reinterpret_cast<void*>(&FakeParentType);
    Put<void*>(g_parent.b, 0, parentVtable);
    Put<void*>(g_event.b, 0, g_eventVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void SetPedPos(CVector pos) { Put<CVector>(g_matrix.b, 0x30, pos); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
extern const int32 standStillTime
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE") = 20000;
extern const int32 stuckCount
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 30;
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubNormalise(CVector* v)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* v) {
    const float mag =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0.0f) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    } else {
        v->x = 1.0f;
    }
}
__attribute__((weak)) bool StubBlocking(void*, const CVector&,
                                        float)
    asm("_ZN20CPedGeometryAnalyser22IsEntityBlockingTargetEP7CEntityRK7CVectorf");
__attribute__((weak)) bool StubBlocking(void*, const CVector&,
                                        float) {
    return g_blocking;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saveBytes.insert(g_saveBytes.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_loadBytes.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised reads
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void*)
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubPointNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void* StubPointNew(std::size_t size) {
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubPointDelete(void* p) asm("_ZN11CPointRoutedlEPv");
void StubPointDelete(void* p) { std::free(p); }
void StubLeaveCar(void*, void*, int32, int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void StubLeaveCar(void*, void*, int32, int32, bool, bool) {
    ++g_leaveCar;
}
void StubStandStill(void*, int32 time, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float) {
    ++g_standStill;
    g_standStillTime = time;
}
void StubFine(void* self, float ratio, CVector point, float,
              void*)
    asm("_ZN24CTaskSimpleGoToPointFineC1Ef7CVectorfP7CEntity");
void StubFine(void* self, float ratio, CVector point, float,
              void*) {
    ++g_fine;
    g_fineRatio = ratio;
    g_finePoint = point;
    Put<uint8>(self, 0x24, 0xF0);
}
float StubBaseRatio(int32 state)
    asm("_ZN24CTaskSimpleGoToPointFine9BaseRatioE10eMoveState");
float StubBaseRatio(int32 state) { return state * 1.0f; }
void StubSetRatio(void*, float ratio)
    asm("_ZN24CTaskSimpleGoToPointFine12SetMoveRatioEf");
void StubSetRatio(void*, float ratio) {
    ++g_setRatio;
    g_lastRatio = ratio;
}
bool StubGoingForDoor(const void*)
    asm("_ZNK24CTaskComplexWalkRoundCar12GoingForDoorEv");
bool StubGoingForDoor(const void*) { return g_goingForDoor; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fence; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeError; }
} // extern "C"

namespace {
using Task = CTaskComplexFollowPointRoute;
struct TestTask : Task {
    using Task::CalcBlendRatio;
    using Task::CalcGoToTaskType;
    using Task::CreateSubTask;
    using Task::GetLastWaypoint;
    using Task::GetNextWaypoint;
    using Task::GetSubTaskType;
    using Task::Task;
};
CPointRoute Route(std::vector<CVector> points) {
    CPointRoute route;
    route.m_iRouteSize = static_cast<int32>(points.size());
    for (std::size_t i = 0; i < points.size(); i++)
        route.m_routePoints[i] = points[i];
    return route;
}
TestTask* NewTask(int32 mode = 0, bool blending = false,
                  bool standStill = false, bool overshoot = false,
                  int32 move = 4) {
    CPointRoute route =
        Route({CVector(0, 0, 0), CVector(10, 0, 0),
               CVector(10, 10, 0)});
    return new TestTask(move, route, mode, 0.5f, 5.0f, overshoot,
                        blending, standStill);
}
void FreeTask(Task* task) {
    task->~Task();
    StubTaskDelete(task);
}
void FreeSub(CTask* task) { StubTaskDelete(task); }
} // namespace

int main() {
    ResetFakes();
    assert(Task::ms_fTargetRadius == 0.5f);
    assert(Task::ms_fSlowDownDistance == 5.0f);
    assert(Task::ms_pointRoute.m_iRouteSize == 0);

    // Ctor / Clone / GetTaskType / SetRoute
    {
        TestTask* task = NewTask(1, true, true, true, 6);
        assert(task->GetTaskType() == 905);
        assert(task->m_iMode == 1 && task->m_iMoveState == 6);
        assert(task->m_pRoute->m_iRouteSize == 3);
        assert(task->m_pRoute->m_routePoints[2].y == 10.0f);
        assert(task->m_bMustOvershootTarget == 1);
        assert(task->m_bStandStillAfterMove == 1);
        assert(task->m_bUseBlending == 1);
        assert(task->m_bNewRoute == 1);
        assert(task->m_bSlowingDown == 0);
        assert(task->m_bSpeedingUp == 1); // ctor blending block
        assert(task->m_SpeedDecreaseAmt == 0.0f);
        assert(task->m_iProgress == 0);
        assert(task->m_iRouteTraversals == 0);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iMode == 1 && clone->m_iMoveState == 6);
        assert(clone->m_pRoute->m_routePoints[1].x == 10.0f);
        assert(clone->m_bStandStillAfterMove == 1);
        FreeTask(clone);

        task->m_iProgress = 2;
        task->m_bNewRoute = 0;
        CPointRoute same =
            Route({CVector(0, 0, 0), CVector(10, 0, 0),
                   CVector(10, 10, 0)});
        task->SetRoute(same, 0.5f, 5.0f, false);
        assert(task->m_iProgress == 2); // no-op
        assert(task->m_bNewRoute == 0);
        task->SetRoute(same, 0.5f, 5.0f, true);
        assert(task->m_iProgress == 0 && task->m_bNewRoute == 1);
        task->m_iProgress = 1;
        CPointRoute other = Route({CVector(1, 2, 3)});
        task->SetRoute(other, 1.0f, 2.0f, false);
        assert(task->m_pRoute->m_iRouteSize == 1);
        assert(task->m_fTargetRadius == 1.0f);
        assert(task->m_iProgress == 0);
        FreeTask(task);
    }

    // MakeAbortable: blocking shrink + priority 0 clears route
    {
        ResetFakes();
        TestTask* task = NewTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Put<float>(g_sub.b, 0x20, 2.0f);
        g_eventType = 1;
        Put<void*>(g_event.b, 0x18, g_entity.b);
        Put<void*>(g_entity.b, 0x18, nullptr);
        Put<CVector>(g_entity.b, 0x8, CVector(3, 4, 0));
        Put<CVector>(g_entity.b, 0x68, CVector(0, 0, 0));
        g_blocking = true;
        assert(task->MakeAbortable(
            Ped(), 1, reinterpret_cast<CEvent*>(g_event.b)));
        assert(Near(Get<float>(g_sub.b, 0x20), 5.0f));
        assert(task->m_pRoute->m_iRouteSize == 3);
        assert(task->MakeAbortable(Ped(), 0, nullptr));
        assert(task->m_pRoute->m_iRouteSize == 0);
        assert(g_subAbortCalls == 2);
        FreeTask(task);
    }

    // GetSubTaskType modes
    {
        ResetFakes();
        TestTask* task = NewTask(0, true, true);
        assert(task->GetSubTaskType() == 900);
        task->m_iProgress = 2;
        assert(task->GetSubTaskType() == 903);
        task->m_bStandStillAfterMove = 0;
        assert(task->GetSubTaskType() == 900);
        task->m_iProgress = 3;
        task->m_bWillSlowDown = 1;
        task->m_bSlowingDown = 1;
        assert(task->GetSubTaskType() == 1302); // SINGLE
        assert(task->m_iRouteTraversals == 1);
        assert(task->m_bWillSlowDown == 0);
        assert(task->m_bSlowingDown == 0);
        task->m_iProgress = 9;
        assert(task->GetSubTaskType() == 200);
        task->m_pRoute->m_iRouteSize = 0;
        assert(task->GetSubTaskType() == 1302);
        FreeTask(task);

        task = NewTask(1); // RETURN: reverse once
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 900);
        assert(task->m_iProgress == 0);
        assert(task->m_pRoute->m_routePoints[0].x == 10.0f);
        assert(task->m_pRoute->m_routePoints[0].y == 10.0f);
        assert(task->m_iRouteTraversals == 1);
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 1302);
        assert(task->m_iRouteTraversals == 2);
        FreeTask(task);

        task = NewTask(2); // SEASON: reverse every time
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 900);
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 900);
        assert(task->m_pRoute->m_routePoints[0].x == 0.0f);
        FreeTask(task);

        task = NewTask(3, false, true); // LOOP
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 900);
        assert(task->m_iProgress == 0);
        FreeTask(task);

        task = NewTask(9);
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 200);
        assert(task->m_iRouteTraversals == 1);
        FreeTask(task);
    }

    // CreateSubTask variants
    {
        ResetFakes();
        TestTask* task = NewTask(0, false, false, true, 6);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CTask* sub = task->CreateSubTask(200, Ped());
        assert(g_allocSizes.back() == 0x10);
        FreeSub(sub);
        sub = task->CreateSubTask(203, Ped());
        assert(g_standStill == 1 && g_standStillTime == 20000);
        FreeSub(sub);
        Put<void*>(g_ped.b, 0x708, g_entity.b);
        sub = task->CreateSubTask(704, Ped());
        assert(g_leaveCar == 1);
        FreeSub(sub);
        task->m_iProgress = 1;
        sub = task->CreateSubTask(900, Ped());
        assert(Get<int32>(sub, 0x10) == 6);
        assert(Get<CVector>(sub, 0x14).x == 10.0f);
        assert(Get<float>(sub, 0x20) == 0.5f);
        assert((Get<uint8>(sub, 0x25) & 0x8) != 0); // overshoot
        assert((Get<uint8>(sub, 0x25) & 0xE0) == 0xA0);
        FreeSub(sub);
        // 926 while slowing from 900 copies flag low nibble
        task->m_bSlowingDown = 1;
        Put<uint8>(g_sub.b, 0x24, 0x5A);
        sub = task->CreateSubTask(926, Ped());
        assert(g_fine == 1 && Near(g_fineRatio, 6.0f));
        assert(Get<uint8>(sub, 0x24) == 0xFA);
        FreeSub(sub);
        assert(task->CreateSubTask(1302, Ped()) == nullptr);
        assert(task->CreateSubTask(999, Ped()) == nullptr);
        FreeTask(task);

        // 903 slow-down by mode; allocation flag bit1 quirk
        task = NewTask(0, false, true, false, 6);
        task->m_iProgress = 2;
        sub = task->CreateSubTask(903, Ped());
        assert(Get<CVector>(sub, 0x1C).y == 10.0f);
        // 0xAB flag byte keeps bit1 -> radius floored, slow 0
        assert(Get<float>(sub, 0x28) == 1.0f);
        assert(Get<float>(sub, 0x2C) == 0.0f);
        FreeSub(sub);
        FreeTask(task);
        task = NewTask(3, false, true, false, 4);
        task->m_fTargetRadius = 2.0f;
        sub = task->CreateSubTask(903, Ped());
        assert(Get<float>(sub, 0x28) == 2.0f); // above floor
        assert(Get<float>(sub, 0x2C) == 0.0f); // LOOP slow 0
        FreeSub(sub);
        FreeTask(task);
    }

    // CreateNextSubTask
    {
        ResetFakes();
        TestTask* task = NewTask(0, false, true);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        for (int type : {1302, 200, 203}) {
            g_subType = type;
            assert(task->CreateNextSubTask(Ped()) == nullptr);
        }
        g_subType = 704;
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        Put<uint8>(g_ped.b, 0x585, 0);
        CTask* sub = task->CreateNextSubTask(Ped()); // first
        assert(sub != nullptr);
        FreeSub(sub);
        g_subType = 900;
        task->m_iProgress = 1;
        sub = task->CreateNextSubTask(Ped());
        assert(task->m_iProgress == 2);
        assert(Get<CVector>(sub, 0x1C).y == 10.0f); // 903
        FreeSub(sub);
        FreeTask(task);

        task = NewTask(0, false, false);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task->m_iProgress = 2;
        g_subType = 900;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(task->m_iProgress == 2);
        FreeTask(task);
    }

    // CreateFirstSubTask
    {
        ResetFakes();
        TestTask* task = NewTask(0);
        task->m_pRoute->m_iRouteSize = 0;
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x10); // 200 none
        assert(task->m_bNewRoute == 0);
        FreeSub(sub);
        FreeTask(task);

        task = NewTask(0);
        Put<uint8>(g_ped.b, 0x585, 1);
        sub = task->CreateFirstSubTask(Ped());
        assert(g_leaveCar == 1);
        FreeSub(sub);
        FreeTask(task);
        Put<uint8>(g_ped.b, 0x585, 0);

        // SINGLE keeps progress
        task = NewTask(0, false, true);
        task->m_iProgress = 2;
        sub = task->CreateFirstSubTask(Ped());
        assert(task->m_iProgress == 2);
        FreeSub(sub);
        FreeTask(task);

        // LOOP picks segment projection: ped beside segment
        // (10,0)->(10,10) starts at progress 2
        task = NewTask(3);
        SetPedPos(CVector(12, 5, 0));
        sub = task->CreateFirstSubTask(Ped());
        assert(task->m_iProgress == 2);
        FreeSub(sub);
        FreeTask(task);

        // Fallback nearest point when no projection inside
        task = NewTask(3);
        SetPedPos(CVector(100, 100, 0));
        sub = task->CreateFirstSubTask(Ped());
        assert(task->m_iProgress == 2);
        FreeSub(sub);
        FreeTask(task);
        SetPedPos(CVector(0, 0, 0));
    }

    // CalcGoToTaskType + waypoints
    {
        ResetFakes();
        TestTask* task = NewTask(3, true, false, false, 7);
        task->m_iProgress = 1; // sharp 90-degree turn
        task->m_SpeedDecreaseAmt = 2.0f;
        assert(task->CalcGoToTaskType(Ped(), 900) == 900);
        assert(task->m_bWillSlowDown == 1);
        assert(task->m_SpeedDecreaseDistance == 5.0f);
        assert(task->m_SpeedIncreaseAmt == 2.0f);
        assert(task->m_SpeedDecreaseAmt > 0.0f);
        task->m_bSlowingDown = 1;
        assert(task->CalcGoToTaskType(Ped(), 903) == 926);
        assert(task->m_bSlowingDown == 0);
        assert(task->m_bSpeedingUp == 1);
        FreeTask(task);

        task = NewTask(3, true, false, false, 4); // move < 5
        task->m_bSlowingDown = 1;
        assert(task->CalcGoToTaskType(Ped(), 200) == 200);
        assert(task->m_bSlowingDown == 0);
        assert(task->m_bSpeedingUp == 0);
        // waypoints
        task->m_iProgress = 0;
        assert(task->GetLastWaypoint(Ped()).x == 0.0f); // ped
        task->m_iRouteTraversals = 1;
        assert(task->GetLastWaypoint(Ped()).y == 10.0f);
        task->m_iProgress = 2;
        assert(task->GetNextWaypoint(Ped()).x == 0.0f); // wrap
        task->m_iMode = 0;
        assert(task->GetNextWaypoint(Ped()).x == 10.0f);
        task->m_iMode = 9;
        assert(task->GetNextWaypoint(Ped()).x == 0.0f);
        assert(task->GetLastWaypoint(Ped()).y == 0.0f);
        FreeTask(task);
    }

    // CalcBlendRatio
    {
        ResetFakes();
        TestTask* task = NewTask(0, true, false, false, 6);
        task->m_iProgress = 1;
        task->m_SpeedDecreaseDistance = 10.0f;
        task->m_SpeedDecreaseAmt = 1.0f;
        SetPedPos(CVector(10, 0, 0)); // at point: t=0
        assert(Near(task->CalcBlendRatio(Ped(), true), 5.0f));
        SetPedPos(CVector(100, 0, 0));
        assert(task->CalcBlendRatio(Ped(), true) == -1.0f);
        task->m_SpeedIncreaseDistance = 10.0f;
        task->m_SpeedIncreaseAmt = 1.0f;
        SetPedPos(CVector(0, 0, 0)); // at last waypoint
        assert(Near(task->CalcBlendRatio(Ped(), false), 5.0f));
        FreeTask(task);
    }

    // ControlSubTask
    {
        ResetFakes();
        TestTask* task = NewTask(0, true, true, false, 6);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task->m_bNewRoute = 0;
        g_subType = 704;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        g_subType = 900;
        Put<int32>(g_intel.b, 0x414, 31); // stuck
        assert(task->ControlSubTask(Ped()) == nullptr);
        Put<int32>(g_intel.b, 0x414, 0);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        // blending + 200 clears blend flags
        g_subType = 200;
        task->m_bWillSlowDown = 1;
        task->m_bSlowingDown = 1;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task->m_bWillSlowDown == 0);
        assert(task->m_bSlowingDown == 0);
        // willSlow -> create fine subtask with ratio
        g_subType = 900;
        task->m_iProgress = 1;
        task->m_SpeedDecreaseDistance = 20.0f;
        task->m_SpeedDecreaseAmt = 1.0f;
        task->m_bWillSlowDown = 1;
        SetPedPos(CVector(9, 0, 0));
        CTask* sub = task->ControlSubTask(Ped());
        assert(sub != reinterpret_cast<CTask*>(g_sub.b));
        assert(g_fine == 1 && g_setRatio == 1);
        assert(task->m_bSlowingDown == 1);
        FreeSub(sub);
        // speeding finished -> back to 900
        g_subType = 926;
        task->m_bSlowingDown = 0;
        task->m_bSpeedingUp = 1;
        task->m_SpeedIncreaseDistance = 1.0f;
        SetPedPos(CVector(100, 0, 0));
        sub = task->ControlSubTask(Ped());
        assert(task->m_bSpeedingUp == 0);
        assert(Get<CVector>(sub, 0x14).x == 10.0f);
        FreeSub(sub);
        // new route -> CreateFirst
        task->m_bNewRoute = 1;
        task->m_iProgress = 0;
        SetPedPos(CVector(0, 0, 0));
        sub = task->ControlSubTask(Ped());
        assert(sub != nullptr);
        assert(task->m_bNewRoute == 0);
        FreeSub(sub);
        FreeTask(task);
    }

    // Serialize / CreateTask round trip
    {
        ResetFakes();
        useDataFence = 1;
        TestTask* task = NewTask(2, true, true, true, 6);
        task->Serialize();
        assert(g_serializeError == 0);
        assert(g_fence == 9);
        assert(g_saveBytes.size() ==
               4 + 4 + 0x64 + 4 + 4 + 4 + 1 + 1 + 1);
        // Build load stream: fence(2) before each value;
        // first saved int is task type, not loaded here.
        const int sizes[] = {4, 4, 0x64, 4, 4, 4, 1, 1, 1};
        std::size_t pos = 4;
        for (int i = 1; i < 9; i++) {
            g_loadBytes.push_back(0);
            g_loadBytes.push_back(0);
            g_loadBytes.insert(g_loadBytes.end(),
                               g_saveBytes.begin() + pos,
                               g_saveBytes.begin() + pos +
                                   sizes[i]);
            pos += sizes[i];
        }
        g_fence = 0;
        Task* loaded = static_cast<Task*>(Task::CreateTask());
        assert(loaded->m_iMoveState == 6);
        assert(loaded->m_iMode == 2);
        assert(loaded->m_pRoute->m_iRouteSize == 3);
        assert(loaded->m_pRoute->m_routePoints[2].y == 10.0f);
        assert(loaded->m_bMustOvershootTarget == 1);
        assert(loaded->m_bUseBlending == 1);
        assert(loaded->m_bStandStillAfterMove == 1);
        FreeTask(loaded);
        FreeTask(task);
        useDataFence = 0;
    }

    std::printf("ok\n");
    return 0;
}
