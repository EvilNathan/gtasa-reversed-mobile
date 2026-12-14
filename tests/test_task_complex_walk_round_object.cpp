// Host tests for CTaskComplexWalkRoundObject
// (source/game/Task/TaskComplexWalkRoundObject.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong and
// live only here. No libc/libm/std:: stubs (malloc/free are the
// real ones). The base-class typeinfo is provided like the
// other task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexWalkRoundObject.h"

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

Raw g_ped, g_pedMatrix, g_object, g_objectMatrix, g_intel, g_sub;
void* g_subVtable[16];
int g_subType = 905;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority, const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_routeNews = 0, g_routeDeletes = 0;
int g_followCalls = 0;
int32 g_followMoveState = -1, g_followArg = -1;
const void* g_followRoute = nullptr;
float g_followRadius = 0, g_followRadius2 = 0;
bool g_followFlags[3] = {};
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillFlags[2] = {};
float g_standStillRadius = 0;
int g_headingCalls = 0;
float g_heading = 0, g_headingA = 0, g_headingB = 0;
int g_goToCalls = 0;
int32 g_goToMoveState = -1;
CVector g_goToTarget;
float g_goToRadius = 0, g_goToSlowDown = 0;
bool g_goToFlags[2] = {};
std::vector<int32> g_hitSideQueue;
std::vector<CVector> g_hitSideArgs;
CVector g_closestPedPoint, g_closestVecPoint;
CVector g_closestVecArg;
std::vector<float> g_radiusSeen;
float g_planesZ = 0;
CVector g_planeDirs[4];
float g_planeDists[4] = {};
std::vector<CVector> g_routePoints;
int32 g_routeMode = -99;
CVector g_routeTarget;
int g_allocMatrixCalls = 0, g_updateMatrixCalls = 0;
void* g_getResult = nullptr;
int32 g_getRefArg = -99;
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;

