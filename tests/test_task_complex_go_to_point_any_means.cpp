// Host tests for CTaskComplexGoToPointAnyMeans
// (source/game/Task/TaskComplexGoToPointAnyMeans.cpp).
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

#include "game/Task/TaskComplexGoToPointAnyMeans.h"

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

Raw g_ped, g_pedMatrix, g_vehicle, g_otherVehicle, g_intel, g_sub;
void* g_subVtable[16];
int g_subType = 906;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
void (*g_allocHook)(void*, std::size_t) = nullptr;
int g_taskDeletes = 0, g_routeNews = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_enterCalls = 0;
void* g_enterVehicle = nullptr;
int g_leaveCalls = 0;
void* g_leaveVehicle = nullptr;
int32 g_leaveA = -1, g_leaveB = -1;
bool g_leaveC = false, g_leaveD = true;
int g_driveCalls = 0;
void* g_driveVehicle = nullptr;
CVector g_driveTarget;
float g_driveA = 0, g_driveD = 0;
int32 g_driveB = -1, g_driveC = -1, g_driveE = -1;
int g_createCarCalls = 0;
CVector g_createCarPos;
int32 g_createCarModel = -99;
bool g_isDriver = false;
int g_isDriverCalls = 0;
void* g_closestVehicle = nullptr;
int g_scannerCalls = 0;
const void* g_scannerArg = nullptr;
bool g_stealable = false;
int g_stealableCalls = 0;
void* g_getVehicleResult = nullptr;
int32 g_getVehicleArg = -99, g_vehicleRef = 4242;
void* g_vehicleRefArg = nullptr;
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;
int32 g_serializeErrorExpected = 0, g_serializeErrorActual = 0;

