// Host tests for CTaskComplexCarDriveMission
// (source/game/Task/TaskComplexCarDriveMission.cpp).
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

#include "game/Task/TaskComplexCarDriveMission.h"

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

Raw g_ped, g_vehicle, g_target, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_joinCalls = 0;
void* g_joinVehicle = nullptr;
int g_delegateCalls[5] = {0, 0, 0, 0, 0};
// next/first/control/cannotGetIn/drive
void* g_delegateResult = nullptr;
int g_getCalls[3] = {0, 0, 0}; // ped/vehicle/object
int32 g_getRef[3] = {-99, -99, -99};
void* g_getResult[3] = {nullptr, nullptr, nullptr};
int g_poolRefCalls[3] = {0, 0, 0}; // vehicle/ped/object
void* g_poolRefEntity[3] = {nullptr, nullptr, nullptr};
int32 g_poolRef[3] = {4242, 5151, 6262};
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
    Put<void*>(g_vehicle.b, 0x550, nullptr); // target slot
    Put<uint64>(g_vehicle.b, 0x568, 0);    // vehicle flags
}
void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_joinCalls = 0;
    g_joinVehicle = nullptr;
    for (int& calls : g_delegateCalls)
        calls = 0;
    g_delegateResult = g_sub.b;
    for (int i = 0; i < 3; ++i) {
        g_getCalls[i] = 0;
        g_getRef[i] = -99;
        g_getResult[i] = nullptr;
        g_poolRefCalls[i] = 0;
        g_poolRefEntity[i] = nullptr;
    }
    g_poolRef[0] = 4242;
    g_poolRef[1] = 5151;
    g_poolRef[2] = 6262;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    g_serializeErrorExpected = g_serializeErrorActual = 0;
    g_stopTimerCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_target.b, 0, sizeof(g_target.b));
    Put<uint8>(g_target.b, 0x5A, 0xF8 | 3); // nType ped
    ResetVehicle();
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CEntity* Target() {
    return reinterpret_cast<CEntity*>(g_target.b);
}
// SetUpCar is protected in the original; reach it through
// vtable slot 13 exactly like the base CreateSubTask does.
void CallSetUpCar(const CTaskComplexCarDriveMission& task) {
    void** vtable = *reinterpret_cast<void***>(
        const_cast<CTaskComplexCarDriveMission*>(&task));
    auto fn = reinterpret_cast<void (*)(const void*)>(vtable[13]);
    fn(&task);
}
template <typename T>
void AppendLoadValue(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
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
__attribute__((weak)) int32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 123456;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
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
__attribute__((weak)) void* StubCannotGetIn(const void*, void*)
    asm("_ZNK20CTaskComplexCarDrive27CreateSubTaskCannotGetInCarEP4CPed");
__attribute__((weak)) void* StubCannotGetIn(const void*, void*) {
    ++g_delegateCalls[3];
    return g_delegateResult;
}
__attribute__((weak)) void* StubDrive(void*, void*)
    asm("_ZN20CTaskComplexCarDrive5DriveEP4CPed");
__attribute__((weak)) void* StubDrive(void*, void*) {
    ++g_delegateCalls[4];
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
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getCalls[0];
    g_getRef[0] = ref;
    return g_getResult[0];
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getCalls[1];
    g_getRef[1] = ref;
    return g_getResult[1];
}
__attribute__((weak)) void* StubGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    ++g_getCalls[2];
    g_getRef[2] = ref;
    return g_getResult[2];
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
    ++g_poolRefCalls[0];
    g_poolRefEntity[0] = vehicle;
    return vehicle ? g_poolRef[0] : -1; // like the original
}
int32 StubGetPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPoolPedRef(void* ped) {
    ++g_poolRefCalls[1];
    g_poolRefEntity[1] = ped;
    return ped ? g_poolRef[1] : -1;
}
int32 StubGetPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");
int32 StubGetPoolObjRef(void* object) {
    ++g_poolRefCalls[2];
    g_poolRefEntity[2] = object;
    return object ? g_poolRef[2] : -1;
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
    static_assert(sizeof(CTaskComplexCarDriveMission) == 0x48,
                  "size");

    // Ctor: CarDrive fields with desired model -1, driver,
    // not set up; vehicle then target registered. Dtor
    // without SetUpCar leaves the vehicle bytes alone,
    // cleans up target and vehicle.
    ResetFakes();
    useDataFence = 0;
    {
        CTaskComplexCarDriveMission task(Vehicle(), Target(), 7,
                                         3, 17.5f);
        assert(task.m_pVehicle == Vehicle());
        assert(task.m_pTargetEntity == Target());
        assert(task.m_iMission == 7);
        assert(task.m_iDrivingStyle == 3);
        assert(task.m_fCruiseSpeed == 17.5f);
        assert(task.m_iDesiredCarModel == -1);
        assert(task.m_bAsDriver);
        assert(!task.m_bIsCarSetUp);
        assert(task.GetTaskType() == 724);
        assert(g_registerCalls == 2);
        assert(g_registerEntity == g_target.b);
        assert(!task.IsSimpleTask());
        assert(task.GetSubTask() == nullptr);
        task.SetSubTask(reinterpret_cast<CTask*>(g_sub.b));
        assert(task.GetSubTask() ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        task.StopTimer(nullptr);
        assert(g_stopTimerCalls == 1);
        // Inherited CarDrive slots delegate to the base.
        assert(task.CreateNextSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task.CreateFirstSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
    }
    assert(g_cleanupCalls == 2);
    assert(g_delegateCalls[0] == 1 && g_delegateCalls[1] == 1 &&
           g_delegateCalls[2] == 1);
    assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);
    assert(Get<int8>(g_vehicle.b, 0x4EA) == 22);
    assert(Get<uint8>(g_vehicle.b, 0x500) == 33);

    // Null vehicle and target: no register, no cleanup.
    ResetFakes();
    {
        CTaskComplexCarDriveMission task(nullptr, nullptr, 0, 0,
                                         10.0f);
        assert(task.m_pVehicle == nullptr);
        assert(task.m_pTargetEntity == nullptr);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // Clone: copies vehicle/target/mission/style/cruise;
    // asDriver, desired model and isSetUp reset, m_orig*
    // uninitialised (0xAB allocation fill), alloc is 0x48.
    ResetFakes();
    {
        CTaskComplexCarDriveMission task(Vehicle(), Target(), 9,
                                         4, 12.25f);
        task.m_bAsDriver = false;
        task.m_iDesiredCarModel = 123;
        task.m_bIsCarSetUp = true;
        CTask* clone = task.Clone();
        auto* mission =
            static_cast<CTaskComplexCarDriveMission*>(clone);
        assert(g_allocSizes.size() == 1);
        assert(g_allocSizes[0] == 0x48);
        assert(mission->m_pVehicle == Vehicle());
        assert(mission->m_pTargetEntity == Target());
        assert(mission->m_iMission == 9);
        assert(mission->m_iDrivingStyle == 4);
        assert(mission->m_fCruiseSpeed == 12.25f);
        assert(mission->m_iDesiredCarModel == -1);
        assert(mission->m_bAsDriver);
        assert(!mission->m_bIsCarSetUp);
        assert(mission->m_origDrivingMode ==
               static_cast<int8>(0xAB));
        assert(mission->GetTaskType() == 724);
        assert(g_registerCalls == 4);
        delete clone; // D0 -> CTask::operator delete
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 2);
    }

    // SetUpCar (slot 13), engine not broken: joins the road
    // system, info status 3 keeping type bits, mission /
    // cruise / driving-mode bytes truncated, actual speed
    // from the cruise byte, target stored and registered in
    // the autopilot slot, engine-on set, time stamped.
    ResetFakes();
    timerMs = 123456;
    {
        CTaskComplexCarDriveMission task(Vehicle(), Target(),
                                         0x107, 0x123, 17.9f);
        Put<uint64>(g_vehicle.b, 0x568, uint64{1} << 20);
        CallSetUpCar(task);
        assert(task.m_origDrivingMode == 11);
        assert(task.m_origMission == 22);
        assert(task.m_origCruiseSpeed == 33);
        assert(task.m_bIsCarSetUp);
        assert(g_joinCalls == 1);
        assert(g_joinVehicle == g_vehicle.b);
        assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x1F);
        assert(Get<uint8>(g_vehicle.b, 0x4EA) == 0x07);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 17);
        assert(Get<float>(g_vehicle.b, 0x4F8) == 17.0f);
        assert(Get<uint8>(g_vehicle.b, 0x4E9) == 0x23);
        assert(Get<void*>(g_vehicle.b, 0x550) == g_target.b);
        assert(g_registerEntity == g_target.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(g_vehicle.b + 0x550));
        assert(Get<uint64>(g_vehicle.b, 0x568) ==
               ((uint64{1} << 20) | (uint64{1} << 4)));
        assert(Get<int32>(g_vehicle.b, 0x4DC) == 123456);
    }
    // Dtor after SetUpCar restores the saved bytes.
    assert(Get<int8>(g_vehicle.b, 0x4E9) == 11);
    assert(Get<int8>(g_vehicle.b, 0x4EA) == 22);
    assert(Get<uint8>(g_vehicle.b, 0x500) == 33);
    assert(g_cleanupCalls == 2);

    // SetUpCar, engine broken and no target: engine-on
    // cleared, other bits kept, target slot stored null and
    // not registered; negative cruise wraps through the byte.
    ResetFakes();
    {
        CTaskComplexCarDriveMission task(Vehicle(), nullptr, 5,
                                         2, -1.5f);
        Put<uint64>(g_vehicle.b, 0x568,
                    (uint64{1} << 41) | (uint64{1} << 4) |
                        (uint64{1} << 20));
        const int registers = g_registerCalls;
        CallSetUpCar(task);
        assert(g_joinCalls == 1);
        assert(Get<void*>(g_vehicle.b, 0x550) == nullptr);
        assert(g_registerCalls == registers);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 0xFF);
        assert(Get<float>(g_vehicle.b, 0x4F8) == 255.0f);
        assert(Get<uint64>(g_vehicle.b, 0x568) ==
               ((uint64{1} << 41) | (uint64{1} << 20)));
    }

    // Serialize, ped target: type, vehicle ref, target type
    // 3, ped ref, mission. Cruise/style/asDriver not saved.
    ResetFakes();
    {
        CTaskComplexCarDriveMission task(Vehicle(), Target(), 7,
                                         3, 17.5f);
        task.m_bAsDriver = false;
        task.Serialize();
        assert(g_save.size() == 20);
        assert(SavedValue<int32>(0) == 724);
        assert(SavedValue<int32>(1) == 4242);
        assert(SavedValue<int32>(2) == 3);
        assert(SavedValue<int32>(3) == 5151);
        assert(SavedValue<int32>(4) == 7);
        assert(g_poolRefCalls[0] == 1);
        assert(g_poolRefEntity[0] == g_vehicle.b);
        assert(g_poolRefCalls[1] == 1);
        assert(g_poolRefEntity[1] == g_target.b);
        assert(g_serializeErrors == 0);
    }
    // Serialize, vehicle / object targets use their pool ref.
    for (int type = 2; type <= 4; type += 2) {
        ResetFakes();
        Put<uint8>(g_target.b, 0x5A,
                   static_cast<uint8>(0xF8 | type));
        CTaskComplexCarDriveMission task(Vehicle(), Target(), 8,
                                         0, 10.0f);
        task.Serialize();
        assert(g_save.size() == 20);
        assert(SavedValue<int32>(2) == type);
        assert(SavedValue<int32>(3) ==
               (type == 2 ? 4242 : 6262));
        assert(SavedValue<int32>(4) == 8);
    }
    // Serialize, no target: type 0 and no ref, but the
    // vehicle ref helper still runs (null vehicle -> -1).
    ResetFakes();
    {
        CTaskComplexCarDriveMission task(nullptr, nullptr, 6, 0,
                                         10.0f);
        task.Serialize();
        assert(g_save.size() == 16);
        assert(SavedValue<int32>(0) == 724);
        assert(SavedValue<int32>(1) == -1);
        assert(SavedValue<int32>(2) == 0);
        assert(SavedValue<int32>(3) == 6);
        assert(g_poolRefCalls[0] == 1);
        assert(g_poolRefEntity[0] == nullptr);
    }
    // Serialize, other target type: type saved, no ref.
    ResetFakes();
    {
        Put<uint8>(g_target.b, 0x5A, 0xF8 | 1);
        CTaskComplexCarDriveMission task(Vehicle(), Target(), 6,
                                         0, 10.0f);
        task.Serialize();
        assert(g_save.size() == 16);
        assert(SavedValue<int32>(2) == 1);
        assert(SavedValue<int32>(3) == 6);
        assert(g_poolRefCalls[1] == 0 && g_poolRefCalls[2] == 0);
    }

    // CreateTask, ped target: vehicle and ped resolved from
    // refs, mission loaded, style 0 and cruise 10.0f.
    ResetFakes();
    {
        AppendLoadValue<int32>(4242);
        AppendLoadValue<int32>(3);
        AppendLoadValue<int32>(5151);
        AppendLoadValue<int32>(7);
        g_getResult[1] = g_vehicle.b;
        g_getResult[0] = g_target.b;
        CTask* loaded = CTaskComplexCarDriveMission::CreateTask();
        auto* mission =
            static_cast<CTaskComplexCarDriveMission*>(loaded);
        assert(g_getCalls[1] == 1 && g_getRef[1] == 4242);
        assert(g_getCalls[0] == 1 && g_getRef[0] == 5151);
        assert(mission->m_pVehicle == Vehicle());
        assert(mission->m_pTargetEntity == Target());
        assert(mission->m_iMission == 7);
        assert(mission->m_iDrivingStyle == 0);
        assert(mission->m_fCruiseSpeed == 10.0f);
        assert(mission->m_bAsDriver);
        assert(g_loadPos == g_load.size());
        delete loaded;
    }
    // CreateTask, vehicle / object targets.
    for (int type = 2; type <= 4; type += 2) {
        ResetFakes();
        AppendLoadValue<int32>(-1);
        AppendLoadValue<int32>(type);
        AppendLoadValue<int32>(777);
        AppendLoadValue<int32>(8);
        g_getResult[type == 2 ? 1 : 2] = g_target.b;
        CTask* loaded = CTaskComplexCarDriveMission::CreateTask();
        auto* mission =
            static_cast<CTaskComplexCarDriveMission*>(loaded);
        assert(mission->m_pVehicle == nullptr);
        assert(mission->m_pTargetEntity == Target());
        assert(mission->m_iMission == 8);
        assert(g_loadPos == g_load.size());
        delete loaded;
    }
    // CreateTask, no target (type 0) and unknown type: no
    // target ref is read, mission follows immediately.
    for (int type : {0, 1, 7}) {
        ResetFakes();
        AppendLoadValue<int32>(-1);
        AppendLoadValue<int32>(type);
        AppendLoadValue<int32>(6);
        CTask* loaded = CTaskComplexCarDriveMission::CreateTask();
        auto* mission =
            static_cast<CTaskComplexCarDriveMission*>(loaded);
        assert(mission->m_pTargetEntity == nullptr);
        assert(mission->m_iMission == 6);
        assert(g_getCalls[0] == 0 && g_getCalls[2] == 0);
        assert(g_loadPos == g_load.size());
        delete loaded;
    }
    // CreateTask, target ref -1: target stays null, the
    // pool getter is not called for it.
    ResetFakes();
    {
        AppendLoadValue<int32>(4242);
        AppendLoadValue<int32>(3);
        AppendLoadValue<int32>(-1);
        AppendLoadValue<int32>(9);
        g_getResult[1] = g_vehicle.b;
        CTask* loaded = CTaskComplexCarDriveMission::CreateTask();
        auto* mission =
            static_cast<CTaskComplexCarDriveMission*>(loaded);
        assert(mission->m_pTargetEntity == nullptr);
        assert(mission->m_iMission == 9);
        assert(g_getCalls[0] == 0);
        assert(g_loadPos == g_load.size());
        delete loaded;
    }

    // Serialize/CreateTask round trip with the data fence on:
    // fences are added on save and skipped on load.
    ResetFakes();
    useDataFence = 1;
    {
        CTaskComplexCarDriveMission task(Vehicle(), Target(), 11,
                                         5, 30.0f);
        task.Serialize();
        assert(g_fenceCalls == 5);
        // Rebuild the load stream: type already consumed by
        // the dispatcher, each value preceded by a fence.
        g_load.clear();
        for (std::size_t i = 4; i < g_save.size(); i += 4) {
            AppendLoadValue<uint16>(0xBEEF);
            int32 value;
            std::memcpy(&value, g_save.data() + i, 4);
            AppendLoadValue<int32>(value);
        }
        g_getResult[1] = g_vehicle.b;
        g_getResult[0] = g_target.b;
        CTask* loaded = CTaskComplexCarDriveMission::CreateTask();
        auto* mission =
            static_cast<CTaskComplexCarDriveMission*>(loaded);
        assert(mission->m_pVehicle == Vehicle());
        assert(mission->m_pTargetEntity == Target());
        assert(mission->m_iMission == 11);
        assert(mission->m_fCruiseSpeed == 10.0f);
        assert(g_loadPos == g_load.size());
        delete loaded;
    }
    useDataFence = 0;

    std::printf("test_task_complex_car_drive_mission: OK\n");
    return 0;
}
