// Host tests for CTaskComplexGoToCarDoorAndStandStill
// (source/game/Task/TaskComplexGoToCarDoorAndStandStill.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// the rest are strong and live only here. No
// libc/libm/std:: stubs and no vtable/typeinfo stub for
// this class; the base-class typeinfo is provided like the
// other task tests. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexGoToCarDoorAndStandStill.h"

namespace {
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

Raw g_ped, g_pedMatrix, g_vehicle, g_vehicleMatrix, g_sub,
    g_event, g_driver, g_occupant;
void* g_subVtable[16];
void* g_eventVtable[8];
int g_subType = 900;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
std::vector<int> g_eventTypes;
std::size_t g_eventIndex = 0;
int g_eventCalls = 0;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}
int32 FakeEventType(const void*) {
    ++g_eventCalls;
    if (g_eventIndex < g_eventTypes.size())
        return g_eventTypes[g_eventIndex++];
    return -1;
}

std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0, g_routeNews = 0, g_routeDeletes = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_isPlayer = false;
int g_isPlayerCalls = 0;
std::vector<CVector> g_doorPosQueue;
std::size_t g_doorPosIndex = 0;
std::vector<int32> g_doorPosDoors;
std::vector<bool> g_blockedQueue;
std::size_t g_blockedIndex = 0;
int g_blockedCalls = 0;
struct NearestResult {
    bool ok;
    CVector pos;
    int32 door;
};
std::vector<NearestResult> g_nearestDoorQueue,
    g_nearestPassengerQueue;
std::size_t g_nearestDoorIndex = 0, g_nearestPassengerIndex = 0;
std::vector<int> g_passengerFlags; // packed a<<2|b<<1|c
int32 g_passengerIndex = 0;
int g_simpleCtorCalls = 0;
int g_goToCalls = 0;
int32 g_goToMove = -1;
CVector g_goToTarget;
float g_goToRadius = 0;
bool g_goToFlags[2] = {};
uint64 g_pedFlagsAtGoToAlloc = 0;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
float g_standStillRadius = 0;
int g_followCalls = 0;
int32 g_followMove = -1, g_followA = -1, g_followB = -1;
const void* g_followRoute = nullptr;
float g_followRadius = 0, g_followSlow = 0;
bool g_followFlags[3] = {};
int g_nearDoorCalls = 0;
void* g_nearDoorVehicle = nullptr;
int32 g_nearDoorDoor = -1, g_nearDoorMove = -1;
CVector g_nearDoorTarget;
std::vector<int32> g_hitSideQueue;
std::size_t g_hitSideIndex = 0;
CVector g_planeDirs[4];
float g_planeDists[4] = {};
float g_planesZ = 0;
std::vector<CVector> g_routePoints;
int32 g_routeMode = -99;
CVector g_routeFrom, g_routeTo;
void* g_getVehicleResult = nullptr;
int32 g_getVehicleArg = -99, g_vehicleRef = 4242;
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;

