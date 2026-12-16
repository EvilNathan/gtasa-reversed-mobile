// Host tests for CTaskComplexCarDriveMissionKillPed
// (source/game/Task/TaskComplexCarDriveMissionKillPed.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition, out-of-line), the unmapped/wrapper-known
// externals (AddDataFence, ClassSerializeError,
// GettPoolVehicleRef/GettPoolPedRef/GettPoolObjRef,
// UseDataFence) are strong and live only here. No
// libc/libm/std::/global new/delete or vtable/typeinfo
// stubs, and the vptr is never asserted: compile with
// -fno-rtti so no base typeinfo is needed standalone (at
// integration the real base TUs provide it).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexCarDriveMissionKillPed.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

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
int g_missionCtorCalls = 0;
void* g_ctorSelf = nullptr;
void* g_ctorVehicle = nullptr;
void* g_ctorTarget = nullptr;
int32 g_ctorMission = -99;
int32 g_ctorStyle = -99;
float g_ctorCruise = -99.0f;
int g_missionDtorCalls = 0;
int g_setUpCarCalls = 0;
int g_delegateCalls[5] = {0, 0, 0, 0, 0};
// next/first/control/cannotGetIn/drive
void* g_delegateResult = nullptr;
int g_getCalls[3] = {0, 0, 0}; // ped/vehicle/object
int32 g_getRefs[3] = {-99, -99, -99};
void* g_getResults[3] = {nullptr, nullptr, nullptr};
int g_poolRefCalls[3] = {0, 0, 0}; // vehicle/ped/object
void* g_poolRefArgs[3] = {nullptr, nullptr, nullptr};
int32 g_poolRefs[3] = {4242, 5151, 6262};
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::vector<int32> g_loadSizes;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;
int32 g_serializeErrorExpected = 0, g_serializeErrorActual = 0;
int g_stopTimerCalls = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_missionCtorCalls = 0;
    g_ctorSelf = g_ctorVehicle = g_ctorTarget = nullptr;
    g_ctorMission = g_ctorStyle = -99;
    g_ctorCruise = -99.0f;
    g_missionDtorCalls = 0;
    g_setUpCarCalls = 0;
    for (int& calls : g_delegateCalls)
        calls = 0;
    g_delegateResult = g_sub.b;
    for (int i = 0; i < 3; ++i) {
        g_getCalls[i] = 0;
        g_getRefs[i] = -99;
        g_poolRefCalls[i] = 0;
        g_poolRefArgs[i] = nullptr;
    }
    g_getResults[0] = g_ped.b;
    g_getResults[1] = g_vehicle.b;
    g_getResults[2] = g_target.b;
    g_poolRefs[0] = 4242;
    g_poolRefs[1] = 5151;
    g_poolRefs[2] = 6262;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadSizes.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    g_serializeErrorExpected = g_serializeErrorActual = 0;
    g_stopTimerCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    std::memset(g_target.b, 0, sizeof(g_target.b));
    // Target entity info byte: status bits set, nType ped.
    Put<uint8>(g_target.b, 0x5A, 0xF8 | 3);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CEntity* Target() {
    return reinterpret_cast<CEntity*>(g_target.b);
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

// Subclass probing the virtual GetTaskType dispatch
// Serialize relies on, and reaching the protected
// SetUpCar/CannotGetIn/Drive slots.
struct Probe : CTaskComplexCarDriveMissionKillPed {
    Probe(CVehicle* vehicle, CEntity* target)
        : CTaskComplexCarDriveMissionKillPed(vehicle, target) {}
    int typeCalls = 0;
    int32 type = 729;
    int32 GetTaskType() const override {
        ++const_cast<Probe*>(this)->typeCalls;
        return type;
    }
    void CallSetUpCar() { SetUpCar(); }
    CTask* CallCannotGetIn(CPed* ped) {
        return CreateSubTaskCannotGetInCar(ped);
    }
    CTask* CallDrive(CPed* ped) { return Drive(ped); }
};

} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// CTaskComplexCarDriveMission base ctor/dtor/SetUpCar,
// mimicking the reversed bodies' field stores (desired
// model -1, driver, not set up; m_orig*/padding untouched).
__attribute__((weak)) void StubMissionCtor(void* self,
                                           void* vehicle,
                                           void* target,
                                           int32 mission,
                                           int32 style,
                                           float cruise)
    asm("_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif");
