// Host tests for CTaskComplexFleeAnyMeans
// (source/game/Task/TaskComplexFleeAnyMeans.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (base-class stubs for
// the not-yet-reversed CTask/CTaskComplex are strong because
// tests/collision_stubs.cpp carries weak inert ones). No
// libc/libm/std:: stubs (rand is driven via srand); the
// 928/912 subtask and event vtables are weak externs in the
// .cpp and stay null here, so those vtable pointers read as
// 0x10. The base-class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexFleeAnyMeans.h"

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
int32 Bits(float f) {
    int32 v;
    std::memcpy(&v, &f, 4);
    return v;
}

Raw g_ped, g_entity, g_pedMatrix, g_entityMatrix, g_vehicle,
    g_vehicleMatrix, g_intelligence, g_sub, g_poolEntity,
    g_modelInfo, g_colModel, g_driver, g_passenger1, g_passenger2,
    g_occupantIntelligence;
void* g_subVtable[16];
void* g_vehicleVtable[64];
void* g_modelInfoPtrs[256];
int g_subType = 912;
int g_subTypeCalls = 0;
bool g_abortResult = true;
int g_abortCalls = 0;
bool g_vehicleCheck = true;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(void*, void*, int32, const void*) {
    ++g_abortCalls;
    return g_abortResult;
}
bool FakeVehicleCheck(void*, int32 arg) {
    assert(arg == 0);
    return g_vehicleCheck;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0;
int g_cleanupCalls = 0;
int g_carDriveCalls = 0;
void* g_carDriveVehicle = nullptr;
float g_carDriveFloat = 0;
int32 g_carDriveArgs[2] = {};
int g_stealCalls = 0;
void* g_stealVehicle = nullptr;
int g_shootingCalls = 0;
int32 g_shootingMoveState = -1;
CVector g_shootingTarget, g_shootingOffset;
void* g_shootingEntity = nullptr;
float g_shootingFloats[2] = {};
int g_wanderCalls = 0;
int32 g_wanderType = -1;
uint8 g_wanderTime = 0;
bool g_wanderFlag = true;
float g_wanderRadius = 0;
void* g_scannerVehicle = nullptr;
bool g_stealable = true;
int g_eventCtorCalls = 0;
int32 g_eventWeapon = -1;
int g_eventDtorCalls = 0;
int g_groupAddCalls = 0;
void* g_groupAddGroup = nullptr;
int16 g_eventType = 0;
int g_fenceCalls = 0;
int g_serializeErrorCalls = 0;
std::vector<int32> g_saved;
std::vector<int32> g_savedSizes;
std::vector<int32> g_loadQueue;
std::size_t g_loadIndex = 0;
int g_poolCalls[3] = {};

void ResetFakes() {
    g_subType = 912;
    g_subTypeCalls = 0;
    g_abortResult = true;
    g_abortCalls = 0;
    g_vehicleCheck = true;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_carDriveCalls = g_stealCalls = g_shootingCalls = 0;
    g_wanderCalls = 0;
    g_scannerVehicle = nullptr;
    g_stealable = true;
    g_eventCtorCalls = g_eventDtorCalls = g_groupAddCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrorCalls = 0;
    g_saved.clear();
    g_savedSizes.clear();
    g_loadQueue.clear();
    g_loadIndex = 0;
    g_poolCalls[0] = g_poolCalls[1] = g_poolCalls[2] = 0;
    for (Raw* r : {&g_ped, &g_entity, &g_pedMatrix, &g_entityMatrix,
                   &g_vehicle, &g_vehicleMatrix, &g_intelligence,
                   &g_sub, &g_driver, &g_passenger1, &g_passenger2,
                   &g_occupantIntelligence})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    for (void*& slot : g_vehicleVtable)
        slot = nullptr;
    g_vehicleVtable[58] =
        reinterpret_cast<void*>(&FakeVehicleCheck);
    Put<void*>(g_vehicle.b, 0, g_vehicleVtable);
    // Ped at origin, forward +x; flee entity far away; vehicle
    // ahead of the ped.
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x10, CVector(1, 0, 0));
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<void*>(g_entity.b, 0x18, g_entityMatrix.b);
    Put<CVector>(g_entityMatrix.b, 0x30, CVector(100, 0, 0));
    Put<uint8>(g_entity.b, 0x5A, 3); // ped type
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<CVector>(g_vehicleMatrix.b, 0x30, CVector(10, 0, 0));
    Put<int16>(g_vehicle.b, 0x32, 7); // model index
    g_modelInfoPtrs[7] = g_modelInfo.b;
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 2.0f); // sphere radius
    for (Raw* occupant : {&g_driver, &g_passenger1, &g_passenger2})
        Put<void*>(occupant->b, 0x538, g_occupantIntelligence.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() { return reinterpret_cast<CEntity*>(g_entity.b); }
using Task = CTaskComplexFleeAnyMeans;
Task* MakeTask(CEntity* entity, bool attack = true) {
    return new Task(entity, attack, 60.0f, 5000, 111, 222, 20.0f,
                    1000, 1.0f);
}
void SetSubTask(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void FreeTask(CTask* task) { std::free(task); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char smartFleeEntityTypeInfo[32]
    asm("_ZTI27CTaskComplexSmartFleeEntity");
uint8 useDataFence asm("UseDataFence") = 0;
void** modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE") =
    g_modelInfoPtrs;
__attribute__((weak)) float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
__attribute__((weak)) float aimingSlowDownDistance
    asm("_ZN27CTaskComplexGoToPointAiming20ms_fSlowDownDistanceE") =
    4.0f;
__attribute__((weak)) float smartFleeThreshold
    asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE") =
    1.0f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
// Base ctor/dtor: minimal field init mirroring the reversed
// SmartFleeEntity implementation (register/cleanup once).
__attribute__((weak)) void StubBaseCtor(void* self, void* entity,
                                        bool scream,
                                        float safeDistance,
                                        int32 fleeTime, int32 period,
                                        float threshold)
    asm("_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif");
__attribute__((weak)) void StubBaseCtor(void* self, void* entity,
                                        bool scream,
                                        float safeDistance,
                                        int32 fleeTime, int32 period,
                                        float threshold) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<void*>(self, 0x18, entity);
    Put<int32>(self, 0x2C, fleeTime);
    Put<float>(self, 0x30, safeDistance);
    Put<bool>(self, 0x34, scream);
    Put<int32>(self, 0x38, period);
    Put<float>(self, 0x3C, threshold);
    Put<int32>(self, 0x40, 7);
    Put<uint64>(self, 0x44, 0);
    Put<uint16>(self, 0x4C, 0);
    if (entity)
        StubRegister(entity, nullptr);
}
__attribute__((weak)) void StubBaseDtor(void* self)
    asm("_ZN27CTaskComplexSmartFleeEntityD2Ev");
__attribute__((weak)) void StubBaseDtor(void* self) {
    if (Get<void*>(self, 0x18))
        StubCleanup(nullptr, nullptr);
}
__attribute__((weak)) void StubWanderCtor(void*, int32 type,
                                          uint8 time, bool flag,
                                          float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void*, int32 type,
                                          uint8 time, bool flag,
                                          float radius) {
    ++g_wanderCalls;
    g_wanderType = type;
    g_wanderTime = time;
    g_wanderFlag = flag;
    g_wanderRadius = radius;
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    return ped == g_passenger1.b;
}
__attribute__((weak)) void StubGroupAdd(void* group, void* event,
                                        bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubGroupAdd(void* group, void* event,
                                        bool) {
    ++g_groupAddCalls;
    g_groupAddGroup = group;
    g_eventType = Get<int16>(event, 0xE);
    assert(Get<void*>(event, 0) ==
           reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
}
__attribute__((weak)) void StubNormalise(CVector* vec)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* vec) {
    const float mag = std::sqrt(vec->x * vec->x + vec->y * vec->y +
                                vec->z * vec->z);
    if (mag > 0) {
        vec->x /= mag;
        vec->y /= mag;
        vec->z /= mag;
    }
}
__attribute__((weak)) void* StubGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32) {
    ++g_poolCalls[0];
    return g_poolEntity.b;
}
__attribute__((weak)) void* StubGetVehicle(int32)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32) {
    ++g_poolCalls[1];
    return g_poolEntity.b;
}
__attribute__((weak)) void* StubGetObject(int32)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32) {
    ++g_poolCalls[2];
    return g_poolEntity.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    g_savedSizes.push_back(size);
    if (size == 1)
        g_saved.push_back(*static_cast<uint8*>(data));
    else {
        assert(size == 4);
        g_saved.push_back(*static_cast<int32*>(data));
    }
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    if (size == 2) { // data fence
        *static_cast<uint16*>(data) = 0;
        return;
    }
    assert(g_loadIndex < g_loadQueue.size());
    if (size == 1)
        *static_cast<uint8*>(data) =
            static_cast<uint8>(g_loadQueue[g_loadIndex++]);
    else {
        assert(size == 4);
        *static_cast<int32*>(data) = g_loadQueue[g_loadIndex++];
    }
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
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
    return false;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubCarDriveCtor(void*, void* vehicle, void* entity, int32 a,
                      int32 b, float c)
    asm("_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif");
void StubCarDriveCtor(void*, void* vehicle, void* entity, int32 a,
                      int32 b, float c) {
    ++g_carDriveCalls;
    g_carDriveVehicle = vehicle;
    assert(entity == nullptr);
    g_carDriveArgs[0] = a;
    g_carDriveArgs[1] = b;
    g_carDriveFloat = c;
}
void StubShootingCtor(void*, int32 moveState, const CVector& target,
                      void* entity, CVector offset, float a,
                      float b)
    asm("_ZN29CTaskComplexGoToPointShootingC1EiRK7CVectorP7CEntityS0_ff");
void StubShootingCtor(void*, int32 moveState, const CVector& target,
                      void* entity, CVector offset, float a,
                      float b) {
    ++g_shootingCalls;
    g_shootingMoveState = moveState;
    g_shootingTarget = target;
    g_shootingEntity = entity;
    g_shootingOffset = offset;
    g_shootingFloats[0] = a;
    g_shootingFloats[1] = b;
}
void StubStealCarCtor(void*, void* vehicle)
    asm("_ZN20CTaskComplexStealCarC1EP8CVehicle");
void StubStealCarCtor(void*, void* vehicle) {
    ++g_stealCalls;
    g_stealVehicle = vehicle;
}
void* StubScanner(const void* scanner)
    asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");
void* StubScanner(const void* scanner) {
    assert(scanner == g_intelligence.b + 0x180);
    return g_scannerVehicle;
}
bool StubStealable(const void*, const void*)
    asm("_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed");
bool StubStealable(const void*, const void*) { return g_stealable; }
void StubEventCtor(void*, void* vehicle, void* entity, int32 weapon)
    asm("_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType");
void StubEventCtor(void*, void* vehicle, void* entity,
                   int32 weapon) {
    ++g_eventCtorCalls;
    assert(vehicle == g_vehicle.b);
    assert(entity == g_ped.b);
    g_eventWeapon = weapon;
}
void StubEventDtor(void*) asm("_ZN19CEventVehicleDamageD2Ev");
void StubEventDtor(void*) { ++g_eventDtorCalls; }
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return 71; }
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return 72; }
int32 StubGetObjectRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubGetObjectRef(void*) { return 74; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32, int32) {
    ++g_serializeErrorCalls;
}
} // extern "C"

