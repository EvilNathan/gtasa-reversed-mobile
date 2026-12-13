// Host tests for CTaskComplexWalkRoundCar
// (source/game/Task/TaskComplexWalkRoundCar.cpp).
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

#include "game/Task/TaskComplexWalkRoundCar.h"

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

Raw g_ped, g_pedMatrix, g_vehicle, g_vehicleMatrix, g_intel, g_sub,
    g_primary, g_enterTask;
void* g_subVtable[16];
void* g_primaryVtable[16];
int g_subType = 905;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
int g_primaryType = 701;
int g_primaryAbortCalls = 0, g_primaryAbortPriority = -1;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority, const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbort;
}
int32 FakePrimaryType(const void*) { return g_primaryType; }
bool FakePrimaryAbort(const void*, void*, int32 priority,
                      const void*) {
    ++g_primaryAbortCalls;
    g_primaryAbortPriority = priority;
    return true;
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
int g_standStillCalls = 0, g_standStillDtorCalls = 0,
    g_standStillProcessCalls = 0;
int32 g_standStillTime = -1;
float g_standStillRadius = 0;
int g_headingCalls = 0;
float g_heading = 0, g_headingA = 0, g_headingB = 0;
bool g_isPlayer = false;
void* g_findTaskResult = nullptr;
int32 g_findTaskArgs[2] = {-1, -1};
bool g_quitCarEnter = false;
int g_quitCalls = 0;
int32 g_quitStartTime = -1;
int32 g_hitSidePed = -1, g_hitSideVec = -1;
CVector g_hitSideVecArg;
CVector g_closestPedPoint;
std::vector<CVector> g_closestVecQueue;
std::size_t g_closestVecIndex = 0;
std::vector<float> g_radiusSeen;
float g_cornersZ = 0, g_planesZ = 0;
CVector g_planeDirs[4];
float g_planeDists[4] = {};
std::vector<CVector> g_routePoints;
int32 g_routeDir = 1, g_routeMode = -99;
CVector g_routeTarget, g_routePedPos;
void* g_getVehicleResult = nullptr;
int32 g_getVehicleRefArg = -99, g_vehicleRef = 4242;
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;

void ResetFakes() {
    g_subType = 905;
    g_subAbort = true;
    g_subAbortCalls = g_primaryAbortCalls = 0;
    g_subAbortPriority = g_primaryAbortPriority = -1;
    g_primaryType = 701;
    g_allocSizes.clear();
    g_routeNews = g_routeDeletes = 0;
    g_followCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_standStillCalls = g_standStillDtorCalls = 0;
    g_standStillProcessCalls = 0;
    g_headingCalls = 0;
    g_isPlayer = false;
    g_findTaskResult = nullptr;
    g_quitCarEnter = false;
    g_quitCalls = 0;
    g_hitSidePed = g_hitSideVec = -1;
    g_closestVecQueue.clear();
    g_closestVecIndex = 0;
    g_radiusSeen.clear();
    for (int i = 0; i < 4; ++i) {
        g_planeDirs[i] = CVector(0, 0, 0);
        g_planeDists[i] = 0;
    }
    g_routePoints.clear();
    g_routeDir = 1;
    g_routeMode = -99;
    g_getVehicleResult = nullptr;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    for (Raw* r : {&g_ped, &g_pedMatrix, &g_vehicle,
                   &g_vehicleMatrix, &g_intel, &g_sub, &g_primary,
                   &g_enterTask})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    for (void*& slot : g_primaryVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_primaryVtable[5] = reinterpret_cast<void*>(&FakePrimaryType);
    g_primaryVtable[7] =
        reinterpret_cast<void*>(&FakePrimaryAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_primary.b, 0, g_primaryVtable);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<CVector>(g_pedMatrix.b, 0x00, CVector(1, 0, 0));
    Put<CVector>(g_pedMatrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<CVector>(g_vehicleMatrix.b, 0x00, CVector(1, 0, 0));
    Put<CVector>(g_vehicleMatrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_vehicleMatrix.b, 0x30, CVector(5, 5, 0));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
void SetVehicleBig(bool big) {
    Put<uint8>(g_vehicle.b, 0x569, big ? 0x4 : 0x0);
}
using Task = CTaskComplexWalkRoundCar;
Task* MakeTask(int32 moveState = 4, bool goingForDoor = false,
               int32 force = 0) {
    return new Task(moveState, CVector(10, 0, 0), Vehicle(),
                    goingForDoor, force);
}
void FreeRaw(CTask* task) { std::free(task); }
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
float pedNominalRadius
    asm("_ZN20CPedGeometryAnalyser20ms_fPedNominalRadiusE") = 0.35f;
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
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubFindTask(const void*, int32 a,
                                         int32 type)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
__attribute__((weak)) void* StubFindTask(const void*, int32 a,
                                         int32 type) {
    g_findTaskArgs[0] = a;
    g_findTaskArgs[1] = type;
    return g_findTaskResult;
}
__attribute__((weak)) bool StubQuit(const void*, const void*,
                                    int32 startTime, const void*)
    asm("_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicle"
        "iP5CTask");
__attribute__((weak)) bool StubQuit(const void*, const void*,
                                    int32 startTime, const void*) {
    ++g_quitCalls;
    g_quitStartTime = startTime;
    return g_quitCarEnter;
}
__attribute__((weak)) int32 StubHitSidePed(const void*, void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPed"
        "R7CEntity");
__attribute__((weak)) int32 StubHitSidePed(const void*, void*) {
    return g_hitSidePed;
}
__attribute__((weak)) int32 StubHitSideVec(const CVector& vec,
                                           void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVector"
        "R7CEntity");
__attribute__((weak)) int32 StubHitSideVec(const CVector& vec,
                                           void*) {
    g_hitSideVecArg = vec;
    return g_hitSideVec;
}
__attribute__((weak)) void StubClosestPed(const void*, void*,
                                          CVector& point)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK4CPed"
        "R7CEntityR7CVector");
__attribute__((weak)) void StubClosestPed(const void*, void*,
                                          CVector& point) {
    g_radiusSeen.push_back(pedNominalRadius);
    point = g_closestPedPoint;
}
__attribute__((weak)) void StubClosestVec(const CVector&, void*,
                                          CVector& point)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePoint"
        "ERK7CVectorR7CEntityRS0_");
__attribute__((weak)) void StubClosestVec(const CVector&, void*,
                                          CVector& point) {
    g_radiusSeen.push_back(pedNominalRadius);
    assert(g_closestVecIndex < g_closestVecQueue.size());
    point = g_closestVecQueue[g_closestVecIndex++];
}
__attribute__((weak)) void StubCorners(float z, void*, CVector*)
    asm("_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCorners"
        "EfR7CEntityP7CVector");
__attribute__((weak)) void StubCorners(float z, void*, CVector*) {
    g_cornersZ = z;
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
__attribute__((weak)) int32 StubRoute(const void* ped, void*,
                                      const CVector& target,
                                      CPointRoute& route, int32 mode)
    asm("_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBox"
        "ERK4CPedR7CEntityRK7CVectorR11CPointRoutei");
__attribute__((weak)) int32 StubRoute(const void* ped, void*,
                                      const CVector& target,
                                      CPointRoute& route,
                                      int32 mode) {
    g_routeMode = mode;
    g_routeTarget = target;
    g_routePedPos = Get<CVector>(Get<void*>(ped, 0x18), 0x30);
    for (const CVector& p : g_routePoints)
        if (route.m_iRouteSize <= 7)
            route.m_routePoints[route.m_iRouteSize++] = p;
    return g_routeDir;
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
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    g_getVehicleRefArg = ref;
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
void StubStandStill(void*, int32 time, bool, bool, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillRadius = radius;
}
void StubStandStillDtor(void*) asm("_ZN21CTaskSimpleStandStillD1Ev");
void StubStandStillDtor(void*) { ++g_standStillDtorCalls; }
void StubStandStillProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void StubStandStillProcess(void*, void*) {
    ++g_standStillProcessCalls;
}
void StubHeading(void*, float heading, float a, float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubHeading(void*, float heading, float a, float b) {
    ++g_headingCalls;
    g_heading = heading;
    g_headingA = a;
    g_headingB = b;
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
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(4, CVector(10, 1, 2), Vehicle(),
                                  true, -2);
    assert(task->GetTaskType() == 508);
    assert(task->m_iMoveState == 4);
    assert(task->m_bGoingForDoor == 1);
    assert(task->m_bNewVehicle == 0);
    // Direction bits and top nibble untouched (quirk).
    assert(Get<uint8>(buf, 0x19) == 0xFD);
    assert(Get<uint8>(buf, 0x1A) == 0xFE);
    assert(VecNear(task->m_vTargetPos, 10, 1, 2));
    assert(task->m_pVehicle == Vehicle());
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(buf, 0x44) == 0xFF); // vehicle pos untouched
    assert(task->m_iEnterCarStartTime == -1);
    assert(task->m_pPointRoute->m_iRouteSize == 0);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);

    // GoingForDoor needs the big-vehicle flag too.
    SetVehicleBig(false);
    assert(!task->GoingForDoor());
    SetVehicleBig(true);
    assert(task->GoingForDoor());

    Task* cloned = static_cast<Task*>(task->Clone());
    assert(cloned->m_iMoveState == 4);
    assert(cloned->m_bGoingForDoor == 1);
    assert(cloned->m_iForceThisDirectionRoundCar == -2);
    assert(VecNear(cloned->m_vTargetPos, 10, 1, 2));
    assert(cloned->m_pPointRoute != task->m_pPointRoute);
    assert(g_registerCalls == 2);
    delete cloned;
    assert(g_cleanupCalls == 1);
    assert(g_routeDeletes == 1);

    // SetNewVehicle registers even a null vehicle (quirk).
    task->m_pPointRoute->m_iRouteSize = 3;
    task->SetNewVehicle(nullptr, 1);
    assert(g_cleanupCalls == 2);
    assert(g_registerCalls == 3);
    assert(g_registerEntity == nullptr);
    assert(task->m_pVehicle == nullptr);
    assert(task->m_bNewVehicle == 1);
    assert(task->m_iForceThisDirectionRoundCar == 1);
    assert(task->m_pPointRoute->m_iRouteSize == 0);
    assert(!task->GoingForDoor());
    task->~Task();
    assert(g_cleanupCalls == 2); // null vehicle: no cleanup
    assert(g_routeDeletes == 2);

    // Null vehicle in the ctor is not registered.
    ResetFakes();
    Task* noVehicle = new Task(6, CVector(0, 0, 0), nullptr, false,
                               0);
    assert(g_registerCalls == 0);
    delete noVehicle;
    assert(g_cleanupCalls == 0);
}

void TestRouteTaskAndNext() {
    ResetFakes();
    Task* task = MakeTask(6);
    assert(task->CreateRouteTask(Ped()) == nullptr);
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

    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 905;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 902;
    route = task->CreateNextSubTask(Ped());
    assert(route != nullptr);
    assert(g_followCalls == 2);
    FreeRaw(route);
    task->m_pSubTask = nullptr;
    delete task;
}

void TestSmallCar() {
    ResetFakes();
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(1, 0, 7));
    g_planeDirs[0] = CVector(1, 0, 0);
    g_planeDists[0] = 10;
    g_hitSidePed = 0;
    g_routePoints = {CVector(2, 0, 7)};
    g_routeDir = -1;
    Task* task = MakeTask(4, false, 2);
    const float dist = task->ComputeRouteRoundSmallCar(Ped());
    assert(Near(dist, 11.0f)); // plane + dot(dir, pedPos)
    assert(Near(g_cornersZ, 7.0f));
    assert(Near(g_planesZ, 7.0f));
    assert(g_routeMode == 2); // forced direction passed through
    assert(task->m_iDirectionGoingRoundCar == -1);
    assert(task->m_pPointRoute->m_iRouteSize == 1);
    delete task;

    // Going for a door with the target inside every plane pushes
    // it out along the target hit side.
    ResetFakes();
    for (int i = 0; i < 4; ++i) {
        g_planeDirs[i] = CVector(1, 0, 0);
        g_planeDists[i] = -20;
    }
    g_hitSidePed = -1;
    g_hitSideVec = 0;
    task = MakeTask(4, true, 0);
    assert(Near(task->ComputeRouteRoundSmallCar(Ped()), 0.0f));
    // targetDist = -20 + 10 = -10; push = 0.05 - (-10) along +x.
    assert(VecNear(task->m_vTargetPos, 20.05f, 0, 0));
    delete task;

    // Outside one plane: no push.
    ResetFakes();
    g_planeDirs[0] = CVector(1, 0, 0);
    g_planeDists[0] = 0;
    task = MakeTask(4, true, 0);
    task->ComputeRouteRoundSmallCar(Ped());
    assert(VecNear(task->m_vTargetPos, 10, 0, 0));
    delete task;
}

void TestBigCar() {
    // Same hit side: ped surface point, then target surface.
    ResetFakes();
    SetVehicleBig(true);
    g_hitSidePed = 1;
    g_hitSideVec = 1;
    g_closestPedPoint = CVector(1, 1, 0);
    g_closestVecQueue = {CVector(2, 2, 0)};
    Task* task = MakeTask();
    assert(Near(task->ComputeRouteRoundBigCar(Ped()), 0.0f));
    assert(task->m_pPointRoute->m_iRouteSize == 2);
    assert(VecNear(task->m_pPointRoute->m_routePoints[0], 1, 1, 0));
    assert(VecNear(task->m_pPointRoute->m_routePoints[1], 2, 2, 0));
    assert(g_radiusSeen.size() == 2);
    assert(Near(g_radiusSeen[0], 0.7f));
    assert(Near(pedNominalRadius, 0.35f)); // restored
    delete task;

    // Different sides: small-car route from the surface points,
    // ped point prepended, target surface point appended.
    ResetFakes();
    SetVehicleBig(true);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    g_hitSidePed = 0;
    g_hitSideVec = 1;
    g_closestPedPoint = CVector(1, 0, 0);
    g_closestVecQueue = {CVector(9, 0, 0), CVector(10, 1, 0)};
    g_routePoints = {CVector(3, 0, 0), CVector(6, 0, 0)};
    task = MakeTask();
    assert(Near(task->ComputeRouteRoundBigCar(Ped()), 0.0f));
    assert(task->m_pPointRoute->m_iRouteSize == 4);
    assert(VecNear(task->m_pPointRoute->m_routePoints[0], 1, 0, 0));
    assert(VecNear(task->m_pPointRoute->m_routePoints[1], 3, 0, 0));
    assert(VecNear(task->m_pPointRoute->m_routePoints[2], 6, 0, 0));
    assert(VecNear(task->m_pPointRoute->m_routePoints[3], 10, 1, 0));
    // Small car saw the swapped-in surface points...
    assert(VecNear(g_routePedPos, 1, 0, 0));
    assert(VecNear(g_routeTarget, 9, 0, 0));
    // ...and both were restored afterwards.
    assert(VecNear(Get<CVector>(g_pedMatrix.b, 0x30), 0, 0, 0));
    assert(VecNear(task->m_vTargetPos, 10, 0, 0));
    assert(Near(pedNominalRadius, 0.35f));
    delete task;

    // ComputeRoute dispatch: big returns 0.
    ResetFakes();
    SetVehicleBig(true);
    g_hitSidePed = g_hitSideVec = 0;
    g_closestVecQueue = {CVector(2, 2, 0)};
    task = MakeTask();
    assert(Near(task->ComputeRoute(Ped()), 0.0f));
    delete task;
}

void TestCreateFirstSubTask() {
    // Small car, far first point ahead: direct route task.
    ResetFakes();
    Put<CVector>(g_pedMatrix.b, 0x10, CVector(1, 0, 0));
    g_planeDirs[0] = CVector(1, 0, 0);
    g_planeDists[0] = 10;
    g_hitSidePed = 0;
    g_routePoints = {CVector(10, 0, 0)};
    Task* task = MakeTask(4);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr);
    assert(g_followCalls == 1);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 20000); // walking
    assert(task->m_timer.m_bIsActive == 1);
    assert(VecNear(task->m_VehiclePos, 5, 5, 0));
    assert(VecNear(task->m_VehicleForwardsVec, 0, 1, 0));
    assert(VecNear(task->m_VehicleRightVec, 1, 0, 0));
    FreeRaw(sub);
    delete task;

    // Close first point: stand still + achieve heading; the
    // player enter-car start time is copied.
    ResetFakes();
    g_isPlayer = true;
    Put<int32>(g_enterTask.b, 0x68, 777);
    g_findTaskResult = g_enterTask.b;
    g_routePoints = {CVector(1, 0, 0)};
    task = MakeTask(6);
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x20);
    assert(g_findTaskArgs[0] == 3 && g_findTaskArgs[1] == 701);
    assert(task->m_iEnterCarStartTime == 777);
    assert(task->m_timer.m_iDuration == 15000); // running
    assert(g_standStillCalls == 1);
    assert(g_standStillTime == 0);
    assert(Near(g_standStillRadius, 8.0f));
    assert(g_standStillProcessCalls == 1);
    assert(g_standStillDtorCalls == 1);
    assert(g_headingCalls == 1);
    assert(Near(g_heading, 1010.0f)); // (1*10+0) + 1000
    assert(Near(g_headingA, 1.0f));
    assert(Near(g_headingB, 0.1f));
    FreeRaw(sub);
    delete task;

    // Empty route: no subtask, timer untouched.
    ResetFakes();
    task = MakeTask(4);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(task->m_timer.m_bIsActive == 0);
    delete task;

    // Big car + towing: heading path, duration quartered.
    ResetFakes();
    SetVehicleBig(true);
    Put<void*>(g_vehicle.b, 0x640, g_vehicle.b);
    g_hitSidePed = g_hitSideVec = 0;
    g_closestPedPoint = CVector(10, 0, 0);
    g_closestVecQueue = {CVector(11, 0, 0)};
    task = MakeTask(4);
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr);
    assert(g_followCalls == 0);
    assert(g_headingCalls == 1);
    assert(task->m_timer.m_iDuration == 5000);
    FreeRaw(sub);
    delete task;
}

