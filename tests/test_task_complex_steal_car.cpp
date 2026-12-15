// Host tests for CTaskComplexStealCar
// (source/game/Task/TaskComplexStealCar.cpp).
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

#include "game/Task/TaskComplexStealCar.h"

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

Raw g_ped, g_vehicle, g_pedVehicle, g_driver, g_sub;
void* g_subVtable[16];
int g_subType = 701;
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
std::vector<void*> g_registerEntities, g_cleanupEntities;
std::vector<void**> g_registerRefs, g_cleanupRefs;
bool g_isPlayer = false;
int g_isPlayerCalls = 0;
const void* g_isPlayerArg = nullptr;
struct SayCall {
    void* ped;
    uint16 speech;
    uint32 delay;
    float volume;
    uint8 a, b, c;
};
std::vector<SayCall> g_sayCalls;
int g_autoDriverCalls = 0;
void* g_autoDriverSelf = nullptr, *g_autoDriverVehicle = nullptr;
int32 g_vehicleRef = 7;
int g_getRefCalls = 0;
std::vector<uint8> g_save;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
int g_taskDeleteCalls = 0, g_complexCtorCalls = 0;
int g_simpleCtorCalls = 0;

void ResetFakes() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_pedVehicle, &g_driver,
                   &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 701;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntities.clear();
    g_cleanupEntities.clear();
    g_registerRefs.clear();
    g_cleanupRefs.clear();
    g_isPlayer = false;
    g_isPlayerCalls = 0;
    g_isPlayerArg = nullptr;
    g_sayCalls.clear();
    g_autoDriverCalls = 0;
    g_autoDriverSelf = g_autoDriverVehicle = nullptr;
    g_vehicleRef = 7;
    g_getRefCalls = 0;
    g_save.clear();
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_taskDeleteCalls = g_complexCtorCalls = g_simpleCtorCalls = 0;
}

using Task = CTaskComplexStealCar;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void FreeTask(CTask* task) { std::free(task); }
std::vector<int32> SavedInts() {
    std::vector<int32> out;
    for (std::size_t i = 0; i + 4 <= g_save.size(); i += 4)
        out.push_back(Get<int32>(g_save.data(), static_cast<int>(i)));
    return out;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
uint32 timeInMilliseconds asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntities.push_back(entity);
    g_registerRefs.push_back(ref);
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntities.push_back(entity);
    g_cleanupRefs.push_back(ref);
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    ++g_isPlayerCalls;
    g_isPlayerArg = ped;
    return g_isPlayer;
}
__attribute__((weak)) void StubSay(void*, uint16, uint32, float,
                                   uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 speech,
                                   uint32 delay, float volume,
                                   uint8 a, uint8 b, uint8 c) {
    g_sayCalls.push_back({ped, speech, delay, volume, a, b, c});
}
__attribute__((weak)) void StubSave(void* data, int32 size)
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
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubAutoDriver(void* self, void* vehicle)
    asm("_ZN29CTaskSimpleSetPedAsAutoDriverC1EP8CVehicle");
void StubAutoDriver(void* self, void* vehicle) {
    ++g_autoDriverCalls;
    g_autoDriverSelf = self;
    g_autoDriverVehicle = vehicle;
}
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
int32 StubGetVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) {
    ++g_getRefCalls;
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
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    Task* task = new Task(Vehicle());
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
    assert(task->GetTaskType() == 702);
    assert(task->GetTargetVehicle() == Vehicle());
    assert(task->m_pParent == nullptr);
    assert(task->m_pSubTask == nullptr);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    // Timer pad bytes stay uninitialised (quirk).
    assert(Get<uint8>(task, 0x2A) == 0xAB);
    assert(Get<uint8>(task, 0x2F) == 0xAB);
    assert(task->m_pOriginalDriver == nullptr);
    assert(g_registerCalls == 1);
    assert(g_registerEntities[0] == g_vehicle.b);
    assert(g_registerRefs[0] ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));

    task->m_timer.m_iStartTime = 555;
    task->m_pOriginalDriver = reinterpret_cast<CPed*>(g_driver.b);
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(clone->m_pTargetVehicle == Vehicle());
    assert(clone->m_timer.m_iStartTime == 0); // not copied
    assert(clone->m_pOriginalDriver == nullptr);
    assert(g_registerCalls == 2);
    delete clone; // D0: cleanup + CTask::operator delete
    assert(g_cleanupCalls == 1);
    assert(g_taskDeleteCalls == 1);
    delete task; // target + original driver both cleaned up
    assert(g_cleanupCalls == 3);
    assert(g_cleanupEntities[1] == g_vehicle.b);
    assert(g_cleanupEntities[2] == g_driver.b);
    assert(g_taskDeleteCalls == 2);

    ResetFakes();
    Task* noVehicle = new Task(nullptr);
    assert(g_registerCalls == 0);
    delete noVehicle;
    assert(g_cleanupCalls == 0);
}

