// Host tests for CTaskComplexScreamInCarThenLeave
// (source/game/Task/TaskComplexScreamInCarThenLeave.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here. No libc/libm/std:: stubs (malloc/free/rand and the
// global new/delete are the real ones). The base-class
// typeinfo is provided like the other task tests.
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

#include "game/Task/TaskComplexScreamInCarThenLeave.h"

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

Raw g_ped, g_vehicle, g_sub, g_matrix, g_driver, g_intel,
    g_wander;
void* g_subVtable[16];
void* g_vehicleVtable[64];
int g_subType = 709;
int g_subTypeCalls = 0;
bool g_subAbortResult = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortResult;
}
uint8 g_stepOut = 0, g_jumpOut = 0;
int g_stepCalls = 0, g_jumpCalls = 0;
bool g_stepArg = true;
const void* g_jumpArg = nullptr;
uint8 FakeStepOut(const void*, bool arg) {
    ++g_stepCalls;
    g_stepArg = arg;
    return g_stepOut;
}
uint8 FakeJumpOut(const void*, void* ped) {
    ++g_jumpCalls;
    g_jumpArg = ped;
    return g_jumpOut;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
uint8 g_onMission = 0;
int g_missionCalls = 0;
int g_wanderCalls = 0;
const void* g_wanderArg = nullptr;
int g_setTaskCalls = 0, g_setTaskSlot = -1;
void* g_setTaskManager = nullptr;
void* g_setTaskTask = nullptr;
bool g_setTaskKeep = true;
int g_sayCalls = 0;
const void* g_sayPed = nullptr;
uint16 g_saySound = 0;
uint32 g_sayA = 1;
float g_sayVolume = 0;
uint8 g_sayB = 1, g_sayC = 1, g_sayD = 1;
int g_getVehicleCalls = 0, g_getVehicleRefArg = 0;
int g_vehicleRefCalls = 0;
int g_fenceCalls = 0;
int g_serializeErrors = 0, g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saved, g_load;
std::size_t g_loadPos = 0;
std::vector<int> g_loadSizes;
std::vector<int> g_loadFenceStates;
int g_simpleCtorCalls = 0, g_complexCtorCalls = 0;

void Reset() {
    for (Raw* r :
         {&g_ped, &g_vehicle, &g_sub, &g_matrix, &g_driver,
          &g_intel, &g_wander})
        std::memset(r->b, 0, sizeof(r->b));
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    for (int i = 0; i < 64; ++i)
        g_vehicleVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_vehicleVtable[58] = reinterpret_cast<void*>(&FakeStepOut);
    g_vehicleVtable[59] = reinterpret_cast<void*>(&FakeJumpOut);
    Put<void*>(g_vehicle.b, 0, g_vehicleVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    g_subType = 709;
    g_subTypeCalls = 0;
    g_subAbortResult = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_stepOut = g_jumpOut = 0;
    g_stepCalls = g_jumpCalls = 0;
    g_stepArg = true;
    g_jumpArg = nullptr;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_onMission = 0;
    g_missionCalls = 0;
    g_wanderCalls = 0;
    g_wanderArg = nullptr;
    g_setTaskCalls = 0;
    g_setTaskSlot = -1;
    g_setTaskManager = g_setTaskTask = nullptr;
    g_setTaskKeep = true;
    g_sayCalls = 0;
    g_sayPed = nullptr;
    g_saySound = 0;
    g_sayA = 1;
    g_sayVolume = 0;
    g_sayB = g_sayC = g_sayD = 1;
    g_getVehicleCalls = g_getVehicleRefArg = 0;
    g_vehicleRefCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = g_errorExpected = g_errorActual = 0;
    g_saved.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceStates.clear();
    g_simpleCtorCalls = g_complexCtorCalls = 0;
}

using Task = CTaskComplexScreamInCarThenLeave;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(int32 door = 8, bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr, door);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void QueueInt(int32 value) {
    const std::size_t at = g_load.size();
    g_load.resize(at + 4);
    std::memcpy(g_load.data() + at, &value, 4);
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_saved.data() + index * 4, 4);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
} // extern "C"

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
__attribute__((weak)) uint8 StubOnMission()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
__attribute__((weak)) uint8 StubOnMission() {
    ++g_missionCalls;
    return g_onMission;
}
__attribute__((weak)) void* StubWander(const void* ped)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
__attribute__((weak)) void* StubWander(const void* ped) {
    ++g_wanderCalls;
    g_wanderArg = ped;
    return g_wander.b;
}
__attribute__((weak)) void StubSetTask(void* manager, void* task,
                                       int32 slot, bool keep)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void StubSetTask(void* manager, void* task,
                                       int32 slot, bool keep) {
    ++g_setTaskCalls;
    g_setTaskManager = manager;
    g_setTaskTask = task;
    g_setTaskSlot = slot;
    g_setTaskKeep = keep;
}
__attribute__((weak)) int16 StubSay(void* ped, uint16 sound,
                                    uint32 a, float volume,
                                    uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 sound,
                                    uint32 a, float volume,
                                    uint8 b, uint8 c, uint8 d) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_saySound = sound;
    g_sayA = a;
    g_sayVolume = volume;
    g_sayB = b;
    g_sayC = c;
    g_sayD = d;
    return 0;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleRefArg = ref;
    return g_vehicle.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), bytes, bytes + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    g_loadSizes.push_back(size);
    g_loadFenceStates.push_back(useDataFence);
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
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
void StubComplexDtor(void*) {}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
int32 StubVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubVehicleRef(void*) {
    ++g_vehicleRefCalls;
    return 42;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    // Ctor / type / timer pad quirk.
    Reset();
    timerNow = 0;
    useDataFence = 0;
    Task* task = MakeTask(8);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTargetDoor == 8);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(task, 0x2E) == 0xAB); // pad untouched
    assert(Get<uint8>(task, 0x2F) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(task->GetTaskType() == 708);
    delete task;
    assert(g_cleanupCalls == 1);

    // Ctor/dtor with null vehicle: no register/cleanup.
    Reset();
    task = MakeTask(3, false);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: fields copied, timer reset.
    Reset();
    task = MakeTask(9);
    task->m_timer.m_iStartTime = 111;
    task->m_timer.m_bIsActive = 1;
    g_registerCalls = 0;
    CTask* clone = task->Clone();
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x20) == 9);
    assert(Get<int32>(clone, 0x24) == 0);
    assert(Get<uint8>(clone, 0x2C) == 0);
    assert(Get<uint8>(clone, 0x2E) == 0xAB);
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    // MakeAbortable: only priority 2, forwards the result.
    Reset();
    task = MakeTask();
    const CEvent* event =
        reinterpret_cast<const CEvent*>(g_driver.b);
    assert(!task->MakeAbortable(Ped(), 1, event));
    assert(g_subAbortCalls == 0);
    assert(task->MakeAbortable(Ped(), 2, event));
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 2);
    assert(g_subAbortEvent == event);
    g_subAbortResult = false;
    assert(!task->MakeAbortable(Ped(), 2, nullptr));
    delete task;

    // CreateSubTask 709: timer starts (stopped byte kept),
    // inline car-drive layout.
    Reset();
    timerNow = 123456;
    task = MakeTask();
    task->m_timer.m_bIsStopped = 1;
    g_registerCalls = 0;
    CTask* sub = task->CreateSubTask(709, Ped());
    assert(g_allocSizes.back() == 0x78);
    assert(g_simpleCtorCalls == 1);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 1); // quirk
    assert(task->m_timer.m_iStartTime == 123456);
    assert(task->m_timer.m_iDuration == 5000);
    assert(Get<void*>(sub, 0x10) == g_vehicle.b);
    assert(Get<void*>(sub, 0x18) == nullptr);
    assert(Get<void*>(sub, 0x20) == nullptr);
    assert(Get<void*>(sub, 0x28) == nullptr);
    assert(Get<uint16>(sub, 0x30) == 0);
    assert(Get<int32>(sub, 0x34) == -1);
    assert(Get<uint64>(sub, 0x50) == 0);
    assert(Get<int32>(sub, 0x58) == 0);
    for (int i = 0x60; i <= 0x6D; ++i)
        assert(Get<uint8>(sub, i) == 0);
    assert(Get<uint8>(sub, 0x70) == 0x88); // 0xAB & 0xC3 | 8 & ~3
    for (int i : {0x38, 0x4F, 0x5C, 0x6E, 0x77})
        assert(Get<uint8>(sub, i) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) + 0x10));
    std::free(sub);
    delete task;

    // 709 with null vehicle: no register, flags still masked.
    Reset();
    task = MakeTask(8, false);
    sub = task->CreateSubTask(709, Ped());
    assert(g_registerCalls == 0);
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint8>(sub, 0x70) == 0x88);
    std::free(sub);
    delete task;

    // CreateSubTask 706 on a mission: flag 0, matrix position.
    Reset();
    g_onMission = 1;
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x30, 1.5f);
    Put<float>(g_matrix.b, 0x34, -2.5f);
    Put<float>(g_matrix.b, 0x38, 3.5f);
    task = MakeTask();
    g_registerCalls = 0;
    sub = task->CreateSubTask(706, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<int32>(sub, 0x20) == 0);
    assert(Get<float>(sub, 0x24) == 1.5f);
    assert(Get<float>(sub, 0x28) == -2.5f);
    assert(Get<float>(sub, 0x2C) == 3.5f);
    assert(Get<int32>(sub, 0x30) == 0);
    assert(Get<uint8>(sub, 0x34) == 0);
    for (int i = 0x35; i < 0x38; ++i)
        assert(Get<uint8>(sub, i) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) + 0x18));
    std::free(sub);
    delete task;

    // 706 position fallback (no matrix) + rand flag off-mission.
    Reset();
    Put<float>(g_vehicle.b, 0x8, 7.0f);
    Put<float>(g_vehicle.b, 0xC, 8.0f);
    Put<float>(g_vehicle.b, 0x10, 9.0f);
    task = MakeTask();
    bool sawFlag0 = false, sawFlag1 = false;
    for (unsigned seed = 1; seed <= 60 && !(sawFlag0 && sawFlag1);
         ++seed) {
        std::srand(seed);
        const uint8 expected =
            static_cast<uint8>((std::rand() & 0x3FF) < 0x201);
        std::srand(seed);
        sub = task->CreateSubTask(706, Ped());
        assert(Get<float>(sub, 0x24) == 7.0f);
        assert(Get<float>(sub, 0x2C) == 9.0f);
        assert(Get<uint8>(sub, 0x34) == expected);
        sawFlag0 = sawFlag0 || expected == 0;
        sawFlag1 = sawFlag1 || expected == 1;
        std::free(sub);
    }
    assert(sawFlag0 && sawFlag1);
    delete task;

    // CreateSubTask 1302 and unknown types.
    Reset();
    task = MakeTask();
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(g_wanderCalls == 1);
    assert(g_wanderArg == g_ped.b);
    assert(g_setTaskCalls == 1);
    assert(g_setTaskManager == g_intel.b + 8);
    assert(g_setTaskTask == g_wander.b);
    assert(g_setTaskSlot == 4);
    assert(!g_setTaskKeep);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    assert(task->CreateSubTask(-1, Ped()) == nullptr);
    delete task;

    // CreateFirstSubTask: mission leaves, otherwise screams.
    Reset();
    g_onMission = 1;
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    task = MakeTask();
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(Get<uint8>(sub, 0x34) == 0);
    std::free(sub);
    delete task;
    Reset();
    timerNow = 777;
    task = MakeTask();
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x78);
    assert(task->m_timer.m_iStartTime == 777);
    std::free(sub);
    delete task;

    // CreateNextSubTask transitions.
    Reset();
    g_onMission = 1;
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    task = MakeTask();
    g_subType = 709;
    sub = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x38); // 709 -> 706
    std::free(sub);
    g_subType = 706;
    assert(task->CreateNextSubTask(Ped()) == nullptr); // -> 1302
    assert(g_setTaskCalls == 1);
    g_subType = 999;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_setTaskCalls == 1);
    delete task;

    // ControlSubTask, timer inactive: scream while driving.
    Reset();
    task = MakeTask();
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_sayCalls == 1);
    assert(g_sayPed == g_ped.b);
    assert(g_saySound == 227);
    assert(g_sayA == 0 && g_sayVolume == 1.0f);
    assert(g_sayB == 0 && g_sayC == 0 && g_sayD == 0);
    g_subType = 706;
    task->ControlSubTask(Ped());
    assert(g_sayCalls == 1);
    delete task;

    // Active, not yet expired (boundary is <=, unsigned).
    Reset();
    timerNow = 5999;
    task = MakeTask();
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_sayCalls == 1 && g_saySound == 227);
    // Expired exactly at start+duration, no driver: leave.
    timerNow = 6000;
    g_onMission = 1;
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(g_sayCalls == 1);
    assert(g_stepCalls == 0);
    std::free(sub);
    delete task;

    // Expired with driver: step-out, then jump-out checks.
    Reset();
    timerNow = 6000;
    g_onMission = 1;
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    task = MakeTask();
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
    g_stepOut = 1;
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(g_stepCalls == 1 && !g_stepArg);
    assert(g_jumpCalls == 0);
    std::free(sub);
    g_stepOut = 0;
    g_jumpOut = 1;
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(g_jumpCalls == 1 && g_jumpArg == g_ped.b);
    std::free(sub);
    // Neither: say 347 and stay.
    g_jumpOut = 0;
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_sayCalls == 1 && g_saySound == 347);
    delete task;

    // Expired but subtask is not 709: type read twice, no say.
    Reset();
    timerNow = 6000;
    g_subType = 706;
    task = MakeTask();
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subTypeCalls == 2);
    assert(g_sayCalls == 0);
    delete task;

    // Expired, 709, but no vehicle: scream and stay.
    Reset();
    timerNow = 6000;
    task = MakeTask(8, false);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_sayCalls == 1 && g_saySound == 227);
    delete task;

    // Stopped timer restarts from now instead of expiring.
    Reset();
    timerNow = 10000;
    task = MakeTask();
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 5000;
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 10000);
    assert(g_sayCalls == 1 && g_saySound == 227);
    delete task;

    // Unsigned wrap: start+duration wraps to 4984 <= now.
    Reset();
    timerNow = 6000;
    g_onMission = 1;
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    task = MakeTask();
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime =
        static_cast<int32>(0xFFFFFFF0u);
    task->m_timer.m_iDuration = 5000;
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    std::free(sub);
    delete task;

    // Serialize: type, vehicle ref, door; fence per value.
    Reset();
    useDataFence = 1;
    task = MakeTask(7);
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedInt(0) == 708);
    assert(SavedInt(1) == 42);
    assert(SavedInt(2) == 7);
    assert(g_fenceCalls == 3);
    delete task;
    Reset();
    useDataFence = 0;
    task = MakeTask(7, false);
    task->Serialize();
    assert(SavedInt(0) == 708);
    assert(SavedInt(1) == -1);
    assert(SavedInt(2) == 7);
    assert(g_vehicleRefCalls == 0);
    assert(g_fenceCalls == 0);
    delete task;

    // Serialize error path via a foreign GetTaskType.
    Reset();
    task = MakeTask(7);
    void* realVtable = Get<void*>(task, 0);
    void* fakeVtable[16] = {};
    fakeVtable[5] = reinterpret_cast<void*>(
        +[](const void*) -> int32 { return 999; });
    Put<void*>(task, 0, fakeVtable);
    task->Task::Serialize();
    Put<void*>(task, 0, realVtable);
    assert(g_saved.size() == 4);
    assert(SavedInt(0) == 999);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 708 && g_errorActual == 999);
    delete task;

    // CreateTask: vehicle ref then door.
    Reset();
    QueueInt(42);
    QueueInt(9);
    CTask* created = Task::CreateTask();
    assert(g_getVehicleCalls == 1 && g_getVehicleRefArg == 42);
    assert(Get<void*>(created, 0x18) == g_vehicle.b);
    assert(Get<int32>(created, 0x20) == 9);
    assert(g_registerCalls == 1);
    delete static_cast<Task*>(created);
    Reset();
    QueueInt(-1);
    QueueInt(4);
    created = Task::CreateTask();
    assert(g_getVehicleCalls == 0);
    assert(Get<void*>(created, 0x18) == nullptr);
    assert(Get<int32>(created, 0x20) == 4);
    delete static_cast<Task*>(created);

    // CreateTask with data fence: 2-byte fence before each
    // value, fence flag cleared during the fence load.
    Reset();
    useDataFence = 1;
    g_load = {0x34, 0x12};
    QueueInt(42);
    g_load.push_back(0x78);
    g_load.push_back(0x56);
    QueueInt(9);
    created = Task::CreateTask();
    assert((g_loadSizes == std::vector<int>{2, 4, 2, 4}));
    assert((g_loadFenceStates == std::vector<int>{0, 1, 0, 1}));
    assert(useDataFence == 1);
    assert(Get<int32>(created, 0x20) == 9);
    delete static_cast<Task*>(created);
    useDataFence = 0;

    std::printf("all tests passed\n");
    return 0;
}