void ResetFakes() {
    g_subType = 905;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_allocSizes.clear();
    g_routeNews = g_routeDeletes = 0;
    g_followCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_standStillCalls = 0;
    g_headingCalls = 0;
    g_goToCalls = 0;
    g_hitSideQueue.clear();
    g_hitSideArgs.clear();
    g_radiusSeen.clear();
    for (int i = 0; i < 4; ++i) {
        g_planeDirs[i] = CVector(0, 0, 0);
        g_planeDists[i] = 0;
    }
    g_routePoints.clear();
    g_routeMode = -99;
    g_allocMatrixCalls = g_updateMatrixCalls = 0;
    g_getResult = nullptr;
    g_getRefArg = -99;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    for (Raw* r : {&g_ped, &g_pedMatrix, &g_object, &g_objectMatrix,
                   &g_intel, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<CVector>(g_pedMatrix.b, 0x00, CVector(1, 0, 0));
    Put<CVector>(g_pedMatrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_object.b, 0x18, g_objectMatrix.b);
    Put<CVector>(g_objectMatrix.b, 0x00, CVector(1, 0, 0));
    Put<CVector>(g_objectMatrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_objectMatrix.b, 0x30, CVector(5, 5, 0));
    Put<uint8>(g_object.b, 0x5A, 4); // object type
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Object() { return reinterpret_cast<CEntity*>(g_object.b); }
using Task = CTaskComplexWalkRoundObject;
Task* MakeTask(int32 moveState = 4) {
    return new Task(moveState, CVector(10, 0, 0), Object());
}
void FreeRaw(CTask* task) { std::free(task); }
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
template <typename T>
T SavedAt(std::size_t offset) {
    T value;
    std::memcpy(&value, g_save.data() + offset, sizeof(T));
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
extern const float followRadius
    asm("_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE") =
        0.75f;
extern const float goToRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE") =
        0.5f;
extern const float goToSlowDown
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE") =
        2.5f;
float pedNominalRadius
    asm("_ZN20CPedGeometryAnalyser20ms_fPedNominalRadiusE") = 0.35f;
int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 10;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) float StubNormaliseAndMag(void* self)
    asm("_ZN7CVector15NormaliseAndMagEv");
__attribute__((weak)) float StubNormaliseAndMag(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float magSq = v.y * v.y + v.x * v.x + v.z * v.z;
    if (magSq <= 0.0f) {
        v.x = 1.0f;
        return 1.0f;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
    return 1.0f / inv;
}
__attribute__((weak)) void StubRegister(void* entity, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    ++g_registerCalls;
    g_registerEntity = entity;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void StubFollow(void*, int32 moveState,
                                      const void* route, int32 arg,
                                      float radius, float radius2,
                                      bool a, bool b, bool c)
    asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb");
__attribute__((weak)) void StubFollow(void*, int32 moveState,
                                      const void* route, int32 arg,
                                      float radius, float radius2,
                                      bool a, bool b, bool c) {
    ++g_followCalls;
    g_followMoveState = moveState;
    g_followRoute = route;
    g_followArg = arg;
    g_followRadius = radius;
    g_followRadius2 = radius2;
    g_followFlags[0] = a;
    g_followFlags[1] = b;
    g_followFlags[2] = c;
}
__attribute__((weak)) int32 StubHitSideVec(const CVector& vec,
                                           void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVector"
        "R7CEntity");
__attribute__((weak)) int32 StubHitSideVec(const CVector& vec,
                                           void*) {
    g_hitSideArgs.push_back(vec);
    if (g_hitSideQueue.empty())
        return -1;
    const int32 side = g_hitSideQueue.front();
    g_hitSideQueue.erase(g_hitSideQueue.begin());
    return side;
}
__attribute__((weak)) void StubClosestPed(const void*, void*,
                                          CVector& point)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK4CPed"
        "R7CEntityR7CVector");
__attribute__((weak)) void StubClosestPed(const void*, void*,
                                          CVector& point) {
    point = g_closestPedPoint;
}
__attribute__((weak)) void StubClosestVec(const CVector& vec, void*,
                                          CVector& point)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePoint"
        "ERK7CVectorR7CEntityRS0_");
__attribute__((weak)) void StubClosestVec(const CVector& vec, void*,
                                          CVector& point) {
    g_closestVecArg = vec;
    point = g_closestVecPoint;
}
__attribute__((weak)) void StubPlanes(float z, void*, CVector* dirs,
                                      float* planes)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanes"
        "EfR7CEntityP7CVectorPf");
__attribute__((weak)) void StubPlanes(float z, void*, CVector* dirs,
                                      float* planes) {
    g_planesZ = z;
    for (int i = 0; i < 4; ++i) {
        dirs[i] = g_planeDirs[i];
        planes[i] = g_planeDists[i];
    }
}
__attribute__((weak)) int32 StubRoute(const void*, void*,
                                      const CVector& target,
                                      CPointRoute& route, int32 mode)
    asm("_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBox"
        "ERK4CPedR7CEntityRK7CVectorR11CPointRoutei");
__attribute__((weak)) int32 StubRoute(const void*, void*,
                                      const CVector& target,
                                      CPointRoute& route,
                                      int32 mode) {
    g_radiusSeen.push_back(pedNominalRadius);
    g_routeMode = mode;
    g_routeTarget = target;
    for (const CVector& p : g_routePoints)
        if (route.m_iRouteSize <= 7)
            route.m_routePoints[route.m_iRouteSize++] = p;
    return 0;
}
__attribute__((weak)) float StubRadian(float x1, float y1, float,
                                       float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadian(float x1, float y1, float,
                                       float) {
    return x1 * 10 + y1;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    return angle + 1000;
}
__attribute__((weak)) void StubAllocateMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void* entity) {
    ++g_allocMatrixCalls;
    Put<void*>(entity, 0x18, g_objectMatrix.b);
}
__attribute__((weak)) void StubUpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubUpdateMatrix(const void*, void*) {
    ++g_updateMatrixCalls;
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    g_getRefArg = ref;
    return g_getResult;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    g_getRefArg = ref;
    return g_getResult;
}
__attribute__((weak)) void* StubGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    g_getRefArg = ref;
    return g_getResult;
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
    assert(g_loadPos + size <= g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubStandStill(void*, int32 time, bool a, bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillFlags[0] = a;
    g_standStillFlags[1] = b;
    g_standStillRadius = radius;
}
void StubHeading(void*, float heading, float a, float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubHeading(void*, float heading, float a, float b) {
    ++g_headingCalls;
    g_heading = heading;
    g_headingA = a;
    g_headingB = b;
}
void StubGoTo(void*, int32 moveState, const CVector& target,
              float radius, float slowDown, bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
void StubGoTo(void*, int32 moveState, const CVector& target,
              float radius, float slowDown, bool a, bool b) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToSlowDown = slowDown;
    g_goToFlags[0] = a;
    g_goToFlags[1] = b;
}
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return 111; }
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return 222; }
int32 StubGetObjectRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubGetObjectRef(void*) { return 333; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32, int32) asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    assert(Task::ms_iWalkRoundTimeRunning == 4000);
    assert(Task::ms_iWalkRoundTimeWalking == 8000);
    assert(Near(Task::ms_fObjectPosChangedThresholdSq, 0.0625f));
    assert(Near(Task::ms_fObjectDotAngleChangedThreshold, 0.9f));
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(4, CVector(10, 1, 2), Object());
    assert(task->GetTaskType() == 510);
    assert(task->m_iMoveState == 4);
    assert(VecNear(task->m_vTargetPos, 10, 1, 2));
    assert(task->m_pObject == Object());
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(buf, 0x44) == 0xFF); // object pos untouched
    assert(Get<uint8>(buf, 0x5C) == 0xFF); // right vec untouched
    assert(task->m_pPointRoute->m_iRouteSize == 0);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_object.b);

    Task* cloned = static_cast<Task*>(task->Clone());
    assert(cloned->m_iMoveState == 4);
    assert(VecNear(cloned->m_vTargetPos, 10, 1, 2));
    assert(cloned->m_pObject == Object());
    assert(cloned->m_pPointRoute != task->m_pPointRoute);
    assert(g_registerCalls == 2);
    delete cloned;
    assert(g_cleanupCalls == 1);
    assert(g_routeDeletes == 1);
    task->~Task();
    assert(g_cleanupCalls == 2);
    assert(g_routeDeletes == 2);

    // Null object in the ctor is not registered.
    ResetFakes();
    Task* noObject = new Task(6, CVector(0, 0, 0), nullptr);
    assert(g_registerCalls == 0);
    delete noObject;
    assert(g_cleanupCalls == 0);
    assert(g_routeDeletes == 1);
}