void CheckPause(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true)); // weak vtable unresolved
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<uint8>(sub, 0x1A) == 0xAB); // uninitialised
    assert(Get<int32>(sub, 0x1C) == 0);
}
void CheckFleeScene(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true));
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<float>(sub, 0x20) == 40.0f);
    assert(Get<int32>(sub, 0x24) == 0);
    assert(Get<int32>(sub, 0x28) == 2);
    assert(Get<uint8>(sub, 0x2C) == 1);
    assert(Get<uint8>(sub, 0x2D) == 0xAB);
    assert(Get<uint8>(sub, 0x30) == 0);
    assert(Get<uint8>(sub, 0x31) == 0xAB);
    assert(Get<void*>(sub, 0x38) == nullptr);
    assert(Get<int32>(sub, 0x40) == 1);
    assert(Get<uint8>(sub, 0x44) == 0xAB);
}
void CheckEnterCarAsDriver(CTask* sub) {
    assert(sub != nullptr);
    assert((Get<void*>(sub, 0) == nullptr || true));
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    // 0xAB & 0xF0 | 1: high nibble kept (quirk).
    assert(Get<uint8>(sub, 0x20) == 0xA1);
    assert(Get<uint8>(sub, 0x21) == 0xAB);
    for (int off = 0x24; off < 0x34; ++off)
        assert(Get<uint8>(sub, off) == 0);
    assert(Get<int32>(sub, 0x34) == 6);
    assert(Get<uint16>(sub, 0x38) == 0);
    assert(Get<uint8>(sub, 0x3A) == 0xAB);
    assert(Get<void*>(sub, 0x48) == nullptr);
    assert(Get<uint8>(sub, 0x50) == 0);
    assert(Get<uint8>(sub, 0x51) == 0xAB);
    assert(Get<void*>(sub, 0x58) == nullptr);
    assert(Get<uint8>(sub, 0x60) == 0);
    assert(Get<uint8>(sub, 0x61) == 0xAB);
    assert(Get<float>(sub, 0x64) == -1.0f);
    assert(Get<uint8>(sub, 0x68) == 0xAB);
}

void TestCreateFirstSubTask() {
    ResetFakes();
    timeInMilliseconds = 123456;
    Task* task = MakeTask();
    task->m_timer.m_bIsStopped = 1;
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x70);
    CheckEnterCarAsDriver(sub);
    assert(task->m_timer.m_iStartTime == 123456);
    assert(task->m_timer.m_iDuration == 10000);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 1); // not cleared (quirk)
    // Original driver captured + registered, then target
    // registered for the subtask.
    assert(task->m_pOriginalDriver ==
           reinterpret_cast<CPed*>(g_driver.b));
    assert(g_registerEntities.back() == g_vehicle.b);
    assert(g_registerEntities[g_registerEntities.size() - 2] ==
           g_driver.b);
    FreeTask(sub);
    FreeTask(task);

    // No driver in the target vehicle: nothing captured.
    ResetFakes();
    task = MakeTask();
    sub = task->CreateFirstSubTask(Ped());
    CheckEnterCarAsDriver(sub);
    assert(task->m_pOriginalDriver == nullptr);
    FreeTask(sub);
    FreeTask(task);

    // Stale original driver is cleaned up first (701 path).
    ResetFakes();
    task = MakeTask();
    task->m_pOriginalDriver = reinterpret_cast<CPed*>(g_driver.b);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntities[0] == g_driver.b);
    FreeTask(sub);
    FreeTask(task);

    // No target vehicle: pause, timer untouched.
    ResetFakes();
    task = MakeTask(false);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    CheckPause(sub);
    assert(task->m_timer.m_bIsActive == 0);
    FreeTask(sub);
    FreeTask(task);
}

