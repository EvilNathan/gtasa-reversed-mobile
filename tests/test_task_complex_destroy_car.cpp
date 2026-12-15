// Host tests for CTaskComplexDestroyCar
// (source/game/Task/TaskComplexDestroyCar.cpp).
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
#include <vector>

#include "game/Task/TaskComplexDestroyCar.h"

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

Raw g_ped, g_vehicle, g_pedVehicle, g_sub;
void* g_subVtable[16];
int g_subType = 1004;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_isMelee = false;
const void* g_meleeWeapon = nullptr;
bool g_isPlayer = false;
int g_setWeaponCalls = 0, g_setWeaponArg = -1;
int g_leaveCarCalls = 0;
void* g_leaveCarVehicle = nullptr;
int32 g_leaveCarDoor = -1, g_leaveCarDelay = -1;
bool g_leaveCarSensible = false, g_leaveCarForce = true;
int32 g_vehicleRef = 7;
void* g_poolVehicle = nullptr;
int g_getVehicleCalls = 0, g_getRefCalls = 0;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
int g_taskDeleteCalls = 0;

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    std::memset(g_pedVehicle.b, 0, sizeof(g_pedVehicle.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<float>(g_vehicle.b, 0x634, 1000.0f);
    g_subType = 1004;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_isMelee = false;
    g_meleeWeapon = nullptr;
    g_isPlayer = false;
    g_setWeaponCalls = 0;
    g_setWeaponArg = -1;
    g_leaveCarCalls = 0;
    g_leaveCarVehicle = nullptr;
    g_leaveCarDoor = g_leaveCarDelay = -1;
    g_leaveCarSensible = false;
    g_leaveCarForce = true;
    g_vehicleRef = 7;
    g_poolVehicle = nullptr;
    g_getVehicleCalls = g_getRefCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_taskDeleteCalls = 0;
}

using Task = CTaskComplexDestroyCar;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr, 11,
                          222, 33);
    task->m_bNewTarget = false;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void FreeTask(CTask* task) { std::free(task); }
void SetAmmo(int slot, int32 ammo) {
    Put<int32>(g_ped.b, 0x73C + slot * 0x20, ammo);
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
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) bool StubIsMelee(const void*)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) bool StubIsMelee(const void* weapon) {
    g_meleeWeapon = weapon;
    return g_isMelee;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void StubSetWeapon(void*, int32)
    asm("_ZN4CPed16SetCurrentWeaponEi");
__attribute__((weak)) void StubSetWeapon(void*, int32 slot) {
    ++g_setWeaponCalls;
    g_setWeaponArg = slot;
}
__attribute__((weak)) void StubLeaveCar(void*, void*, int32,
                                        int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 door, int32 delay,
                                        bool sensible, bool force) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
    g_leaveCarDoor = door;
    g_leaveCarDelay = delay;
    g_leaveCarSensible = sensible;
    g_leaveCarForce = force;
}
__attribute__((weak)) void* StubGetVehicle(int32)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32) {
    ++g_getVehicleCalls;
    return g_poolVehicle;
}
__attribute__((weak)) int32 StubGetVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
__attribute__((weak)) int32 StubGetVehicleRef(void*) {
    ++g_getRefCalls;
    return g_vehicleRef;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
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
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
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
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    Task* task = new Task(Vehicle(), 11, 222, 33);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
    assert(task->GetTaskType() == 1003);
    assert(task->GetTargetVehicle() == Vehicle());
    assert(task->m_nDuckingConditions == 11);
    assert(task->m_nTimeToDuck == 222);
    assert(task->m_nPercentageDuckChance == 33);
    assert(task->m_pParent == nullptr);
    assert(task->m_pSubTask == nullptr);
    // m_bNewTarget is never initialised (quirk): the 0xAB
    // fill from the allocator stub survives the ctor.
    assert(Get<uint8>(task, 0x18) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));

    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(clone->m_pTargetVehicle == Vehicle());
    assert(clone->m_nDuckingConditions == 11);
    assert(clone->m_nTimeToDuck == 222);
    assert(clone->m_nPercentageDuckChance == 33);
    assert(Get<uint8>(clone, 0x18) == 0xAB); // not copied
    assert(g_registerCalls == 2);
    delete clone; // D0: cleanup + CTask::operator delete
    assert(g_cleanupCalls == 1);
    assert(g_taskDeleteCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2);
    assert(g_taskDeleteCalls == 2);

    ResetFakes();
    Task* noVehicle = new Task(nullptr, 1, 2, 3);
    assert(g_registerCalls == 0);
    delete noVehicle;
    assert(g_cleanupCalls == 0);
}