int main() {
    ResetFakes();
    assert(Task::ms_iShootTime == 4000);
    assert(Task::ms_iShootRecoverTime == 4000);
    assert(Task::ms_fStealCarDist == 20.0f);

    // Ctor: base scream forced false, entity registered twice.
    Task* task = MakeTask(Entity());
    assert(task->GetTaskType() == 927);
    assert(task->m_pFleeEntity == Entity());
    assert(!task->m_bScream && task->m_bAttackWhileFleeing);
    assert(task->m_fSafeDistance == 60.0f && task->m_iFleeTime == 5000);
    assert(task->m_iShootTime == 111 && task->m_iShootRecoverTime == 222);
    assert(task->m_fStealCarDist == 20.0f);
    assert(task->m_iEntityPosCheckPeriod == 1000);
    assert(task->m_fEntityPosChangeThreshold == 1.0f);
    assert(task->m_iMoveState == 7 && task->m_pStealVehicle == nullptr);
    assert(g_registerCalls == 2);

    // Clone: move state reset, steal vehicle dropped.
    task->m_iMoveState = 3;
    task->m_pStealVehicle =
        reinterpret_cast<CVehicle*>(g_vehicle.b);
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_iMoveState == 7);
    assert(clone->m_pStealVehicle == nullptr);
    assert(clone->m_iShootTime == 111 && clone->m_bAttackWhileFleeing);
    delete clone;
    assert(g_cleanupCalls == 2); // double cleanup (quirk)

    // CreateFirstSubTask in a vehicle -> 724.
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_carDriveCalls == 1 && g_carDriveVehicle == g_vehicle.b);
    assert(g_carDriveArgs[0] == 1 && g_carDriveArgs[1] == 3);
    assert(g_carDriveFloat == 40.0f);
    assert(g_allocSizes.back() == 0x48);
    FreeTask(sub);
    Put<void*>(g_ped.b, 0x708, nullptr);
    Put<uint8>(g_ped.b, 0x585, 0);

    // CreateFirstSubTask attacking -> 928 inline flee shooting.
    g_registerCalls = 0;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x68);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
    assert(Get<void*>(sub, 0x18) == g_entity.b);
    assert(Get<int32>(sub, 0x2C) == 5000);
    assert(Get<float>(sub, 0x30) == 60.0f);
    assert(Get<bool>(sub, 0x34) == false);
    assert(Get<int32>(sub, 0x40) == 7);
    assert(Get<int32>(sub, 0x50) == 111);
    assert(Get<int32>(sub, 0x54) == 222);
    assert(Get<void*>(sub, 0x58) == nullptr);
    assert(Get<int16>(sub, 0x60) == 0);
    assert(Get<uint8>(sub, 0x20) == 0xAB); // flee pos untouched
    assert(g_registerCalls == 2);
    FreeTask(sub);

    // CreateSubTask 901 / 702 / unknown.
    sub = task->CreateSubTask(901, Ped());
    assert(g_shootingCalls == 1 && g_shootingMoveState == 6);
    assert(g_shootingEntity == g_vehicle.b);
    assert(g_shootingTarget.x == 10.0f);
    assert(g_shootingOffset.x == 0.0f && g_shootingOffset.y == 0.0f);
    assert(std::fabs(g_shootingFloats[0] - 2.35f) < 1e-6f);
    assert(g_shootingFloats[1] == 4.0f);
    assert(g_allocSizes.back() == 0x50);
    FreeTask(sub);
    sub = task->CreateSubTask(702, Ped());
    assert(g_stealCalls == 1 && g_stealVehicle == g_vehicle.b);
    assert(g_allocSizes.back() == 0x38);
    FreeTask(sub);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    delete task;

    // Not attacking -> 912 wander flee.
    ResetFakes();
    task = MakeTask(Entity(), false);
    std::srand(42);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_wanderCalls == 1 && g_wanderType == 7);
    assert(g_wanderTime <= 7 && !g_wanderFlag);
    assert(g_wanderRadius == 0.5f);
    assert(g_allocSizes.back() == 0x38);
    FreeTask(sub);

    // CreateNextSubTask paths.
    SetSubTask(task);
    task->m_pStealVehicle =
        reinterpret_cast<CVehicle*>(g_vehicle.b);
    g_subType = 901;
    sub = task->CreateNextSubTask(Ped());
    assert(g_stealCalls == 1);
    assert(task->m_pStealVehicle != nullptr); // kept
    FreeTask(sub);
    task->m_pStealVehicle = nullptr;
    sub = task->CreateNextSubTask(Ped()); // falls to first (912)
    assert(g_wanderCalls == 2);
    FreeTask(sub);
    g_subType = 724;
    task->m_pStealVehicle =
        reinterpret_cast<CVehicle*>(g_vehicle.b);
    sub = task->CreateNextSubTask(Ped()); // not in vehicle: first
    assert(g_wanderCalls == 3);
    assert(task->m_pStealVehicle != nullptr); // kept
    FreeTask(sub);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    sub = task->CreateNextSubTask(Ped()); // drive again, cleared
    assert(g_carDriveCalls == 1);
    assert(task->m_pStealVehicle == nullptr);
    FreeTask(sub);
    g_subType = 702;
    Put<void*>(g_ped.b, 0x708, nullptr);
    Put<uint8>(g_ped.b, 0x585, 0);
    task->m_pStealVehicle =
        reinterpret_cast<CVehicle*>(g_vehicle.b);
    sub = task->CreateNextSubTask(Ped()); // first, then cleared
    assert(g_wanderCalls == 4);
    assert(task->m_pStealVehicle == nullptr);
    FreeTask(sub);
    g_subType = 203;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // ControlSubTask: null entity.
    ResetFakes();
    task = MakeTask(nullptr);
    assert(g_registerCalls == 0);
    SetSubTask(task);
    g_abortResult = true;
    assert(task->ControlSubTask(Ped()) == nullptr);
    g_abortResult = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    delete task;

    // ControlSubTask gates.
    ResetFakes();
    task = MakeTask(Entity(), false);
    SetSubTask(task);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b)); // no vehicle
    g_scannerVehicle = g_vehicle.b;
    g_subType = 203;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subTypeCalls == 2);
    g_subType = 912;
    Put<CVector>(g_entityMatrix.b, 0x30, CVector(10, 0, 0));
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b)); // within steal dist
    Put<CVector>(g_entityMatrix.b, 0x30, CVector(100, 0, 0));
    Put<CVector>(g_vehicleMatrix.b, 0x30, CVector(-10, 0, 0));
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b)); // behind ped
    Put<CVector>(g_vehicleMatrix.b, 0x30, CVector(10, 0, 0));
    g_stealable = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_pStealVehicle == nullptr);
    // Non-attacking: vehicle check false keeps subtask but the
    // vehicle is already adopted.
    g_stealable = true;
    g_vehicleCheck = false;
    g_registerCalls = 0;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_pStealVehicle ==
           reinterpret_cast<CVehicle*>(g_vehicle.b));
    assert(g_registerCalls == 1);
    // Check true + abortable -> 702 steal car; old steal
    // vehicle cleaned up first.
    g_vehicleCheck = true;
    g_abortResult = true;
    g_cleanupCalls = 0;
    sub = task->ControlSubTask(Ped());
    assert(g_stealCalls == 1 && g_stealVehicle == g_vehicle.b);
    assert(g_cleanupCalls == 1);
    FreeTask(sub);
    delete task;

    // ControlSubTask attacking: occupants notified (player
    // passenger skipped), then 901.
    ResetFakes();
    task = MakeTask(Entity(), true);
    SetSubTask(task);
    g_scannerVehicle = g_vehicle.b;
    g_subType = 928;
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    Put<uint8>(g_vehicle.b, 0x5EC, 2);
    Put<void*>(g_vehicle.b, 0x5A8, g_passenger1.b); // player
    Put<void*>(g_vehicle.b, 0x5B0, g_passenger2.b);
    g_abortResult = true;
    sub = task->ControlSubTask(Ped());
    assert(g_eventCtorCalls == 2 && g_eventDtorCalls == 2);
    assert(g_eventWeapon == 22 && g_eventType == 706);
    assert(g_groupAddCalls == 2);
    assert(g_groupAddGroup == g_occupantIntelligence.b + 0xC8);
    assert(g_shootingCalls == 1);
    assert(task->m_pStealVehicle ==
           reinterpret_cast<CVehicle*>(g_vehicle.b));
    FreeTask(sub);
    delete task;

    // Serialize: full field sequence.
    ResetFakes();
    task = MakeTask(Entity());
    task->Serialize();
    const std::vector<int32> expected = {
        927, 3, 71, 1, Bits(60.0f), 5000, 111, 222,
        Bits(20.0f), 1000, Bits(1.0f)};
    assert(g_saved == expected);
    assert(g_savedSizes[3] == 1); // bool in place
    assert(g_serializeErrorCalls == 0);
    delete task;
    // Null entity: type 0 and the rest still follows.
    ResetFakes();
    task = MakeTask(nullptr, false);
    task->Serialize();
    assert(g_saved.size() == 10);
    assert(g_saved[0] == 927 && g_saved[1] == 0 && g_saved[2] == 0);
    delete task;

    // CreateTask: shifted-argument quirk (see header).
    ResetFakes();
    g_loadQueue = {3, 71, 0, Bits(60.0f), 5000, 111, 222,
                   Bits(20.5f), 1000, Bits(2.5f)};
    task = static_cast<Task*>(Task::CreateTask());
    assert(g_poolCalls[0] == 1);
    assert(task->m_pFleeEntity ==
           reinterpret_cast<CEntity*>(g_poolEntity.b));
    assert(task->m_bAttackWhileFleeing); // safeDistance != 0
    assert(task->m_fSafeDistance == 5000.0f);
    assert(task->m_iFleeTime == 111);
    assert(task->m_iShootTime == 222);
    assert(task->m_iShootRecoverTime == 20);
    assert(task->m_fStealCarDist == 1000.0f);
    assert(task->m_iEntityPosCheckPeriod == 2);
    assert(task->m_fEntityPosChangeThreshold == 1.0f);
    delete task;
    // Zero safe distance -> attack false; unknown type -> no
    // ref load, null entity.
    ResetFakes();
    g_loadQueue = {0, 1, Bits(0.0f), 5000, 111, 222, Bits(20.5f),
                   1000, Bits(2.5f)};
    task = static_cast<Task*>(Task::CreateTask());
    assert(task->m_pFleeEntity == nullptr);
    assert(!task->m_bAttackWhileFleeing);
    delete task;

    std::printf("test_task_complex_flee_any_means: OK\n");
    return 0;
}