Task* MakeControlTask() {
    Task* task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_VehiclePos = CVector(5, 5, 0);
    task->m_VehicleForwardsVec = CVector(0, 1, 0);
    task->m_VehicleRightVec = CVector(1, 0, 0);
    task->m_timer.m_iStartTime = 100000;
    task->m_timer.m_iDuration = 20000;
    task->m_timer.m_bIsActive = 1;
    return task;
}

void TestControlSubTask() {
    // Timer running, vehicle unchanged: keep the subtask.
    ResetFakes();
    Task* task = MakeControlTask();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    delete task;

    // Timer expired: abort.
    ResetFakes();
    task = MakeControlTask();
    task->m_timer.m_iStartTime = 0;
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 1);
    delete task;

    // Stopped timer restarts from now and keeps the subtask.
    ResetFakes();
    task = MakeControlTask();
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 100000);
    delete task;

    // Vehicle moved: abort even with time left.
    ResetFakes();
    task = MakeControlTask();
    Put<CVector>(g_vehicleMatrix.b, 0x30, CVector(6, 5, 0));
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    // Vehicle turned (forwards dot below threshold): abort.
    ResetFakes();
    task = MakeControlTask();
    Put<CVector>(g_vehicleMatrix.b, 0x10, CVector(1, 0, 0));
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    // Right vector turned: abort.
    ResetFakes();
    task = MakeControlTask();
    Put<CVector>(g_vehicleMatrix.b, 0x00, CVector(0, 1, 0));
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    // Abort refused: keep the subtask.
    ResetFakes();
    g_subAbort = false;
    task = MakeControlTask();
    task->m_timer.m_iStartTime = 0;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    delete task;

    // Player quitting the car enter aborts both tasks.
    ResetFakes();
    g_isPlayer = true;
    g_quitCarEnter = true;
    Put<void*>(g_intel.b, 0x20, g_primary.b);
    task = MakeControlTask();
    task->m_iEnterCarStartTime = 555;
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(g_quitCalls == 1);
    assert(g_quitStartTime == 555);
    assert(g_subAbortCalls == 1);
    assert(g_primaryAbortCalls == 1);
    assert(g_primaryAbortPriority == 0);
    delete task;

    // New vehicle: rerun CreateFirstSubTask (empty route here).
    ResetFakes();
    task = MakeControlTask();
    task->m_bNewVehicle = 1;
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(task->m_bNewVehicle == 0);
    assert(g_subAbortCalls == 0);
    task->m_pSubTask = nullptr;
    delete task;
}

