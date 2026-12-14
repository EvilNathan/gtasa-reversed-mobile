// Host tests for CTaskComplexShuffleSeats
// (source/game/Task/TaskComplexShuffleSeats.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here. No libc/libm/std:: stubs (malloc/free and the global
// new/delete are the real ones). The base-class typeinfo is
// provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexShuffleSeats.h"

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

Raw g_ped, g_vehicle, g_sub, g_matrix, g_other;
void* g_subVtable[16];
int g_subType = 808;
int g_subTypeCalls = 0;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
void* g_subAbortPed = nullptr;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

struct Call {
    const char* name;
    void* self;
    void* vehicle;
    int32 a;
    int32 b;
    void* lineUp;
    float vec[3];
};
std::vector<Call> g_calls;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
bool g_vehicleHealthy = true, g_pedHealthy = true;
int g_vehicleHealthyCalls = 0, g_pedHealthyCalls = 0;
int32 g_computeDoor = 9;
int g_computeDoorCalls = 0;
void* g_computeDoorVehicle = nullptr;
int32 g_passengerIndex = 0;
int g_passengerIndexCalls = 0;
int32 g_passengerIndexDoor = -1;
float g_doorPos[3] = {10.0f, 20.0f, 30.0f};
int g_doorPosCalls = 0;
int32 g_doorPosDoor = -1;
int g_lineUpDtorCalls = 0;
int32 g_vehicleRef = 42;
int g_vehicleRefCalls = 0;
std::vector<uint8> g_save;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

void Record(const char* name, void* self, void* vehicle, int32 a,
            int32 b = 0, void* lineUp = nullptr,
            const float* vec = nullptr) {
    Call c{name, self, vehicle, a, b, lineUp, {0, 0, 0}};
    if (vec)
        std::memcpy(c.vec, vec, sizeof(c.vec));
    g_calls.push_back(c);
}
const Call* FindCall(const char* name) {
    for (const Call& c : g_calls)
        if (std::strcmp(c.name, name) == 0)
            return &c;
    return nullptr;
}
int CountCalls(const char* name) {
    int n = 0;
    for (const Call& c : g_calls)
        if (std::strcmp(c.name, name) == 0)
            ++n;
    return n;
}

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_other.b, 0, sizeof(g_other.b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    g_subType = 808;
    g_subTypeCalls = 0;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = nullptr;
    g_subAbortEvent = nullptr;
    g_calls.clear();
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_vehicleHealthy = g_pedHealthy = true;
    g_vehicleHealthyCalls = g_pedHealthyCalls = 0;
    g_computeDoor = 9;
    g_computeDoorCalls = 0;
    g_computeDoorVehicle = nullptr;
    g_passengerIndex = 0;
    g_passengerIndexCalls = 0;
    g_passengerIndexDoor = -1;
    g_doorPos[0] = 10.0f;
    g_doorPos[1] = 20.0f;
    g_doorPos[2] = 30.0f;
    g_doorPosCalls = 0;
    g_doorPosDoor = -1;
    g_lineUpDtorCalls = 0;
    g_vehicleRef = 42;
    g_vehicleRefCalls = 0;
    g_save.clear();
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = -1;
}