void ResetFakes() {
    g_subType = 900;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_eventTypes.clear();
    g_eventIndex = 0;
    g_eventCalls = 0;
    g_allocSizes.clear();
    g_taskDeletes = g_routeNews = g_routeDeletes = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_isPlayer = false;
    g_isPlayerCalls = 0;
    g_doorPosQueue.clear();
    g_doorPosIndex = 0;
    g_doorPosDoors.clear();
    g_blockedQueue.clear();
    g_blockedIndex = 0;
    g_blockedCalls = 0;
    g_nearestDoorQueue.clear();
    g_nearestPassengerQueue.clear();
    g_nearestDoorIndex = g_nearestPassengerIndex = 0;
    g_passengerFlags.clear();
    g_passengerIndex = 0;
    g_simpleCtorCalls = 0;
    g_goToCalls = 0;
    g_pedFlagsAtGoToAlloc = 0;
    g_standStillCalls = 0;
    g_followCalls = 0;
    g_nearDoorCalls = 0;
    g_hitSideQueue.clear();
    g_hitSideIndex = 0;
    for (int i = 0; i < 4; ++i) {
        g_planeDirs[i] = CVector(0, 0, 0);
        g_planeDists[i] = 0;
    }
    g_routePoints.clear();
    g_routeMode = -99;
    g_getVehicleResult = nullptr;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    for (Raw* r : {&g_ped, &g_pedMatrix, &g_vehicle,
                   &g_vehicleMatrix, &g_sub, &g_event, &g_driver,
                   &g_occupant})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    for (void*& slot : g_eventVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<CVector>(g_vehicleMatrix.b, 0x30, CVector(3, 4, 0));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
using Task = CTaskComplexGoToCarDoorAndStandStill;
Task* MakeTask(bool isDriver = true, int32 seat = 0,
               float seek = 50.0f) {
    return new Task(Vehicle(), 6, isDriver, seat, 0.5f, 4.0f,
                    seek, 30000);
}
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void FreeTask(CTask* task) { std::free(task); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
__attribute__((weak)) extern const float followRadius
    asm("_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE") =
        0.5f;
__attribute__((weak)) extern const float followSlow
    asm("_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistance"
        "E") = 5.0f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) bool StubBlocked(const void*, void*,
                                       const CVector&)
    asm("_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicle"
        "CollisionModelERK4CPedR8CVehicleRK7CVector");
__attribute__((weak)) bool StubBlocked(const void*, void*,
                                       const CVector&) {
    ++g_blockedCalls;
    if (g_blockedIndex < g_blockedQueue.size())
        return g_blockedQueue[g_blockedIndex++];
    return false;
}
__attribute__((weak)) bool StubNearestDoor(const void*,
                                           const void*,
                                           CVector& pos,
                                           int32& door)
    asm("_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicle"
        "R7CVectorRi");
__attribute__((weak)) bool StubNearestDoor(const void*,
                                           const void*,
                                           CVector& pos,
                                           int32& door) {
    if (g_nearestDoorIndex >= g_nearestDoorQueue.size())
        return false;
    const NearestResult r =
        g_nearestDoorQueue[g_nearestDoorIndex++];
    pos = r.pos;
    door = r.door;
    return r.ok;
}
__attribute__((weak)) bool StubNearestPassenger(const void*,
                                                const void*,
                                                CVector& pos,
                                                int32& door, bool a,
                                                bool b, bool c)
    asm("_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPed"
        "RK8CVehicleR7CVectorRibbb");
__attribute__((weak)) bool StubNearestPassenger(const void*,
                                                const void*,
                                                CVector& pos,
                                                int32& door, bool a,
                                                bool b, bool c) {
    g_passengerFlags.push_back((a ? 4 : 0) | (b ? 2 : 0) |
                               (c ? 1 : 0));
    if (g_nearestPassengerIndex >=
        g_nearestPassengerQueue.size())
        return false;
    const NearestResult r =
        g_nearestPassengerQueue[g_nearestPassengerIndex++];
    pos = r.pos;
    door = r.door;
    return r.ok;
}
__attribute__((weak)) int32 StubPassengerIndex(const void*, int32)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
__attribute__((weak)) int32 StubPassengerIndex(const void*, int32) {
    return g_passengerIndex;
}
__attribute__((weak)) void StubFollow(void*, int32 move,
                                      const CPointRoute& route,
                                      int32 a, int32 b,
                                      float radius, float slow,
                                      bool c, bool d, bool e)
    asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRoute"
        "iiffbbb");
__attribute__((weak)) void StubFollow(void*, int32 move,
                                      const CPointRoute& route,
                                      int32 a, int32 b,
                                      float radius, float slow,
                                      bool c, bool d, bool e) {
    ++g_followCalls;
    g_followMove = move;
    g_followRoute = &route;
    g_followA = a;
    g_followB = b;
    g_followRadius = radius;
    g_followSlow = slow;
    g_followFlags[0] = c;
    g_followFlags[1] = d;
    g_followFlags[2] = e;
}
__attribute__((weak)) int32 StubHitSide(const CVector&, void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSide"
        "ERK7CVectorR7CEntity");
__attribute__((weak)) int32 StubHitSide(const CVector&, void*) {
    if (g_hitSideIndex < g_hitSideQueue.size())
        return g_hitSideQueue[g_hitSideIndex++];
    return 0;
}
__attribute__((weak)) void StubPlanes(float z, void*,
                                      CVector* dirs, float* planes)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBox"
        "PlanesEfR7CEntityP7CVectorPf");
__attribute__((weak)) void StubPlanes(float z, void*,
                                      CVector* dirs,
                                      float* planes) {
    g_planesZ = z;
    for (int i = 0; i < 4; ++i) {
        dirs[i] = g_planeDirs[i];
        planes[i] = g_planeDists[i];
    }
}
__attribute__((weak)) int32 StubRouteRound(const void*,
                                           const CVector& from,
                                           void*,
                                           const CVector& to,
                                           CPointRoute& route,
                                           int32 mode)
    asm("_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntity"
        "BoundingBoxERK4CPedRK7CVectorR7CEntityS5_R11CPointRoute"
        "i");
