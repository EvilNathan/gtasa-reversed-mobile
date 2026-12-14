// Host tests for CTaskComplexEnterCarAsPassengerWait
// (source/game/Task/TaskComplexEnterCarAsPassengerWait.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here (several also have weak inert versions in
// tests/collision_stubs.cpp, which the strong ones here must
// win over). No libc/libm/std:: stubs (malloc/free are the
// real ones). The base-class typeinfo is provided like the
// other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskComplexEnterCarAsPassengerWait.h"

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

Raw g_ped, g_vehicle, g_waitPed, g_sub, g_group, g_leader,
    g_holder, g_matrix, g_modelInfo, g_colModel;
void* g_subVtable[16];
int32 g_subType = 0;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
std::vector<std::string> g_events;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity[4] = {};
void** g_registerRef[4] = {};
int32 g_door = 9, g_doorSeat = -1, g_doorCalls = 0;
const void* g_doorVehicle = nullptr;
uint8 g_surfaceOk = 1;
float g_surface[3] = {10.0f, 20.0f, 30.0f};
int g_surfaceCalls = 0;
void* g_waitUntilSelf = nullptr, *g_waitUntilPed = nullptr;
int g_sequenceCalls = 0;
void* g_sequenceSelf = nullptr;
void* g_added[4] = {};
int g_addCalls = 0;
void* g_turnSelf = nullptr, *g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
void* g_standSelf = nullptr;
int32 g_standTime = -1;
bool g_standA = true, g_standB = true;
float g_standRadius = 0;
void* g_goToSelf = nullptr;
int32 g_goToMoveState = -1;
float g_goToTarget[3] = {};
float g_goToRadius = 0, g_goToSlow = 0;
bool g_goToA = true, g_goToB = true;
uint8 g_isPassenger = 0, g_isPlayer = 0;
int g_isPassengerCalls = 0;
const void* g_isPlayerArg = nullptr;
void* g_activeTask = nullptr;
const void* g_findManager = nullptr;
int32 g_findType = -1;
void* g_groupResult = nullptr;
const void* g_groupArg = nullptr;
void* g_leaderResult = nullptr;
const void* g_leaderArg = nullptr;
int g_sayCalls = 0;
void* g_sayPed = nullptr;
uint16 g_sayEvent = 0;
uint32 g_sayA = 99;
float g_sayVolume = 0;
int g_getVehicleCalls = 0, g_getPedCalls = 0;
int32 g_getVehicleRef = 0, g_getPedRef = 0;
int g_vehicleRefCalls = 0, g_pedRefCalls = 0;
int g_fenceCalls = 0, g_deleteCalls = 0;
int g_serializeErrors = 0, g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saved, g_load;
std::size_t g_loadPos = 0;
std::vector<int> g_loadSizes, g_loadFenceStates;
int g_complexCtorCalls = 0, g_simpleCtorCalls = 0;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_waitPed, &g_sub,
                   &g_group, &g_leader, &g_holder, &g_matrix,
                   &g_modelInfo, &g_colModel})
        std::memset(r->b, 0, sizeof(r->b));
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x538, g_holder.b);
    // Vehicle at the origin via its matrix, model index 7
    // with model radius 2.5.
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<int16>(g_vehicle.b, 0x32, 7);
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 2.5f);
    g_subType = 0;
    g_allocSizes.clear();
    g_events.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_door = 9;
    g_doorCalls = 0;
    g_doorSeat = -1;
    g_doorVehicle = nullptr;
    g_surfaceOk = 1;
    g_surface[0] = 10.0f;
    g_surface[1] = 20.0f;
    g_surface[2] = 30.0f;
    g_surfaceCalls = 0;
    g_waitUntilSelf = g_waitUntilPed = nullptr;
    g_sequenceCalls = g_addCalls = 0;
    g_sequenceSelf = nullptr;
    g_turnSelf = g_turnEntity = nullptr;
    g_standSelf = nullptr;
    g_standTime = -1;
    g_goToSelf = nullptr;
    g_goToMoveState = -1;
    g_isPassenger = g_isPlayer = 0;
    g_isPassengerCalls = 0;
    g_isPlayerArg = nullptr;
    g_activeTask = nullptr;
    g_findManager = nullptr;
    g_findType = -1;
    g_groupResult = nullptr;
    g_groupArg = nullptr;
    g_leaderResult = nullptr;
    g_leaderArg = nullptr;
    g_sayCalls = 0;
    g_sayPed = nullptr;
    g_sayEvent = 0;
    g_getVehicleCalls = g_getPedCalls = 0;
    g_vehicleRefCalls = g_pedRefCalls = 0;
    g_fenceCalls = g_deleteCalls = 0;
    g_serializeErrors = 0;
    g_saved.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceStates.clear();
    g_complexCtorCalls = g_simpleCtorCalls = 0;
}