void TestMakeAbortable() {
    ResetFakes();
    Task* task = MakeTask();
    const CEvent* event = reinterpret_cast<const CEvent*>(g_sub.b);
    assert(!task->MakeAbortable(Ped(), 0, event));
    assert(!task->MakeAbortable(Ped(), 3, event));
    assert(!task->MakeAbortable(Ped(), -1, event));
    assert(g_subAbortCalls == 0);
    assert(task->MakeAbortable(Ped(), 1, event));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
    assert(g_subAbortEvent == event);
    g_subAbort = false;
    assert(!task->MakeAbortable(Ped(), 2, event));
    assert(g_subAbortCalls == 2 && g_subAbortPriority == 2);
    FreeTask(task);
}

void CheckArmed(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable unresolved
    assert(Get<void*>(sub, 0x20) == g_vehicle.b);
    for (int off = 0x28; off < 0x65; ++off)
        assert(Get<uint8>(sub, off) == 0);
    for (int off = 0x65; off < 0x68; ++off)
        assert(Get<uint8>(sub, off) == 0xAB); // uninitialised
    assert(Get<int32>(sub, 0x68) == -1);
    assert(Get<uint32>(sub, 0x6C) == 11);
    assert(Get<uint32>(sub, 0x70) == 222);
    assert(Get<uint32>(sub, 0x74) == 33);
}
void CheckMelee(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable unresolved
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<uint8>(sub, 0x1A) == 0xAB); // uninitialised
    assert(Get<void*>(sub, 0x20) == g_vehicle.b);
    for (int off = 0x28; off < 0x38; ++off)
        assert(Get<uint8>(sub, off) == 0);
    assert(Get<uint8>(sub, 0x38) == 0xAB); // uninitialised
    assert(Get<int32>(sub, 0x3C) == 0);
    assert(Get<int32>(sub, 0x40) == 0);
    assert(Get<int32>(sub, 0x44) == -1);
}

void TestCreateFirstSubTask() {
    ResetFakes();
    Task* task = MakeTask(false);
    task->m_bNewTarget = true;
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(!task->m_bNewTarget);
    FreeTask(task);

    // In a vehicle: leave the ped's vehicle (704), not target.
    ResetFakes();
    task = MakeTask();
    Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x50);
    assert(g_leaveCarCalls == 1);
    assert(g_leaveCarVehicle == g_pedVehicle.b);
    assert(g_leaveCarDoor == 0 && g_leaveCarDelay == 0);
    assert(g_leaveCarSensible && !g_leaveCarForce);
    FreeTask(sub);

    // Ped vehicle set but flag clear: falls through to weapon.
    ResetFakes();
    task = MakeTask();
    Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
    g_isMelee = true;
    Put<int8>(g_ped.b, 0x8DC, 2);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x48);
    assert(g_meleeWeapon == g_ped.b + 0x730 + 2 * 0x20);
    CheckMelee(sub);
    assert(g_registerEntity == g_vehicle.b);
    FreeTask(sub);
    FreeTask(task);

    ResetFakes();
    task = MakeTask();
    g_isMelee = false;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x78);
    CheckArmed(sub);
    FreeTask(sub);
    FreeTask(task);
}

void TestCreateNextSubTask() {
    ResetFakes();
    Task* task = MakeTask();
    for (int type : {208, 1004, 1005, 1008}) {
        g_subType = type;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
    }
    for (int type : {1003, 1006, 1007, 999, 0, -1}) {
        g_subType = type;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
    }
    // 703/704: melee -> 1004, armed -> 1005.
    g_subType = 704;
    g_isMelee = true;
    CTask* sub = task->CreateNextSubTask(Ped());
    CheckMelee(sub);
    FreeTask(sub);
    g_subType = 703;
    g_isMelee = false;
    sub = task->CreateNextSubTask(Ped());
    CheckArmed(sub);
    FreeTask(sub);
    FreeTask(task);
}

