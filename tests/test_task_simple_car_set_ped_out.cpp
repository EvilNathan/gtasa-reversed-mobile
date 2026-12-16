// Host tests for CTaskSimpleCarSetPedOut
// (source/game/Task/TaskSimpleCarSetPedOut.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// base CTaskSimple/CTask stubs are strong so they beat the
// weak inert ones in tests/collision_stubs.cpp (same for
// the CWorld::pIgnoreEntity storage the tests observe).
// No libc/libm/std:: stubs; the base-class typeinfo
// stand-in follows the other task tests (foreign base, not
// this class). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include "game/Task/TaskSimpleCarSetPedOut.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
struct Vec {
    float x, y, z;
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

Raw g_vehicle, g_ped, g_handling, g_intelligence, g_pedMatrix,
    g_vehicleMatrix, g_other;
void* g_pedVtable[20];

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_updateStatCalls = 0, g_removeSitCalls = 0;
int g_restartAnimsCalls = 0, g_replaceWeaponCalls = 0;
int g_clearFlagsCalls = 0;
uint8 g_clearFlagsArg = 0;
void* g_clearFlagsVehicle = nullptr;
int g_removePassengerCalls = 0, g_removeDriverCalls = 0;
bool g_removeDriverArg = false;
bool g_isLawResult = false;
int g_changeLawCalls = 0;
uint8 g_changeLawArg = 0;
bool g_garageResult = false;
int g_garageCalls = 0;
Vec g_garagePoint{};
bool g_isPlayerResult = false;
int g_playerOnFootCalls = 0, g_standStillCalls = 0;
int32 g_standStillDuration = 0;
bool g_standStillForever = false, g_standStillTillStopped = true;
float g_standStillBlend = 0.0f;
int g_wanderCalls = 0;
Raw g_wanderTask;
int g_setTaskCalls = 0;
void* g_setTaskManager = nullptr;
void* g_setTaskTask = nullptr;
int32 g_setTaskSlot = -1;
bool g_setTaskUnk = true;
int g_setPedStateCalls = 0;
int32 g_setPedStateArg = -1;
int g_setRotateCalls = 0;
void* g_setRotateMatrix = nullptr;
float g_setRotateHeading = 0.0f;
std::vector<void*> g_sphereResults;
struct SphereCall {
    Vec pos;
    float radius;
    void* entity;
    bool flags[6];
    void* ignore;
};
std::vector<SphereCall> g_sphereCalls;
bool g_losResult = true;
int g_losCalls = 0;
bool g_losFlags[7];
Vec g_losFrom{}, g_losTo{};
int g_pedPosOutCalls = 0;
int32 g_pedPosOutDoor = -1;
void* g_pedPosOutVehicle = nullptr;
bool g_pedPosOutUnk = false;
std::vector<bool> g_testCollisionResults;
int g_testCollisionCalls = 0;

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling,
                   &g_intelligence, &g_pedMatrix, &g_vehicleMatrix,
                   &g_other, &g_wanderTask})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_pedVtable, 0, sizeof(g_pedVtable));
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_updateStatCalls = g_removeSitCalls = 0;
    g_restartAnimsCalls = g_replaceWeaponCalls = 0;
    g_clearFlagsCalls = 0;
    g_clearFlagsArg = 0;
    g_clearFlagsVehicle = nullptr;
    g_removePassengerCalls = g_removeDriverCalls = 0;
    g_removeDriverArg = false;
    g_isLawResult = false;
    g_changeLawCalls = 0;
    g_changeLawArg = 0;
    g_garageResult = false;
    g_garageCalls = 0;
    g_garagePoint = {};
    g_isPlayerResult = false;
    g_playerOnFootCalls = g_standStillCalls = 0;
    g_standStillDuration = 0;
    g_standStillForever = false;
    g_standStillTillStopped = true;
    g_standStillBlend = 0.0f;
    g_wanderCalls = 0;
    g_setTaskCalls = 0;
    g_setTaskManager = g_setTaskTask = nullptr;
    g_setTaskSlot = -1;
    g_setTaskUnk = true;
    g_setPedStateCalls = 0;
    g_setPedStateArg = -1;
    g_setRotateCalls = 0;
    g_setRotateMatrix = nullptr;
    g_setRotateHeading = 0.0f;
    g_sphereResults.clear();
    g_sphereCalls.clear();
    g_losResult = true;
    g_losCalls = 0;
    std::memset(g_losFlags, 0, sizeof(g_losFlags));
    g_losFrom = g_losTo = {};
    g_pedPosOutCalls = 0;
    g_pedPosOutDoor = -1;
    g_pedPosOutVehicle = nullptr;
    g_pedPosOutUnk = false;
    g_testCollisionResults.clear();
    g_testCollisionCalls = 0;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Self = CTaskSimpleCarSetPedOut;
} // namespace