void TestCreateSubAndRouteTask() {
    ResetFakes();
    Task* task = MakeTask(6);
    assert(task->CreateRouteTask(Ped()) == nullptr);
    assert(task->CreateSubTask(905, Ped()) == nullptr);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    CTask* stand = task->CreateSubTask(203, Ped());
    assert(stand != nullptr);
    assert(g_allocSizes.back() == 0x28);
    assert(g_standStillCalls == 1);
    assert(g_standStillTime == 500);
    assert(!g_standStillFlags[0] && !g_standStillFlags[1]);
    assert(Near(g_standStillRadius, 8.0f));
    FreeRaw(stand);

    task->m_pPointRoute->m_iRouteSize = 1;
    task->m_pPointRoute->m_routePoints[0] = CVector(1, 2, 3);
    CTask* route = task->CreateRouteTask(Ped());
    assert(route != nullptr);
    assert(g_allocSizes.back() == 0x50);
    assert(g_followCalls == 1);
    assert(g_followMoveState == 6);
    assert(g_followRoute == task->m_pPointRoute);
    assert(g_followArg == 0);
    assert(Near(g_followRadius, 0.75f));
    assert(Near(g_followRadius2, 0.0f));
    assert(g_followFlags[0] && !g_followFlags[1] &&
           !g_followFlags[2]);
    FreeRaw(route);
    route = task->CreateSubTask(905, Ped());
    assert(route != nullptr);
    assert(g_followCalls == 2);
    FreeRaw(route);
    delete task;
}