using Task = CTaskComplexShuffleSeats;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void Destroy(Task* task) {
    // Fake line-up pointers are not heap objects here; the
    // dtor path itself is exercised separately.
    task->m_pTaskUtilityLineUpPedWithCar = nullptr;
    delete task;
}
void SeatPed(int offset) {
    Put<void*>(g_vehicle.b, offset, g_ped.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    ++g_cleanupCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubRemovePassenger(void*, void*)
    asm("_ZN8CVehicle15RemovePassengerEP4CPed");
__attribute__((weak)) void StubRemovePassenger(void* vehicle,
                                               void* ped) {
    Record("RemovePassenger", ped, vehicle, 0);
}
__attribute__((weak)) void StubRemoveDriver(void*, bool)
    asm("_ZN8CVehicle12RemoveDriverEb");
__attribute__((weak)) void StubRemoveDriver(void* vehicle, bool b) {
    Record("RemoveDriver", nullptr, vehicle, b ? 1 : 0);
}
__attribute__((weak)) int32 StubComputeDoor(const void*, const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
__attribute__((weak)) int32 StubComputeDoor(const void* vehicle,
                                            const void*) {
    ++g_computeDoorCalls;
    g_computeDoorVehicle = const_cast<void*>(vehicle);
    return g_computeDoor;
}
__attribute__((weak)) int32 StubPassengerIndex(const void*, int32)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoorERK8CVehiclei");
__attribute__((weak)) int32 StubPassengerIndex(const void*,
                                               int32 door) {
    ++g_passengerIndexCalls;
    g_passengerIndexDoor = door;
    return g_passengerIndex;
}
__attribute__((weak)) bool StubVehicleHealthy(const void*)
    asm("_ZN13CCarEnterExit16IsVehicleHealthyERK8CVehicle");
__attribute__((weak)) bool StubVehicleHealthy(const void*) {
    ++g_vehicleHealthyCalls;
    return g_vehicleHealthy;
}
__attribute__((weak)) bool StubPedHealthy(const void*)
    asm("_ZN13CCarEnterExit12IsPedHealthyERK4CPed");
__attribute__((weak)) bool StubPedHealthy(const void*) {
    ++g_pedHealthyCalls;
    return g_pedHealthy;
}
struct StubVec3 {
    float x, y, z;
};
__attribute__((weak)) StubVec3 StubDoorPos(const void*, int32)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");
__attribute__((weak)) StubVec3 StubDoorPos(const void*, int32 door) {
    ++g_doorPosCalls;
    g_doorPosDoor = door;
    return {g_doorPos[0], g_doorPos[1], g_doorPos[2]};
}
__attribute__((weak)) void StubSave(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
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
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void* StubGetSubTask(const void* self)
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
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) {
    ++g_vehicleRefCalls;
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
    g_errorExpected = expected;
    g_errorActual = actual;
}
void StubCarShuffle(void* s, void* v, int32 d, void* l)
    asm("_ZN21CTaskSimpleCarShuffleC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void StubCarShuffle(void* s, void* v, int32 d, void* l) {
    Record("CarShuffle", s, v, d, 0, l);
}
void StubSetPedInAsDriver(void* s, void* v, void* l)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCar");
void StubSetPedInAsDriver(void* s, void* v, void* l) {
    Record("SetPedInAsDriver", s, v, 0, 0, l);
}
void StubSetPedInAsPassenger(void* s, void* v, int32 d, void* l)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void StubSetPedInAsPassenger(void* s, void* v, int32 d, void* l) {
    Record("SetPedInAsPassenger", s, v, d, 0, l);
}
void StubSetPedOut(void* s, void* v, int32 d, bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void StubSetPedOut(void* s, void* v, int32 d, bool sensible) {
    Record("SetPedOut", s, v, d, sensible ? 1 : 0);
}
void StubLineUpCtor(void* s, const void* vec, int32 a, int32 b,
                    int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void StubLineUpCtor(void* s, const void* vec, int32 a, int32 b,
                    int32 door) {
    Record("LineUp", s, nullptr, a, b, nullptr,
           static_cast<const float*>(vec));
    g_calls.back().lineUp =
        reinterpret_cast<void*>(static_cast<intptr_t>(door));
}
void StubLineUpDtor(void*)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
void StubLineUpDtor(void*) { ++g_lineUpDtorCalls; }
} // extern "C"

namespace {
struct BadTask : Task {
    BadTask() : Task(Vehicle()) {}
    int32 GetTaskType() const override { return 999; }
};

void TestCtorDtorClone() {
    ResetFakes();
    Task* task = MakeTask();
    assert(g_complexCtorCalls == 1);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_pTaskUtilityLineUpPedWithCar == nullptr);
    assert(!task->m_bIsAborting);
    // Doors/vector left as the allocation contained (0xAB).
    assert(task->m_iStartDoor ==
           static_cast<int32>(0xABABABAB));
    assert(task->m_iDestinationDoor ==
           static_cast<int32>(0xABABABAB));
    assert(Get<uint32>(task, 0x28) == 0xABABABAB);
    assert(task->GetTaskType() == 720);

    task->m_iStartDoor = 8;
    task->m_iDestinationDoor = 10;
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x48);
    assert(g_registerCalls == 2);
    Task* cloned = static_cast<Task*>(clone);
    assert(cloned->m_pTargetVehicle == Vehicle());
    assert(cloned->m_pTaskUtilityLineUpPedWithCar == nullptr);
    assert(!cloned->m_bIsAborting);
    // Clone does not copy the doors.
    assert(cloned->m_iStartDoor ==
           static_cast<int32>(0xABABABAB));
    Destroy(cloned);

    // Dtor: cleanup + line-up dtor/delete + base dtor.
    task->m_pTaskUtilityLineUpPedWithCar =
        static_cast<CTaskUtilityLineUpPedWithCar*>(
            ::operator new(0x1C));
    delete task;
    assert(g_cleanupCalls == 2); // clone + task
    assert(g_lineUpDtorCalls == 1);
    assert(g_complexDtorCalls == 2); // clone + task

    // Null vehicle: no register/cleanup.
    ResetFakes();
    Task* empty = MakeTask(false);
    assert(g_registerCalls == 0);
    delete empty;
    assert(g_cleanupCalls == 0);
    assert(g_lineUpDtorCalls == 0);
}

void TestMakeAbortable() {
    ResetFakes();
    Task* task = MakeTask();
    assert(!task->MakeAbortable(Ped(), 1, nullptr));
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(g_subAbortCalls == 0);
    g_subAbort = false;
    assert(!task->MakeAbortable(Ped(), 2, nullptr));
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPed == g_ped.b);
    assert(g_subAbortPriority == 2);
    Destroy(task);
}

void TestCreateSubTask() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_iStartDoor = 8;
    task->m_iDestinationDoor = 11;
    task->m_pTaskUtilityLineUpPedWithCar =
        reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(g_other.b);

    CTask* sub = task->CreateSubTask(808, Ped());
    assert(sub && g_allocSizes.back() == 0x38);
    const Call* c = FindCall("CarShuffle");
    assert(c && c->self == sub && c->vehicle == g_vehicle.b &&
           c->a == 8 && c->lineUp == g_other.b);
    std::free(sub);

    for (int32 type : {809, 810, 813, 814, 815, 0, 999})
        assert(task->CreateSubTask(type, Ped()) == nullptr);

    // 811, ped is driver: RemoveDriver(true).
    SeatPed(0x5A0);
    sub = task->CreateSubTask(811, Ped());
    assert(sub && g_allocSizes.back() == 0x40);
    c = FindCall("RemoveDriver");
    assert(c && c->vehicle == g_vehicle.b && c->a == 1);
    assert(CountCalls("RemovePassenger") == 0);
    c = FindCall("SetPedInAsPassenger");
    assert(c && c->a == 11 && c->lineUp == g_other.b);
    std::free(sub);

    // 811, ped is not driver: RemovePassenger.
    ResetFakes();
    task->m_iStartDoor = 8;
    task->m_iDestinationDoor = 11;
    task->m_pTaskUtilityLineUpPedWithCar =
        reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(g_other.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_other.b);
    sub = task->CreateSubTask(811, Ped());
    assert(CountCalls("RemoveDriver") == 0);
    c = FindCall("RemovePassenger");
    assert(c && c->self == g_ped.b && c->vehicle == g_vehicle.b);
    std::free(sub);

    // 812: RemovePassenger + SetPedInAsDriver.
    ResetFakes();
    task->m_pTaskUtilityLineUpPedWithCar =
        reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(g_other.b);
    sub = task->CreateSubTask(812, Ped());
    assert(sub && g_allocSizes.back() == 0x38);
    assert(CountCalls("RemovePassenger") == 1);
    c = FindCall("SetPedInAsDriver");
    assert(c && c->vehicle == g_vehicle.b &&
           c->lineUp == g_other.b);
    std::free(sub);

    // 816: SetPedOut from the ped's vehicle.
    ResetFakes();
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    sub = task->CreateSubTask(816, Ped());
    assert(sub && g_allocSizes.back() == 0x28);
    assert(g_computeDoorCalls == 1);
    assert(g_computeDoorVehicle == g_vehicle.b);
    c = FindCall("SetPedOut");
    assert(c && c->vehicle == g_vehicle.b && c->a == 9 &&
           c->b == 1);
    std::free(sub);

    // 1302: finish flag, unless already in vehicle / null ped.
    ResetFakes();
    Put<uint64>(g_ped.b, 0x28, 0x10);
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(Get<uint64>(g_ped.b, 0x28) == 0x11);
    Put<uint64>(g_ped.b, 0x28, 0x10);
    Put<uint8>(g_ped.b, 0x585, 0x1);
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(Get<uint64>(g_ped.b, 0x28) == 0x10);
    assert(task->CreateSubTask(1302, nullptr) == nullptr);
    Destroy(task);
}

void TestCreateNextAborting() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_bIsAborting = true;
    for (int32 type : {808, 811, 812}) {
        ResetFakes();
        task->m_bIsAborting = true;
        g_subType = type;
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub && FindCall("SetPedOut"));
        std::free(sub);
    }
    for (int32 type : {816, 200}) {
        ResetFakes();
        task->m_bIsAborting = true;
        g_subType = type;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Get<uint64>(g_ped.b, 0x28) == 0x1);
    }
    for (int32 type : {809, 810, 813, 814, 815, 999}) {
        ResetFakes();
        task->m_bIsAborting = true;
        g_subType = type;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Get<uint64>(g_ped.b, 0x28) == 0);
        assert(g_calls.empty());
    }
    Destroy(task);
}