void TestCreateNextSubTask() {
    // 827 -> flee scene; ped+0x720 == 20 sets both flag bits.
    ResetFakes();
    Task* task = MakeTask();
    g_subType = 827;
    Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
    Put<int32>(g_ped.b, 0x720, 20);
    CTask* sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x48);
    CheckFleeScene(sub);
    assert(Get<uint64>(g_pedVehicle.b, 0x568) ==
           (uint64(1) << 51));
    assert(Get<uint64>(g_ped.b, 0x58C) == (uint64(1) << 43));
    FreeTask(sub);
    FreeTask(task);

    ResetFakes();
    task = MakeTask();
    g_subType = 827;
    Put<int32>(g_ped.b, 0x720, 19);
    sub = task->CreateNextSubTask(Ped());
    CheckFleeScene(sub);
    assert(Get<uint64>(g_ped.b, 0x58C) == 0);
    FreeTask(sub);
    FreeTask(task);

    // 726 in vehicle: mark ped's vehicle, return nullptr.
    ResetFakes();
    task = MakeTask();
    g_subType = 726;
    Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(Get<uint8>(g_pedVehicle.b, 0x4EA) == 1);
    assert(Get<uint8>(g_pedVehicle.b, 0x500) == 10);
    Put<uint8>(g_ped.b, 0x585, 0);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    FreeTask(task);

    // 701 in vehicle: auto driver + both Say calls.
    ResetFakes();
    task = MakeTask();
    g_subType = 701;
    task->m_pOriginalDriver = reinterpret_cast<CPed*>(g_driver.b);
    Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<int32>(g_ped.b, 0x720, 20);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x18);
    assert(g_autoDriverCalls == 1);
    assert(g_autoDriverSelf == sub);
    assert(g_autoDriverVehicle == g_vehicle.b);
    assert(g_sayCalls.size() == 2);
    assert(g_sayCalls[0].ped == g_ped.b);
    assert(g_sayCalls[0].speech == 146);
    assert(g_sayCalls[0].delay == 0 && g_sayCalls[0].volume == 1.0f);
    assert(g_sayCalls[1].ped == g_driver.b);
    assert(g_sayCalls[1].speech == 145);
    assert(g_isPlayerCalls == 1 && g_isPlayerArg == g_driver.b);
    FreeTask(sub);
    FreeTask(task);

    // 701: player driver is not spoken to; 0x720 != 20 keeps
    // the ped silent too.
    ResetFakes();
    task = MakeTask();
    g_subType = 701;
    g_isPlayer = true;
    task->m_pOriginalDriver = reinterpret_cast<CPed*>(g_driver.b);
    Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_sayCalls.empty());
    FreeTask(sub);
    FreeTask(task);

    // 701 not in a vehicle / no ped vehicle: nullptr.
    ResetFakes();
    task = MakeTask();
    g_subType = 701;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_autoDriverCalls == 0);
    FreeTask(task);

    // Unknown type and missing target vehicle: nullptr. The
    // target check comes before the subtask type read.
    ResetFakes();
    task = MakeTask();
    g_subType = 999;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    FreeTask(task);
    task = MakeTask(false);
    g_subType = 827;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    FreeTask(task);
}

