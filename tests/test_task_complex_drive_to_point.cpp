// Host tests for CTaskComplexDriveToPoint
// (source/game/Task/TaskComplexDriveToPoint.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the rest are strong and live only here. No
// libc/libm/std:: stubs and no stub for this class's own
// vtable/typeinfo; the foreign base-class typeinfo
// (_ZTI12CTaskComplex) is provided like the other task
// tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include "game/Task/TaskComplexDriveToPoint.h"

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

Raw g_ped, g_pedMatrix, g_vehicle, g_vehicleMatrix, g_entity,
    g_entityMatrix, g_intelligence, g_vehModel, g_vehCol,
    g_entModel, g_entCol, g_sub;

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
int g_goToCalls = 0, g_goToMoveState = -99;
CVector g_goToTarget;
float g_goToRadius = -99.0f;
int32 g_goToModel = -99;
int g_carAiCalls[4] = {0, 0, 0, 0};
void* g_carAiVehicle = nullptr;
CVector* g_carAiTarget = nullptr;
int32 g_carAiStyle = -99;
bool g_carAiSetSpeed = true;
int g_delegateCalls[3] = {0, 0, 0};
void* g_delegateSelf = nullptr;
void* g_delegatePed = nullptr;
void* g_delegateResult = nullptr;
int g_getVehicleCalls = 0;
int32 g_getVehicleRef = -99;
void* g_getVehicleResult = nullptr;
int g_poolRefCalls = 0;
void* g_poolRefVehicle = nullptr;
int32 g_poolRef = 4242;
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_goToCalls = 0;
    g_goToMoveState = -99;
    g_goToRadius = -99.0f;
    g_goToModel = -99;
    for (int& c : g_carAiCalls)
        c = 0;
    g_carAiVehicle = nullptr;
    g_carAiTarget = nullptr;
    g_carAiStyle = -99;
    g_carAiSetSpeed = true;
    for (int& c : g_delegateCalls)
        c = 0;
    g_delegateSelf = g_delegatePed = g_delegateResult = nullptr;
    g_getVehicleCalls = 0;
    g_getVehicleRef = -99;
    g_getVehicleResult = nullptr;
    g_poolRefCalls = 0;
    g_poolRefVehicle = nullptr;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    for (Raw* r : {&g_ped, &g_pedMatrix, &g_vehicle,
                   &g_vehicleMatrix, &g_entity, &g_entityMatrix,
                   &g_intelligence, &g_vehModel, &g_vehCol,
                   &g_entModel, &g_entCol, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<CVector>(g_vehicleMatrix.b, 0x30, CVector(0, 0, 0));
    Put<int16>(g_vehicle.b, 0x32, 1);
    Put<int8>(g_vehicle.b, 0x4E9, 11);
    Put<int8>(g_vehicle.b, 0x4EA, 22);
    Put<uint8>(g_vehicle.b, 0x500, 33);
    Put<void*>(g_entity.b, 0x18, g_entityMatrix.b);
    Put<CVector>(g_entityMatrix.b, 0x30, CVector(0, 0, 0));
    Put<int16>(g_entity.b, 0x32, 2);
    Put<void*>(g_vehModel.b, 0x30, g_vehCol.b);
    Put<float>(g_vehCol.b, 0x24, 1.0f); // vehicle radius
    Put<void*>(g_entModel.b, 0x30, g_entCol.b);
    Put<float>(g_entCol.b, 0x24, 2.0f); // entity radius
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
void SetVehiclePos(const CVector& pos) {
    Put<CVector>(g_vehicleMatrix.b, 0x30, pos);
}
void SetPedPos(const CVector& pos) {
    Put<CVector>(g_pedMatrix.b, 0x30, pos);
}
void SetEntityPos(const CVector& pos) {
    Put<CVector>(g_entityMatrix.b, 0x30, pos);
}
void SetNearEntity(int i, void* entity) {
    Put<void*>(g_intelligence.b, 0x228 + 8 * i, entity);
}
void SetFarEntity(int i, void* entity) {
    Put<void*>(g_intelligence.b, 0x190 + 8 * i, entity);
}
int CarAiTotal() {
    return g_carAiCalls[0] + g_carAiCalls[1] + g_carAiCalls[2] +
           g_carAiCalls[3];
}
// Protected members are reached through a derived probe.
struct Probe : CTaskComplexDriveToPoint {
    Probe(CVehicle* v, const CVector& target, float cruise,
          int32 mode, int32 model, float radius, int32 style)
        : CTaskComplexDriveToPoint(v, target, cruise, mode, model,
                                   radius, style) {}
    using CTaskComplexDriveToPoint::CreateSubTaskCannotGetInCar;
    using CTaskComplexDriveToPoint::Drive;
    using CTaskComplexDriveToPoint::IsTargetBlocked;
    using CTaskComplexDriveToPoint::SetUpCar;
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
extern const float goToTargetRadius
    asm("_ZN29CTaskComplexGoToPointAnyMeans16ms_fTargetRadiusE");
const float goToTargetRadius = 0.5f;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 123456;
void* modelInfoPtrs[8] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void StubGoToCtor(void*, int32 moveState,
                                        const CVector& target,
                                        float radius, int32 model)
    asm("_ZN29CTaskComplexGoToPointAnyMeansC1EiRK7CVectorfi");
__attribute__((weak)) void StubGoToCtor(void*, int32 moveState,
                                        const CVector& target,
                                        float radius, int32 model) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToModel = model;
}
__attribute__((weak)) float StubCarAi0(void* vehicle,
                                       CVector* target,
                                       int32 style, bool setSpeed)
    asm("_ZN6CCarAI17GetCarToGoToCoorsEP8CVehicleP7CVectorib");
__attribute__((weak)) float StubCarAi0(void* vehicle,
                                       CVector* target,
                                       int32 style, bool setSpeed) {
    ++g_carAiCalls[0];
    g_carAiVehicle = vehicle;
    g_carAiTarget = target;
    g_carAiStyle = style;
    g_carAiSetSpeed = setSpeed;
    return 0.0f;
}
__attribute__((weak)) float StubCarAi1(void*, CVector*, int32,
                                       bool)
    asm("_ZN6CCarAI25GetCarToGoToCoorsAccurateEP8CVehicleP7CVectorib");
__attribute__((weak)) float StubCarAi1(void*, CVector*, int32,
                                       bool) {
    ++g_carAiCalls[1];
    return 0.0f;
}
__attribute__((weak)) float StubCarAi2(void*, CVector*, int32,
                                       bool)
    asm("_ZN6CCarAI29GetCarToGoToCoorsStraightLineEP8CVehicleP7CVectorib");
__attribute__((weak)) float StubCarAi2(void*, CVector*, int32,
                                       bool) {
    ++g_carAiCalls[2];
    return 0.0f;
}
__attribute__((weak)) float StubCarAi3(void*, CVector*, int32,
                                       bool)
    asm("_ZN6CCarAI23GetCarToGoToCoorsRacingEP8CVehicleP7CVectorib");
__attribute__((weak)) float StubCarAi3(void*, CVector*, int32,
                                       bool) {
    ++g_carAiCalls[3];
    return 0.0f;
}
__attribute__((weak)) void* StubCreateNext(void* self, void* ped)
    asm("_ZN20CTaskComplexCarDrive17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateNext(void* self, void* ped) {
    ++g_delegateCalls[0];
    g_delegateSelf = self;
    g_delegatePed = ped;
    return g_delegateResult;
}
__attribute__((weak)) void* StubCreateFirst(void* self, void* ped)
    asm("_ZN20CTaskComplexCarDrive18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateFirst(void* self,
                                            void* ped) {
    ++g_delegateCalls[1];
    g_delegateSelf = self;
    g_delegatePed = ped;
    return g_delegateResult;
}
__attribute__((weak)) void* StubControl(void* self, void* ped)
    asm("_ZN20CTaskComplexCarDrive14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubControl(void* self, void* ped) {
    ++g_delegateCalls[2];
    g_delegateSelf = self;
    g_delegatePed = ped;
    return g_delegateResult;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleRef = ref;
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
int32 StubGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetPoolVehicleRef(void* vehicle) {
    ++g_poolRefCalls;
    g_poolRefVehicle = vehicle;
    return vehicle ? g_poolRef : -1;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32, int32) {
    ++g_serializeErrors;
}
} // extern "C"

int main() {
    modelInfoPtrs[1] = g_vehModel.b;
    modelInfoPtrs[2] = g_entModel.b;

    // Ctor fields + register; dtor without SetUpCar leaves
    // the vehicle bytes alone.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(1, 2, 3), 12.5f, 2, 411,
                   4.5f, 3);
        assert(task.m_pVehicle == Vehicle());
        assert(task.m_fCruiseSpeed == 12.5f);
        assert(task.m_iDesiredCarModel == 411);
        assert(task.m_iDrivingStyle == 3);
        assert(task.m_bAsDriver);
        assert(!task.m_bIsCarSetUp);
        assert(task.m_vTarget.x == 1 && task.m_vTarget.y == 2 &&
               task.m_vTarget.z == 3);
        assert(task.m_iMode == 2);
        assert(task.m_fTargetRadius == 4.5f);
        assert(!task.m_bAchievedTarget);
        assert(!task.HasAchievedTarget());
        assert(task.GetTaskType() == 710);
        assert(g_registerCalls == 1);
        task.SetTarget(CVector(7, 8, 9));
        assert(task.m_vTarget.x == 7 && task.m_vTarget.z == 9);
    }
    assert(g_cleanupCalls == 1);
    assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);

    // SetUpCar saves orig bytes, writes style/cruise/time;
    // dtor restores. Style byte truncates (258 -> 2).
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(0, 0, 0), 12.9f, 0, -1,
                   1.0f, 258);
        task.SetUpCar();
        assert(task.m_bIsCarSetUp);
        assert(task.m_origDrivingMode == 11);
        assert(task.m_origMission == 22);
        assert(task.m_origCruiseSpeed == 33);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 12);
        assert(Get<uint8>(g_vehicle.b, 0x4E9) == 2);
        assert(Get<int32>(g_vehicle.b, 0x4DC) == 123456);
        Put<int8>(g_vehicle.b, 0x4E9, 1);
        Put<int8>(g_vehicle.b, 0x4EA, 2);
        Put<uint8>(g_vehicle.b, 0x500, 3);
    }
    assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);
    assert(Get<int8>(g_vehicle.b, 0x4EA) == 22);
    assert(Get<uint8>(g_vehicle.b, 0x500) == 33);
    assert(g_cleanupCalls == 1);

    // SetUpCar with cruise <= 0 leaves the cruise byte.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(0, 0, 0), -5.0f, 0, -1,
                   1.0f, 1);
        task.SetUpCar();
        assert(Get<uint8>(g_vehicle.b, 0x500) == 33);
        assert(Get<uint8>(g_vehicle.b, 0x4E9) == 1);
    }

    // Clone copies fields, resets asDriver/setUp/achieved.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(1, 2, 3), 7.0f, 3, 500,
                   2.5f, 4);
        task.m_bAsDriver = false;
        task.m_bAchievedTarget = true;
        task.SetUpCar();
        CTask* clone = task.Clone();
        assert(g_allocSizes.back() == 0x50);
        auto* c = static_cast<CTaskComplexDriveToPoint*>(clone);
        assert(c->m_pVehicle == Vehicle());
        assert(c->m_vTarget.x == 1 && c->m_vTarget.z == 3);
        assert(c->m_fCruiseSpeed == 7.0f);
        assert(c->m_iMode == 3);
        assert(c->m_iDesiredCarModel == 500);
        assert(c->m_fTargetRadius == 2.5f);
        assert(c->m_iDrivingStyle == 4);
        assert(c->m_bAsDriver);
        assert(!c->m_bIsCarSetUp);
        assert(!c->m_bAchievedTarget);
        delete clone;
    }
    assert(g_registerCalls == 2 && g_cleanupCalls == 2);

    // CreateSubTaskCannotGetInCar: go on foot, move state 6.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(5, 6, 7), 0.0f, 0, 411,
                   1.0f, 0);
        CTask* sub = task.CreateSubTaskCannotGetInCar(Ped());
        assert(g_allocSizes.back() == 0x48);
        assert(g_goToCalls == 1);
        assert(g_goToMoveState == 6);
        assert(g_goToTarget.x == 5 && g_goToTarget.z == 7);
        assert(g_goToRadius == 0.5f);
        assert(g_goToModel == 411);
        std::free(sub);
    }

    // Drive: within target radius -> achieved, mission
    // byte cleared, returns nullptr.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(1, 0, 0), 20.0f, 0, -1,
                   2.0f, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Put<uint8>(g_vehicle.b, 0x4EA, 7);
        assert(task.Drive(Ped()) == nullptr);
        assert(task.m_bAchievedTarget);
        assert(Get<uint8>(g_vehicle.b, 0x4EA) == 0);
        assert(CarAiTotal() == 0);
    }
    // Drive: NaN radius counts as achieved (b.ge quirk).
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(1, 0, 0), 20.0f, 0, -1,
                   std::numeric_limits<float>::quiet_NaN(), 0);
        assert(task.Drive(Ped()) == nullptr);
        assert(task.m_bAchievedTarget);
    }
    // Drive: inside slow-down distance, mission clear ->
    // achieved before the cruise-byte refill.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(2.5f, 0, 0), 20.0f, 0, -1,
                   1.0f, 0);
        Put<uint8>(g_vehicle.b, 0x4EA, 0);
        Put<uint8>(g_vehicle.b, 0x500, 0);
        assert(task.Drive(Ped()) == nullptr);
        assert(task.m_bAchievedTarget);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 0);
        assert(CarAiTotal() == 0);
    }
    // Drive: slow-down distance but mission set -> drives;
    // cruise byte refilled (truncated), mode dispatch 0..3,
    // other modes do nothing; returns m_pSubTask.
    for (int32 mode = 0; mode < 4; ++mode) {
        ResetFakes();
        Probe task(Vehicle(), CVector(2.5f, 0, 0), 20.7f, mode,
                   -1, 1.0f, 9);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Put<uint8>(g_vehicle.b, 0x4EA, 5);
        Put<uint8>(g_vehicle.b, 0x500, 0);
        SetPedPos(CVector(100, 0, 0)); // far: no blocked check
        assert(task.Drive(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(!task.m_bAchievedTarget);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 20);
        assert(g_carAiCalls[mode] == 1);
        assert(CarAiTotal() == 1);
        if (mode == 0) {
            assert(g_carAiVehicle == g_vehicle.b);
            assert(g_carAiTarget == &task.m_vTarget);
            assert(g_carAiStyle == 9);
            assert(!g_carAiSetSpeed);
        }
    }
    for (int32 mode : {4, -1}) {
        ResetFakes();
        Probe task(Vehicle(), CVector(50, 0, 0), 20.0f, mode, -1,
                   1.0f, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Put<uint8>(g_vehicle.b, 0x500, 17); // not overwritten
        SetPedPos(CVector(100, 0, 0));
        assert(task.Drive(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(CarAiTotal() == 0);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 17);
    }

    // Drive: target blocked (near array) -> achieved. The
    // far array holds an entity with a null model info,
    // which would fault if it were consulted: the near hit
    // short-circuits.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(100, 0, 0), 20.0f, 0, -1,
                   1.0f, 0);
        SetVehiclePos(CVector(97, 0, 0));
        SetPedPos(CVector(98, 0, 0));
        SetEntityPos(CVector(100, 0, 0));
        SetNearEntity(0, g_entity.b);
        Raw bad;
        Put<void*>(bad.b, 0x18, nullptr);
        Put<int16>(bad.b, 0x32, 7); // modelInfoPtrs[7] is null
        SetFarEntity(0, bad.b);
        assert(task.Drive(Ped()) == nullptr);
        assert(task.m_bAchievedTarget);
        assert(CarAiTotal() == 0);
    }
    // Drive: near clear, far blocked -> achieved; both
    // clear -> drives.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(100, 0, 0), 20.0f, 0, -1,
                   1.0f, 0);
        SetVehiclePos(CVector(97, 0, 0));
        SetPedPos(CVector(98, 0, 0));
        SetEntityPos(CVector(100, 0, 0));
        SetFarEntity(3, g_entity.b);
        assert(task.Drive(Ped()) == nullptr);
        assert(task.m_bAchievedTarget);
    }
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(100, 0, 0), 20.0f, 0, -1,
                   1.0f, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        SetVehiclePos(CVector(97, 0, 0));
        SetPedPos(CVector(98, 0, 0));
        assert(task.Drive(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_carAiCalls[0] == 1);
    }

    // IsTargetBlocked(ped): ped beyond 6 from target ->
    // false even with a blocking entity; within -> checks.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(100, 0, 0), 20.0f, 0, -1,
                   1.0f, 0);
        SetVehiclePos(CVector(97, 0, 0));
        SetEntityPos(CVector(100, 0, 0));
        SetNearEntity(0, g_entity.b);
        SetPedPos(CVector(90, 0, 0)); // distSq 100 > 36
        assert(!task.IsTargetBlocked(Ped()));
        SetPedPos(CVector(94, 0, 0)); // distSq 36, boundary
        assert(task.IsTargetBlocked(Ped()));
        SetNearEntity(0, nullptr);
        assert(!task.IsTargetBlocked(Ped()));
        SetFarEntity(0, g_entity.b);
        assert(task.IsTargetBlocked(Ped()));
    }

    // IsTargetBlocked(ped, entities, count) edges.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(100, 0, 0), 20.0f, 0, -1,
                   1.0f, 0);
        SetVehiclePos(CVector(97, 0, 0));
        SetEntityPos(CVector(100, 0, 0));
        CEntity* list[2] = {
            reinterpret_cast<CEntity*>(g_entity.b), nullptr};
        assert(task.IsTargetBlocked(Ped(), list, 2));
        assert(!task.IsTargetBlocked(Ped(), list, 0));
        assert(!task.IsTargetBlocked(Ped(), list, -3));
        // Own vehicle in the list is skipped.
        CEntity* selfList[1] = {
            reinterpret_cast<CEntity*>(g_vehicle.b)};
        assert(!task.IsTargetBlocked(Ped(), selfList, 1));
        // Entity at exactly its radius from the target is
        // skipped (distSq >= radius^2).
        SetEntityPos(CVector(102, 0, 0));
        assert(!task.IsTargetBlocked(Ped(), list, 1));
        // Entity near the target but vehicle far away:
        // (1+2)^2 * 1.5 = 13.5 is not > 100.
        SetEntityPos(CVector(100, 0, 0));
        SetVehiclePos(CVector(90, 0, 0));
        assert(!task.IsTargetBlocked(Ped(), list, 1));
        // No vehicle -> false.
        Put<void*>(g_ped.b, 0x708, nullptr);
        SetVehiclePos(CVector(97, 0, 0));
        assert(!task.IsTargetBlocked(Ped(), list, 1));
    }

    // Delegating overrides reach the CarDrive bodies.
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(0, 0, 0), 0.0f, 0, -1,
                   1.0f, 0);
        g_delegateResult = g_sub.b;
        assert(task.CreateNextSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task.CreateFirstSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_delegateCalls[0] == 1 &&
               g_delegateCalls[1] == 1 &&
               g_delegateCalls[2] == 1);
        assert(g_delegateSelf == &task);
        assert(g_delegatePed == g_ped.b);
    }

    // Serialize + CreateTask round trip (m_bAsDriver and
    // m_bAchievedTarget not saved).
    ResetFakes();
    {
        Probe task(Vehicle(), CVector(1, 2, 3), 9.5f, 2, 411,
                   4.5f, 4);
        task.m_bAsDriver = false;
        task.m_bAchievedTarget = true;
        task.Serialize();
        assert(g_poolRefCalls == 1);
        assert(g_poolRefVehicle == g_vehicle.b);
        assert(g_save.size() == 40);
        assert(Get<int32>(g_save.data(), 0) == 710);
        assert(Get<int32>(g_save.data(), 4) == g_poolRef);
        assert(Get<float>(g_save.data(), 8) == 1.0f);
        assert(Get<float>(g_save.data(), 12) == 2.0f);
        assert(Get<float>(g_save.data(), 16) == 3.0f);
        assert(Get<float>(g_save.data(), 20) == 9.5f);
        assert(Get<int32>(g_save.data(), 24) == 2);
        assert(Get<int32>(g_save.data(), 28) == 411);
        assert(Get<float>(g_save.data(), 32) == 4.5f);
        assert(Get<int32>(g_save.data(), 36) == 4);
        g_load.assign(g_save.begin() + 4, g_save.end());
        g_getVehicleResult = g_vehicle.b;
        CTask* loaded = CTaskComplexDriveToPoint::CreateTask();
        auto* l = static_cast<CTaskComplexDriveToPoint*>(loaded);
        assert(g_getVehicleCalls == 1);
        assert(g_getVehicleRef == g_poolRef);
        assert(l->m_pVehicle == Vehicle());
        assert(l->m_vTarget.x == 1 && l->m_vTarget.z == 3);
        assert(l->m_fCruiseSpeed == 9.5f);
        assert(l->m_iMode == 2);
        assert(l->m_iDesiredCarModel == 411);
        assert(l->m_fTargetRadius == 4.5f);
        assert(l->m_iDrivingStyle == 4);
        assert(l->m_bAsDriver);
        assert(!l->m_bAchievedTarget);
        delete loaded;
    }
    // Serialize with no vehicle still calls the pool-ref
    // helper (saves -1); CreateTask with -1 skips GetVehicle.
    ResetFakes();
    {
        Probe task(nullptr, CVector(0, 0, 0), 1.0f, 0, -1, 1.0f,
                   0);
        task.Serialize();
        assert(g_poolRefCalls == 1);
        assert(g_poolRefVehicle == nullptr);
        assert(Get<int32>(g_save.data(), 4) == -1);
        g_load.assign(g_save.begin() + 4, g_save.end());
        CTask* loaded = CTaskComplexDriveToPoint::CreateTask();
        assert(g_getVehicleCalls == 0);
        assert(static_cast<CTaskComplexDriveToPoint*>(loaded)
                   ->m_pVehicle == nullptr);
        delete loaded;
    }
    assert(g_registerCalls == 0 && g_cleanupCalls == 0);

    std::printf("test_task_complex_drive_to_point: OK\n");
    return 0;
}