using Task = CTaskComplexEnterCarAsPassengerWait;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* WaitPed() { return reinterpret_cast<CPed*>(g_waitPed.b); }
Task* MakeTask(bool withVehicle = true, bool withWait = true,
               bool force = false, int32 moveState = 4) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr,
                          withWait ? WaitPed() : nullptr, force,
                          moveState);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_allocSizes.clear(); // drop the task's own allocation
    g_events.clear();
    return task;
}
void QueueBytes(const void* data, std::size_t size) {
    const std::size_t at = g_load.size();
    g_load.resize(at + size);
    std::memcpy(g_load.data() + at, data, size);
}
template <typename T>
void Queue(T value) {
    QueueBytes(&value, sizeof(T));
}
int32 SavedInt(std::size_t byteOffset) {
    int32 value;
    std::memcpy(&value, g_saved.data() + byteOffset, 4);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
__attribute__((weak)) float ms_fSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE") = 2.0f;
float ms_fHeadingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.25f;
float ms_fHeadingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.5f;
__attribute__((weak)) void* ms_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    if (g_registerCalls < 4) {
        g_registerEntity[g_registerCalls] = entity;
        g_registerRef[g_registerCalls] = ref;
    }
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) int32 StubDoor(const void* vehicle,
                                     int32 seat)
    asm("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassenger"
        "ERK8CVehiclei");
__attribute__((weak)) int32 StubDoor(const void* vehicle,
                                     int32 seat) {
    ++g_doorCalls;
    g_doorVehicle = vehicle;
    g_doorSeat = seat;
    g_events.push_back("door");
    return g_door;
}
__attribute__((weak)) uint8 StubSurface(const void*, const void*,
                                        float* out)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePoint"
        "ERK4CPedR7CEntityR7CVector");