void TestCreateNextSubTask() {
    ResetFakes();
    Task* task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);

    g_subType = 999;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 903;
    assert(task->CreateNextSubTask(Ped()) == nullptr); // empty route
    task->m_pPointRoute->m_iRouteSize = 1;
    CTask* route = task->CreateNextSubTask(Ped());
    assert(route != nullptr);
    assert(g_followCalls == 1);
    FreeRaw(route);

    // 902 with a route already: straight to the route task.
    g_subType = 902;
    route = task->CreateNextSubTask(Ped());
    assert(route != nullptr);
    assert(g_followCalls == 2);
    FreeRaw(route);

    // 902, empty route, same side: both surface points added.
    task->m_pPointRoute->m_iRouteSize = 0;
    g_closestPedPoint = CVector(1, 1, 0);
    g_closestVecPoint = CVector(9, 1, 0);
    g_hitSideQueue = {2, 2};
    route = task->CreateNextSubTask(Ped());
    assert(route != nullptr);
    assert(g_followCalls == 3);
    assert(task->m_pPointRoute->m_iRouteSize == 2);
    assert(VecNear(task->m_pPointRoute->m_routePoints[0], 1, 1, 0));
    assert(VecNear(task->m_pPointRoute->m_routePoints[1], 9, 1, 0));
    assert(VecNear(g_hitSideArgs[0], 1, 1, 0));
    assert(VecNear(g_hitSideArgs[1], 10, 0, 0));
    assert(VecNear(g_closestVecArg, 10, 0, 0));
    FreeRaw(route);

    // 902, empty route, different sides: go to the ped surface
    // point and stand still, route left empty.
    task->m_pPointRoute->m_iRouteSize = 0;
    g_hitSideQueue = {1, 3};
    CTask* goTo = task->CreateNextSubTask(Ped());
    assert(goTo != nullptr);
    assert(g_allocSizes.back() == 0x38);
    assert(g_goToCalls == 1);
    assert(g_goToMoveState == 4);
    assert(VecNear(g_goToTarget, 1, 1, 0));
    assert(Near(g_goToRadius, 0.5f));
    assert(Near(g_goToSlowDown, 2.5f));
    assert(!g_goToFlags[0] && !g_goToFlags[1]);
    assert(task->m_pPointRoute->m_iRouteSize == 0);
    FreeRaw(goTo);

    // No object: nullptr whatever the subtask.
    task->m_pObject = nullptr;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    task->m_pSubTask = nullptr;
    delete task; // null object: no cleanup
    assert(g_cleanupCalls == 0);
}

void TestComputeRoute() {
    ResetFakes();
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(1, 0, 7));
    g_planeDirs[0] = CVector(1, 0, 0);
    g_planeDists[0] = 10;
    g_hitSideQueue = {0};
    g_routePoints = {CVector(2, 0, 7)};
    Task* task = MakeTask(4);
    task->m_pPointRoute->m_iRouteSize = 1; // not cleared (quirk)
    const float dist = task->ComputeRoute(Ped());
    assert(Near(dist, 11.0f)); // plane + dot(dir, pedPos)
    assert(Near(g_planesZ, 7.0f));
    assert(g_routeMode == 0);
    assert(VecNear(g_routeTarget, 10, 0, 0));
    assert(task->m_pPointRoute->m_iRouteSize == 2);
    assert(g_radiusSeen.size() == 1);
    assert(Near(g_radiusSeen[0], 0.7f));
    assert(Near(pedNominalRadius, 0.35f)); // restored
    delete task;
}