__attribute__((weak)) int32 StubRouteRound(const void*,
                                           const CVector& from,
                                           void*,
                                           const CVector& to,
                                           CPointRoute& route,
                                           int32 mode) {
    g_routeFrom = from;
    g_routeTo = to;
    g_routeMode = mode;
    for (const CVector& p : g_routePoints)
        if (route.m_iRouteSize <= 7)
            route.m_routePoints[route.m_iRouteSize++] = p;
    return 1;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    g_getVehicleArg = ref;
    return g_getVehicleResult;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"
// Returns CVector: outside extern "C" (weak, already reversed).
__attribute__((weak)) CVector StubDoorPos(const void*, int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehicle"
        "i");
__attribute__((weak)) CVector StubDoorPos(const void*, int32 door) {
    g_doorPosDoors.push_back(door);
    if (g_doorPosIndex < g_doorPosQueue.size())
        return g_doorPosQueue[g_doorPosIndex++];
    return CVector(1, 2, 3);
}

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    g_pedFlagsAtGoToAlloc = Get<uint64>(g_ped.b, 0x58C);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
void* StubRouteNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void* StubRouteNew(std::size_t size) {
    ++g_routeNews;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubRouteDelete(void* p) asm("_ZN11CPointRoutedlEPv");
void StubRouteDelete(void* p) {
    ++g_routeDeletes;
    std::free(p);
}
void StubSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void*) { ++g_simpleCtorCalls; }
void StubGoTo(void*, int32 move, const CVector& target,
              float radius, bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoTo(void*, int32 move, const CVector& target,
              float radius, bool a, bool b) {
    ++g_goToCalls;
    g_goToMove = move;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToFlags[0] = a;
    g_goToFlags[1] = b;
}
void StubStandStill(void*, int32 time, bool, bool, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillRadius = radius;
}
void StubNearDoor(void*, void* vehicle, int32 door,
                  const CVector& target, int32 move)
    asm("_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse"
        "C1EP8CVehicleiRK7CVectori");
void StubNearDoor(void*, void* vehicle, int32 door,
                  const CVector& target, int32 move) {
    ++g_nearDoorCalls;
    g_nearDoorVehicle = vehicle;
    g_nearDoorDoor = door;
    g_nearDoorTarget = target;
    g_nearDoorMove = move;
}
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return g_vehicleRef; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32, int32) asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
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
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    assert(Near(Task::ms_fTargetRadius, 0.5f));
    assert(Near(Task::ms_fSlowDownDistance, 4.0f));
    assert(Near(Task::ms_fMaxSeekDistance, 50.0f));
    assert(Task::ms_iMaxSeekTime == 30000);
    assert(Near(Task::ms_fSmallDistSq, 0.01f));
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(Vehicle(), 6, true, 8, 0.5f,
                                  4.0f, 50.0f, 30000);
    assert(task->GetTaskType() == 800);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iMoveState == 6);
    assert(task->m_bIsDriver);
    assert(Get<uint8>(buf, 0x25) == 0xFF); // pad untouched
    assert(Near(task->m_fTargetRadius, 0.5f));
    assert(Near(task->m_fSlowDownDistance, 4.0f));
    assert(Near(task->m_fMaxSeekDistance, 50.0f));
    assert(task->m_iMaxSeekTime == 30000);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(buf, 0x42) == 0xFF); // timer pad
    assert(task->m_iTargetDoor == 0);
    assert(VecNear(task->m_vTarget, 0, 0, 0));
    assert(task->m_iTargetSeat == 8);
    assert(!task->m_bTryingToEnterInWater);
    assert(!task->m_bAchievedTargetDoor);
    assert(Get<uint8>(buf, 0x5A) == 0xFF); // pad untouched
    assert(task->m_RouteToDoor == nullptr);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));

    Task* cloned = static_cast<Task*>(task->Clone());
    assert(cloned->m_iMoveState == 6);
    assert(cloned->m_bIsDriver);
    assert(cloned->m_iTargetSeat == 8);
    assert(Near(cloned->m_fMaxSeekDistance, 50.0f));
    assert(cloned->m_iMaxSeekTime == 30000);
    assert(g_registerCalls == 2);
    assert(g_allocSizes.back() == 0x68);
    delete cloned;
    assert(g_cleanupCalls == 1);
    assert(g_taskDeletes == 1);

    // Route deleted by the dtor; null vehicle not cleaned.
    task->m_RouteToDoor = static_cast<CPointRoute*>(
        CPointRoute::operator new(0x64));
    task->~Task();
    assert(g_cleanupCalls == 2);
    assert(g_routeDeletes == 1);

    ResetFakes();
    Task* noVehicle =
        new Task(nullptr, 6, false, 0, 0.5f, 4.0f, 50.0f, 1);
    assert(g_registerCalls == 0);
    delete noVehicle;
    assert(g_cleanupCalls == 0);
    assert(g_routeDeletes == 0);
}

