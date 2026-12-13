// Host tests for CTaskComplexFollowNodeRoute
// (source/game/Task/TaskComplexFollowNodeRoute.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front), the rest are strong and live
// only here. No libc/libm/std::/global new/delete stubs.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexFollowNodeRoute.h"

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

Raw g_ped, g_matrix, g_intel, g_event, g_entity, g_sub;
void* g_subVtable[16];
void* g_pedVtable[16];
void* g_eventVtable[4];
int g_subType = 900;
bool g_subAbort = true;
int g_subAbortCalls = 0;
int g_pedSlot15 = 0;
CVector g_pedSlot15Target;
int g_eventType = 0;

int g_computeRoute = 0;
CVector g_routeFrom, g_routeTo;
CNodeAddress g_routeStart;
std::vector<CNodeAddress> g_routeFill;
bool g_adjacent = false;
bool g_groundFound = false;
float g_groundZ = 0.0f;
int g_wanderClear = 4;
bool g_blocking = false;
bool g_temporary = false;
void* g_group = nullptr;
void* g_pedInterior = nullptr;
void* g_vecInterior = nullptr;
int g_leaveCar = 0, g_standStill = 0, g_fine = 0, g_setRatio = 0;
float g_lastRatio = 0.0f, g_fineRatio = 0.0f;
CVector g_finePoint;
int g_fence = 0, g_serializeError = 0;
std::vector<uint8> g_saveBytes, g_loadBytes;
std::size_t g_loadPos = 0;

int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32, const void*) {
    ++g_subAbortCalls;
    return g_subAbort;
}
void FakePedSlot15(void*, int32, float x, float y, float z) {
    ++g_pedSlot15;
    g_pedSlot15Target = CVector(x, y, z);
}
int32 FakeEventType(const void*) { return g_eventType; }