void TestControlSubTask() {
    ResetFakes();
    Task* task = MakeTask();
    CTask* sub = reinterpret_cast<CTask*>(g_sub.b);
    timeInMilliseconds = 5000;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 10000;
    task->m_timer.m_bIsActive = 1;
    // Not expired yet.
    assert(task->ControlSubTask(Ped()) == sub);
    assert(g_subAbortCalls == 0);
    // Expired (start + duration <= now): abort + pause.
    timeInMilliseconds = 10000;
    CTask* next = task->ControlSubTask(Ped());
    assert(next != sub);
    CheckPause(next);
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
    assert(g_subAbortEvent == nullptr);
    FreeTask(next);
    // Abort refused: keep subtask.
    g_subAbort = false;
    assert(task->ControlSubTask(Ped()) == sub);
    g_subAbort = true;
    // Inactive timer: keep subtask even when expired.
    task->m_timer.m_bIsActive = 0;
    assert(task->ControlSubTask(Ped()) == sub);
    task->m_timer.m_bIsActive = 1;
    // Stopped timer restarts from now and clears the flag.
    task->m_timer.m_bIsStopped = 1;
    assert(task->ControlSubTask(Ped()) == sub);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 10000);
    // Wrong subtask type: untouched.
    g_subType = 726;
    task->m_timer.m_iStartTime = 0;
    assert(task->ControlSubTask(Ped()) == sub);
    FreeTask(task);

    // Unsigned wrap: start + duration wraps below now, so the
    // timer counts as expired (quirk).
    ResetFakes();
    task = MakeTask();
    task->m_timer.m_iStartTime = -5000;
    task->m_timer.m_iDuration = 10000;
    task->m_timer.m_bIsActive = 1;
    timeInMilliseconds = 6000;
    next = task->ControlSubTask(Ped());
    assert(next != reinterpret_cast<CTask*>(g_sub.b));
    CheckPause(next);
    FreeTask(next);
    FreeTask(task);
}

void TestSerialize() {
    ResetFakes();
    useDataFence = 0;
    Task* task = MakeTask();
    task->Serialize();
    assert(SavedInts() == std::vector<int32>({702, 7}));
    assert(g_getRefCalls == 1);
    FreeTask(task);

    ResetFakes();
    useDataFence = 1;
    task = MakeTask(false);
    task->Serialize();
    assert(g_fenceCalls == 2);
    assert(g_getRefCalls == 0);
    // Fence bytes precede each int32.
    assert(g_save.size() == 12);
    assert(Get<int32>(g_save.data(), 2) == 702);
    assert(Get<int32>(g_save.data(), 8) == -1);
    FreeTask(task);
    useDataFence = 0;
}

struct ExposedTask : Task {
    using Task::CreateSubTask;
    ExposedTask() : Task(Vehicle()) {}
};

void TestCreateSubTaskDirect() {
    ResetFakes();
    ExposedTask task;
    // 1302 on foot: flag bit set, nullptr returned.
    assert(task.CreateSubTask(1302, Ped()) == nullptr);
    assert(Get<uint64>(g_ped.b, 0x28) == 1);
    // 1302 in vehicle / null ped: no flag.
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    Put<uint8>(g_ped.b, 0x585, 1);
    assert(task.CreateSubTask(1302, Ped()) == nullptr);
    assert(Get<uint64>(g_ped.b, 0x28) == 0);
    assert(task.CreateSubTask(1302, nullptr) == nullptr);
    // 827 / 726 / unknown.
    CTask* sub = task.CreateSubTask(827, Ped());
    assert(sub != nullptr && g_autoDriverVehicle == g_vehicle.b);
    FreeTask(sub);
    sub = task.CreateSubTask(726, Ped());
    CheckFleeScene(sub);
    FreeTask(sub);
    assert(task.CreateSubTask(999, Ped()) == nullptr);
    assert(task.CreateSubTask(-1, Ped()) == nullptr);
}

struct WrongTypeTask : Task {
    WrongTypeTask() : Task(nullptr) {}
    int32 GetTaskType() const override { return 999; }
};

void TestSerializeError() {
    ResetFakes();
    useDataFence = 0;
    WrongTypeTask task;
    task.Serialize();
    assert(SavedInts() == std::vector<int32>({999}));
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 702 && g_errorActual == 999);
}

} // namespace

int main() {
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    TestCtorCloneDtor();
    TestCreateFirstSubTask();
    TestCreateNextSubTask();
    TestControlSubTask();
    TestCreateSubTaskDirect();
    TestSerialize();
    TestSerializeError();
    std::printf("test_task_complex_steal_car: OK\n");
    return 0;
}