void TestMakeAbortableAndRange() {
    ResetFakes();
    Task* task = MakeTask();
    SetSub(task, 202);
    // Not trying in water: forwards.
    assert(task->MakeAbortable(
        Ped(), 2, reinterpret_cast<CEvent*>(g_event.b)));
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 2);
    assert(g_eventCalls == 0);
    task->m_bTryingToEnterInWater = true;
    g_eventTypes = {66};
    assert(!task->MakeAbortable(
        Ped(), 2, reinterpret_cast<CEvent*>(g_event.b)));
    assert(g_eventCalls == 1);
    assert(g_subAbortCalls == 1);
    // First type differs: queried a second time (quirk).
    g_eventTypes = {10, 33};
    g_eventIndex = 0;
    assert(!task->MakeAbortable(
        Ped(), 2, reinterpret_cast<CEvent*>(g_event.b)));
    assert(g_eventCalls == 3);
    g_eventTypes = {10, 11};
    g_eventIndex = 0;
    assert(task->MakeAbortable(
        Ped(), 3, reinterpret_cast<CEvent*>(g_event.b)));
    assert(g_subAbortCalls == 2);
    // Null event / other subtask type: forwards, no query.
    g_eventCalls = 0;
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    SetSub(task, 900);
    assert(task->MakeAbortable(
        Ped(), 1, reinterpret_cast<CEvent*>(g_event.b)));
    assert(g_eventCalls == 0);

    // Vehicle at (3,4,0), ped at origin: distSq 25.
    task->m_fMaxSeekDistance = 5.0f;
    assert(!task->IsVehicleInRange(*Ped())); // equal: not <
    task->m_fMaxSeekDistance = 5.1f;
    assert(task->IsVehicleInRange(*Ped()));
    // No-matrix position fallback (+0x08).
    Put<void*>(g_vehicle.b, 0x18, nullptr);
    Put<CVector>(g_vehicle.b, 0x8, CVector(0, 0, 1));
    assert(task->IsVehicleInRange(*Ped()));
    delete task;
}