__attribute__((weak)) void StubMissionCtor(void* self,
                                           void* vehicle,
                                           void* target,
                                           int32 mission,
                                           int32 style,
                                           float cruise) {
    ++g_missionCtorCalls;
    g_ctorSelf = self;
    g_ctorVehicle = vehicle;
    g_ctorTarget = target;
    g_ctorMission = mission;
    g_ctorStyle = style;
    g_ctorCruise = cruise;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
    Put<void*>(self, 0x18, vehicle);
    Put<float>(self, 0x20, cruise);
    Put<int32>(self, 0x24, -1); // m_iDesiredCarModel
    Put<int32>(self, 0x28, style);
    Put<uint8>(self, 0x2C, 1); // m_bAsDriver
    Put<uint8>(self, 0x30, 0); // m_bIsCarSetUp
    Put<void*>(self, 0x38, target);
    Put<int32>(self, 0x40, mission);
}
__attribute__((weak)) void StubMissionDtor(void*)
    asm("_ZN27CTaskComplexCarDriveMissionD2Ev");
__attribute__((weak)) void StubMissionDtor(void*) {
    ++g_missionDtorCalls;
}
__attribute__((weak)) void StubSetUpCar(const void*)
    asm("_ZNK27CTaskComplexCarDriveMission8SetUpCarEv");
__attribute__((weak)) void StubSetUpCar(const void*) {
    ++g_setUpCarCalls;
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
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) {
    return false;
}
__attribute__((weak)) void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
__attribute__((weak)) void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                             const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                             const void*) {
    return false;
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
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getCalls[0];
    g_getRefs[0] = ref;
    return g_getResults[0];
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getCalls[1];
    g_getRefs[1] = ref;
    return g_getResults[1];
}
__attribute__((weak)) void* StubGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    ++g_getCalls[2];
    g_getRefs[2] = ref;
    return g_getResults[2];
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
    g_loadSizes.push_back(size);
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (unmapped / wrapper-known) --------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
int32 StubGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetPoolVehicleRef(void* vehicle) {
    ++g_poolRefCalls[0];
    g_poolRefArgs[0] = vehicle;
    return g_poolRefs[0];
}
int32 StubGetPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPoolPedRef(void* ped) {
    ++g_poolRefCalls[1];
    g_poolRefArgs[1] = ped;
    return g_poolRefs[1];
}
int32 StubGetPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");
int32 StubGetPoolObjRef(void* object) {
    ++g_poolRefCalls[2];
    g_poolRefArgs[2] = object;
    return g_poolRefs[2];
}
} // extern "C"