void ResetFakes() {
    g_subType = 906;
    g_allocSizes.clear();
    g_allocHook = nullptr;
    g_taskDeletes = g_routeNews = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_enterCalls = g_leaveCalls = g_driveCalls = 0;
    g_createCarCalls = 0;
    g_isDriver = false;
    g_isDriverCalls = 0;
    g_closestVehicle = nullptr;
    g_scannerCalls = 0;
    g_scannerArg = nullptr;
    g_stealable = false;
    g_stealableCalls = 0;
    g_getVehicleResult = nullptr;
    g_getVehicleArg = -99;
    g_vehicleRef = 4242;
    g_vehicleRefArg = nullptr;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    for (Raw* r :
         {&g_ped, &g_pedMatrix, &g_vehicle, &g_otherVehicle,
          &g_intel, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CVehicle* OtherVehicle() {
    return reinterpret_cast<CVehicle*>(g_otherVehicle.b);
}
void SetPedVehicle(void* vehicle, bool inVehicle) {
    Put<void*>(g_ped.b, 0x708, vehicle);
    Put<uint8>(g_ped.b, 0x585, inVehicle ? 1 : 0);
}
void SetPedPos(const CVector& pos) {
    Put<CVector>(g_pedMatrix.b, 0x30, pos);
}
using Task = CTaskComplexGoToPointAnyMeans;
Task* MakeTask(int32 desired = -1) {
    return new Task(6, CVector(10, 20, 30), Vehicle(), 0.5f,
                    desired);
}
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
// Subtasks from external/inline ctors have no usable vtable
// here; free the allocation (and 906's routes) directly.
void FreeSub(CTask* task) {
    if (!task)
        return;
    if (g_allocSizes.back() == 0x78) {
        std::free(Get<void*>(task, 0x38));
        std::free(Get<void*>(task, 0x40));
    }
    std::free(task);
}
template <typename T>
void AppendLoad(T value, bool fence) {
    if (fence) {
        const uint16 f = 0x1234;
        const char* p = reinterpret_cast<const char*>(&f);
        g_load.insert(g_load.end(), p, p + 2);
    }
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
template <typename T>
T ReadSave(std::size_t& pos) {
    T value;
    std::memcpy(&value, g_save.data() + pos, sizeof(T));
    pos += sizeof(T);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
} // extern "C"
__attribute__((weak)) CNodeAddress EmptyNodeAddress(0xFFFF,
                                                    0xFFFF);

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
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d) {
    ++g_leaveCalls;
    g_leaveVehicle = vehicle;
    g_leaveA = a;
    g_leaveB = b;
    g_leaveC = c;
    g_leaveD = d;
}
__attribute__((weak)) bool StubIsDriver(const void*, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) bool StubIsDriver(const void*, const void*) {
    ++g_isDriverCalls;
    return g_isDriver;
}
__attribute__((weak)) bool StubStealable(const void*, const void*)
    asm("_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicle"
        "RK4CPed");
__attribute__((weak)) bool StubStealable(const void*,
                                         const void*) {
    ++g_stealableCalls;
    return g_stealable;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    g_getVehicleArg = ref;
    return g_getVehicleResult;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    if (g_allocHook)
        g_allocHook(p, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
void* StubPointRouteNew(std::size_t size)
    asm("_ZN11CPointRoutenwEm");
void* StubPointRouteNew(std::size_t size) {
    ++g_routeNews;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void* StubNodeRouteNew(std::size_t size) asm("_ZN10CNodeRoutenwEm");
void* StubNodeRouteNew(std::size_t size) {
    ++g_routeNews;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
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
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubEnterCar(void*, void* vehicle)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void StubEnterCar(void*, void* vehicle) {
    ++g_enterCalls;
    g_enterVehicle = vehicle;
}
void StubDrive(void*, void* vehicle, const CVector& target,
               float a, int32 b, int32 c, float d, int32 e)
    asm("_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVector"
        "fiifi");
void StubDrive(void*, void* vehicle, const CVector& target, float a,
               int32 b, int32 c, float d, int32 e) {
    ++g_driveCalls;
    g_driveVehicle = vehicle;
    g_driveTarget = target;
    g_driveA = a;
    g_driveB = b;
    g_driveC = c;
    g_driveD = d;
    g_driveE = e;
}
void StubCreateCar(void*, const CVector& pos, int32 model)
    asm("_ZN28CTaskSimpleCreateCarAndGetInC1ERK7CVectori");
void StubCreateCar(void*, const CVector& pos, int32 model) {
    ++g_createCarCalls;
    g_createCarPos = pos;
    g_createCarModel = model;
}
void* StubClosest(const void* scanner)
    asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");
void* StubClosest(const void* scanner) {
    ++g_scannerCalls;
    g_scannerArg = scanner;
    return g_closestVehicle;
}
int32 StubGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void* vehicle) {
    g_vehicleRefArg = vehicle;
    return g_vehicleRef;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    assert(Near(Task::ms_fTargetRadius, 0.5f));
    assert(Near(Task::ms_fOnFootDistance, 50.0f));

    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(6, CVector(1, 2, 3), 0.25f, 411);
    assert(task->GetTaskType() == 918);
    assert(VecNear(task->m_vTarget, 1, 2, 3));
    assert(task->m_iMoveState == 6);
    assert(Near(task->m_fTargetRadius, 0.25f));
    assert(Get<uint8>(buf, 0x2C) == 0xFF); // pad untouched
    assert(task->m_pTargetVehicle == nullptr);
    assert(task->m_iDesiredCarModel == 411);
    assert(task->m_forceMakeCarTimer.m_iStartTime == 0);
    assert(task->m_forceMakeCarTimer.m_iDuration == 0);
    assert(task->m_forceMakeCarTimer.m_bIsActive == 0);
    assert(task->m_forceMakeCarTimer.m_bIsStopped == 0);
    assert(Get<uint8>(buf, 0x46) == 0xFF); // timer pad untouched
    assert(g_registerCalls == 0);
    task->SetTarget(CVector(4, 5, 6));
    assert(VecNear(task->m_vTarget, 4, 5, 6));
    task->~Task();
    assert(g_cleanupCalls == 0);

    task = MakeTask(411);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    // Clone zeroes the timer instead of copying it (quirk).
    task->m_forceMakeCarTimer.m_iStartTime = 777;
    task->m_forceMakeCarTimer.m_iDuration = 3000;
    task->m_forceMakeCarTimer.m_bIsActive = 1;
    Task* cloned = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.back() == 0x48);
    assert(cloned->m_pTargetVehicle == Vehicle());
    assert(VecNear(cloned->m_vTarget, 10, 20, 30));
    assert(cloned->m_iMoveState == 6);
    assert(cloned->m_iDesiredCarModel == 411);
    assert(cloned->m_forceMakeCarTimer.m_iStartTime == 0);
    assert(cloned->m_forceMakeCarTimer.m_bIsActive == 0);
    assert(g_registerCalls == 2);
    delete cloned;
    assert(g_cleanupCalls == 1);
    assert(g_taskDeletes == 1);
    delete task;
    assert(g_cleanupCalls == 2);

    // Null vehicle via the vehicle ctor: no register/cleanup.
    ResetFakes();
    task = new Task(6, CVector(0, 0, 0), nullptr, 0.5f, -1);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);
}

void TestCreateSubTask() {
    ResetFakes();
    Task* task = MakeTask(411);
    SetPedVehicle(g_otherVehicle.b, true);
    SetPedPos(CVector(7, 8, 9));
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    assert(task->CreateSubTask(1302, Ped()) == nullptr);

    CTask* sub = task->CreateSubTask(701, Ped());
    assert(g_allocSizes.back() == 0x70);
    assert(g_enterCalls == 1 && g_enterVehicle == g_vehicle.b);
    FreeSub(sub);

    sub = task->CreateSubTask(704, Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(g_leaveCalls == 1);
    assert(g_leaveVehicle == g_otherVehicle.b);
    assert(g_leaveA == 0 && g_leaveB == 0);
    assert(g_leaveC && !g_leaveD);
    FreeSub(sub);

    sub = task->CreateSubTask(710, Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(g_driveCalls == 1);
    assert(g_driveVehicle == g_vehicle.b);
    assert(VecNear(g_driveTarget, 10, 20, 30));
    assert(Near(g_driveA, -1.0f) && Near(g_driveD, -1.0f));
    assert(g_driveB == 0 && g_driveC == -1 && g_driveE == 0);
    FreeSub(sub);

    sub = task->CreateSubTask(832, Ped());
    assert(g_allocSizes.back() == 0x40);
    assert(g_createCarCalls == 1);
    assert(VecNear(g_createCarPos, 7, 8, 9));
    assert(g_createCarModel == 411);
    FreeSub(sub);
    // No-matrix position fallback (+0x08).
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<CVector>(g_ped.b, 0x8, CVector(1, 1, 1));
    sub = task->CreateSubTask(832, Ped());
    assert(VecNear(g_createCarPos, 1, 1, 1));
    FreeSub(sub);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);

    // 903 inline: 0xAB-filled allocation, fields written.
    sub = task->CreateSubTask(903, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(Get<int32>(sub, 0x18) == 6);
    assert(VecNear(Get<CVector>(sub, 0x1C), 10, 20, 30));
    assert(Near(Get<float>(sub, 0x28), 0.5f));
    assert(Near(Get<float>(sub, 0x2C), 2.0f));
    assert(Get<uint8>(sub, 0x30) == ((0xAB & 0xE4) | 0x04));
    FreeSub(sub);
    // 903 when the allocation already matches: fields and
    // flag bit2 are left alone (quirk).
    g_allocHook = [](void* p, std::size_t size) {
        if (size != 0x38)
            return;
        Put<CVector>(p, 0x1C, CVector(10, 20, 30));
        Put<float>(p, 0x28, 9.0f);
        Put<float>(p, 0x2C, 2.0f);
        Put<uint8>(p, 0x30, 0xFB);
    };
    sub = task->CreateSubTask(903, Ped());
    assert(Near(Get<float>(sub, 0x28), 9.0f));
    assert(Get<uint8>(sub, 0x30) == (0xFB & 0xE4));
    FreeSub(sub);
    g_allocHook = nullptr;

    // 906 inline follow-node-route.
    sub = task->CreateSubTask(906, Ped());
    assert(g_allocSizes.back() == 0x78);
    assert(VecNear(Get<CVector>(sub, 0x18), 10, 20, 30));
    assert(Get<int32>(sub, 0x24) == 6);
    assert(Near(Get<float>(sub, 0x28), 0.5f));
    assert(Near(Get<float>(sub, 0x2C), 3.0f));
    assert(Near(Get<float>(sub, 0x30), 2.0f));
    assert(Get<uint16>(sub, 0x34) == 0xFFFF);
    assert(Get<uint16>(sub, 0x36) == 0xFFFF); // EmptyNodeAddress
    assert(Get<uint16>(sub, 0x48) == 0xFFFF);
    assert(Get<uint16>(sub, 0x4A) == 0xABAB); // index untouched
    assert(Get<int32>(sub, 0x4C) == 0);
    assert(Get<int32>(sub, 0x50) == -1);
    assert(Get<int32>(sub, 0x54) == 0);
    assert(Get<int32>(sub, 0x58) == 0);
    assert(Get<uint16>(sub, 0x5C) == 0);
    assert(Get<uint8>(sub, 0x60) == ((0xAB & 0x96) | 0x08));
    for (int off = 0x64; off <= 0x70; off += 4)
        assert(Near(Get<float>(sub, off), 0.0f));
    void* pointRoute = Get<void*>(sub, 0x40);
    void* nodeRoute = Get<void*>(sub, 0x38);
    assert(pointRoute && nodeRoute);
    assert(Get<int32>(pointRoute, 0) == 0);
    assert(Get<int32>(nodeRoute, 0) == 0);
    for (int i = 0; i < 8; ++i) {
        assert(Get<uint16>(nodeRoute, 0x4 + i * 4) == 0xFFFF);
        assert(Get<uint16>(nodeRoute, 0x6 + i * 4) == 0xABAB);
    }
    assert(g_routeNews == 2);
    FreeSub(sub);
    delete task;
}

void TestCreateNextAndFirst() {
    ResetFakes();
    Task* task = MakeTask();
    auto next = [&](int32 subType, void* pedVehicle,
                    bool inVehicle) {
        SetSub(task, subType);
        SetPedVehicle(pedVehicle, inVehicle);
        g_enterCalls = g_leaveCalls = g_driveCalls = 0;
        g_createCarCalls = 0;
        CTask* sub = task->CreateNextSubTask(Ped());
        const std::size_t size =
            sub ? g_allocSizes.back() : 0;
        FreeSub(sub);
        return size;
    };
    assert(next(701, g_otherVehicle.b, true) == 0x50); // 710
    assert(g_driveCalls == 1);
    assert(next(701, nullptr, true) == 0x78);  // 906
    assert(next(701, g_otherVehicle.b, false) == 0x78);
    assert(next(704, nullptr, false) == 0x38); // 903
    assert(next(710, nullptr, false) == 0x50); // 704
    assert(g_leaveCalls == 1);
    assert(next(832, nullptr, true) == 0x50);  // 710
    assert(next(832, nullptr, false) == 0x78); // 906
    assert(next(903, nullptr, false) == 0);    // 1302 -> null
    assert(next(906, nullptr, false) == 0);
    assert(next(999, nullptr, false) == 0);

    auto first = [&](void* pedVehicle, bool inVehicle,
                     bool driver) {
        SetPedVehicle(pedVehicle, inVehicle);
        g_isDriver = driver;
        g_isDriverCalls = 0;
        g_enterCalls = g_driveCalls = 0;
        CTask* sub = task->CreateFirstSubTask(Ped());
        const std::size_t size = g_allocSizes.back();
        FreeSub(sub);
        return size;
    };
    // Target vehicle set.
    assert(first(g_otherVehicle.b, true, false) == 0x50); // 710
    assert(first(g_otherVehicle.b, false, false) == 0x70); // 701
    assert(first(nullptr, false, false) == 0x70);
    assert(g_isDriverCalls == 0);
    // No target vehicle.
    task->m_pTargetVehicle = nullptr;
    assert(first(g_otherVehicle.b, true, true) == 0x50); // 710
    assert(g_isDriverCalls == 1);
    assert(first(g_otherVehicle.b, true, false) == 0x78); // 906
    assert(first(g_otherVehicle.b, false, true) == 0x78);
    assert(g_isDriverCalls == 0);
    assert(first(nullptr, false, true) == 0x78);
    task->m_pTargetVehicle = Vehicle();
    delete task;
}

void TestControl() {
    ResetFakes();
    timeInMilliseconds = 100000;
    Task* task = MakeTask(); // desired -1, target (10,20,30)
    SetSub(task, 710);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    SetSub(task, 906);
    // Exactly 50 away: on foot, no scanner query.
    SetPedPos(CVector(40, 60, 30));
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_scannerCalls == 0);
    // Far: scanner consulted at intelligence+0x180.
    SetPedPos(CVector(110, 20, 30));
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_scannerCalls == 1);
    assert(g_scannerArg ==
           static_cast<const void*>(g_intel.b + 0x180));
    // Closest is the target vehicle itself: keep walking.
    g_closestVehicle = g_vehicle.b;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_stealableCalls == 0);
    // Not stealable: keep walking.
    g_closestVehicle = g_otherVehicle.b;
    g_stealable = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_pTargetVehicle == Vehicle());
    // Stealable: enter it; old reference not cleaned (quirk).
    g_stealable = true;
    const int cleanupBefore = g_cleanupCalls;
    const int registerBefore = g_registerCalls;
    CTask* sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x70);
    assert(g_enterVehicle == g_otherVehicle.b);
    assert(task->m_pTargetVehicle == OtherVehicle());
    assert(g_cleanupCalls == cleanupBefore);
    assert(g_registerCalls == registerBefore + 1);
    assert(g_registerEntity == g_otherVehicle.b);
    FreeSub(sub);
    task->m_pTargetVehicle = Vehicle();
    delete task;

    // Timer: desired model set, inactive -> started, then
    // the distance check still runs.
    ResetFakes();
    timeInMilliseconds = 100000;
    task = MakeTask(411);
    SetSub(task, 906);
    SetPedPos(CVector(10, 20, 30));
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_forceMakeCarTimer.m_bIsActive == 1);
    assert(task->m_forceMakeCarTimer.m_iStartTime == 100000);
    assert(task->m_forceMakeCarTimer.m_iDuration == 3000);
    // Active, not out of time: unchanged.
    timeInMilliseconds = 102999;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_createCarCalls == 0);
    // Out of time at the deadline: force-create + restart.
    timeInMilliseconds = 103000;
    SetPedPos(CVector(7, 8, 9));
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x40);
    assert(g_createCarModel == 411);
    assert(VecNear(g_createCarPos, 7, 8, 9));
    assert(task->m_forceMakeCarTimer.m_iStartTime == 103000);
    assert(task->m_forceMakeCarTimer.m_iDuration == 3000);
    assert(task->m_forceMakeCarTimer.m_bIsActive == 1);
    FreeSub(sub);
    // Stopped timer resumes from now instead of firing.
    task->m_forceMakeCarTimer.m_iStartTime = 0;
    task->m_forceMakeCarTimer.m_bIsStopped = 1;
    timeInMilliseconds = 200000;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_forceMakeCarTimer.m_bIsStopped == 0);
    assert(task->m_forceMakeCarTimer.m_iStartTime == 200000);
    assert(g_createCarCalls == 1);
    delete task;

    // Stale stopped flag on a freshly started timer is
    // cleared by the resume path (quirk).
    ResetFakes();
    timeInMilliseconds = 5000;
    task = MakeTask(411);
    SetSub(task, 906);
    SetPedPos(CVector(10, 20, 30));
    task->m_forceMakeCarTimer.m_bIsStopped = 1;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_forceMakeCarTimer.m_bIsStopped == 0);
    assert(task->m_forceMakeCarTimer.m_iStartTime == 5000);
    delete task;

    // Desired -1 but timer already active and out of time:
    // still force-creates model -1 (quirk).
    ResetFakes();
    timeInMilliseconds = 100000;
    task = MakeTask(-1);
    SetSub(task, 906);
    task->m_forceMakeCarTimer.m_bIsActive = 1;
    task->m_forceMakeCarTimer.m_iStartTime = 90000;
    task->m_forceMakeCarTimer.m_iDuration = 3000;
    sub = task->ControlSubTask(Ped());
    assert(g_createCarCalls == 1);
    assert(g_createCarModel == -1);
    FreeSub(sub);
    // Unsigned deadline wrap: start near INT32_MAX, now
    // wrapped negative counts as out of time.
    task->m_forceMakeCarTimer.m_iStartTime = 2147483000;
    task->m_forceMakeCarTimer.m_iDuration = 3000;
    timeInMilliseconds = -2147480000;
    sub = task->ControlSubTask(Ped());
    assert(g_createCarCalls == 2);
    FreeSub(sub);
    delete task;
}