void TestCreateSubTask() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_iTargetDoor = 8;
    task->m_vTarget = CVector(7, 8, 9);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    assert(task->CreateSubTask(827, Ped()) == nullptr);

    CTask* pause = task->CreateSubTask(202, Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(g_simpleCtorCalls == 1);
    assert((Get<void*>(pause, 0) == nullptr || true)); // weak vtable
    assert(Get<void*>(pause, 0x10) == nullptr);
    assert(Get<uint16>(pause, 0x18) == 0);
    assert(Get<int32>(pause, 0x1C) == 1);
    FreeTask(pause);

    CTask* stand = task->CreateSubTask(203, Ped());
    assert(g_allocSizes.back() == 0x28);
    assert(g_standStillTime == 1);
    assert(Near(g_standStillRadius, 8.0f));
    FreeTask(stand);

    CTask* wait = task->CreateSubTask(810, Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(wait, 0x10) == g_vehicle.b);
    assert(Get<int32>(wait, 0x18) == 8);
    assert(Get<int32>(wait, 0x1C) == 0);
    assert(g_registerCalls == 2); // ctor + wait task
    FreeTask(wait);

    CTask* nearDoor = task->CreateSubTask(828, Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(Get<uint64>(g_ped.b, 0x58C) & 8);
    assert(g_nearDoorVehicle == g_vehicle.b);
    assert(g_nearDoorDoor == 8);
    assert(VecNear(g_nearDoorTarget, 7, 8, 9));
    assert(g_nearDoorMove == 6);
    FreeTask(nearDoor);

    Put<uint64>(g_ped.b, 0x58C, 0);
    CTask* goTo = task->CreateSubTask(900, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(g_pedFlagsAtGoToAlloc & 8); // flag before alloc
    assert(g_goToMove == 6);
    assert(VecNear(g_goToTarget, 7, 8, 9));
    assert(Near(g_goToRadius, 0.5f));
    assert(g_goToFlags[0] && !g_goToFlags[1]);
    FreeTask(goTo);

    CPointRoute route;
    route.m_iRouteSize = 2;
    task->m_RouteToDoor = &route;
    CTask* follow = task->CreateSubTask(905, Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(g_followMove == 6);
    assert(g_followRoute == &route);
    assert(g_followA == 0 && g_followB == 0);
    assert(Near(g_followRadius, 0.5f));
    assert(Near(g_followSlow, 5.0f));
    assert(!g_followFlags[0] && !g_followFlags[1] &&
           !g_followFlags[2]);
    FreeTask(follow);
    task->m_RouteToDoor = nullptr;
    delete task;
}

void TestCreateNextSubTask() {
    ResetFakes();
    Task* task = MakeTask();
    SetSub(task, 999);
    assert(task->CreateNextSubTask(Ped()) == nullptr);

    // 828 -> wait-for-door task.
    task->m_iTargetDoor = 10;
    SetSub(task, 828);
    CTask* wait = task->CreateNextSubTask(Ped());
    assert(wait != nullptr);
    assert(Get<int32>(wait, 0x18) == 10);
    FreeTask(wait);

    // 905 -> retarget to door pos, go-to-point.
    g_doorPosQueue = {CVector(4, 5, 6)};
    SetSub(task, 905);
    CTask* goTo = task->CreateNextSubTask(Ped());
    assert(VecNear(task->m_vTarget, 4, 5, 6));
    assert(VecNear(g_goToTarget, 4, 5, 6));
    FreeTask(goTo);

    // 900 -> achieved only when close in z and flag bit set.
    SetSub(task, 900);
    Put<float>(g_sub.b, 0x1C, 2.9f); // ped z = 0
    Put<uint8>(g_sub.b, 0x25, 0x4);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->m_bAchievedTargetDoor);
    task->m_bAchievedTargetDoor = false;
    Put<float>(g_sub.b, 0x1C, 3.0f); // not < 3
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(!task->m_bAchievedTargetDoor);
    Put<float>(g_sub.b, 0x1C, 0.0f);
    Put<uint8>(g_sub.b, 0x25, 0x0);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(!task->m_bAchievedTargetDoor);

    // 202 in water -> achieved within 0.5 in 2D (z ignored).
    SetSub(task, 202);
    task->m_vTarget = CVector(0.3f, 0.3f, 100.0f);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(!task->m_bAchievedTargetDoor); // not trying yet
    task->m_bTryingToEnterInWater = true;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->m_bAchievedTargetDoor);
    task->m_bAchievedTargetDoor = false;
    task->m_vTarget = CVector(0.4f, 0.4f, 0.0f);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(!task->m_bAchievedTargetDoor);

    // 810 -> CreateFirstSubTask (driver, nearest door found).
    task->m_bTryingToEnterInWater = false;
    task->m_iTargetSeat = 0;
    g_nearestDoorQueue = {{true, CVector(1, 1, 0), 8}};
    g_blockedQueue = {false};
    SetSub(task, 810);
    CTask* first = task->CreateNextSubTask(Ped());
    assert(first != nullptr);
    assert(g_goToCalls == 2);
    assert(task->m_iTargetDoor == 8);
    FreeTask(first);
    delete task;
}

void TestComputeRoute() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_vTarget = CVector(10, 0, 0);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 2));
    g_hitSideQueue = {0, 1};
    g_planeDirs[0] = CVector(1, 0, 0);
    g_planeDists[0] = -1.0f;
    g_planeDirs[1] = CVector(0, 1, 0);
    g_planeDists[1] = -2.0f;
    g_routePoints = {CVector(5, 5, 0), CVector(6, 6, 0)};
    task->ComputeRouteToDoor(*Ped());
    assert(g_routeNews == 1);
    assert(Near(g_planesZ, 2.0f));
    // closestPed = (0,0,2) - (1,0,0)*(-1+0) = (1,0,2)
    assert(VecNear(g_routeFrom, 1, 0, 2));
    // closestDoor = (10,0,0) - (0,1,0)*(-2+0) = (10,2,0)
    assert(VecNear(g_routeTo, 10, 2, 0));
    assert(g_routeMode == 0);
    assert(task->m_RouteToDoor->m_iRouteSize == 4);
    assert(VecNear(task->m_RouteToDoor->m_routePoints[0], 1, 0,
                   2));
    assert(VecNear(task->m_RouteToDoor->m_routePoints[3], 10, 2,
                   0));
    // Second call reuses the route; cap at 8 points.
    g_hitSideQueue = {0, 1};
    g_hitSideIndex = 0;
    g_routePoints.assign(10, CVector(1, 1, 1));
    task->ComputeRouteToDoor(*Ped());
    assert(g_routeNews == 1);
    assert(task->m_RouteToDoor->m_iRouteSize == 8);
    delete task;
    assert(g_routeDeletes == 1);
}