void TestCreateNextNormal() {
    ResetFakes();
    Task* task = MakeTask();

    // 808 start 8 -> dest 10, driver seat taken: finish.
    task->m_iStartDoor = 8;
    g_subType = 808;
    Put<void*>(g_vehicle.b, 0x5A0, g_other.b);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->m_iDestinationDoor == 10);
    assert(Get<uint64>(g_ped.b, 0x28) == 0x1);
    assert(g_calls.empty());

    // 808 start 8 -> dest 10, driver seat free: set in.
    ResetFakes();
    task->m_iStartDoor = 8;
    g_subType = 808;
    CTask* sub = task->CreateNextSubTask(Ped());
    assert(sub && FindCall("SetPedInAsDriver"));
    assert(CountCalls("RemovePassenger") == 1);
    std::free(sub);

    // Opposite-door mapping for the other start doors, with
    // the destination passenger seat occupied -> finish.
    const int32 starts[3] = {9, 10, 11};
    const int32 dests[3] = {11, 8, 9};
    for (int i = 0; i < 3; ++i) {
        ResetFakes();
        task->m_iStartDoor = starts[i];
        g_subType = 808;
        g_passengerIndex = 1;
        Put<void*>(g_vehicle.b, 0x5B0, g_other.b);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(task->m_iDestinationDoor == dests[i]);
        assert(g_passengerIndexDoor == dests[i]);
        assert(Get<uint64>(g_ped.b, 0x28) == 0x1);
    }

    // Destination passenger seat free -> 811 path.
    ResetFakes();
    task->m_iStartDoor = 9;
    g_subType = 808;
    g_passengerIndex = 0;
    sub = task->CreateNextSubTask(Ped());
    assert(sub);
    const Call* c = FindCall("SetPedInAsPassenger");
    assert(c && c->a == 11);
    assert(CountCalls("RemovePassenger") == 1);
    std::free(sub);

    // Start door outside 8..11: destination kept as-is.
    ResetFakes();
    task->m_iStartDoor = 99;
    task->m_iDestinationDoor = 10;
    g_subType = 808;
    sub = task->CreateNextSubTask(Ped());
    assert(sub && FindCall("SetPedInAsDriver"));
    assert(task->m_iDestinationDoor == 10);
    std::free(sub);

    for (int32 type : {811, 812, 816, 200}) {
        ResetFakes();
        g_subType = type;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Get<uint64>(g_ped.b, 0x28) == 0x1);
    }
    for (int32 type : {809, 810, 813, 814, 815, 999}) {
        ResetFakes();
        g_subType = type;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Get<uint64>(g_ped.b, 0x28) == 0);
    }
    Destroy(task);
}