void TestSerializeCreateTask() {
    ResetFakes();
    useDataFence = 0;
    Task* task = MakeTask(6, true);
    task->Serialize();
    assert(g_serializeErrors == 0);
    // int type, int vehicle ref, int8 move, CVector, int going.
    assert(g_save.size() == 4 + 4 + 1 + 12 + 4);
    assert(Get<int32>(g_save.data(), 0) == 508);
    assert(Get<int32>(g_save.data(), 4) == 4242);
    assert(Get<int8>(g_save.data(), 8) == 6);
    assert(VecNear(Get<CVector>(g_save.data(), 9), 10, 0, 0));
    assert(Get<int32>(g_save.data(), 21) == 1);
    delete task;

    // CreateTask reads vehicle ref, move, target, going-for-door
    // (the saved type int is consumed by the caller in the
    // original; here we feed from after it).
    ResetFakes();
    g_getVehicleResult = g_vehicle.b;
    auto append = [](const void* p, std::size_t n) {
        const char* c = static_cast<const char*>(p);
        g_load.insert(g_load.end(), c, c + n);
    };
    int32 ref = 99;
    int8 move = -3;
    CVector target(1, 2, 3);
    int32 going = 1;
    append(&ref, 4);
    append(&move, 1);
    append(&target, 12);
    append(&going, 4);
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleRefArg == 99);
    assert(created->m_iMoveState == -3);
    assert(VecNear(created->m_vTargetPos, 1, 2, 3));
    assert(created->m_pVehicle == Vehicle());
    assert(created->m_bGoingForDoor == 1);
    assert(created->m_iForceThisDirectionRoundCar == 0);
    delete created;

    // Ref -1: no vehicle lookup.
    ResetFakes();
    ref = -1;
    going = 0;
    append(&ref, 4);
    append(&move, 1);
    append(&target, 12);
    append(&going, 4);
    created = static_cast<Task*>(Task::CreateTask());
    assert(created->m_pVehicle == nullptr);
    assert(created->m_bGoingForDoor == 0);
    delete created;

    // Data fence path.
    ResetFakes();
    useDataFence = 1;
    task = MakeTask(4, false);
    task->Serialize();
    assert(g_fenceCalls == 5);
    delete task;
    useDataFence = 0;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestRouteTaskAndNext();
    TestSmallCar();
    TestBigCar();
    TestCreateFirstSubTask();
    TestControlSubTask();
    TestSerializeCreateTask();
    std::printf("test_task_complex_walk_round_car: ok\n");
    return 0;
}