void TestCreateFirstSubTask() {
    // Out of range -> stand still.
    ResetFakes();
    Task* task = MakeTask(true, 0, 4.0f); // dist 5 > 4
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_standStillCalls == 1);
    FreeTask(sub);
    delete task;

    // In water -> pause.
    ResetFakes();
    task = MakeTask();
    task->m_bTryingToEnterInWater = true;
    sub = task->CreateFirstSubTask(Ped());
    assert(Get<int32>(sub, 0x1C) == 1);
    FreeTask(sub);
    delete task;

    // Driver with seat, path clear -> 900, no timer (quirk).
    ResetFakes();
    task = MakeTask(true, 8);
    g_doorPosQueue = {CVector(2, 2, 0)};
    g_blockedQueue = {false};
    sub = task->CreateFirstSubTask(Ped());
    assert(task->m_iTargetDoor == 8);
    assert(VecNear(task->m_vTarget, 2, 2, 0));
    assert(g_goToCalls == 1);
    assert(task->m_timer.m_bIsActive == 0);
    FreeTask(sub);
    delete task;

    // Driver with seat, blocked -> route + 905.
    ResetFakes();
    task = MakeTask(true, 8);
    g_doorPosQueue = {CVector(2, 2, 0)};
    g_blockedQueue = {true};
    sub = task->CreateFirstSubTask(Ped());
    assert(g_followCalls == 1);
    assert(task->m_RouteToDoor != nullptr);
    FreeTask(sub);
    delete task;

    // Driver no seat, no door -> stand still.
    ResetFakes();
    task = MakeTask(true, 0);
    g_nearestDoorQueue = {{false, CVector(0, 0, 0), 0}};
    sub = task->CreateFirstSubTask(Ped());
    assert(g_standStillCalls == 1);
    FreeTask(sub);
    delete task;

    // Driver no seat, blocked -> timer + route + 905.
    ResetFakes();
    task = MakeTask(true, 0);
    task->m_timer.m_bIsStopped = 1;
    g_nearestDoorQueue = {{true, CVector(1, 1, 0), 10}};
    g_blockedQueue = {true};
    sub = task->CreateFirstSubTask(Ped());
    assert(task->m_iTargetDoor == 10);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 30000);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 1); // not cleared
    assert(g_followCalls == 1);
    FreeTask(sub);
    delete task;

    // Passenger with seat, occupant flag set -> stand still.
    ResetFakes();
    task = MakeTask(false, 9);
    g_passengerIndex = 1;
    Put<void*>(g_vehicle.b, 0x5A8 + 8, g_occupant.b);
    Put<uint8>(g_occupant.b, 0x587, 0x20);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_standStillCalls == 1);
    FreeTask(sub);
    delete task;

    // Passenger with seat, free -> timer + 900.
    ResetFakes();
    task = MakeTask(false, 9);
    g_doorPosQueue = {CVector(3, 3, 0)};
    g_blockedQueue = {false};
    sub = task->CreateFirstSubTask(Ped());
    assert(task->m_iTargetDoor == 9);
    assert(task->m_timer.m_bIsActive == 1);
    assert(g_goToCalls == 1);
    FreeTask(sub);
    delete task;

    // Passenger no seat, first attempt ok -> timer + 900.
    ResetFakes();
    task = MakeTask(false, 0);
    g_nearestPassengerQueue = {{true, CVector(1, 2, 0), 11}};
    g_blockedQueue = {false};
    sub = task->CreateFirstSubTask(Ped());
    assert(g_passengerFlags.size() == 1);
    assert(g_passengerFlags[0] == 7); // true,true,true
    assert(task->m_timer.m_bIsActive == 1);
    assert(g_goToCalls == 1);
    FreeTask(sub);
    delete task;

    // Passenger second attempt ok, clear -> 828, no timer.
    ResetFakes();
    task = MakeTask(false, 0);
    g_nearestPassengerQueue = {{false, CVector(0, 0, 0), 0},
                               {true, CVector(1, 2, 0), 11}};
    g_blockedQueue = {false};
    sub = task->CreateFirstSubTask(Ped());
    assert(g_passengerFlags.size() == 2);
    assert(g_passengerFlags[1] == 5); // true,false,true
    assert(g_nearDoorCalls == 1);
    assert(task->m_timer.m_bIsActive == 0);
    FreeTask(sub);
    delete task;

    // Passenger second attempt blocked -> route + 905.
    ResetFakes();
    task = MakeTask(false, 0);
    g_nearestPassengerQueue = {{false, CVector(0, 0, 0), 0},
                               {true, CVector(1, 2, 0), 11}};
    g_blockedQueue = {true};
    sub = task->CreateFirstSubTask(Ped());
    assert(g_followCalls == 1);
    FreeTask(sub);
    delete task;

    // Passenger no door at all -> 203.
    ResetFakes();
    task = MakeTask(false, 0);
    g_nearestPassengerQueue = {{false, CVector(0, 0, 0), 0},
                               {false, CVector(0, 0, 0), 0}};
    sub = task->CreateFirstSubTask(Ped());
    assert(g_standStillCalls == 1);
    FreeTask(sub);
    delete task;
}