void ResetFakes() {
    g_subType = 900;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_pedSlot15 = 0;
    g_eventType = 0;
    g_computeRoute = 0;
    g_routeFill.clear();
    g_adjacent = false;
    g_groundFound = false;
    g_wanderClear = 4;
    g_blocking = false;
    g_temporary = false;
    g_group = g_pedInterior = g_vecInterior = nullptr;
    g_leaveCar = g_standStill = g_fine = g_setRatio = 0;
    g_fence = g_serializeError = 0;
    g_saveBytes.clear();
    g_loadBytes.clear();
    g_loadPos = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_event.b, 0, sizeof(g_event.b));
    std::memset(g_entity.b, 0, sizeof(g_entity.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    for (void*& slot : g_pedVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_pedVtable[15] = reinterpret_cast<void*>(&FakePedSlot15);
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<float>(g_intel.b, 0x178, 10.0f);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_event.b, 0, g_eventVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void SetPedPos(CVector pos) {
    Put<CVector>(g_matrix.b, 0x30, pos);
}
void SetNode(int region, int index, int16 x, int16 y, int16 z) {
    // ThePaths.pNodes[region] -> static node array
    static Raw nodes[8];
    Put<void*>(&ThePaths, 0x1008 + region * 8, nodes[region].b);
    char* node = nodes[region].b + index * 0x28;
    Put<int16>(node, 0x10, x);
    Put<int16>(node, 0x12, y);
    Put<int16>(node, 0x14, z);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1000;
char interiorMan[16] asm("g_interiorMan");
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"
CPathFind ThePaths;
CNodeAddress EmptyNodeAddress{0xFFFF, 0xFFFF};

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
__attribute__((weak)) void StubComputeRoute(
    void*, uint8, const CVector& from, const CVector& to,
    const CNodeAddress& start, CNodeRoute& route)
    asm("_ZN9CPathFind12ComputeRouteEhRK7CVectorS2_RK12CNodeAddressR10CNodeRoute");
__attribute__((weak)) void StubComputeRoute(
    void*, uint8, const CVector& from, const CVector& to,
    const CNodeAddress& start, CNodeRoute& route) {
    ++g_computeRoute;
    g_routeFrom = from;
    g_routeTo = to;
    g_routeStart = start;
    route.m_iRouteSize =
        static_cast<int32>(g_routeFill.size());
    for (std::size_t i = 0; i < g_routeFill.size(); i++)
        route.m_routePoints[i] = g_routeFill[i];
}
__attribute__((weak)) bool StubAdjacent(void*, CNodeAddress,
                                        CNodeAddress)
    asm("_ZN9CPathFind22These2NodesAreAdjacentE12CNodeAddressS0_");
__attribute__((weak)) bool StubAdjacent(void*, CNodeAddress,
                                        CNodeAddress) {
    return g_adjacent;
}
__attribute__((weak)) float StubGroundZ(float, float, float,
                                        bool* found, void**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
__attribute__((weak)) float StubGroundZ(float, float, float,
                                        bool* found, void**) {
    *found = g_groundFound;
    return g_groundZ;
}
__attribute__((weak)) int32 StubWanderClear(const CVector&,
                                            const CVector&, float,
                                            int32)
    asm("_ZN20CPedGeometryAnalyser17IsWanderPathClearERK7CVectorS2_fi");
__attribute__((weak)) int32 StubWanderClear(const CVector&,
                                            const CVector&, float,
                                            int32) {
    return g_wanderClear;
}
__attribute__((weak)) bool StubBlocking(void*, const CVector&,
                                        float)
    asm("_ZN20CPedGeometryAnalyser22IsEntityBlockingTargetEP7CEntityRK7CVectorf");
__attribute__((weak)) bool StubBlocking(void*, const CVector&,
                                        float) {
    return g_blocking;
}
__attribute__((weak)) bool StubTemporary(const void*)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
__attribute__((weak)) bool StubTemporary(const void*) {
    return g_temporary;
}
__attribute__((weak)) void* StubGroup(void*, void*)
    asm("_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed");
__attribute__((weak)) void* StubGroup(void*, void*) {
    return g_group;
}
__attribute__((weak)) void* StubPedInterior(void*, void*)
    asm("_ZN17InteriorManager_c15GetPedsInteriorEP4CPed");
__attribute__((weak)) void* StubPedInterior(void*, void*) {
    return g_pedInterior;
}
__attribute__((weak)) void* StubVecInterior(void*, CVector*)
    asm("_ZN17InteriorManager_c18GetVectorsInteriorEP7CVector");
__attribute__((weak)) void* StubVecInterior(void*, CVector*) {
    return g_vecInterior;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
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
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void* StubPointNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void* StubPointNew(std::size_t size) {
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubPointDelete(void* p) asm("_ZN11CPointRoutedlEPv");
void StubPointDelete(void* p) { std::free(p); }
void* StubNodeNew(std::size_t size) asm("_ZN10CNodeRoutenwEm");
void* StubNodeNew(std::size_t size) {
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubNodeDelete(void* p) asm("_ZN10CNodeRoutedlEPv");
void StubNodeDelete(void* p) { std::free(p); }
void StubLeaveCar(void*, void*, int32, int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void StubLeaveCar(void*, void*, int32, int32, bool, bool) {
    ++g_leaveCar;
}
void StubStandStill(void*, int32, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32, bool, bool, float) {
    ++g_standStill;
}
void StubFine(void*, float ratio, CVector point, float, void*)
    asm("_ZN24CTaskSimpleGoToPointFineC1Ef7CVectorfP7CEntity");
void StubFine(void*, float ratio, CVector point, float, void*) {
    ++g_fine;
    g_fineRatio = ratio;
    g_finePoint = point;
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
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fence; }
void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saveBytes.insert(g_saveBytes.end(), p, p + size);
}
void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_loadBytes.data() + g_loadPos, size);
    g_loadPos += size;
}
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeError; }
} // extern "C"

namespace {
using Task = CTaskComplexFollowNodeRoute;
Task* NewTask(int32 move = 4, CVector target = CVector(10, 0, 0),
              bool blending = false, int32 time = -1,
              bool keep = false) {
    return new Task(move, target, 0.5f, 3.0f, 2.0f, keep, time,
                    blending);
}
void FreeTask(Task* task) {
    // D0 path: destructor + CTask::operator delete
    task->~Task();
    StubTaskDelete(task);
}
void SetRoute(Task* task, std::vector<CVector> points,
              int32 progress = 0) {
    task->m_pPointRoute->m_iRouteSize =
        static_cast<int32>(points.size());
    for (std::size_t i = 0; i < points.size(); i++)
        task->m_pPointRoute->m_routePoints[i] = points[i];
    task->m_iProgress = progress;
}
} // namespace

int main() {
    ResetFakes();
    assert(Task::ms_fTargetRadius == 0.5f);
    assert(Task::ms_fSlowDownDistance == 3.0f);
    assert(Task::ms_iDefaultTime == 50000);

    // Ctor / dtor / Clone / GetTaskType
    {
        Task* task = NewTask(6, CVector(1, 2, 3), true, 5000,
                             true);
        assert(task->GetTaskType() == 906);
        assert(task->m_iMoveState == 6);
        assert(task->m_vTarget.x == 1 && task->m_vTarget.z == 3);
        assert(task->m_bKeepNodesHeadingAwayFromTarget == 1);
        assert(task->m_bUseBlending == 1);
        assert(task->m_bSlowingDown == 0 &&
               task->m_bSpeedingUp == 0);
        assert(task->m_SpeedDecreaseAmt == 0.0f);
        assert(task->m_pPointRoute->m_iRouteSize == 0);
        assert(task->m_pNodeRoute->m_iRouteSize == 0);
        assert(task->m_pNodeRoute->m_routePoints[0].Region ==
               0xFFFF);
        assert(task->m_startNode.Region == 0xFFFF);
        assert(task->m_CurrentNode.Region == 0xFFFF);
        assert(task->GetRouteSize() == 0);
        task->m_startNode = CNodeAddress(3, 7);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iMoveState == 6);
        assert(clone->m_startNode.Region == 3 &&
               clone->m_startNode.Index == 7);
        assert(clone->m_bUseBlending == 1);
        FreeTask(clone);
        FreeTask(task);
    }

    // StopTimer
    {
        ResetFakes();
        Task* task = NewTask();
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 100;
        task->m_timer.m_iDuration = 5000;
        timerMs = 1100;
        task->StopTimer(reinterpret_cast<CEvent*>(g_event.b));
        assert(task->m_timer.m_bIsStopped == 1);
        assert(task->m_timer.m_iDuration == 4000);
        g_temporary = true;
        task->m_timer.m_bIsStopped = 0;
        task->StopTimer(reinterpret_cast<CEvent*>(g_event.b));
        assert(task->m_timer.m_bIsStopped == 0);
        FreeTask(task);
    }

    // MakeAbortable: blocking entity shrinks subtask radius
    {
        ResetFakes();
        Task* task = NewTask();
        SetRoute(task, {CVector(0, 0, 0), CVector(10, 0, 0)});
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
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
        assert(g_subAbortCalls == 1);
        FreeTask(task);
    }

    // SetTarget no-op vs change; ComputeRoute appends target
    {
        ResetFakes();
        SetPedPos(CVector(0, 0, 0));
        Put<float>(g_intel.b, 0x178, 1.0f); // force route compute
        g_routeFill = {CNodeAddress(0, 0), CNodeAddress(0, 1)};
        SetNode(0, 0, 72, 0, 0);  // (9,0,0)
        SetNode(0, 1, 76, 0, 0);  // (9.5,0,0)
        Task* task = NewTask(4, CVector(10, 0, 0));
        task->SetTarget(Ped(), CVector(10, 0, 0), 0.5f, 3.0f,
                        2.0f, false);
        assert(g_computeRoute == 0);
        task->SetTarget(Ped(), CVector(10, 0, 0), 0.5f, 3.0f,
                        2.0f, true);
        assert(g_computeRoute == 1);
        assert(task->m_bNewTarget == 1);
        assert(task->GetRouteSize() == 3);
        assert(task->m_pPointRoute->m_routePoints[0].x == 9.0f);
        assert(task->m_pPointRoute->m_routePoints[2].x == 10.0f);
        assert(task->m_bLastRoutePointIsTarget == 1);
        assert(task->m_iProgress == 0);
        assert(task->m_CurrentNode.Index == 0);
        FreeTask(task);
    }

    // ComputePathNodes: straight line clears route; ground snap
    {
        ResetFakes();
        SetPedPos(CVector(0, 0, 0));
        Put<float>(g_intel.b, 0x178, 20.0f);
        g_groundFound = true;
        g_groundZ = 4.0f;
        Task* task = NewTask(4, CVector(10, 0, 0));
        task->SetTarget(Ped(), CVector(10, 0, 0), 0.5f, 3.0f,
                        2.0f, true);
        assert(g_computeRoute == 0);
        assert(task->m_vTarget.z == 5.0f);
        assert(task->GetRouteSize() == 1);
        FreeTask(task);
    }

    // GetSubTaskType via CreateFirst/CreateNext flow
    {
        ResetFakes();
        SetPedPos(CVector(0, 0, 0));
        Put<float>(g_intel.b, 0x178, 1.0f);
        g_routeFill = {CNodeAddress(0, 0)};
        SetNode(0, 0, 72, 0, 0);
        Task* task = NewTask(4, CVector(10, 0, 0), false, 5000);
        timerMs = 2000;
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(task->m_timer.m_bIsActive == 1);
        assert(task->m_timer.m_iStartTime == 2000);
        assert(task->m_timer.m_iDuration == 5000);
        // 900 go-to-point inline fields
        assert(Get<int32>(sub, 0x10) == 4);
        assert(Get<CVector>(sub, 0x14).x == 9.0f);
        assert(Get<float>(sub, 0x20) == 0.5f);
        StubTaskDelete(sub);
        // Next: progress 1 of 2 -> 903 stand-still variant
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 900;
        sub = task->CreateNextSubTask(Ped());
        assert(task->m_iProgress == 1);
        assert(Get<int32>(sub, 0x18) == 4);
        assert(Get<CVector>(sub, 0x1C).x == 10.0f);
        assert(Get<float>(sub, 0x28) == 0.5f);
        StubTaskDelete(sub);
        // Next: progress 2 == size -> 1302 -> nullptr
        g_subType = 903;
        sub = task->CreateNextSubTask(Ped());
        assert(sub == nullptr);
        assert(task->m_iProgress == 2);
        FreeTask(task);
    }

    // CreateFirst in vehicle -> leave car; timer timeout
    {
        ResetFakes();
        Put<uint8>(g_ped.b, 0x585, 1);
        Task* task = NewTask();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_leaveCar == 1);
        StubTaskDelete(sub);
        Put<uint8>(g_ped.b, 0x585, 0);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 203;
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 0;
        task->m_timer.m_iDuration = 10;
        timerMs = 100;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_pedSlot15 == 1);
        FreeTask(task);
    }

    // CalcGoToTaskType sharp turn + CalcBlendRatio + Control
    {
        ResetFakes();
        SetPedPos(CVector(0, 0, 0));
        Task* task = NewTask(7, CVector(10, 10, 0), true);
        SetRoute(task, {CVector(10, 0, 0), CVector(10, 10, 0)},
                 0);
        task->m_bLastRoutePointIsTarget = 1;
        // CreateFirst would recompute; call Control path instead:
        // set slowing state and a 926 subtask near the point.
        task->m_bSlowingDown = 1;
        task->m_SpeedDecreaseDistance = 20.0f;
        task->m_SpeedDecreaseAmt = 1.0f;
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 926;
        CTask* out = task->ControlSubTask(Ped());
        assert(out == task->m_pSubTask);
        assert(g_setRatio == 1);
        assert(g_lastRatio >= 4.75f); // BaseRatio(4)+0.75 floor
        FreeTask(task);
    }

    // Control: will-slow-down creates fine subtask
    {
        ResetFakes();
        SetPedPos(CVector(9, 0, 0));
        Task* task = NewTask(6, CVector(10, 0, 0), true);
        SetRoute(task, {CVector(10, 0, 0), CVector(10, 10, 0)},
                 0);
        task->m_bWillSlowDown = 1;
        task->m_SpeedDecreaseDistance = 4.0f;
        task->m_SpeedDecreaseAmt = 1.5f;
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 900;
        CTask* out = task->ControlSubTask(Ped());
        assert(out != task->m_pSubTask);
        assert(g_fine == 1);
        assert(task->m_bSlowingDown == 1);
        assert(task->m_bWillSlowDown == 0);
        StubTaskDelete(out);
        FreeTask(task);
    }

    // Serialize / CreateTask round trip with fence
    {
        ResetFakes();
        useDataFence = 1;
        Task* task = NewTask(6, CVector(1, 2, 3), true, 1234,
                             true);
        task->Serialize();
        assert(g_serializeError == 0);
        assert(g_fence == 9);
        // Build load stream: fence(2) before each value
        g_loadBytes.clear();
        std::size_t pos = 0;
        const int sizes[] = {4, 4, 12, 4, 4, 4, 4, 4, 4};
        // first saved int is task type, not loaded by CreateTask
        pos += 4;
        for (int i = 1; i < 9; i++) {
            g_loadBytes.push_back(0);
            g_loadBytes.push_back(0);
            g_loadBytes.insert(g_loadBytes.end(),
                               g_saveBytes.begin() + pos,
                               g_saveBytes.begin() + pos +
                                   sizes[i]);
            pos += sizes[i];
        }
        Task* loaded =
            static_cast<Task*>(Task::CreateTask());
        assert(loaded->m_iMoveState == 6);
        assert(loaded->m_vTarget.y == 2.0f);
        assert(loaded->m_iTime == 1234);
        assert(loaded->m_bUseBlending == 1);
        assert(loaded->m_bKeepNodesHeadingAwayFromTarget == 1);
        FreeTask(loaded);
        FreeTask(task);
        useDataFence = 0;
    }

    std::printf("test_task_complex_follow_node_route OK\n");
    return 0;
}