struct WrongTypeTask : Task {
    WrongTypeTask() : Task(6, CVector(0, 0, 0), 0.5f, -1) {}
    int32 GetTaskType() const override { return 123; }
};

void TestSerializeCreateTask() {
    ResetFakes();
    useDataFence = 0;
    Task* task = MakeTask(411);
    task->Serialize();
    assert(g_vehicleRefArg == g_vehicle.b);
    std::size_t pos = 0;
    assert(ReadSave<int32>(pos) == 918);
    assert(VecNear(ReadSave<CVector>(pos), 10, 20, 30));
    assert(ReadSave<int32>(pos) == 6);
    assert(Near(ReadSave<float>(pos), 0.5f));
    assert(ReadSave<int32>(pos) == 4242);
    assert(ReadSave<int32>(pos) == 411);
    assert(pos == g_save.size());
    delete task;

    // Wrong task type: only the type is saved, error raised.
    ResetFakes();
    WrongTypeTask wrong;
    wrong.Serialize();
    assert(g_serializeErrors == 1);
    assert(g_serializeErrorExpected == 918);
    assert(g_serializeErrorActual == 123);
    assert(g_save.size() == sizeof(int32));

    // CreateTask with a vehicle ref, fences on.
    ResetFakes();
    useDataFence = 1;
    AppendLoad<CVector>(CVector(1, 2, 3), true);
    AppendLoad<int32>(4, true);
    AppendLoad<float>(0.75f, true);
    AppendLoad<int32>(99, true);
    AppendLoad<int32>(555, true);
    g_getVehicleResult = g_otherVehicle.b;
    task = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleArg == 99);
    assert(VecNear(task->m_vTarget, 1, 2, 3));
    assert(task->m_iMoveState == 4);
    assert(Near(task->m_fTargetRadius, 0.75f));
    assert(task->m_pTargetVehicle == OtherVehicle());
    assert(task->m_iDesiredCarModel == 555);
    assert(g_registerCalls == 1);
    assert(useDataFence == 1); // restored after each load
    delete task;

    // CreateTask with ref -1: no vehicle lookup, no register.
    ResetFakes();
    useDataFence = 0;
    AppendLoad<CVector>(CVector(9, 9, 9), false);
    AppendLoad<int32>(2, false);
    AppendLoad<float>(1.5f, false);
    AppendLoad<int32>(-1, false);
    AppendLoad<int32>(-1, false);
    task = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleArg == -99);
    assert(task->m_pTargetVehicle == nullptr);
    assert(task->m_iDesiredCarModel == -1);
    assert(g_registerCalls == 0);
    delete task;

    // Serialize with fences: fence before every value.
    ResetFakes();
    useDataFence = 1;
    task = MakeTask(411);
    task->Serialize();
    assert(g_fenceCalls == 6);
    assert(g_save.size() == 6 * 2 + 4 + 12 + 4 + 4 + 4 + 4);
    useDataFence = 0;
    delete task;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestCreateSubTask();
    TestCreateNextAndFirst();
    TestControl();
    TestSerializeCreateTask();
    std::printf("test_task_complex_go_to_point_any_means: ok\n");
    return 0;
}