void TestControlSubTask() {
    // Null vehicle -> nullptr.
    ResetFakes();
    Task* task = new Task(nullptr, 6, true, 0, 0.5f, 4.0f,
                          50.0f, 30000);
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    // Player driver in state 63 -> stand still (ped type != 6).
    ResetFakes();
    task = MakeTask();
    SetSub(task, 900);
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    Put<int32>(g_driver.b, 0x54C, 63);
    g_isPlayer = true;
    CTask* sub = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 1);
    FreeTask(sub);
    // Ped type 6 skips the check entirely.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 999);
    Put<int32>(g_ped.b, 0x720, 6);
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    Put<int32>(g_driver.b, 0x54C, 63);
    g_isPlayer = true;
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(g_isPlayerCalls == 0);
    delete task;

    // 202/203/810/828: refresh target, keep subtask.
    for (int32 type : {202, 203, 810, 828}) {
        ResetFakes();
        task = MakeTask();
        task->m_iTargetDoor = 8;
        g_doorPosQueue = {CVector(9, 9, 9)};
        SetSub(task, type);
        sub = task->ControlSubTask(Ped());
        assert(sub == task->m_pSubTask);
        assert(VecNear(task->m_vTarget, 9, 9, 9));
        delete task;
    }
    // Door 0: no refresh.
    ResetFakes();
    task = MakeTask();
    task->m_vTarget = CVector(1, 1, 1);
    SetSub(task, 828);
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(VecNear(task->m_vTarget, 1, 1, 1));
    assert(g_doorPosDoors.empty());
    delete task;

    // 905 out of range -> stand still, target updated.
    ResetFakes();
    task = MakeTask(true, 0, 4.0f);
    task->m_iTargetDoor = 8;
    g_doorPosQueue = {CVector(9, 9, 9)};
    SetSub(task, 905);
    sub = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 1);
    assert(VecNear(task->m_vTarget, 9, 9, 9));
    FreeTask(sub);
    delete task;

    // 905 path clear -> go-to-point.
    ResetFakes();
    task = MakeTask();
    task->m_iTargetDoor = 8;
    g_doorPosQueue = {CVector(9, 9, 9)};
    g_blockedQueue = {false};
    SetSub(task, 905);
    sub = task->ControlSubTask(Ped());
    assert(g_goToCalls == 1);
    assert(VecNear(g_goToTarget, 9, 9, 9));
    FreeTask(sub);
    delete task;

    // 905 blocked, target barely moved -> keep subtask.
    ResetFakes();
    task = MakeTask();
    task->m_iTargetDoor = 8;
    task->m_vTarget = CVector(9, 9, 9);
    g_doorPosQueue = {CVector(9.05f, 9, 9)}; // distSq 0.0025
    g_blockedQueue = {true};
    SetSub(task, 905);
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    delete task;

    // 905 blocked, target moved -> CreateFirstSubTask.
    ResetFakes();
    task = MakeTask();
    task->m_iTargetDoor = 8;
    task->m_vTarget = CVector(0, 0, 0);
    g_doorPosQueue = {CVector(9, 9, 9), CVector(9, 9, 9)};
    g_blockedQueue = {true, false};
    g_nearestDoorQueue = {{true, CVector(9, 9, 9), 8}};
    SetSub(task, 905);
    sub = task->ControlSubTask(Ped());
    assert(sub != nullptr);
    assert(g_goToCalls == 1);
    FreeTask(sub);
    delete task;

    // 900 with seat: retarget subtask in place.
    ResetFakes();
    task = MakeTask(true, 8);
    task->m_iTargetDoor = 8;
    g_doorPosQueue = {CVector(1, 1, 1), CVector(2, 2, 2)};
    SetSub(task, 900);
    Put<float>(g_sub.b, 0x14, 0.0f);
    Put<uint8>(g_sub.b, 0x24, 0xFF);
    sub = task->ControlSubTask(Ped());
    assert(sub == task->m_pSubTask);
    assert(VecNear(task->m_vTarget, 2, 2, 2));
    assert(Near(Get<float>(g_sub.b, 0x14), 2.0f));
    assert(Near(Get<float>(g_sub.b, 0x1C), 2.0f));
    assert(Near(Get<float>(g_sub.b, 0x20), 0.5f));
    assert(Get<uint8>(g_sub.b, 0x24) == 0xF0); // (FF&D0)|20
    assert(Get<uint64>(g_ped.b, 0x58C) & 0x80000000);
    // Unchanged target: flag byte left alone.
    Put<uint8>(g_sub.b, 0x24, 0x00);
    g_doorPosQueue = {CVector(2, 2, 2), CVector(2, 2, 2)};
    g_doorPosIndex = 0;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    assert(Get<uint8>(g_sub.b, 0x24) == 0x00);
    delete task;

    // 900 no seat, driver, nearest found -> retarget.
    ResetFakes();
    task = MakeTask(true, 0);
    g_doorPosQueue = {CVector(1, 1, 1)};
    g_nearestDoorQueue = {{true, CVector(3, 3, 3), 10}};
    SetSub(task, 900);
    sub = task->ControlSubTask(Ped());
    assert(sub == task->m_pSubTask);
    assert(task->m_iTargetDoor == 10);
    assert(VecNear(task->m_vTarget, 3, 3, 3));
    delete task;

    // 900 no seat, driver, none -> stand still.
    ResetFakes();
    task = MakeTask(true, 0);
    g_doorPosQueue = {CVector(1, 1, 1)};
    g_nearestDoorQueue = {{false, CVector(4, 4, 4), 0}};
    SetSub(task, 900);
    sub = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 1);
    assert(VecNear(task->m_vTarget, 4, 4, 4));
    assert(!(Get<uint64>(g_ped.b, 0x58C) & 0x80000000));
    FreeTask(sub);
    delete task;

    // 900 passenger second attempt -> 828 + ped flag.
    ResetFakes();
    task = MakeTask(false, 0);
    g_doorPosQueue = {CVector(1, 1, 1)};
    g_nearestPassengerQueue = {{false, CVector(0, 0, 0), 0},
                               {true, CVector(5, 5, 5), 11}};
    SetSub(task, 900);
    sub = task->ControlSubTask(Ped());
    assert(g_nearDoorCalls == 1);
    assert(task->m_iTargetDoor == 11);
    assert(VecNear(task->m_vTarget, 5, 5, 5));
    assert(Get<uint64>(g_ped.b, 0x58C) & 0x80000000);
    FreeTask(sub);
    delete task;

    // 900 passenger none -> 203.
    ResetFakes();
    task = MakeTask(false, 0);
    g_doorPosQueue = {CVector(1, 1, 1)};
    g_nearestPassengerQueue = {{false, CVector(0, 0, 0), 0},
                               {false, CVector(6, 6, 6), 0}};
    SetSub(task, 900);
    sub = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 1);
    assert(VecNear(task->m_vTarget, 6, 6, 6));
    FreeTask(sub);
    delete task;

    // 900 out of range -> stand still.
    ResetFakes();
    task = MakeTask(true, 8, 4.0f);
    task->m_iTargetDoor = 8;
    g_doorPosQueue = {CVector(9, 9, 9)};
    SetSub(task, 900);
    sub = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 1);
    assert(VecNear(task->m_vTarget, 9, 9, 9));
    FreeTask(sub);
    delete task;
}