void TestCreateFirstSubTask() {
    ResetFakes();
    Task* task = MakeTask(4);
    task->m_timer.m_bIsStopped = 1;
    // Empty route: nullptr, timer untouched.
    g_hitSideQueue = {0};
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(task->m_timer.m_bIsActive == 0);

    // Far first point, plane distance far, facing it: route.
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    Put<CVector>(g_pedMatrix.b, 0x10, CVector(1, 0, 0));
    g_planeDirs[0] = CVector(1, 0, 0);
    g_planeDists[0] = 10;
    g_hitSideQueue = {0};
    g_routePoints = {CVector(10, 0, 0)};
    task->m_pPointRoute->m_iRouteSize = 5; // cleared first
    CTask* route = task->CreateFirstSubTask(Ped());
    assert(route != nullptr);
    assert(g_followCalls == 1);
    assert(task->m_pPointRoute->m_iRouteSize == 1);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 8000); // walking
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 1); // not reset (quirk)
    assert(VecNear(task->m_ObjectPos, 5, 5, 0));
    assert(VecNear(task->m_ObjectForwardsVec, 0, 1, 0));
    assert(VecNear(task->m_ObjectRightVec, 1, 0, 0));
    FreeRaw(route);

    // Near first point: achieve heading instead.
    g_hitSideQueue = {0};
    g_routePoints = {CVector(0, 1, 0)};
    CTask* heading = task->CreateFirstSubTask(Ped());
    assert(heading != nullptr);
    assert(g_allocSizes.back() == 0x20);
    assert(g_headingCalls == 1);
    assert(Near(g_heading, 0 * 10 + 1 + 1000));
    assert(Near(g_headingA, 1.0f));
    assert(Near(g_headingB, 0.2f));
    FreeRaw(heading);

    // Far point but small plane distance: heading.
    g_planeDists[0] = 0;
    g_hitSideQueue = {0};
    g_routePoints = {CVector(10, 0, 0)};
    heading = task->CreateFirstSubTask(Ped());
    assert(heading != nullptr);
    assert(g_headingCalls == 2);
    FreeRaw(heading);

    // Far point and plane, but facing away: heading.
    g_planeDists[0] = 10;
    Put<CVector>(g_pedMatrix.b, 0x10, CVector(-1, 0, 0));
    g_hitSideQueue = {0};
    heading = task->CreateFirstSubTask(Ped());
    assert(heading != nullptr);
    assert(g_headingCalls == 3);
    FreeRaw(heading);
    delete task;

    // Running move state gets the shorter time; a matrix-less
    // object gets one allocated (twice-checked, once allocated).
    ResetFakes();
    Put<void*>(g_object.b, 0x18, nullptr);
    Put<CVector>(g_object.b, 0x8, CVector(5, 5, 0));
    g_planeDirs[0] = CVector(1, 0, 0);
    g_planeDists[0] = 10;
    g_hitSideQueue = {0};
    g_routePoints = {CVector(1, 0, 0)};
    task = MakeTask(6);
    heading = task->CreateFirstSubTask(Ped());
    assert(heading != nullptr);
    assert(task->m_timer.m_iDuration == 4000);
    assert(g_allocMatrixCalls == 1);
    assert(g_updateMatrixCalls == 1);
    assert(VecNear(task->m_ObjectPos, 5, 5, 0));
    FreeRaw(heading);
    delete task;

    // No object: nullptr.
    ResetFakes();
    task = new Task(4, CVector(0, 0, 0), nullptr);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    delete task;
}

Task* MakeControlTask() {
    Task* task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_ObjectPos = CVector(5, 5, 0);
    task->m_ObjectForwardsVec = CVector(0, 1, 0);
    task->m_ObjectRightVec = CVector(1, 0, 0);
    return task;
}
void DeleteControlTask(Task* task) {
    task->m_pSubTask = nullptr;
    delete task;
}

void TestControlSubTask() {
    ResetFakes();
    Task* task = MakeControlTask();
    // Nothing changed: keep the subtask.
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);

    // Object moved: abort into stand still.
    Put<CVector>(g_objectMatrix.b, 0x30, CVector(6, 5, 0));
    CTask* result = task->ControlSubTask(Ped());
    assert(result != nullptr);
    assert(result != reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 1);
    assert(g_standStillCalls == 1);
    FreeRaw(result);

    // Abort refused: keep.
    g_subAbort = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    g_subAbort = true;
    Put<CVector>(g_objectMatrix.b, 0x30, CVector(5, 5, 0));

    // Rotated forwards, then rotated right: both abort.
    Put<CVector>(g_objectMatrix.b, 0x10, CVector(1, 0, 0));
    result = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 2);
    FreeRaw(result);
    Put<CVector>(g_objectMatrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_objectMatrix.b, 0x00, CVector(0, 1, 0));
    result = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 3);
    FreeRaw(result);
    Put<CVector>(g_objectMatrix.b, 0x00, CVector(1, 0, 0));

    // Stand-still subtask is kept even when the object moved.
    g_subType = 203;
    Put<CVector>(g_objectMatrix.b, 0x30, CVector(9, 5, 0));
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    Put<CVector>(g_objectMatrix.b, 0x30, CVector(5, 5, 0));
    g_subType = 905;

    // Stuck counter over the limit: abort.
    Put<int32>(g_intel.b, 0x414, 11);
    result = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 4);
    FreeRaw(result);
    Put<int32>(g_intel.b, 0x414, 10); // equal: not stuck
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));

    // Timer running and expired: abort.
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 0;
    task->m_timer.m_iStartTime = 100000;
    task->m_timer.m_iDuration = 4000;
    timeInMilliseconds = 104000;
    result = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 5);
    FreeRaw(result);

    // Timer stopped: restarted from now, subtask kept.
    task->m_timer.m_bIsStopped = 1;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 104000);
    timeInMilliseconds = 100000;

    // No object: abort.
    task->m_pObject = nullptr;
    result = task->ControlSubTask(Ped());
    assert(g_standStillCalls == 6);
    FreeRaw(result);
    DeleteControlTask(task);
}

