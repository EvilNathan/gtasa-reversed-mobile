// Host tests for CTaskComplexCarDrive
// (source/game/Task/TaskComplexCarDrive.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), the rest are
// strong and live only here. No libc/libm/std:: stubs
// (malloc/free are the real ones) and no stub for this
// class's own vtable/typeinfo; the foreign base-class
// typeinfo (_ZTI12CTaskComplex) is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexCarDrive.h"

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

Raw g_ped, g_pedMatrix, g_vehicle, g_vehicle2, g_sub;
void* g_subVtable[16];
int g_subType = 700;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
int g_createCarCalls = 0;
CVector g_createCarPos;
int32 g_createCarModel = -99;
int g_wanderCalls = 0;
void* g_wanderResult = nullptr;
int g_upsideDownCalls = 0;
uint8 g_upsideDown = 0;
const void* g_upsideDownVehicle = nullptr;
int g_getVehicleCalls = 0;
int32 g_getVehicleRef = -99;
void* g_getVehicleResult = nullptr;
int32 g_poolRef = 4242;
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;

void ResetFakes() {
    g_subType = 700;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_createCarCalls = 0;
    g_createCarModel = -99;
    g_wanderCalls = 0;
    g_wanderResult = nullptr;
    g_upsideDownCalls = 0;
    g_upsideDown = 0;
    g_upsideDownVehicle = nullptr;
    g_getVehicleCalls = 0;
    g_getVehicleRef = -99;
    g_getVehicleResult = nullptr;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    for (Raw* r : {&g_ped, &g_pedMatrix, &g_vehicle, &g_vehicle2,
                   &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(1, 2, 3));
    Put<int32>(g_vehicle.b, 0x734, 0);
    Put<int8>(g_vehicle.b, 0x4E9, 11);
    Put<int8>(g_vehicle.b, 0x4EA, 22);
    Put<uint8>(g_vehicle.b, 0x500, 33);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CVehicle* Vehicle2() {
    return reinterpret_cast<CVehicle*>(g_vehicle2.b);
}
void SetPedInVehicle(CVehicle* vehicle) {
    Put<void*>(g_ped.b, 0x708, vehicle);
    Put<uint8>(g_ped.b, 0x585, vehicle ? 1 : 0);
}
// Protected ctor / CreateSubTask are reached through a
// derived probe, like a mission subclass would.
struct Probe : CTaskComplexCarDrive {
    Probe(CVehicle* v, float speed, int32 model, int32 style)
        : CTaskComplexCarDrive(v, speed, model, style) {}
    using CTaskComplexCarDrive::CreateSubTask;
    using CTaskComplexCarDrive::SetUpCar;
    using CTaskComplexCarDrive::CreateSubTaskCannotGetInCar;
    using CTaskComplexCarDrive::Drive;
};
void FreeRaw(CTask* task) { std::free(task); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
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
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleRef = ref;
    return g_getVehicleResult;
}
__attribute__((weak)) void* StubWander(const void*)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
__attribute__((weak)) void* StubWander(const void*) {
    ++g_wanderCalls;
    return g_wanderResult;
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
void StubCreateCarAndGetIn(void*, const CVector& pos, int32 model)
    asm("_ZN28CTaskSimpleCreateCarAndGetInC1ERK7CVectori");
void StubCreateCarAndGetIn(void*, const CVector& pos, int32 model) {
    ++g_createCarCalls;
    g_createCarPos = pos;
    g_createCarModel = model;
}
uint8 StubIsCarUpsideDown(void*, const void* vehicle)
    asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
uint8 StubIsCarUpsideDown(void*, const void* vehicle) {
    ++g_upsideDownCalls;
    g_upsideDownVehicle = vehicle;
    return g_upsideDown;
}
int32 StubGetPoolVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetPoolVehicleRef(void*) { return g_poolRef; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSaveData(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
void StubClassSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32, int32) {
    ++g_serializeErrors;
}
} // extern "C"

int main() {
    // Ctor (vehicle): defaults + register; dtor without
    // SetUpCar leaves the vehicle bytes alone.
    ResetFakes();
    {
        CTaskComplexCarDrive task(Vehicle());
        assert(task.m_pVehicle == Vehicle());
        assert(task.m_fCruiseSpeed == 0.0f);
        assert(task.m_iDesiredCarModel == -1);
        assert(task.m_iDrivingStyle == 0);
        assert(task.m_bAsDriver);
        assert(!task.m_bIsCarSetUp);
        assert(task.GetTaskType() == 725);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_vehicle.b);
    }
    assert(g_cleanupCalls == 1);
    assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);

    // Protected ctor + SetUpCar + dtor restore.
    ResetFakes();
    {
        Probe task(Vehicle(), 12.5f, 411, 2);
        assert(task.m_fCruiseSpeed == 12.5f);
        assert(task.m_iDesiredCarModel == 411);
        assert(task.m_iDrivingStyle == 2);
        task.SetUpCar();
        assert(task.m_bIsCarSetUp);
        assert(task.m_origDrivingMode == 11);
        assert(task.m_origMission == 22);
        assert(task.m_origCruiseSpeed == 33);
        Put<int8>(g_vehicle.b, 0x4E9, 1);
        Put<int8>(g_vehicle.b, 0x4EA, 2);
        Put<uint8>(g_vehicle.b, 0x500, 3);
    }
    assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);
    assert(Get<int8>(g_vehicle.b, 0x4EA) == 22);
    assert(Get<uint8>(g_vehicle.b, 0x500) == 33);
    assert(g_cleanupCalls == 1);

    // Null vehicle: no register, no cleanup.
    ResetFakes();
    {
        CTaskComplexCarDrive task(nullptr);
        assert(task.m_pVehicle == nullptr);
    }
    assert(g_registerCalls == 0 && g_cleanupCalls == 0);

    // Clone copies fields and m_bAsDriver, resets set-up.
    ResetFakes();
    {
        Probe task(Vehicle(), 7.0f, 500, 3);
        task.SetAsDriver(false);
        task.SetUpCar();
        CTask* clone = task.Clone();
        auto* c = static_cast<CTaskComplexCarDrive*>(clone);
        assert(c->m_pVehicle == Vehicle());
        assert(c->m_fCruiseSpeed == 7.0f);
        assert(c->m_iDesiredCarModel == 500);
        assert(c->m_iDrivingStyle == 3);
        assert(!c->m_bAsDriver);
        assert(!c->m_bIsCarSetUp);
        delete clone;
    }
    assert(g_registerCalls == 2 && g_cleanupCalls == 2);

    // CreateSubTask: enter passenger/driver inline layout.
    ResetFakes();
    {
        Probe task(Vehicle(), 0.0f, -1, 0);
        CTask* sub = task.CreateSubTask(700, Ped());
        assert(g_allocSizes.back() == 0x70);
        assert(Get<void*>(sub, 0x18) == g_vehicle.b);
        assert((Get<uint8>(sub, 0x20) & 0xF0) == 0xA0);
        assert((Get<uint8>(sub, 0x20) & 1) == 0);
        assert(Get<int32>(sub, 0x34) == 6);
        assert(Get<float>(sub, 0x64) == -1.0f);
        FreeRaw(sub);
        sub = task.CreateSubTask(701, Ped());
        assert((Get<uint8>(sub, 0x20) & 1) == 1);
        FreeRaw(sub);
        // 709: SetUpCar ran, simple drive layout.
        sub = task.CreateSubTask(709, Ped());
        assert(task.m_bIsCarSetUp);
        assert(g_allocSizes.back() == 0x78);
        assert(Get<void*>(sub, 0x10) == g_vehicle.b);
        assert(Get<int32>(sub, 0x34) == -1);
        assert((Get<uint8>(sub, 0x70) & 0x3F) == 0x08);
        assert((Get<uint8>(sub, 0x70) & 0xC0) == 0x80);
        FreeRaw(sub);
        sub = task.CreateSubTask(714, Ped());
        assert(g_allocSizes.back() == 0x20);
        assert(Get<int32>(sub, 0x18) == 0);
        assert(Get<int16>(sub, 0x1C) == 1);
        FreeRaw(sub);
        sub = task.CreateSubTask(717, Ped());
        assert(g_allocSizes.back() == 0x18);
        FreeRaw(sub);
        sub = task.CreateSubTask(832, Ped());
        assert(g_allocSizes.back() == 0x40);
        assert(g_createCarCalls == 1);
        assert(g_createCarModel == -1);
        assert(g_createCarPos.x == 1 && g_createCarPos.y == 2 &&
               g_createCarPos.z == 3);
        FreeRaw(sub);
        g_wanderResult = g_sub.b;
        assert(task.CreateSubTask(912, Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_wanderCalls == 1);
        assert(task.CreateSubTask(702, Ped()) == nullptr);
        assert(task.CreateSubTask(999, Ped()) == nullptr);
        assert(task.CreateSubTaskCannotGetInCar(Ped()) ==
               nullptr);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        assert(task.Drive(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
    }

    // CreateFirstSubTask branches.
    ResetFakes();
    {
        Probe task(Vehicle(), 0.0f, -1, 0);
        // Already in the target vehicle: simple drive.
        SetPedInVehicle(Vehicle());
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x78);
        assert(task.m_bIsCarSetUp);
        FreeRaw(sub);
        // In a different vehicle: leave any car.
        SetPedInVehicle(Vehicle2());
        sub = task.CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x20);
        FreeRaw(sub);
        // On foot, upright: enter as driver (701 layout).
        SetPedInVehicle(nullptr);
        sub = task.CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x70);
        assert((Get<uint8>(sub, 0x20) & 1) == 1);
        assert(g_upsideDownCalls == 1);
        assert(g_upsideDownVehicle == g_vehicle.b);
        FreeRaw(sub);
        // Upside down + driver: enter any car (717).
        g_upsideDown = 1;
        sub = task.CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x18);
        FreeRaw(sub);
        // Upside down + passenger: nullptr.
        task.SetAsDriver(false);
        assert(task.CreateFirstSubTask(Ped()) == nullptr);
        // Base type 9 skips the upside-down check.
        Put<int32>(g_vehicle.b, 0x734, 9);
        const int before = g_upsideDownCalls;
        sub = task.CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x70);
        assert((Get<uint8>(sub, 0x20) & 1) == 0);
        assert(g_upsideDownCalls == before);
        FreeRaw(sub);
    }
    ResetFakes();
    {
        // No vehicle, ped in one: adopt it (no cleanup).
        Probe task(nullptr, 0.0f, -1, 0);
        SetPedInVehicle(Vehicle2());
        Put<int8>(g_vehicle2.b, 0x4E9, 5);
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(task.m_pVehicle == Vehicle2());
        assert(g_allocSizes.back() == 0x78);
        assert(g_cleanupCalls == 0);
        FreeRaw(sub);
        // No vehicle, on foot: driver enters any, passenger
        // gets nullptr.
        Probe driver(nullptr, 0.0f, -1, 0);
        SetPedInVehicle(nullptr);
        sub = driver.CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x18);
        FreeRaw(sub);
        driver.SetAsDriver(false);
        assert(driver.CreateFirstSubTask(Ped()) == nullptr);
    }

    // CreateNextSubTask branches.
    ResetFakes();
    {
        Probe task(Vehicle(), 0.0f, 411, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 700;
        SetPedInVehicle(nullptr);
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        SetPedInVehicle(Vehicle());
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x78);
        FreeRaw(sub);
        g_subType = 701;
        SetPedInVehicle(nullptr);
        sub = task.CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x18);
        FreeRaw(sub);
        g_subType = 714;
        sub = task.CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x70);
        FreeRaw(sub);
        g_subType = 717;
        SetPedInVehicle(Vehicle2());
        const int cleanups = g_cleanupCalls;
        sub = task.CreateNextSubTask(Ped());
        assert(task.m_pVehicle == Vehicle2());
        assert(g_cleanupCalls == cleanups + 1);
        assert(g_allocSizes.back() == 0x78);
        FreeRaw(sub);
        // 717 on foot with a desired model: create car.
        SetPedInVehicle(nullptr);
        sub = task.CreateNextSubTask(Ped());
        assert(g_createCarCalls == 1);
        assert(g_createCarModel == 411);
        FreeRaw(sub);
        // 717 on foot, no model: cannot get in -> nullptr.
        task.m_iDesiredCarModel = -1;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        // 832 in a car: adopt without cleanup.
        g_subType = 832;
        SetPedInVehicle(Vehicle());
        const int cleanups2 = g_cleanupCalls;
        sub = task.CreateNextSubTask(Ped());
        assert(task.m_pVehicle == Vehicle());
        assert(g_cleanupCalls == cleanups2);
        assert(g_allocSizes.back() == 0x78);
        FreeRaw(sub);
        SetPedInVehicle(nullptr);
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        // Unhandled types.
        g_subType = 702;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        g_subType = 999;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
    }
    // 714 with no vehicle.
    ResetFakes();
    {
        Probe task(nullptr, 0.0f, -1, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 714;
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x18);
        FreeRaw(sub);
        task.SetAsDriver(false);
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        // 709 delegates to CreateFirstSubTask.
        g_subType = 709;
        task.SetAsDriver(true);
        SetPedInVehicle(nullptr);
        sub = task.CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x18);
        FreeRaw(sub);
    }

    // ControlSubTask.
    ResetFakes();
    {
        Probe task(Vehicle(), 0.0f, -1, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        SetPedInVehicle(nullptr);
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        SetPedInVehicle(Vehicle());
        g_subType = 709;
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b)); // Drive()
        g_subType = 700;
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        g_subType = 918;
        SetPedInVehicle(Vehicle2());
        const int cleanups = g_cleanupCalls;
        CTask* sub = task.ControlSubTask(Ped());
        assert(task.m_pVehicle == Vehicle2());
        assert(g_cleanupCalls == cleanups); // no cleanup
        assert(g_allocSizes.back() == 0x78);
        FreeRaw(sub);
    }

    // Serialize + CreateTask round trip (m_bAsDriver not
    // saved: the loaded task is a driver again).
    ResetFakes();
    {
        Probe task(Vehicle(), 9.5f, 411, 4);
        task.SetAsDriver(false);
        task.Serialize();
        assert(g_save.size() == 20);
        assert(Get<int32>(g_save.data(), 0) == 725);
        assert(Get<int32>(g_save.data(), 4) == g_poolRef);
        assert(Get<float>(g_save.data(), 8) == 9.5f);
        assert(Get<int32>(g_save.data(), 12) == 411);
        assert(Get<int32>(g_save.data(), 16) == 4);
        g_load.assign(g_save.begin() + 4, g_save.end());
        g_getVehicleResult = g_vehicle2.b;
        CTask* loaded = CTaskComplexCarDrive::CreateTask();
        auto* l = static_cast<CTaskComplexCarDrive*>(loaded);
        assert(g_getVehicleCalls == 1);
        assert(g_getVehicleRef == g_poolRef);
        assert(l->m_pVehicle == Vehicle2());
        assert(l->m_fCruiseSpeed == 9.5f);
        assert(l->m_iDesiredCarModel == 411);
        assert(l->m_iDrivingStyle == 4);
        assert(l->m_bAsDriver);
        delete loaded;
    }
    // Serialize with no vehicle saves -1; CreateTask with -1
    // does not call GetVehicle.
    ResetFakes();
    {
        Probe task(nullptr, 1.0f, -1, 0);
        task.Serialize();
        assert(Get<int32>(g_save.data(), 4) == -1);
        g_load.assign(g_save.begin() + 4, g_save.end());
        CTask* loaded = CTaskComplexCarDrive::CreateTask();
        assert(g_getVehicleCalls == 0);
        assert(static_cast<CTaskComplexCarDrive*>(loaded)
                   ->m_pVehicle == nullptr);
        delete loaded;
    }

    std::printf("test_task_complex_car_drive: OK\n");
    return 0;
}