int main() {
    static_assert(
        sizeof(CTaskComplexCarDriveMissionKillPed) == 0x48,
        "size");

    // Ctor: fixed Mission arguments (mission 54, style 3,
    // cruise 40.0f) with the caller's vehicle/target,
    // desired model -1, driver, not set up, type 729.
    // Inherited slots delegate.
    ResetFakes();
    useDataFence = 0;
    {
        CTaskComplexCarDriveMissionKillPed task(Vehicle(),
                                                Target());
        CHECK(g_missionCtorCalls == 1);
        CHECK(g_ctorSelf == &task);
        CHECK(g_ctorVehicle == g_vehicle.b);
        CHECK(g_ctorTarget == g_target.b);
        CHECK(g_ctorMission == 54);
        CHECK(g_ctorStyle == 3);
        CHECK(g_ctorCruise == 40.0f);
        CHECK(task.m_pVehicle == Vehicle());
        CHECK(task.m_pTargetEntity == Target());
        CHECK(task.m_iMission == 54);
        CHECK(task.m_iDrivingStyle == 3);
        CHECK(task.m_fCruiseSpeed == 40.0f);
        CHECK(task.m_iDesiredCarModel == -1);
        CHECK(task.m_bAsDriver);
        CHECK(!task.m_bIsCarSetUp);
        CHECK(task.m_pParent == nullptr);
        CHECK(task.GetTaskType() == 729);
        CHECK(!task.IsSimpleTask());
        CHECK(task.GetSubTask() == nullptr);
        task.SetSubTask(reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task.GetSubTask() ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(!task.MakeAbortable(Ped(), 0, nullptr));
        task.StopTimer(nullptr);
        CHECK(g_stopTimerCalls == 1);
        CHECK(task.CreateNextSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task.CreateFirstSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        task.m_pSubTask = nullptr;
    }
    CHECK(g_missionDtorCalls == 1);
    CHECK(g_delegateCalls[0] == 1 && g_delegateCalls[1] == 1 &&
          g_delegateCalls[2] == 1);

    // Protected inherited slots: Mission SetUpCar, CarDrive
    // CannotGetIn/Drive.
    ResetFakes();
    {
        Probe probe(Vehicle(), Target());
        probe.CallSetUpCar();
        CHECK(g_setUpCarCalls == 1);
        CHECK(probe.CallCannotGetIn(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(probe.CallDrive(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_delegateCalls[3] == 1 &&
              g_delegateCalls[4] == 1);
    }

    // Null vehicle/target ctor: still the fixed arguments.
    ResetFakes();
    {
        CTaskComplexCarDriveMissionKillPed task(nullptr,
                                                nullptr);
        CHECK(task.m_pVehicle == nullptr);
        CHECK(task.m_pTargetEntity == nullptr);
        CHECK(g_ctorVehicle == nullptr);
        CHECK(g_ctorTarget == nullptr);
        CHECK(task.m_iMission == 54);
        CHECK(task.m_fCruiseSpeed == 40.0f);
    }

    // Clone: vehicle and target copied; mutated mission /
    // style / cruise / desired model / asDriver / isSetUp
    // all reset, m_orig* uninitialised (0xAB fill), alloc
    // is 0x48, delete runs Mission D2 + operator delete
    // (the weak D0).
    ResetFakes();
    {
        CTaskComplexCarDriveMissionKillPed task(Vehicle(),
                                                Target());
        task.m_iMission = 9;
        task.m_iDrivingStyle = 4;
        task.m_fCruiseSpeed = 12.25f;
        task.m_iDesiredCarModel = 123;
        task.m_bAsDriver = false;
        task.m_bIsCarSetUp = true;
        const int ctors = g_missionCtorCalls;
        CTask* clone = task.Clone();
        auto* kill = static_cast<
            CTaskComplexCarDriveMissionKillPed*>(clone);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x48);
        CHECK(g_missionCtorCalls == ctors + 1);
        CHECK(g_ctorVehicle == g_vehicle.b);
        CHECK(g_ctorTarget == g_target.b);
        CHECK(g_ctorMission == 54);
        CHECK(g_ctorStyle == 3);
        CHECK(g_ctorCruise == 40.0f);
        CHECK(kill->m_pVehicle == Vehicle());
        CHECK(kill->m_pTargetEntity == Target());
        CHECK(kill->m_iMission == 54);
        CHECK(kill->m_iDrivingStyle == 3);
        CHECK(kill->m_fCruiseSpeed == 40.0f);
        CHECK(kill->m_iDesiredCarModel == -1);
        CHECK(kill->m_bAsDriver);
        CHECK(!kill->m_bIsCarSetUp);
        CHECK(kill->m_origDrivingMode ==
              static_cast<int8>(0xAB));
        CHECK(kill->m_origMission == static_cast<int8>(0xAB));
        CHECK(kill->m_origCruiseSpeed ==
              static_cast<uint8>(0xAB));
        CHECK(kill->GetTaskType() == 729);
        const int dtors = g_missionDtorCalls;
        delete clone;
        CHECK(g_deleteCalls == 1);
        CHECK(g_missionDtorCalls == dtors + 1);
    }

    // Serialize with vehicle + ped target: type, vehicle
    // ref, target type 3, ped ref; fence before each save
    // when enabled; mutated fields are not saved.
    ResetFakes();
    useDataFence = 1;
    {
        CTaskComplexCarDriveMissionKillPed task(Vehicle(),
                                                Target());
        task.m_iMission = 9;
        task.m_fCruiseSpeed = 12.25f;
        task.Serialize();
        CHECK(g_save.size() == 16);
        CHECK(SavedValue<int32>(0) == 729);
        CHECK(SavedValue<int32>(1) == 4242);
        CHECK(SavedValue<int32>(2) == 3);
        CHECK(SavedValue<int32>(3) == 5151);
        CHECK(g_poolRefCalls[0] == 1);
        CHECK(g_poolRefArgs[0] == g_vehicle.b);
        CHECK(g_poolRefCalls[1] == 1);
        CHECK(g_poolRefArgs[1] == g_target.b);
        CHECK(g_poolRefCalls[2] == 0);
        CHECK(g_fenceCalls == 4);
        CHECK(g_serializeErrors == 0);
    }

    // Serialize with null vehicle + null target: -1 and 0
    // saved, no pool-ref helper called at all (quirk vs
    // Mission for the vehicle).
    ResetFakes();
    useDataFence = 0;
    {
        CTaskComplexCarDriveMissionKillPed task(nullptr,
                                                nullptr);
        task.Serialize();
        CHECK(g_save.size() == 12);
        CHECK(SavedValue<int32>(0) == 729);
        CHECK(SavedValue<int32>(1) == -1);
        CHECK(SavedValue<int32>(2) == 0);
        CHECK(g_poolRefCalls[0] == 0 && g_poolRefCalls[1] == 0 &&
              g_poolRefCalls[2] == 0);
        CHECK(g_fenceCalls == 0);
        CHECK(g_serializeErrors == 0);
    }

    // Serialize target types 2 (vehicle) and 4 (object)
    // save their pool refs; any other type saves no ref.
    for (int32 type : {2, 4, 1}) {
        ResetFakes();
        useDataFence = 0;
        Put<uint8>(g_target.b, 0x5A,
                   static_cast<uint8>(0xF8 | type));
        CTaskComplexCarDriveMissionKillPed task(Vehicle(),
                                                Target());
        task.Serialize();
        CHECK(SavedValue<int32>(2) == type);
        if (type == 2) {
            CHECK(g_save.size() == 16);
            CHECK(SavedValue<int32>(3) == 4242);
            CHECK(g_poolRefCalls[0] == 2); // vehicle + target
            CHECK(g_poolRefArgs[0] == g_target.b);
        } else if (type == 4) {
            CHECK(g_save.size() == 16);
            CHECK(SavedValue<int32>(3) == 6262);
            CHECK(g_poolRefCalls[2] == 1);
            CHECK(g_poolRefArgs[2] == g_target.b);
        } else {
            CHECK(g_save.size() == 12);
            CHECK(g_poolRefCalls[0] == 1 &&
                  g_poolRefCalls[1] == 0 &&
                  g_poolRefCalls[2] == 0);
        }
    }

    // Serialize type mismatch (Probe): the wrong type is
    // saved, then ClassSerializeError(729, wrong), and
    // nothing more follows. GetTaskType called 3 times.
    ResetFakes();
    useDataFence = 0;
    {
        Probe probe(Vehicle(), Target());
        probe.type = 999;
        probe.Serialize();
        CHECK(g_save.size() == 4);
        CHECK(SavedValue<int32>(0) == 999);
        CHECK(g_poolRefCalls[0] == 0);
        CHECK(g_serializeErrors == 1);
        CHECK(g_serializeErrorExpected == 729);
        CHECK(g_serializeErrorActual == 999);
        CHECK(probe.typeCalls == 3);
    }
    // Match path through Probe: GetTaskType called twice.
    ResetFakes();
    {
        Probe probe(Vehicle(), Target());
        probe.Serialize();
        CHECK(g_save.size() == 16);
        CHECK(SavedValue<int32>(0) == 729);
        CHECK(probe.typeCalls == 2);
    }

    // CreateTask: vehicle ref and ped target ref resolve
    // through CPools, fixed ctor arguments, alloc 0x48.
    ResetFakes();
    useDataFence = 0;
    {
        AppendLoadValue<int32>(77);
        AppendLoadValue<int32>(3);
        AppendLoadValue<int32>(88);
        CTask* created =
            CTaskComplexCarDriveMissionKillPed::CreateTask();
        auto* kill = static_cast<
            CTaskComplexCarDriveMissionKillPed*>(created);
        CHECK(g_getCalls[1] == 1 && g_getRefs[1] == 77);
        CHECK(g_getCalls[0] == 1 && g_getRefs[0] == 88);
        CHECK(g_getCalls[2] == 0);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x48);
        CHECK(kill->m_pVehicle == Vehicle());
        CHECK(kill->m_pTargetEntity ==
              reinterpret_cast<CEntity*>(g_ped.b));
        CHECK(kill->m_iMission == 54);
        CHECK(kill->m_iDrivingStyle == 3);
        CHECK(kill->m_fCruiseSpeed == 40.0f);
        CHECK(kill->GetTaskType() == 729);
        CHECK(g_loadSizes.size() == 3);
        delete created;
        CHECK(g_deleteCalls == 1);
    }

    // CreateTask target types 2/4 resolve through the
    // vehicle/object pools; other types load no ref and
    // leave the target null; a -1 target ref also leaves
    // it null without a pool lookup.
    for (int32 type : {2, 4, 1, 3}) {
        ResetFakes();
        useDataFence = 0;
        AppendLoadValue<int32>(77);
        AppendLoadValue<int32>(type);
        if (type == 2 || type == 4)
            AppendLoadValue<int32>(55);
        if (type == 3)
            AppendLoadValue<int32>(-1);
        CTask* created =
            CTaskComplexCarDriveMissionKillPed::CreateTask();
        auto* kill = static_cast<
            CTaskComplexCarDriveMissionKillPed*>(created);
        if (type == 2) {
            CHECK(g_getCalls[1] == 2 && g_getRefs[1] == 55);
            CHECK(kill->m_pTargetEntity ==
                  reinterpret_cast<CEntity*>(g_vehicle.b));
            CHECK(g_loadSizes.size() == 3);
        } else if (type == 4) {
            CHECK(g_getCalls[2] == 1 && g_getRefs[2] == 55);
            CHECK(kill->m_pTargetEntity == Target());
            CHECK(g_loadSizes.size() == 3);
        } else if (type == 1) {
            CHECK(g_getCalls[0] == 0 && g_getCalls[2] == 0);
            CHECK(kill->m_pTargetEntity == nullptr);
            CHECK(g_loadSizes.size() == 2);
        } else {
            CHECK(g_getCalls[0] == 0);
            CHECK(kill->m_pTargetEntity == nullptr);
            CHECK(g_loadSizes.size() == 3);
        }
        delete created;
    }

    // CreateTask with refs -1/0: no pool lookup, null
    // vehicle/target. With the data fence on, a 2-byte
    // fence is consumed before each load and UseDataFence
    // is restored.
    ResetFakes();
    useDataFence = 1;
    {
        AppendLoadValue<uint16>(0xBEEF);
        AppendLoadValue<int32>(-1);
        AppendLoadValue<uint16>(0xBEEF);
        AppendLoadValue<int32>(0);
        CTask* created =
            CTaskComplexCarDriveMissionKillPed::CreateTask();
        auto* kill = static_cast<
            CTaskComplexCarDriveMissionKillPed*>(created);
        CHECK(g_getCalls[0] == 0 && g_getCalls[1] == 0 &&
              g_getCalls[2] == 0);
        CHECK(kill->m_pVehicle == nullptr);
        CHECK(kill->m_pTargetEntity == nullptr);
        CHECK(kill->m_iMission == 54);
        CHECK(g_loadSizes.size() == 4);
        CHECK(g_loadSizes[0] == 2 && g_loadSizes[1] == 4 &&
              g_loadSizes[2] == 2 && g_loadSizes[3] == 4);
        CHECK(useDataFence == 1);
        delete created;
    }
    useDataFence = 0;

    if (g_failures == 0)
        std::printf(
            "test_task_complex_car_drive_mission_kill_ped: "
            "all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