void TestLineUpAndFirst() {
    ResetFakes();
    Task* task = MakeTask();
    // Seat -> start door.
    const int offsets[4] = {0x5A0, 0x5A8, 0x5B0, -1};
    const int32 doors[4] = {10, 8, 9, 11};
    for (int i = 0; i < 4; ++i) {
        ResetFakes();
        if (offsets[i] >= 0)
            SeatPed(offsets[i]);
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_matrix.b, 0x30, 1.0f);
        Put<float>(g_matrix.b, 0x34, 2.0f);
        Put<float>(g_matrix.b, 0x38, 3.0f);
        task->CreateTaskUtilityLineUpPedWithCar(Ped());
        assert(task->m_iStartDoor == doors[i]);
        assert(g_doorPosDoor == doors[i]);
        assert(task->m_pTaskUtilityLineUpPedWithCar != nullptr);
        const Call* c = FindCall("LineUp");
        assert(c && c->a == 600 && c->b == 0);
        assert(reinterpret_cast<intptr_t>(c->lineUp) == doors[i]);
        assert(c->vec[0] == 9.0f && c->vec[1] == 18.0f &&
               c->vec[2] == 27.0f);
        ::operator delete(task->m_pTaskUtilityLineUpPedWithCar);
        task->m_pTaskUtilityLineUpPedWithCar = nullptr;
    }
    // No matrix: ped position at ped+0x08. Second call leaks
    // the first utility (dtor not called).
    ResetFakes();
    SeatPed(0x5A0);
    Put<float>(g_ped.b, 0x8, 4.0f);
    Put<float>(g_ped.b, 0xC, 5.0f);
    Put<float>(g_ped.b, 0x10, 6.0f);
    task->CreateTaskUtilityLineUpPedWithCar(Ped());
    void* first = task->m_pTaskUtilityLineUpPedWithCar;
    const Call* c = FindCall("LineUp");
    assert(c->vec[0] == 6.0f && c->vec[1] == 15.0f &&
           c->vec[2] == 24.0f);
    task->CreateTaskUtilityLineUpPedWithCar(Ped());
    assert(task->m_pTaskUtilityLineUpPedWithCar != first);
    assert(g_lineUpDtorCalls == 0);
    ::operator delete(first);
    ::operator delete(task->m_pTaskUtilityLineUpPedWithCar);
    task->m_pTaskUtilityLineUpPedWithCar = nullptr;

    // CreateFirstSubTask health gates.
    ResetFakes();
    g_vehicleHealthy = false;
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_pedHealthyCalls == 0);
    ResetFakes();
    g_pedHealthy = false;
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_calls.empty());
    ResetFakes();
    SeatPed(0x5A8);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(sub && g_allocSizes.back() == 0x38);
    c = FindCall("CarShuffle");
    assert(c && c->a == 8 &&
           c->lineUp == task->m_pTaskUtilityLineUpPedWithCar);
    std::free(sub);
    ::operator delete(task->m_pTaskUtilityLineUpPedWithCar);
    task->m_pTaskUtilityLineUpPedWithCar = nullptr;
    Destroy(task);

    ResetFakes();
    Task* empty = MakeTask(false);
    assert(empty->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_vehicleHealthyCalls == 0);
    Destroy(empty);
}