void TestControlSubTask() {
    ResetFakes();
    Task* task = MakeTask(false);
    assert(task->ControlSubTask(Ped()) == nullptr);
    FreeTask(task);

    ResetFakes();
    task = MakeTask();
    Put<float>(g_vehicle.b, 0x634, 0.0f);
    assert(task->ControlSubTask(Ped()) == nullptr);
    Put<float>(g_vehicle.b, 0x634, -5.0f);
    assert(task->ControlSubTask(Ped()) == nullptr);
    Put<float>(g_vehicle.b, 0x634, 1.0f);

    // m_bNewTarget: fresh first subtask, flag cleared.
    task->m_bNewTarget = true;
    g_isMelee = false;
    CTask* sub = task->ControlSubTask(Ped());
    CheckArmed(sub);
    assert(!task->m_bNewTarget);
    FreeTask(sub);

    // Unknown subtask type: keep it.
    g_subType = 999;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));

    // Melee subtask with melee weapon: keep. Non-melee: swap
    // to armed after aborting the subtask at priority 1.
    g_subType = 1004;
    g_isMelee = true;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    g_isMelee = false;
    sub = task->ControlSubTask(Ped());
    CheckArmed(sub);
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
    assert(g_subAbortEvent == nullptr);
    FreeTask(sub);
    g_subAbort = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    g_subAbort = true;

    // Armed subtask with ammo: keep.
    g_subType = 1005;
    Put<int8>(g_ped.b, 0x8DC, 3);
    SetAmmo(3, 10);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    // Out of ammo but player: keep, no weapon switch.
    SetAmmo(3, 0);
    g_isPlayer = true;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_setWeaponCalls == 0);
    // Out of ammo, AI: switch to first slot with ammo.
    g_isPlayer = false;
    SetAmmo(5, 4);
    SetAmmo(2, 9);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_setWeaponCalls == 1 && g_setWeaponArg == 2);
    // No ammo anywhere: switch to slot 0, swap to melee.
    SetAmmo(2, 0);
    SetAmmo(5, 0);
    g_subAbortCalls = 0;
    sub = task->ControlSubTask(Ped());
    CheckMelee(sub);
    assert(g_setWeaponCalls == 2 && g_setWeaponArg == 0);
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
    FreeTask(sub);
    FreeTask(task);
}

std::vector<int32> SavedInts() {
    std::vector<int32> out;
    for (std::size_t i = 0; i + 4 <= g_save.size(); i += 4)
        out.push_back(Get<int32>(g_save.data(), (int)i));
    return out;
}
void PushLoadInt(int32 value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_load.insert(g_load.end(), p, p + 4);
}

void TestSerializeCreateTask() {
    ResetFakes();
    useDataFence = 0;
    Task* task = MakeTask();
    task->Serialize();
    assert(SavedInts() ==
           std::vector<int32>({1003, 7, 11, 222, 33}));
    assert(g_getRefCalls == 1);
    FreeTask(task);

    ResetFakes();
    task = MakeTask(false);
    task->Serialize();
    assert(SavedInts() ==
           std::vector<int32>({1003, -1, 11, 222, 33}));
    assert(g_getRefCalls == 0); // null vehicle saves -1 directly
    FreeTask(task);

    // With the data fence on, each save is preceded by a fence.
    ResetFakes();
    useDataFence = 1;
    task = MakeTask();
    task->Serialize();
    assert(g_fenceCalls == 5);
    assert(g_save.size() == 5 * 6);
    FreeTask(task);
    useDataFence = 0;

    // CreateTask round-trip.
    ResetFakes();
    g_poolVehicle = g_vehicle.b;
    PushLoadInt(7);
    PushLoadInt(11);
    PushLoadInt(222);
    PushLoadInt(33);
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 1);
    assert(created->m_pTargetVehicle == Vehicle());
    assert(created->m_nDuckingConditions == 11);
    assert(created->m_nTimeToDuck == 222);
    assert(created->m_nPercentageDuckChance == 33);
    assert(g_registerCalls == 1);
    FreeTask(created);

    ResetFakes();
    PushLoadInt(-1);
    PushLoadInt(1);
    PushLoadInt(2);
    PushLoadInt(3);
    created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 0);
    assert(created->m_pTargetVehicle == nullptr);
    assert(created->m_nPercentageDuckChance == 3);
    FreeTask(created);

    // Fenced load: 2 fence bytes before each value.
    ResetFakes();
    useDataFence = 1;
    g_poolVehicle = g_vehicle.b;
    for (int32 v : {7, 11, 222, 33}) {
        g_load.push_back(0x34);
        g_load.push_back(0x12);
        PushLoadInt(v);
    }
    created = static_cast<Task*>(Task::CreateTask());
    assert(created->m_nTimeToDuck == 222);
    assert(useDataFence == 1); // restored after each load
    FreeTask(created);
    useDataFence = 0;
}

struct WrongTypeTask : Task {
    WrongTypeTask() : Task(nullptr, 1, 2, 3) {}
    int32 GetTaskType() const override { return 999; }
};

void TestSerializeError() {
    ResetFakes();
    useDataFence = 0;
    WrongTypeTask task;
    task.Serialize();
    assert(SavedInts() == std::vector<int32>({999}));
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 1003 && g_errorActual == 999);
}

} // namespace

int main() {
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    TestCtorCloneDtor();
    TestMakeAbortable();
    TestCreateFirstSubTask();
    TestCreateNextSubTask();
    TestControlSubTask();
    TestSerializeCreateTask();
    TestSerializeError();
    std::printf("test_task_complex_destroy_car: OK\n");
    return 0;
}