void TestSerializeCreateTask() {
    ResetFakes();
    Task* task = MakeTask(4);
    task->Serialize();
    assert(g_save.size() == 4 + 4 + 12 + 4 + 4);
    assert(SavedAt<int32>(0) == 510);
    assert(SavedAt<int32>(4) == 4);
    assert(VecNear(SavedAt<CVector>(8), 10, 0, 0));
    assert(SavedAt<int32>(20) == 4);   // object type
    assert(SavedAt<int32>(24) == 333); // object ref
    delete task;

    // Vehicle and ped types pick their pool refs.
    ResetFakes();
    Put<uint8>(g_object.b, 0x5A, 2);
    task = MakeTask(6);
    task->Serialize();
    assert(SavedAt<int32>(20) == 2);
    assert(SavedAt<int32>(24) == 222);
    delete task;
    ResetFakes();
    Put<uint8>(g_object.b, 0x5A, 3);
    task = MakeTask(6);
    task->Serialize();
    assert(SavedAt<int32>(20) == 3);
    assert(SavedAt<int32>(24) == 111);
    delete task;

    // Unknown type: no reference saved (quirk).
    ResetFakes();
    Put<uint8>(g_object.b, 0x5A, 5);
    task = MakeTask(6);
    task->Serialize();
    assert(g_save.size() == 4 + 4 + 12 + 4);
    assert(SavedAt<int32>(20) == 5);
    delete task;

    // Null object: only type 0 saved (quirk).
    ResetFakes();
    task = new Task(6, CVector(1, 2, 3), nullptr);
    task->Serialize();
    assert(g_save.size() == 4 + 4 + 12 + 4);
    assert(SavedAt<int32>(20) == 0);
    delete task;

    // CreateTask: known type loads a ref and resolves it.
    ResetFakes();
    g_getResult = g_object.b;
    PushLoad<int32>(6);
    PushLoad(CVector(1, 2, 3));
    PushLoad<int32>(4);
    PushLoad<int32>(77);
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(created->m_iMoveState == 6);
    assert(VecNear(created->m_vTargetPos, 1, 2, 3));
    assert(created->m_pObject == Object());
    assert(g_getRefArg == 77);
    assert(g_loadPos == g_load.size());
    delete created;

    // Ref -1: no entity, no pool lookup.
    ResetFakes();
    PushLoad<int32>(4);
    PushLoad(CVector(0, 0, 0));
    PushLoad<int32>(2);
    PushLoad<int32>(-1);
    created = static_cast<Task*>(Task::CreateTask());
    assert(created->m_pObject == nullptr);
    assert(g_getRefArg == -99);
    delete created;

    // Unknown type: no ref loaded at all (quirk).
    ResetFakes();
    PushLoad<int32>(4);
    PushLoad(CVector(0, 0, 0));
    PushLoad<int32>(0);
    created = static_cast<Task*>(Task::CreateTask());
    assert(created->m_pObject == nullptr);
    assert(g_loadPos == g_load.size());
    delete created;

    // Data fence: saved before every value.
    ResetFakes();
    useDataFence = 1;
    task = MakeTask(4);
    task->Serialize();
    assert(g_fenceCalls == 5);
    delete task;
    useDataFence = 0;
}
} // namespace

int main() {
    TestCtorCloneDtor();
    TestCreateSubAndRouteTask();
    TestCreateNextSubTask();
    TestComputeRoute();
    TestCreateFirstSubTask();
    TestControlSubTask();
    TestSerializeCreateTask();
    std::printf("test_task_complex_walk_round_object: OK\n");
    return 0;
}