__attribute__((weak)) uint8 StubSurface(const void*, const void*,
                                        float* out) {
    ++g_surfaceCalls;
    std::memcpy(out, g_surface, sizeof(g_surface));
    return g_surfaceOk;
}
__attribute__((weak)) void StubSequence(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequence(void* self) {
    ++g_sequenceCalls;
    g_sequenceSelf = self;
    std::memset(self, 0xAB, 0x70);
}
__attribute__((weak)) void StubAddTask(void*, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) void StubAddTask(void*, void* task) {
    if (g_addCalls < 4)
        g_added[g_addCalls] = task;
    ++g_addCalls;
}
__attribute__((weak)) void StubTurn(void* self, void* entity,
                                    float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
__attribute__((weak)) void StubTurn(void* self, void* entity,
                                    float a, float b) {
    g_turnSelf = self;
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
    std::memset(self, 0xAB, 0x38);
}
__attribute__((weak)) void StubGoTo(void* self, int32 moveState,
                                    const float* target,
                                    float radius, float slow, bool a,
                                    bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
__attribute__((weak)) void StubGoTo(void* self, int32 moveState,
                                    const float* target,
                                    float radius, float slow, bool a,
                                    bool b) {
    g_goToSelf = self;
    g_goToMoveState = moveState;
    std::memcpy(g_goToTarget, target, sizeof(g_goToTarget));
    g_goToRadius = radius;
    g_goToSlow = slow;
    g_goToA = a;
    g_goToB = b;
    std::memset(self, 0xAB, 0x38);
}
__attribute__((weak)) uint8 StubIsPassenger(const void*,
                                            const void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
__attribute__((weak)) uint8 StubIsPassenger(const void*,
                                            const void*) {
    ++g_isPassengerCalls;
    return g_isPassenger;
}
__attribute__((weak)) uint8 StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) uint8 StubIsPlayer(const void* ped) {
    g_isPlayerArg = ped;
    return g_isPlayer;
}
__attribute__((weak)) void* StubFindActive(const void* manager,
                                           int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFindActive(const void* manager,
                                           int32 type) {
    g_findManager = manager;
    g_findType = type;
    return g_activeTask;
}
__attribute__((weak)) void* StubGetGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetGroup(const void* ped) {
    g_groupArg = ped;
    return g_groupResult;
}
__attribute__((weak)) void* StubGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void* membership) {
    g_leaderArg = membership;
    return g_leaderResult;
}
__attribute__((weak)) void StubSay(void* ped, uint16 event,
                                   uint32 a, float volume, uint8,
                                   uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 event,
                                   uint32 a, float volume, uint8,
                                   uint8, uint8) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayEvent = event;
    g_sayA = a;
    g_sayVolume = volume;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleRef = ref;
    return g_vehicle.b;
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_getPedRef = ref;
    return g_waitPed.b;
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
    g_events.push_back("new");
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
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
void StubWaitUntil(void* self, void* ped)
    asm("_ZN30CTaskSimpleWaitUntilPedIsInCarC1EP4CPed");
void StubWaitUntil(void* self, void* ped) {
    g_waitUntilSelf = self;
    g_waitUntilPed = ped;
    std::memset(self, 0xAB, 0x20);
}
void StubStandStill(void* self, int32 time, bool a, bool b,
                    float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void* self, int32 time, bool a, bool b,
                    float radius) {
    g_standSelf = self;
    g_standTime = time;
    g_standA = a;
    g_standB = b;
    g_standRadius = radius;
    std::memset(self, 0xAB, 0x28);
}
int32 StubVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubVehicleRef(void*) {
    ++g_vehicleRefCalls;
    return 42;
}
int32 StubPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubPedRef(void*) {
    ++g_pedRefCalls;
    return 43;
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

namespace {
struct Derived : Task {
    Derived() : Task(nullptr, nullptr, false, 0) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    ms_modelInfoPtrs[7] = g_modelInfo.b;

    // Ctor/dtor: fields, both references registered/cleaned.
    Reset();
    {
        Task task(Vehicle(), WaitPed(), true, 6);
        assert(task.GetTaskType() == 718);
        assert(task.GetTargetVehicle() == Vehicle());
        assert(task.m_pWaitForPed == WaitPed());
        assert(task.m_iEnterCarFails == 0);
        assert(task.m_bForceFrontSeat);
        assert(task.m_iMoveState == 6);
        assert(!task.m_bPlayedSample);
        assert(g_registerCalls == 2);
        assert(g_registerEntity[0] == g_vehicle.b);
        assert(g_registerRef[0] ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(g_registerEntity[1] == g_waitPed.b);
        assert(g_registerRef[1] ==
               reinterpret_cast<void**>(&task.m_pWaitForPed));
    }
    assert(g_cleanupCalls == 2);
    Reset();
    {
        Task task(nullptr, nullptr, false, 0);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // Clone copies fields, resets fails/sample.
    Reset();
    {
        Task* task = MakeTask(true, true, true, 7);
        task->m_iEnterCarFails = 5;
        task->m_bPlayedSample = true;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task);
        assert(clone->m_pTargetVehicle == Vehicle());
        assert(clone->m_pWaitForPed == WaitPed());
        assert(clone->m_bForceFrontSeat);
        assert(clone->m_iMoveState == 7);
        assert(clone->m_iEnterCarFails == 0);
        assert(!clone->m_bPlayedSample);
        delete clone;
        delete task;
    }

    // CreateFirstSubTask routing.
    Reset();
    {
        Task* task = MakeTask(); // vehicle + wait ped -> 903
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub == g_goToSelf);
        assert(g_goToMoveState == 4);
        assert(g_goToTarget[0] == 10.0f && g_goToTarget[2] == 30.0f);
        assert(g_goToRadius == 1.5f && g_goToSlow == 2.0f);
        assert(!g_goToA && !g_goToB);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
        std::free(sub);
        delete task;
    }
    Reset();
    g_surfaceOk = 0; // fallback: vehicle pos, model radius + 1.5
    Put<float>(g_matrix.b, 0x30, 1.0f);
    Put<float>(g_matrix.b, 0x34, 2.0f);
    Put<float>(g_matrix.b, 0x38, 3.0f);
    {
        Task* task = MakeTask();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_goToTarget[0] == 1.0f && g_goToTarget[1] == 2.0f &&
               g_goToTarget[2] == 3.0f);
        assert(g_goToRadius == 4.0f);
        std::free(sub);
        delete task;
    }
    Reset();
    {
        Task* task = MakeTask(true, false); // no wait ped -> 712
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        assert(Get<void*>(sub, 0x18) == g_vehicle.b);
        assert(Get<int32>(sub, 0x20) == -1); // time
        assert(Get<int32>(sub, 0x24) == -1); // seat
        assert(Get<uint8>(sub, 0x28) == 1);  // carry
        assert(Get<int32>(sub, 0x2C) == 4);  // move state copied
        assert(Get<uint64>(sub, 0x30) == 0);
        assert(Get<uint16>(sub, 0x38) == 0);
        assert(Get<uint8>(sub, 0x29) == 0xAB); // pad untouched
        assert(Get<uint8>(sub, 0x3A) == 0xAB);
        assert(g_doorCalls == 0);
        std::free(sub);
        delete task;
    }
    Reset();
    {
        // Force front seat: door computed before allocation.
        Task* task = MakeTask(true, false, true, 6);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_doorCalls == 1 && g_doorVehicle == g_vehicle.b);
        assert(g_doorSeat == 0);
        assert(g_events.size() >= 2 && g_events[0] == "door" &&
               g_events[1] == "new");
        assert(Get<int32>(sub, 0x24) == 9);
        std::free(sub);
        delete task;
    }
    Reset();
    {
        Task* task = MakeTask(false, true); // wait, no vehicle
        assert(task->CreateFirstSubTask(Ped()) == nullptr);
        delete task;
        task = MakeTask(false, false);
        assert(task->CreateFirstSubTask(Ped()) == nullptr);
        delete task;
    }
    Reset();
    {
        // Already a passenger of the target vehicle -> 719.
        Put<uint8>(g_ped.b, 0x585, 1);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        g_isPassenger = 1;
        Task* task = MakeTask();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x88);
        assert(Get<void*>(sub, 0x10) == g_vehicle.b);
        assert(Get<void*>(sub, 0x18) == nullptr);
        assert(Get<void*>(sub, 0x20) == nullptr);
        assert(Get<void*>(sub, 0x28) == nullptr);
        assert(Get<uint16>(sub, 0x30) == 0);
        assert(Get<int32>(sub, 0x34) == -1);
        assert(Get<uint64>(sub, 0x50) == 0);
        assert(Get<int32>(sub, 0x58) == 0);
        assert(Get<uint8>(sub, 0x60) == 0);
        assert(Get<uint8>(sub, 0x6D) == 0);
        // Flag byte: 0xAB & 0xC3 | 8, then & 0xFC.
        assert(Get<uint8>(sub, 0x70) == 0x88);
        assert(Get<uint8>(sub, 0x74) == 0);
        assert(Get<uint8>(sub, 0x81) == 0);
        assert(Get<uint8>(sub, 0x82) == 0xAB); // untouched
        assert(Get<uint8>(sub, 0x38) == 0xAB);
        std::free(sub);
        delete task;
    }
    Reset();
    {
        // In a different vehicle: no 719, falls through to 903.
        Put<uint8>(g_ped.b, 0x585, 1);
        Put<void*>(g_ped.b, 0x708, g_waitPed.b);
        g_isPassenger = 1;
        Task* task = MakeTask();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub == g_goToSelf);
        assert(g_isPassengerCalls == 0);
        std::free(sub);
        delete task;
    }

    // CreateSubTask direct: 833 / 244 / unknown.
    Reset();
    {
        Task* task = MakeTask();
        CTask* sub = task->CreateSubTask(833, Ped());
        assert(sub == g_waitUntilSelf);
        assert(g_waitUntilPed == g_waitPed.b);
        assert(g_allocSizes[0] == 0x20);
        std::free(sub);
        assert(task->CreateSubTask(1302, Ped()) == nullptr);
        assert(task->CreateSubTask(999, Ped()) == nullptr);
        delete task;
    }
    Reset();
    {
        Task* task = MakeTask();
        CTask* sub = task->CreateSubTask(244, Ped());
        assert(sub == g_sequenceSelf);
        assert(g_allocSizes.size() == 3);
        assert(g_allocSizes[0] == 0x70 && g_allocSizes[1] == 0x38 &&
               g_allocSizes[2] == 0x28);
        assert(g_turnEntity == g_vehicle.b);
        assert(g_turnA == 0.25f && g_turnB == 0.5f);
        assert(g_standTime == 1000 && !g_standA && !g_standB);
        assert(g_standRadius == 8.0f);
        assert(g_addCalls == 2 && g_added[0] == g_turnSelf &&
               g_added[1] == g_standSelf);
        std::free(g_turnSelf);
        std::free(g_standSelf);
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask routing.
    Reset();
    {
        Task* task = MakeTask(false, true); // no vehicle -> done
        g_subType = 712;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(task->m_iEnterCarFails == 0);
        delete task;
    }
    Reset();
    {
        Task* task = MakeTask();
        g_subType = 719;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        g_subType = 833; // -> 712
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(Get<int32>(sub, 0x20) == -1);
        std::free(sub);
        g_subType = 903; // wait ped -> 833
        sub = task->CreateNextSubTask(Ped());
        assert(sub == g_waitUntilSelf);
        std::free(sub);
        g_subType = 244; // -> 712
        sub = task->CreateNextSubTask(Ped());
        assert(Get<int32>(sub, 0x20) == -1);
        std::free(sub);
        g_subType = 123; // unknown -> nullptr
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }
    Reset();
    {
        Task* task = MakeTask(true, false);
        g_subType = 903; // no wait ped -> done
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }
    Reset();
    {
        // 712 finished in a vehicle -> done, no fail counted.
        Task* task = MakeTask();
        g_subType = 712;
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(task->m_iEnterCarFails == 0);
        // Not in vehicle -> 244, fail counted.
        Put<uint8>(g_ped.b, 0x585, 0);
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub == g_sequenceSelf);
        assert(task->m_iEnterCarFails == 1);
        std::free(g_turnSelf);
        std::free(g_standSelf);
        std::free(sub);
        // Old count 14 -> still retries; 15 -> gives up, and
        // the increment is stored either way.
        task->m_iEnterCarFails = 14;
        sub = task->CreateNextSubTask(Ped());
        assert(sub == g_sequenceSelf);
        assert(task->m_iEnterCarFails == 15);
        std::free(g_turnSelf);
        std::free(g_standSelf);
        std::free(sub);
        sub = task->CreateNextSubTask(Ped());
        assert(sub == nullptr);
        assert(task->m_iEnterCarFails == 16);
        delete task;
    }

    // ControlSubTask sample: waiting for the player.
    Reset();
    {
        g_isPlayer = 1;
        g_activeTask = g_sub.b;
        Task* task = MakeTask();
        task->m_bPlayedSample = false;
        g_subType = 833;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_isPlayerArg == g_waitPed.b);
        assert(g_findManager ==
               static_cast<const void*>(g_holder.b + 8));
        assert(g_findType == 807);
        assert(task->m_bPlayedSample);
        assert(g_sayCalls == 1 && g_sayPed == g_ped.b);
        assert(g_sayEvent == 35 && g_sayA == 0 &&
               g_sayVolume == 1.0f);
        // One-shot: no second sample.
        task->ControlSubTask(Ped());
        assert(g_sayCalls == 1);
        delete task;
    }
    Reset();
    {
        // Player waited for, but no active 807: no sample.
        g_isPlayer = 1;
        g_activeTask = nullptr;
        Task* task = MakeTask();
        g_subType = 833;
        task->ControlSubTask(Ped());
        assert(!task->m_bPlayedSample && g_sayCalls == 0);
        delete task;
    }
    Reset();
    {
        // Wait ped is not the player: group path NOT taken.
        g_isPlayer = 0;
        g_groupResult = g_group.b;
        Task* task = MakeTask();
        g_subType = 833;
        task->ControlSubTask(Ped());
        assert(g_groupArg == nullptr && g_sayCalls == 0);
        delete task;
    }
    Reset();
    {
        // No wait ped: group leader is the player -> sample 40.
        g_groupResult = g_group.b;
        g_leaderResult = g_leader.b;
        g_isPlayer = 1;
        g_activeTask = g_sub.b;
        Task* task = MakeTask(true, false);
        g_subType = 712;
        task->ControlSubTask(Ped());
        assert(g_groupArg == g_ped.b);
        assert(g_leaderArg ==
               static_cast<const void*>(g_group.b + 0x10));
        assert(g_isPlayerArg == g_leader.b);
        assert(task->m_bPlayedSample);
        assert(g_sayCalls == 1 && g_sayEvent == 40);
        delete task;
    }
    Reset();
    {
        // No group: nothing.
        Task* task = MakeTask(true, false);
        g_subType = 712;
        task->ControlSubTask(Ped());
        assert(!task->m_bPlayedSample && g_sayCalls == 0);
        delete task;
    }

    // ControlSubTask 903 retargeting.
    Reset();
    {
        Task* task = MakeTask();
        task->m_bPlayedSample = true;
        g_subType = 903;
        Put<float>(g_sub.b, 0x1C, 0.0f);
        Put<float>(g_sub.b, 0x20, 0.0f);
        Put<float>(g_sub.b, 0x24, 0.0f);
        Put<float>(g_sub.b, 0x28, 1.5f);
        Put<float>(g_sub.b, 0x2C, 9.0f);
        Put<uint8>(g_sub.b, 0x30, 0x10);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Get<float>(g_sub.b, 0x1C) == 10.0f);
        assert(Get<float>(g_sub.b, 0x20) == 20.0f);
        assert(Get<float>(g_sub.b, 0x24) == 30.0f);
        assert(Get<float>(g_sub.b, 0x28) == 0.75f);
        assert(Get<float>(g_sub.b, 0x2C) == 2.0f);
        assert(Get<uint8>(g_sub.b, 0x30) == 0x14); // bit 2 set
        delete task;
    }
    Reset();
    {
        // Within 0.025 squared: untouched.
        Task* task = MakeTask();
        task->m_bPlayedSample = true;
        g_subType = 903;
        g_surface[0] = 0.1f;
        g_surface[1] = 0.0f;
        g_surface[2] = 0.0f;
        Put<float>(g_sub.b, 0x28, 1.5f);
        Put<uint8>(g_sub.b, 0x30, 0);
        task->ControlSubTask(Ped());
        assert(Get<float>(g_sub.b, 0x1C) == 0.0f);
        assert(Get<float>(g_sub.b, 0x28) == 1.5f);
        assert(Get<uint8>(g_sub.b, 0x30) == 0);
        delete task;
    }
    Reset();
    {
        // Far, but target already equals the surface point
        // and slow-down matches: radius-only change dropped.
        Task* task = MakeTask();
        task->m_bPlayedSample = true;
        g_subType = 903;
        Put<float>(g_sub.b, 0x1C, 10.0f);
        Put<float>(g_sub.b, 0x20, 20.0f);
        Put<float>(g_sub.b, 0x24, 30.0f);
        Put<float>(g_sub.b, 0x28, 1.5f);
        Put<float>(g_sub.b, 0x2C, 2.0f);
        Put<uint8>(g_sub.b, 0x30, 0);
        // Move the surface far away in the stub but keep the
        // equality: use a surface equal to target yet far
        // from... distance is measured to the surface, so
        // instead verify with slow-down mismatch below.
        task->ControlSubTask(Ped());
        assert(Get<float>(g_sub.b, 0x28) == 1.5f);
        assert(Get<uint8>(g_sub.b, 0x30) == 0);
        delete task;
    }
    Reset();
    {
        // No surface point: retarget at vehicle position
        // with model radius + 1.5. Distance is still
        // measured to the (stub-filled) surface point.
        Task* task = MakeTask();
        task->m_bPlayedSample = true;
        g_subType = 903;
        g_surfaceOk = 0;
        Put<float>(g_matrix.b, 0x30, 1.0f);
        Put<float>(g_matrix.b, 0x34, 2.0f);
        Put<float>(g_matrix.b, 0x38, 3.0f);
        Put<float>(g_sub.b, 0x2C, 9.0f);
        task->ControlSubTask(Ped());
        assert(Get<float>(g_sub.b, 0x1C) == 1.0f);
        assert(Get<float>(g_sub.b, 0x20) == 2.0f);
        assert(Get<float>(g_sub.b, 0x24) == 3.0f);
        assert(Get<float>(g_sub.b, 0x28) == 4.0f);
        assert(Get<float>(g_sub.b, 0x2C) == 2.0f);
        assert(Get<uint8>(g_sub.b, 0x30) == 4);
        delete task;
    }
    Reset();
    {
        // Non-903 subtask / no vehicle: no retargeting.
        Task* task = MakeTask();
        task->m_bPlayedSample = true;
        g_subType = 712;
        task->ControlSubTask(Ped());
        assert(g_surfaceCalls == 0);
        delete task;
        task = MakeTask(false, false);
        task->m_bPlayedSample = true;
        g_subType = 903;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_surfaceCalls == 0);
        delete task;
    }

    // Serialize / CreateTask round trip.
    Reset();
    {
        Task* task = MakeTask(true, true, true, 6);
        task->Serialize();
        assert(g_saved.size() == 4 + 4 + 4 + 1 + 4);
        assert(SavedInt(0) == 718);
        assert(SavedInt(4) == 42);
        assert(SavedInt(8) == 43);
        assert(g_saved[12] == 1);
        assert(SavedInt(13) == 6);
        assert(g_vehicleRefCalls == 1 && g_pedRefCalls == 1);
        delete task;
    }
    Reset();
    {
        Task* task = MakeTask(false, false, false, 3);
        task->Serialize();
        assert(SavedInt(4) == -1 && SavedInt(8) == -1);
        assert(g_saved[12] == 0 && SavedInt(13) == 3);
        assert(g_vehicleRefCalls == 0 && g_pedRefCalls == 0);
        delete task;
    }
    Reset();
    {
        Derived derived;
        derived.Serialize();
        assert(g_saved.size() == 4 && SavedInt(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_errorExpected == 718 && g_errorActual == 999);
    }
    Reset();
    {
        Queue<int32>(42);
        Queue<int32>(43);
        Queue<uint8>(1);
        Queue<int32>(6);
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(task->m_pTargetVehicle == Vehicle());
        assert(task->m_pWaitForPed == WaitPed());
        assert(task->m_bForceFrontSeat);
        assert(task->m_iMoveState == 6);
        assert(g_getVehicleCalls == 1 && g_getVehicleRef == 42);
        assert(g_getPedCalls == 1 && g_getPedRef == 43);
        assert(g_loadSizes.size() == 4);
        assert(g_loadSizes[0] == 4 && g_loadSizes[1] == 4 &&
               g_loadSizes[2] == 1 && g_loadSizes[3] == 4);
        delete task;
    }
    Reset();
    {
        Queue<int32>(-1);
        Queue<int32>(-1);
        Queue<uint8>(0);
        Queue<int32>(2);
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(task->m_pTargetVehicle == nullptr);
        assert(task->m_pWaitForPed == nullptr);
        assert(g_getVehicleCalls == 0 && g_getPedCalls == 0);
        delete task;
    }
    Reset();
    {
        // Data fence: a 2-byte fence precedes each load, and
        // UseDataFence is cleared while loading.
        useDataFence = 1;
        Queue<uint16>(0x1234);
        Queue<int32>(-1);
        Queue<uint16>(0x1234);
        Queue<int32>(-1);
        Queue<uint16>(0x1234);
        Queue<uint8>(0);
        Queue<uint16>(0x1234);
        Queue<int32>(2);
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(task->m_iMoveState == 2);
        assert(g_loadSizes.size() == 8);
        for (std::size_t i = 0; i < g_loadFenceStates.size(); ++i)
            assert(g_loadFenceStates[i] == (i % 2 == 0 ? 0 : 1));
        assert(useDataFence == 1);
        delete task;
        useDataFence = 0;
    }

    std::printf("test_task_complex_enter_car_as_passenger_wait: "
                "all passed\n");
    return 0;
}
