// Host tests for CTaskComplexCarDriveWander
// (source/game/Task/TaskComplexCarDriveWander.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition, out-of-line), the not-yet-reversed base
// CTaskComplex symbols and other unmapped externals are
// strong and live only here. No libc/libm/std:: stubs
// (malloc/free are the real ones) and no stub for this
// class's own vtable/typeinfo; the foreign base-class
// typeinfo (_ZTI20CTaskComplexCarDrive) is provided like
// the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexCarDriveWander.h"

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

Raw g_ped, g_vehicle, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
int g_joinCalls = 0;
void* g_joinVehicle = nullptr;
int g_wanderCalls = 0;
const void* g_wanderPed = nullptr;
void* g_wanderResult = nullptr;
int g_delegateCalls[4] = {0, 0, 0, 0}; // next/first/control/drive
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
int32 g_serializeErrorExpected = 0, g_serializeErrorActual = 0;
int g_stopTimerCalls = 0;

void ResetVehicle() {
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    Put<uint8>(g_vehicle.b, 0x5A, 0xFF);   // CEntityInfo
    Put<int32>(g_vehicle.b, 0x4DC, -7);    // LastTimeNotStuck
    Put<int8>(g_vehicle.b, 0x4E9, 11);     // DrivingMode
    Put<int8>(g_vehicle.b, 0x4EA, 22);     // Mission
    Put<float>(g_vehicle.b, 0x4F8, -1.0f); // ActualSpeed
    Put<uint8>(g_vehicle.b, 0x500, 33);    // CruiseSpeed
    Put<uint64>(g_vehicle.b, 0x568, 0);    // vehicle flags
}
void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_joinCalls = 0;
    g_joinVehicle = nullptr;
    g_wanderCalls = 0;
    g_wanderPed = nullptr;
    g_wanderResult = g_sub.b;
    for (int& calls : g_delegateCalls)
        calls = 0;
    g_delegateResult = g_sub.b;
    g_getVehicleCalls = 0;
    g_getVehicleRef = -99;
    g_getVehicleResult = g_vehicle.b;
    g_poolRefCalls = 0;
    g_poolRefVehicle = nullptr;
    g_poolRef = 4242;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    g_serializeErrorExpected = g_serializeErrorActual = 0;
    g_stopTimerCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    ResetVehicle();
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
// SetUpCar is private in the original; reach it through
// vtable slot 13 exactly like the base CreateSubTask does.
void CallSetUpCar(const CTaskComplexCarDriveWander& task) {
    void** vtable = *reinterpret_cast<void***>(
        const_cast<CTaskComplexCarDriveWander*>(&task));
    auto fn = reinterpret_cast<void (*)(const void*)>(vtable[13]);
    fn(&task);
}
void AppendLoad(const void* data, std::size_t size) {
    const char* p = static_cast<const char*>(data);
    g_load.insert(g_load.end(), p, p + size);
}
template <typename T>
void AppendLoadValue(T value) {
    AppendLoad(&value, sizeof(T));
}
template <typename T>
T SavedValue(std::size_t index) {
    T value;
    std::memcpy(&value, g_save.data() + index * sizeof(T),
                sizeof(T));
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char carDriveTypeInfo[32] asm("_ZTI20CTaskComplexCarDrive");
uint8 useDataFence asm("UseDataFence") = 0;
__attribute__((weak)) bool carIsBeingCreated
    asm("_ZN8CCarCtrl18bCarIsBeingCreatedE") = false;
__attribute__((weak)) int32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 123456;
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
// CTaskComplexCarDrive base ctor/dtor, mimicking the
// reversed bodies (fields + register; restore + cleanup).
// m_orig*/padding stay untouched, as in the original.
__attribute__((weak)) void StubCarDriveCtor(void* self,
                                            void* vehicle,
                                            float cruiseSpeed,
                                            int32 desiredModel,
                                            int32 drivingStyle)
    asm("_ZN20CTaskComplexCarDriveC2EP8CVehiclefii");
__attribute__((weak)) void StubCarDriveCtor(void* self,
                                            void* vehicle,
                                            float cruiseSpeed,
                                            int32 desiredModel,
                                            int32 drivingStyle) {
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
    Put<void*>(self, 0x18, vehicle);
    Put<float>(self, 0x20, cruiseSpeed);
    Put<int32>(self, 0x24, desiredModel);
    Put<int32>(self, 0x28, drivingStyle);
    Put<uint8>(self, 0x2C, 1); // m_bAsDriver
    Put<uint8>(self, 0x30, 0); // m_bIsCarSetUp
    if (vehicle)
        StubRegister(vehicle,
                     reinterpret_cast<void**>(
                         static_cast<char*>(self) + 0x18));
}
__attribute__((weak)) void StubCarDriveDtor(void* self)
    asm("_ZN20CTaskComplexCarDriveD2Ev");
__attribute__((weak)) void StubCarDriveDtor(void* self) {
    void* vehicle = Get<void*>(self, 0x18);
    if (vehicle) {
        if (Get<uint8>(self, 0x30)) {
            Put<int8>(vehicle, 0x4E9, Get<int8>(self, 0x2D));
            Put<int8>(vehicle, 0x4EA, Get<int8>(self, 0x2E));
            Put<uint8>(vehicle, 0x500, Get<uint8>(self, 0x2F));
        }
        StubCleanup(vehicle,
                    reinterpret_cast<void**>(
                        static_cast<char*>(self) + 0x18));
    }
}
__attribute__((weak)) void* StubCreateNext(void*, void*)
    asm("_ZN20CTaskComplexCarDrive17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateNext(void*, void*) {
    ++g_delegateCalls[0];
    return g_delegateResult;
}
__attribute__((weak)) void* StubCreateFirst(void*, void*)
    asm("_ZN20CTaskComplexCarDrive18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateFirst(void*, void*) {
    ++g_delegateCalls[1];
    return g_delegateResult;
}
__attribute__((weak)) void* StubControl(void*, void*)
    asm("_ZN20CTaskComplexCarDrive14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubControl(void*, void*) {
    ++g_delegateCalls[2];
    return g_delegateResult;
}
__attribute__((weak)) void* StubDrive(void*, void*)
    asm("_ZN20CTaskComplexCarDrive5DriveEP4CPed");
__attribute__((weak)) void* StubDrive(void*, void*) {
    ++g_delegateCalls[3];
    return g_delegateResult;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised reads
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubJoinCar(void* vehicle)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
__attribute__((weak)) void StubJoinCar(void* vehicle) {
    ++g_joinCalls;
    g_joinVehicle = vehicle;
}
__attribute__((weak)) void* StubWander(const void* ped)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
__attribute__((weak)) void* StubWander(const void* ped) {
    ++g_wanderCalls;
    g_wanderPed = ped;
    return g_wanderResult;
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
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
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
int32 StubGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetPoolVehicleRef(void* vehicle) {
    ++g_poolRefCalls;
    g_poolRefVehicle = vehicle;
    return vehicle ? g_poolRef : -1; // like the original
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
} // extern "C"

int main() {
    static_assert(sizeof(CTaskComplexCarDriveWander) == 0x38,
                  "size");

    // Ctor: CarDrive fields with desired model -1, driver,
    // not set up; register once. Dtor without SetUpCar
    // leaves the vehicle bytes alone, cleans up once.
    ResetFakes();
    carIsBeingCreated = false;
    useDataFence = 0;
    {
        CTaskComplexCarDriveWander task(Vehicle(), 7, 17.5f);
        assert(task.m_pVehicle == Vehicle());
        assert(task.m_iDrivingStyle == 7);
        assert(task.m_fCruiseSpeed == 17.5f);
        assert(task.m_iDesiredCarModel == -1);
        assert(task.m_bAsDriver);
        assert(!task.m_bIsCarSetUp);
        assert(task.GetTaskType() == 711);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_vehicle.b);
        assert(!task.IsSimpleTask());
        assert(task.GetSubTask() == nullptr);
        task.SetSubTask(reinterpret_cast<CTask*>(g_sub.b));
        assert(task.GetSubTask() ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        task.StopTimer(nullptr);
        assert(g_stopTimerCalls == 1);
    }
    assert(g_cleanupCalls == 1);
    assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);
    assert(Get<int8>(g_vehicle.b, 0x4EA) == 22);
    assert(Get<uint8>(g_vehicle.b, 0x500) == 33);

    // Null vehicle: no register, no cleanup.
    ResetFakes();
    {
        CTaskComplexCarDriveWander task(nullptr, 0, 10.0f);
        assert(task.m_pVehicle == nullptr);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // Clone: copies vehicle/style/cruise only; asDriver,
    // desired model and isSetUp reset, m_orig* uninitialised
    // (0xAB allocation fill), alloc is the full 0x38.
    ResetFakes();
    {
        CTaskComplexCarDriveWander task(Vehicle(), 3, 12.25f);
        task.m_bAsDriver = false;
        task.m_iDesiredCarModel = 123;
        task.m_bIsCarSetUp = true;
        CTask* clone = task.Clone();
        auto* wander =
            static_cast<CTaskComplexCarDriveWander*>(clone);
        assert(g_allocSizes.size() == 1);
        assert(g_allocSizes[0] == 0x38);
        assert(wander->m_pVehicle == Vehicle());
        assert(wander->m_iDrivingStyle == 3);
        assert(wander->m_fCruiseSpeed == 12.25f);
        assert(wander->m_iDesiredCarModel == -1);
        assert(wander->m_bAsDriver);
        assert(!wander->m_bIsCarSetUp);
        assert(wander->m_origDrivingMode ==
               static_cast<int8>(0xAB));
        assert(wander->GetTaskType() == 711);
        assert(g_registerCalls == 2);
        delete clone; // D0 -> CTask::operator delete
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1);
    }

    // SetUpCar (slot 13), engine not broken: joins the road
    // system, info status 3 keeping type bits, mission 1,
    // cruise byte truncated, actual speed from the byte,
    // driving mode byte, engine-on set, time stamped.
    ResetFakes();
    timerMs = 123456;
    {
        CTaskComplexCarDriveWander task(Vehicle(), 0x123,
                                        17.9f);
        Put<uint64>(g_vehicle.b, 0x568, uint64{1} << 20);
        CallSetUpCar(task);
        assert(task.m_origDrivingMode == 11);
        assert(task.m_origMission == 22);
        assert(task.m_origCruiseSpeed == 33);
        assert(task.m_bIsCarSetUp);
        assert(g_joinCalls == 1);
        assert(g_joinVehicle == g_vehicle.b);
        assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x1F);
        assert(Get<uint8>(g_vehicle.b, 0x4EA) == 1);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 17);
        assert(Get<float>(g_vehicle.b, 0x4F8) == 17.0f);
        assert(Get<uint8>(g_vehicle.b, 0x4E9) == 0x23);
        assert(Get<uint64>(g_vehicle.b, 0x568) ==
               ((uint64{1} << 20) | (uint64{1} << 4)));
        assert(Get<int32>(g_vehicle.b, 0x4DC) == 123456);
    }
    // Dtor after SetUpCar restores the saved bytes.
    assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);
    assert(Get<int8>(g_vehicle.b, 0x4EA) == 22);
    assert(Get<uint8>(g_vehicle.b, 0x500) == 33);
    assert(g_cleanupCalls == 1);

    // SetUpCar, engine broken: engine-on cleared, other
    // bits preserved; negative cruise wraps through the
    // int32 truncation into the byte (253), actual speed
    // follows the byte.
    ResetFakes();
    {
        CTaskComplexCarDriveWander task(Vehicle(), 1, -3.7f);
        Put<uint64>(g_vehicle.b, 0x568,
                    (uint64{1} << 41) | (uint64{1} << 4) |
                        (uint64{1} << 20));
        CallSetUpCar(task);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 253);
        assert(Get<float>(g_vehicle.b, 0x4F8) == 253.0f);
        assert(Get<uint64>(g_vehicle.b, 0x568) ==
               ((uint64{1} << 41) | (uint64{1} << 20)));
    }

    // SetUpCar while a car is being created: no join and
    // the autopilot/info bytes stay, but m_orig*, isSetUp,
    // engine flag and time are still updated.
    ResetFakes();
    carIsBeingCreated = true;
    timerMs = 777;
    {
        CTaskComplexCarDriveWander task(Vehicle(), 9, 20.0f);
        CallSetUpCar(task);
        assert(g_joinCalls == 0);
        assert(task.m_origDrivingMode == 11);
        assert(task.m_origMission == 22);
        assert(task.m_origCruiseSpeed == 33);
        assert(task.m_bIsCarSetUp);
        assert(Get<uint8>(g_vehicle.b, 0x5A) == 0xFF);
        assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);
        assert(Get<int8>(g_vehicle.b, 0x4EA) == 22);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 33);
        assert(Get<float>(g_vehicle.b, 0x4F8) == -1.0f);
        assert(Get<uint64>(g_vehicle.b, 0x568) ==
               (uint64{1} << 4));
        assert(Get<int32>(g_vehicle.b, 0x4DC) == 777);
    }
    carIsBeingCreated = false;

    // Inherited CarDrive slots 10-12 delegate to the base
    // bodies; slot 15 (Drive) likewise.
    ResetFakes();
    {
        CTaskComplexCarDriveWander task(Vehicle(), 0, 10.0f);
        assert(task.CreateNextSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task.CreateFirstSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        void** vtable =
            *reinterpret_cast<void***>(&task);
        auto drive = reinterpret_cast<void* (*)(void*, void*)>(
            vtable[15]);
        assert(drive(&task, Ped()) == g_sub.b);
        assert(g_delegateCalls[0] == 1);
        assert(g_delegateCalls[1] == 1);
        assert(g_delegateCalls[2] == 1);
        assert(g_delegateCalls[3] == 1);
    }

    // Cannot get in car: on-foot wander for the ped type.
    ResetFakes();
    {
        CTaskComplexCarDriveWander task(Vehicle(), 0, 10.0f);
        CTask* sub = task.CreateSubTaskCannotGetInCar(Ped());
        assert(sub == reinterpret_cast<CTask*>(g_sub.b));
        assert(g_wanderCalls == 1);
        assert(g_wanderPed == g_ped.b);
    }

    // Serialize: type, pool ref, driving style, cruise
    // (that order); fence before each value when enabled.
    ResetFakes();
    useDataFence = 1;
    {
        CTaskComplexCarDriveWander task(Vehicle(), 5, 9.5f);
        task.Serialize();
        assert(g_save.size() == 16);
        assert(SavedValue<int32>(0) == 711);
        assert(SavedValue<int32>(1) == 4242);
        assert(SavedValue<int32>(2) == 5);
        assert(SavedValue<float>(3) == 9.5f);
        assert(g_poolRefCalls == 1);
        assert(g_poolRefVehicle == g_vehicle.b);
        assert(g_fenceCalls == 4);
        assert(g_serializeErrors == 0);
    }
    useDataFence = 0;

    // Serialize with a null vehicle still calls
    // GettPoolVehicleRef, which returns -1 for null.
    ResetFakes();
    {
        CTaskComplexCarDriveWander task(nullptr, 2, 3.0f);
        task.Serialize();
        assert(g_poolRefCalls == 1);
        assert(g_poolRefVehicle == nullptr);
        assert(SavedValue<int32>(1) == -1);
    }

    // Serialize through a subclass whose type is not 711:
    // only the type is saved, then the error path runs.
    ResetFakes();
    {
        struct Probe : CTaskComplexCarDriveWander {
            Probe() : CTaskComplexCarDriveWander(nullptr, 0,
                                                 0.0f) {}
            int32 GetTaskType() const override { return 999; }
        } probe;
        probe.Serialize();
        assert(g_save.size() == 4);
        assert(SavedValue<int32>(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorExpected == 711);
        assert(g_serializeErrorActual == 999);
        assert(g_poolRefCalls == 0);
    }

    // CreateTask: ref/style/cruise are loaded, but the
    // cruise value is ignored — the task cruises at
    // (float)drivingStyle (quirk).
    ResetFakes();
    {
        AppendLoadValue<int32>(77);
        AppendLoadValue<int32>(5);
        AppendLoadValue<float>(99.0f);
        CTask* created =
            CTaskComplexCarDriveWander::CreateTask();
        auto* wander =
            static_cast<CTaskComplexCarDriveWander*>(created);
        assert(g_getVehicleCalls == 1);
        assert(g_getVehicleRef == 77);
        assert(wander->m_pVehicle == Vehicle());
        assert(wander->m_iDrivingStyle == 5);
        assert(wander->m_fCruiseSpeed == 5.0f);
        assert(wander->m_iDesiredCarModel == -1);
        assert(wander->m_bAsDriver);
        assert(g_loadPos == 12);
        delete created;
    }

    // CreateTask with ref -1: no pool lookup, null vehicle;
    // fences are consumed before each loaded value.
    ResetFakes();
    useDataFence = 1;
    {
        const uint16 fence = 0xBEEF;
        AppendLoad(&fence, 2);
        AppendLoadValue<int32>(-1);
        AppendLoad(&fence, 2);
        AppendLoadValue<int32>(-2);
        AppendLoad(&fence, 2);
        AppendLoadValue<float>(44.0f);
        CTask* created =
            CTaskComplexCarDriveWander::CreateTask();
        auto* wander =
            static_cast<CTaskComplexCarDriveWander*>(created);
        assert(g_getVehicleCalls == 0);
        assert(wander->m_pVehicle == nullptr);
        assert(wander->m_iDrivingStyle == -2);
        assert(wander->m_fCruiseSpeed == -2.0f);
        assert(g_loadPos == g_load.size());
        assert(useDataFence == 1); // restored after loads
        delete created;
    }
    useDataFence = 0;

    std::printf("test_task_complex_car_drive_wander: OK\n");
    return 0;
}