extern "C" {
// Strong: base not reversed yet / storage observed here,
// weak inert stubs exist in tests/collision_stubs.cpp.
void FakeBaseCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void FakeBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 8, nullptr); // m_pParent
}
void FakeBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    return std::malloc(size);
}
void FakeTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    std::free(ptr);
}
void* ignoreEntityStorage asm("_ZN6CWorld13pIgnoreEntityE");
// Inherited vtable slots (base not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
// Base typeinfo stand-in, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

// Weak: already reversed.
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void FakeCleanUpOldReference(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanUpOldReference(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void FakeUpdateStat(void*)
    asm("_ZN4CPed24UpdateStatLeavingVehicleEv");
__attribute__((weak)) void FakeUpdateStat(void*) {
    ++g_updateStatCalls;
}
__attribute__((weak)) void FakeRemoveSit(const void*)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
__attribute__((weak)) void FakeRemoveSit(const void*) {
    ++g_removeSitCalls;
}
__attribute__((weak)) void FakeRestartAnims(void*)
    asm("_ZN4CPed22RestartNonPartialAnimsEv");
__attribute__((weak)) void FakeRestartAnims(void*) {
    ++g_restartAnimsCalls;
}
__attribute__((weak)) void FakeClearFlags(void* vehicle,
                                          uint8 flags)
    asm("_ZN8CVehicle20ClearGettingOutFlagsEh");
__attribute__((weak)) void FakeClearFlags(void* vehicle,
                                          uint8 flags) {
    ++g_clearFlagsCalls;
    g_clearFlagsVehicle = vehicle;
    g_clearFlagsArg = flags;
}
__attribute__((weak)) void FakeRemovePassenger(void*, void*)
    asm("_ZN8CVehicle15RemovePassengerEP4CPed");
__attribute__((weak)) void FakeRemovePassenger(void*, void*) {
    ++g_removePassengerCalls;
}
__attribute__((weak)) void FakeRemoveDriver(void*, bool arg)
    asm("_ZN8CVehicle12RemoveDriverEb");
__attribute__((weak)) void FakeRemoveDriver(void*, bool arg) {
    ++g_removeDriverCalls;
    g_removeDriverArg = arg;
}
__attribute__((weak)) bool FakeIsLaw(const void*)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
__attribute__((weak)) bool FakeIsLaw(const void*) {
    return g_isLawResult;
}
__attribute__((weak)) void FakeChangeLaw(void*, uint8 state)
    asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
__attribute__((weak)) void FakeChangeLaw(void*, uint8 state) {
    ++g_changeLawCalls;
    g_changeLawArg = state;
}
__attribute__((weak)) bool FakeGarage(Vec& point)
    asm("_ZN8CGarages22IsPointWithinAnyGarageER7CVector");
__attribute__((weak)) bool FakeGarage(Vec& point) {
    ++g_garageCalls;
    g_garagePoint = point;
    return g_garageResult;
}
__attribute__((weak)) bool FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool FakeIsPlayer(const void*) {
    return g_isPlayerResult;
}
__attribute__((weak)) void* FakePlayerOnFootCtor(void* mem)
    asm("_ZN23CTaskSimplePlayerOnFootC1Ev");
__attribute__((weak)) void* FakePlayerOnFootCtor(void* mem) {
    ++g_playerOnFootCalls;
    return mem;
}
__attribute__((weak)) void* FakeStandStillCtor(void* mem,
                                                int32 duration,
                                                bool forever,
                                                bool tillStopped,
                                                float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void* FakeStandStillCtor(void* mem,
                                                int32 duration,
                                                bool forever,
                                                bool tillStopped,
                                                float blend) {
    ++g_standStillCalls;
    g_standStillDuration = duration;
    g_standStillForever = forever;
    g_standStillTillStopped = tillStopped;
    g_standStillBlend = blend;
    return mem;
}
__attribute__((weak)) void* FakeWander(const void*)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
__attribute__((weak)) void* FakeWander(const void*) {
    ++g_wanderCalls;
    return g_wanderTask.b;
}
__attribute__((weak)) void FakeSetTask(void* manager, void* task,
                                       int32 slot, bool unk)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void FakeSetTask(void* manager, void* task,
                                       int32 slot, bool unk) {
    ++g_setTaskCalls;
    g_setTaskManager = manager;
    g_setTaskTask = task;
    g_setTaskSlot = slot;
    g_setTaskUnk = unk;
}
__attribute__((weak)) void FakeReplaceWeapon(void*)
    asm("_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv");
__attribute__((weak)) void FakeReplaceWeapon(void*) {
    ++g_replaceWeaponCalls;
}
__attribute__((weak)) void FakeSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void FakeSetPedState(void*, int32 state) {
    ++g_setPedStateCalls;
    g_setPedStateArg = state;
}
__attribute__((weak)) void FakeSetRotateZOnly(void* matrix,
                                              float heading)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
__attribute__((weak)) void FakeSetRotateZOnly(void* matrix,
                                              float heading) {
    ++g_setRotateCalls;
    g_setRotateMatrix = matrix;
    g_setRotateHeading = heading;
}
__attribute__((weak)) void* FakeTestSphere(Vec pos, float radius,
                                            void* entity, bool a,
                                            bool b, bool c, bool d,
                                            bool e, bool f)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntity"
        "bbbbbb");
__attribute__((weak)) void* FakeTestSphere(Vec pos, float radius,
                                            void* entity, bool a,
                                            bool b, bool c, bool d,
                                            bool e, bool f) {
    SphereCall call;
    call.pos = pos;
    call.radius = radius;
    call.entity = entity;
    call.flags[0] = a;
    call.flags[1] = b;
    call.flags[2] = c;
    call.flags[3] = d;
    call.flags[4] = e;
    call.flags[5] = f;
    call.ignore = ignoreEntityStorage;
    g_sphereCalls.push_back(call);
    if (g_sphereResults.empty())
        return nullptr;
    void* result = g_sphereResults.front();
    g_sphereResults.erase(g_sphereResults.begin());
    return result;
}
__attribute__((weak)) bool FakeLos(const Vec& from, const Vec& to,
                                   bool a, bool b, bool c, bool d,
                                   bool e, bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool FakeLos(const Vec& from, const Vec& to,
                                   bool a, bool b, bool c, bool d,
                                   bool e, bool f, bool g) {
    ++g_losCalls;
    g_losFrom = from;
    g_losTo = to;
    g_losFlags[0] = a;
    g_losFlags[1] = b;
    g_losFlags[2] = c;
    g_losFlags[3] = d;
    g_losFlags[4] = e;
    g_losFlags[5] = f;
    g_losFlags[6] = g;
    return g_losResult;
}
__attribute__((weak)) void FakePedPosOut(void*, int32 door,
                                         void* vehicle, bool unk)
    asm("_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb");
__attribute__((weak)) void FakePedPosOut(void*, int32 door,
                                         void* vehicle, bool unk) {
    ++g_pedPosOutCalls;
    g_pedPosOutDoor = door;
    g_pedPosOutVehicle = vehicle;
    g_pedPosOutUnk = unk;
}
} // extern "C"

namespace {
// Ped vtable slot 14 fake (INFERENSI TestCollision).
bool FakeTestCollision(void*, bool arg) {
    assert(!arg);
    ++g_testCollisionCalls;
    if (g_testCollisionResults.empty())
        return false;
    bool result = g_testCollisionResults.front();
    g_testCollisionResults.erase(g_testCollisionResults.begin());
    return result;
}
void UseTestCollision() {
    g_pedVtable[14] =
        reinterpret_cast<void*>(&FakeTestCollision);
}
} // namespace

int main() {
    // Ctor/dtor, type, MakeAbortable, inline setters.
    ResetFakes();
    ignoreEntityStorage = nullptr;
    {
        Self task(Vehicle(), 10, true);
        assert(g_baseCtorCalls == 1);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.m_iTargetDoor == 10);
        assert(task.m_bSwitchOffEngine);
        assert(!task.m_bWarpingOutOfCar);
        assert(!task.m_bFallingOutOfCar);
        assert(!task.m_bKnockedOffBike);
        assert(task.m_nDoorFlagsToClear == 0);
        assert(task.m_nNumGettingInToClear == 0);
        assert(task.GetTaskType() == 816);
        assert(!task.MakeAbortable(Ped(), 2, nullptr));
        task.SetIsWarpingPedOutOfCar();
        task.SetIsFallingOutOfCar();
        task.SetKnockedOffBike();
        task.SetDoorFlagsToClear(0x5A);
        task.SetNumGettingInToClear(3);
        assert(task.m_bWarpingOutOfCar && task.m_bFallingOutOfCar);
        assert(task.m_bKnockedOffBike);
        assert(task.m_nDoorFlagsToClear == 0x5A);
        assert(task.m_nNumGettingInToClear == 3);
    }
    assert(g_cleanupCalls == 1);
    assert(g_baseDtorCalls == 1);
    ResetFakes();
    {
        Self task(nullptr, 8, false);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // Clone copies every field and re-registers.
    ResetFakes();
    {
        Self task(Vehicle(), 11, false);
        task.m_bWarpingOutOfCar = true;
        task.m_bFallingOutOfCar = true;
        task.m_bKnockedOffBike = true;
        task.m_nDoorFlagsToClear = 0x33;
        task.m_nNumGettingInToClear = 2;
        CTask* cloneBase = task.Clone();
        assert(g_allocSizes.size() == 1);
        assert(g_allocSizes[0] == 0x28);
        assert(g_registerCalls == 2);
        Self* clone = static_cast<Self*>(cloneBase);
        assert(clone->m_pTargetVehicle == Vehicle());
        assert(clone->m_iTargetDoor == 11);
        assert(!clone->m_bSwitchOffEngine);
        assert(clone->m_bWarpingOutOfCar);
        assert(clone->m_bFallingOutOfCar);
        assert(clone->m_bKnockedOffBike);
        assert(clone->m_nDoorFlagsToClear == 0x33);
        assert(clone->m_nNumGettingInToClear == 2);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1);
    }

    // ProcessPed: driver path with garage + law enforcer.
    ResetFakes();
    {
        Self task(Vehicle(), 10, false);
        task.SetDoorFlagsToClear(0x0F);
        task.SetNumGettingInToClear(2);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        Put<void*>(g_vehicle.b, 0x5A0, g_ped.b); // driver
        Put<uint8>(g_vehicle.b, 0x5A, 0xF8);
        Put<int32>(g_vehicle.b, 0x684, 5);
        Put<int32>(g_vehicle.b, 0x734, 1); // not boat/slow
        Put<int32>(g_vehicle.b, 0x738, 1);
        Put<uint8>(g_vehicle.b, 0x5E9, 7);
        Put<uint8>(g_vehicle.b, 0x61A, 0xFF);
        Put<uint64>(g_vehicle.b, 0x568, ~uint64(0));
        Put<uint8>(g_vehicle.b, 0x67, 8);
        Put<int32>(g_ped.b, 0x720, 6);
        Put<uint64>(g_ped.b, 0x584, 0x100);
        Put<float>(g_ped.b, 0x68, 1.0f);
        Put<float>(g_ped.b, 0x6C, 2.0f);
        Put<float>(g_ped.b, 0x70, 3.0f);
        Put<Vec>(g_ped.b, 0x8, Vec{1.0f, 2.0f, 3.0f});
        g_isLawResult = true;
        g_garageResult = true;
        assert(task.ProcessPed(Ped()));
        assert(g_updateStatCalls == 1);
        assert(g_removeSitCalls == 1);
        assert(g_restartAnimsCalls == 1);
        // Internal PositionPedOutOfCollision: sphere path,
        // no hits, sight clear -> no reposition.
        assert(g_sphereCalls.size() == 2);
        assert(Near(g_sphereCalls[0].pos.z, 2.8f));
        assert(Near(g_sphereCalls[1].pos.z, 3.2f));
        assert(Near(g_sphereCalls[0].radius, 0.4f));
        assert(g_sphereCalls[0].entity == g_vehicle.b);
        assert(g_sphereCalls[0].ignore == g_vehicle.b);
        assert(g_sphereCalls[0].flags[0] &&
               g_sphereCalls[0].flags[1] &&
               !g_sphereCalls[0].flags[2]);
        assert(g_losCalls == 1);
        assert(g_losFlags[0] && !g_losFlags[1] &&
               !g_losFlags[2] && g_losFlags[3] &&
               !g_losFlags[4] && !g_losFlags[5] &&
               !g_losFlags[6]);
        assert(g_pedPosOutCalls == 0);
        assert(ignoreEntityStorage == nullptr);
        // Velocity zeroed (target +0x738 != 5).
        assert(Near(Get<float>(g_ped.b, 0x68), 0.0f));
        assert(Near(Get<float>(g_ped.b, 0x70), 0.0f));
        assert(g_clearFlagsCalls == 1);
        assert(g_clearFlagsArg == 0x0F);
        assert(Get<uint8>(g_vehicle.b, 0x5E9) == 5);
        assert(g_removeDriverCalls == 1);
        assert(g_removeDriverArg); // !m_bSwitchOffEngine
        assert(g_removePassengerCalls == 0);
        assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x20);
        assert(Get<int32>(g_vehicle.b, 0x684) == 1);
        assert(g_changeLawCalls == 1 && g_changeLawArg == 0);
        assert(g_garageCalls == 1);
        assert(Near(g_garagePoint.x, 1.0f));
        assert(Get<uint8>(g_vehicle.b, 0x61A) == 0xE7);
        assert((Get<uint64>(g_vehicle.b, 0x568) & 0x40) == 0);
        // Wander task at slot 4.
        assert(g_wanderCalls == 1);
        assert(g_setTaskCalls == 1);
        assert(g_setTaskManager == g_intelligence.b + 8);
        assert(g_setTaskTask == g_wanderTask.b);
        assert(g_setTaskSlot == 4 && !g_setTaskUnk);
        assert(g_replaceWeaponCalls == 1);
        assert((Get<uint64>(g_ped.b, 0x28) & 1) == 1);
        assert((Get<uint64>(g_ped.b, 0x584) & 0x100) == 0);
        assert((Get<uint64>(g_ped.b, 0x58C) & 8) == 8);
        assert(g_setPedStateCalls == 1 && g_setPedStateArg == 1);
        assert((Get<uint32>(g_ped.b, 0x64) & 0x8000000) != 0);
    }

    // ProcessPed: passenger, knocked off bike, player task.
    ResetFakes();
    {
        Self task(Vehicle(), 9, true);
        task.SetKnockedOffBike();
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        Put<void*>(g_vehicle.b, 0x5A0, g_other.b); // not driver
        Put<float>(g_ped.b, 0x68, 4.0f);
        g_isPlayerResult = true;
        assert(task.ProcessPed(Ped()));
        assert(g_sphereCalls.empty()); // position step skipped
        assert(Near(Get<float>(g_ped.b, 0x68), 4.0f));
        assert(g_removePassengerCalls == 1);
        assert(g_removeDriverCalls == 0);
        assert(g_playerOnFootCalls == 1);
        assert(g_allocSizes.size() == 1);
        assert(g_allocSizes[0] == 0x48);
        assert(g_setTaskSlot == 4);
        std::free(g_setTaskTask);
    }

    // ProcessPed: stand-still choice, no ped vehicle.
    ResetFakes();
    {
        Self task(Vehicle(), 8, false);
        task.SetIsFallingOutOfCar();
        Put<uint8>(g_ped.b, 0x548, 2);
        Put<float>(g_ped.b, 0x68, 5.0f);
        assert(task.ProcessPed(Ped()));
        // Falling: velocity kept; position step still ran
        // but ped has no vehicle -> untouched.
        assert(Near(Get<float>(g_ped.b, 0x68), 5.0f));
        assert(g_sphereCalls.empty());
        assert(g_standStillCalls == 1);
        assert(g_standStillDuration == 999999);
        assert(g_standStillForever && !g_standStillTillStopped);
        assert(Near(g_standStillBlend, 8.0f));
        assert(g_allocSizes[0] == 0x28);
        std::free(g_setTaskTask);
    }

    // ProcessPed: slow type-9 vehicle flag, incl. NaN quirk.
    for (int i = 0; i < 3; ++i) {
        ResetFakes();
        Self task(Vehicle(), 10, false);
        task.SetKnockedOffBike(); // skip position step only
        // Knocked also skips the slow check, so clear it and
        // let the sphere path run instead.
        task.m_bKnockedOffBike = false;
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        Put<void*>(g_vehicle.b, 0x5A0, g_other.b);
        Put<int32>(g_vehicle.b, 0x734, 9);
        Put<float>(g_vehicle.b, 0x68,
                   i == 0 ? 0.05f
                          : (i == 1 ? std::numeric_limits<float>::
                                          quiet_NaN()
                                    : 0.2f));
        Put<float>(g_vehicle.b, 0x6C, -0.05f);
        assert(task.ProcessPed(Ped()));
        const bool flagged =
            (Get<uint8>(g_vehicle.b, 0x800) & 0x10) != 0;
        assert(flagged == (i != 2));
    }

    // PositionPedOutOfCollision: null vehicle, no fallback.
    ResetFakes();
    Put<float>(g_ped.b, 0x6C4, 1.25f);
    Self::PositionPedOutOfCollision(Ped(), nullptr, 10);
    assert(Near(Get<float>(g_ped.b, 0x6C4), 1.25f));
    assert(g_sphereCalls.empty());

    // Sphere path: blocked by other entity, heading from
    // vehicle matrix, ped matrix rotate.
    ResetFakes();
    {
        Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
        Put<float>(g_vehicleMatrix.b, 0x10, 0.0f);
        Put<float>(g_vehicleMatrix.b, 0x14, -1.0f);
        Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
        Put<Vec>(g_pedMatrix.b, 0x30, Vec{1.0f, 2.0f, 3.0f});
        Put<Vec>(g_vehicleMatrix.b, 0x30, Vec{4.0f, 5.0f, 6.0f});
        Put<int32>(g_vehicle.b, 0x734, 1);
        g_sphereResults = {g_other.b, nullptr};
        Self::PositionPedOutOfCollision(Ped(), Vehicle(), 11);
        const float heading = std::atan2(-0.0f, -1.0f);
        assert(Near(Get<float>(g_ped.b, 0x6C4), heading));
        assert(Near(Get<float>(g_ped.b, 0x6C8), heading));
        assert(g_setRotateCalls == 1);
        assert(g_setRotateMatrix == g_pedMatrix.b);
        assert(g_pedPosOutCalls == 1);
        assert(g_pedPosOutDoor == 11);
        assert(g_pedPosOutVehicle == g_vehicle.b);
        assert(g_pedPosOutUnk);
        assert(ignoreEntityStorage == nullptr);
        assert(Near(g_losFrom.x, 4.0f) && Near(g_losTo.x, 1.0f));
    }

    // Sphere hit equal to vehicle+0x150 is ignored; sight
    // not clear alone still repositions.
    ResetFakes();
    {
        Put<void*>(g_vehicle.b, 0x150, g_other.b);
        Put<float>(g_vehicle.b, 0x14, 0.5f);
        g_sphereResults = {g_other.b, g_other.b};
        Self::PositionPedOutOfCollision(Ped(), Vehicle(), 8);
        assert(g_pedPosOutCalls == 0);
        assert(Near(Get<float>(g_ped.b, 0x14), 0.5f));
        g_losResult = false;
        g_sphereResults = {nullptr, nullptr};
        Self::PositionPedOutOfCollision(Ped(), Vehicle(), 8);
        assert(g_pedPosOutCalls == 1);
    }

    // Boat path: nudge, second probe fails -> inherit
    // velocity and register vehicle at ped+0x6D8.
    ResetFakes();
    UseTestCollision();
    {
        Put<int32>(g_vehicle.b, 0x734, 5);
        Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
        Put<uint8>(g_handling.b, 0xCD, 4);
        Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
        Put<Vec>(g_vehicleMatrix.b, 0x20, Vec{2.0f, 0.0f, 0.0f});
        Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
        Put<Vec>(g_pedMatrix.b, 0x10, Vec{0.0f, 1.0f, 0.0f});
        Put<Vec>(g_pedMatrix.b, 0x30, Vec{10.0f, 10.0f, 10.0f});
        Put<float>(g_vehicle.b, 0x68, 10.0f);
        Put<float>(g_vehicle.b, 0x6C, 20.0f);
        Put<float>(g_vehicle.b, 0x70, 30.0f);
        g_testCollisionResults = {true, false};
        Self::PositionPedOutOfCollision(Ped(), Vehicle(), 10);
        assert(g_testCollisionCalls == 2);
        Vec pos = Get<Vec>(g_pedMatrix.b, 0x30);
        assert(Near(pos.x, 11.0f));  // +0.5 * matrix vec
        assert(Near(pos.y, 9.7f));   // -0.3 probe offset kept
        assert(Near(Get<float>(g_ped.b, 0x68), 9.0f));
        assert(Near(Get<float>(g_ped.b, 0x6C), 18.0f));
        assert(Near(Get<float>(g_ped.b, 0x70), 26.9f));
        assert((Get<uint64>(g_ped.b, 0x584) & 1) == 1);
        assert(Get<void*>(g_ped.b, 0x6D8) == g_vehicle.b);
        assert(g_registerCalls == 1);
        assert(g_registerRef ==
               reinterpret_cast<void**>(
                   static_cast<char*>(g_ped.b) + 0x6D8));
        assert(g_pedPosOutCalls == 0);
    }

    // Boat path: raised probe restores z and repositions;
    // first-probe failure with occupied +0x6D8 registers
    // nothing.
    ResetFakes();
    UseTestCollision();
    {
        Put<int32>(g_vehicle.b, 0x734, 5);
        Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
        Put<uint8>(g_vehicle.b, 0x56B, 0x40);
        Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
        Put<Vec>(g_pedMatrix.b, 0x30, Vec{0.0f, 0.0f, 10.0f});
        g_testCollisionResults = {true, true};
        Self::PositionPedOutOfCollision(Ped(), Vehicle(), 9);
        assert(Near(Get<Vec>(g_pedMatrix.b, 0x30).z, 10.0f));
        assert(g_pedPosOutCalls == 1);
        assert(g_pedPosOutDoor == 9);

        Put<void*>(g_ped.b, 0x6D8, g_other.b);
        g_testCollisionResults = {false};
        Self::PositionPedOutOfCollision(Ped(), Vehicle(), 9);
        assert(Get<void*>(g_ped.b, 0x6D8) == g_other.b);
        assert(g_registerCalls == 0);
    }

    std::printf("all CTaskSimpleCarSetPedOut tests passed\n");
    return 0;
}