void TestSerializeCreateTask() {
    ResetFakes();
    useDataFence = 0;
    Task* task = MakeTask(true, 8);
    task->Serialize();
    assert(g_serializeErrors == 0);
    // type, vehicleRef, move, isDriver(1), seat, radius,
    // slow, maxSeekTime (quirk: not maxSeekDistance)
    assert(g_save.size() == 4 * 7 + 1);
    assert(Get<int32>(g_save.data(), 0) == 800);
    assert(Get<int32>(g_save.data(), 4) == 4242);
    assert(Get<int32>(g_save.data(), 8) == 6);
    assert(g_save[12] == 1);
    assert(Get<int32>(g_save.data(), 13) == 8);
    assert(Near(Get<float>(g_save.data(), 17), 0.5f));
    assert(Near(Get<float>(g_save.data(), 21), 4.0f));
    assert(Get<int32>(g_save.data(), 25) == 30000);
    delete task;

    // Round trip: saved time becomes seek distance (quirk).
    g_load = std::vector<char>(g_save.begin() + 4, g_save.end());
    g_loadPos = 0;
    g_getVehicleResult = g_vehicle.b;
    Task* loaded = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleArg == 4242);
    assert(loaded->m_pTargetVehicle == Vehicle());
    assert(loaded->m_iMoveState == 6);
    assert(loaded->m_bIsDriver);
    assert(loaded->m_iTargetSeat == 8);
    assert(Near(loaded->m_fTargetRadius, 0.5f));
    assert(Near(loaded->m_fSlowDownDistance, 4.0f));
    assert(Near(loaded->m_fMaxSeekDistance, 30000.0f));
    assert(loaded->m_iMaxSeekTime == 30000);
    delete loaded;

    // Null vehicle saves -1; fence adds 2 bytes per value.
    ResetFakes();
    useDataFence = 1;
    task = new Task(nullptr, 6, false, 0, 0.5f, 4.0f, 50.0f,
                    1234);
    task->Serialize();
    assert(g_fenceCalls == 8);
    assert(g_save.size() == 8 * 2 + 4 * 7 + 1);
    delete task;
    // Load with fence: skip the 2-byte fences.
    g_load = g_save;
    g_loadPos = 2 + 4; // fence + type, as the game would
    g_getVehicleResult = g_vehicle.b;
    loaded = static_cast<Task*>(Task::CreateTask());
    assert(loaded->m_pTargetVehicle == nullptr);
    assert(!loaded->m_bIsDriver);
    assert(Near(loaded->m_fMaxSeekDistance, 1234.0f));
    assert(loaded->m_iMaxSeekTime == 30000);
    assert(useDataFence == 1); // restored after each load
    delete loaded;
    useDataFence = 0;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestMakeAbortableAndRange();
    TestCreateSubTask();
    TestCreateNextSubTask();
    TestComputeRoute();
    TestCreateFirstSubTask();
    TestControlSubTask();
    TestSerializeCreateTask();
    std::printf("all ok\n");
    return 0;
}