void TestControl() {
    ResetFakes();
    Task* task = MakeTask();
    CTask* sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subTypeCalls == 1); // result discarded
    assert(g_subAbortCalls == 0);
    assert(!task->m_bIsAborting);

    ResetFakes();
    g_pedHealthy = false;
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_bIsAborting);
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPed == g_ped.b);
    assert(g_subAbortPriority == 0);
    assert(g_subAbortEvent == nullptr);
    Destroy(task);

    ResetFakes();
    Task* empty = MakeTask(false);
    sub = empty->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(empty->m_bIsAborting);
    assert(g_vehicleHealthyCalls == 0);
    assert(g_subAbortCalls == 1);
    Destroy(empty);
}

void TestSerialize() {
    ResetFakes();
    useDataFence = 0;
    Task* task = MakeTask();
    task->Serialize();
    assert(g_save.size() == 8);
    assert(Get<int32>(g_save.data(), 0) == 720);
    assert(Get<int32>(g_save.data(), 4) == 42);
    assert(g_vehicleRefCalls == 1);
    assert(g_fenceCalls == 0);
    Destroy(task);

    ResetFakes();
    useDataFence = 1;
    Task* empty = MakeTask(false);
    empty->Serialize();
    // Fence before each value; null vehicle saves -1 and
    // GettPoolVehicleRef is not called.
    assert(g_fenceCalls == 2);
    assert(g_save.size() == 12);
    assert(Get<int32>(g_save.data(), 2) == 720);
    assert(Get<int32>(g_save.data(), 8) == -1);
    assert(g_vehicleRefCalls == 0);
    Destroy(empty);
    useDataFence = 0;

    ResetFakes();
    BadTask bad;
    bad.Serialize();
    assert(g_save.size() == 4);
    assert(Get<int32>(g_save.data(), 0) == 999);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 720 && g_errorActual == 999);
    assert(g_vehicleRefCalls == 0);
    bad.m_pTaskUtilityLineUpPedWithCar = nullptr;
}
} // namespace

int main() {
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] =
        reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] =
        reinterpret_cast<void*>(&FakeSubAbort);
    TestCtorDtorClone();
    TestMakeAbortable();
    TestCreateSubTask();
    TestCreateNextAborting();
    TestCreateNextNormal();
    TestLineUpAndFirst();
    TestControl();
    TestSerialize();
    std::printf("test_task_complex_shuffle_seats: OK\n");
    return 0;
}
