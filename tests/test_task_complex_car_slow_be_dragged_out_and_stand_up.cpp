// Host tests for CTaskComplexCarSlowBeDraggedOutAndStandUp
// (source/game/Task/TaskComplexCarSlowBeDraggedOutAndStandUp.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here. No libc/libm/std:: stubs (malloc/free are the real
// ones) and no vtable/typeinfo stub for the class under test.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <vector>

#include "game/Task/TaskComplexCarSlowBeDraggedOutAndStandUp.h"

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

Raw g_ped, g_vehicle, g_pedVehicle, g_model, g_sub, g_groupOwner;
void* g_subVtable[16];
int g_subType = 823;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
bool g_subAbortResult = false;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_simpleCtorCalls = 0, g_complexCtorCalls = 0;
int g_getUpCtorCalls = 0;
void* g_getUpSelf = nullptr;
int g_leaveCarCtorCalls = 0;
void* g_leaveCarVehicle = nullptr;
int32 g_leaveCarDoor = -1, g_leaveCarDelay = -1;
bool g_leaveCarSensible = true, g_leaveCarForce = false;
bool g_isAlive = true, g_isPlayer = false;
int g_isAliveCalls = 0, g_isPlayerCalls = 0;
int g_eventDeathCtorCalls = 0, g_eventDeathDtorCalls = 0;
bool g_eventDeathArg = true;
int g_eventGroupAddCalls = 0;
void* g_eventGroup = nullptr;
void* g_eventAdded = nullptr;
bool g_eventGroupFlag = true;
void* g_playerPed = nullptr;
int g_findPlayerCalls = 0;
int32 g_findPlayerId = -1;
int g_setRadioCalls = 0;
void* g_setRadioPed = nullptr;
int g_aboutToExitCalls = 0;
void* g_aboutToExitArg = nullptr;
int g_audioCalls = 0;
void* g_audioEntity = nullptr;
int32 g_audioEvent = -1;
float g_audioA = -1.0f, g_audioB = -1.0f;
void* g_audioPhysical = reinterpret_cast<void*>(1);
int g_audioTail = -1;

void Reset() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    std::memset(g_pedVehicle.b, 0, sizeof(g_pedVehicle.b));
    std::memset(g_model.b, 0, sizeof(g_model.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_groupOwner.b, 0, sizeof(g_groupOwner.b));
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 823;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortResult = false;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_simpleCtorCalls = g_complexCtorCalls = 0;
    g_getUpCtorCalls = 0;
    g_getUpSelf = nullptr;
    g_leaveCarCtorCalls = 0;
    g_leaveCarVehicle = nullptr;
    g_leaveCarDoor = g_leaveCarDelay = -1;
    g_leaveCarSensible = true;
    g_leaveCarForce = false;
    g_isAlive = true;
    g_isPlayer = false;
    g_isAliveCalls = g_isPlayerCalls = 0;
    g_eventDeathCtorCalls = g_eventDeathDtorCalls = 0;
    g_eventDeathArg = true;
    g_eventGroupAddCalls = 0;
    g_eventGroup = g_eventAdded = nullptr;
    g_eventGroupFlag = true;
    g_playerPed = nullptr;
    g_findPlayerCalls = 0;
    g_findPlayerId = -1;
    g_setRadioCalls = 0;
    g_setRadioPed = nullptr;
    g_aboutToExitCalls = 0;
    g_aboutToExitArg = nullptr;
    g_audioCalls = 0;
    g_audioEntity = nullptr;
    g_audioEvent = -1;
    g_audioA = g_audioB = -1.0f;
    g_audioPhysical = reinterpret_cast<void*>(1);
    g_audioTail = -1;
    // Ped sits in g_pedVehicle; both vehicles share g_model.
    Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
    Put<void*>(g_ped.b, 0x538, g_groupOwner.b);
    Put<float>(g_ped.b, 0x6AC, 100.0f);
    Put<void*>(g_vehicle.b, 0x4A8, g_model.b);
    Put<void*>(g_pedVehicle.b, 0x4A8, g_model.b);
}
void SetModelByte(uint8 value) { Put<uint8>(g_model.b, 0xDE, value); }

using Task = CTaskComplexCarSlowBeDraggedOutAndStandUp;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(int32 door = 8, bool withVehicle = true) {
    Task* task =
        new Task(withVehicle ? Vehicle() : nullptr, door);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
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
__attribute__((weak)) void StubLeaveCarCtor(
    void*, void* vehicle, int32 door, int32 delay, bool sensible,
    bool force) asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCarCtor(void*, void* vehicle,
                                            int32 door, int32 delay,
                                            bool sensible,
                                            bool force) {
    ++g_leaveCarCtorCalls;
    g_leaveCarVehicle = vehicle;
    g_leaveCarDoor = door;
    g_leaveCarDelay = delay;
    g_leaveCarSensible = sensible;
    g_leaveCarForce = force;
}
__attribute__((weak)) bool StubIsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool StubIsAlive(const void*) {
    ++g_isAliveCalls;
    return g_isAlive;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) void StubEventDeathCtor(void*, bool drowned)
    asm("_ZN11CEventDeathC1Eb");
__attribute__((weak)) void StubEventDeathCtor(void*, bool drowned) {
    ++g_eventDeathCtorCalls;
    g_eventDeathArg = drowned;
}
__attribute__((weak)) void StubEventDeathDtor(void*)
    asm("_ZN11CEventDeathD1Ev");
__attribute__((weak)) void StubEventDeathDtor(void*) {
    ++g_eventDeathDtorCalls;
}
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                             void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                             void* event,
                                             bool flag) {
    ++g_eventGroupAddCalls;
    g_eventGroup = group;
    g_eventAdded = event;
    g_eventGroupFlag = flag;
}
__attribute__((weak)) void StubSetRadioStation(void* ped)
    asm("_ZN4CPed15SetRadioStationEv");
__attribute__((weak)) void StubSetRadioStation(void* ped) {
    ++g_setRadioCalls;
    g_setRadioPed = ped;
}
__attribute__((weak)) void StubAboutToExit(void* audio)
    asm("_ZN21CAEVehicleAudioEntity32PlayerAboutToExitVehicleAsDriverEv");
__attribute__((weak)) void StubAboutToExit(void* audio) {
    ++g_aboutToExitCalls;
    g_aboutToExitArg = audio;
}
__attribute__((weak)) void StubPedAudio(void* audio, int32 event,
                                        float a, float b,
                                        void* physical, int16 c,
                                        int32 d, uint32 e)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
__attribute__((weak)) void StubPedAudio(void* audio, int32 event,
                                        float a, float b,
                                        void* physical, int16 c,
                                        int32 d, uint32 e) {
    ++g_audioCalls;
    g_audioEntity = audio;
    g_audioEvent = event;
    g_audioA = a;
    g_audioB = b;
    g_audioPhysical = physical;
    g_audioTail = c + d + static_cast<int32>(e);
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
void StubGetUpCtor(void* self)
    asm("_ZN30CTaskComplexGetUpAndStandStillC1Ev");
void StubGetUpCtor(void* self) {
    ++g_getUpCtorCalls;
    g_getUpSelf = self;
}
void* StubFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 id) {
    ++g_findPlayerCalls;
    g_findPlayerId = id;
    return g_playerPed;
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
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

int main() {
    // Ctor / type / control / dtor.
    Reset();
    Task* task = MakeTask(8);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTargetDoor == 8);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(task->GetTaskType() == 824);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    delete task;
    assert(g_cleanupCalls == 1);

    // Null vehicle: no register/cleanup.
    Reset();
    task = MakeTask(3, false);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: inline ctor with stored fields, registers again.
    Reset();
    task = MakeTask(9);
    g_registerCalls = 0;
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x28);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x20) == 9);
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    // MakeAbortable: priority gate, then forwards and
    // returns the subtask's result.
    Reset();
    task = MakeTask(8);
    const char eventByte = 0;
    const CEvent* event =
        reinterpret_cast<const CEvent*>(&eventByte);
    assert(!task->MakeAbortable(Ped(), 1, event));
    assert(!task->MakeAbortable(Ped(), 3, event));
    assert(g_subAbortCalls == 0);
    g_subAbortResult = true;
    assert(task->MakeAbortable(Ped(), 2, event));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 2);
    assert(g_subAbortEvent == &eventByte);
    g_subAbortResult = false;
    assert(!task->MakeAbortable(Ped(), 2, event));
    delete task;

    // CreateSubTask 206 / unknown types.
    Reset();
    task = MakeTask(8);
    CTask* sub = task->CreateSubTask(206, Ped());
    assert(g_allocSizes.back() == 0x18);
    assert(g_getUpCtorCalls == 1 && g_getUpSelf == sub);
    std::free(sub);
    const std::size_t allocs = g_allocSizes.size();
    assert(task->CreateSubTask(824, Ped()) == nullptr);
    assert(task->CreateSubTask(0, Ped()) == nullptr);
    assert(task->CreateSubTask(-1, Ped()) == nullptr);
    assert(g_allocSizes.size() == allocs);
    delete task;

    // CreateSubTask 704: door from m_pTargetVehicle's model
    // byte, vehicle from the ped.
    Reset();
    task = MakeTask(8);
    SetModelByte(24);
    sub = task->CreateSubTask(704, Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(g_leaveCarCtorCalls == 1);
    assert(g_leaveCarVehicle == g_pedVehicle.b);
    assert(g_leaveCarDoor == 10 && g_leaveCarDelay == 0);
    assert(!g_leaveCarSensible && g_leaveCarForce);
    std::free(sub);
    SetModelByte(15);
    sub = task->CreateSubTask(704, Ped());
    assert(g_leaveCarDoor == 8);
    std::free(sub);
    SetModelByte(16); // door 8 in the task -> leave via 8
    sub = task->CreateSubTask(704, Ped());
    assert(sub != nullptr && g_leaveCarDoor == 8);
    std::free(sub);
    SetModelByte(0);
    const std::size_t allocs704 = g_allocSizes.size();
    assert(task->CreateSubTask(704, Ped()) == nullptr);
    assert(g_allocSizes.size() == allocs704); // no alloc
    delete task;
    Reset();
    task = MakeTask(10); // model 16 but task door != 8
    SetModelByte(16);
    assert(task->CreateSubTask(704, Ped()) == nullptr);
    delete task;

    // CreateSubTask 816: ped's vehicle, byte 1, zeroed run,
    // uninitialised tail stays 0xAB.
    Reset();
    task = MakeTask(8);
    g_registerCalls = 0;
    sub = task->CreateSubTask(816, Ped());
    assert(g_allocSizes.back() == 0x28);
    assert(g_simpleCtorCalls == 1);
    assert(Get<void*>(sub, 0x10) == g_pedVehicle.b);
    assert(Get<int32>(sub, 0x18) == 8);
    assert(Get<uint8>(sub, 0x1C) == 1);
    for (int i = 0x1D; i <= 0x21; ++i)
        assert(Get<uint8>(sub, i) == 0);
    for (int i = 0x22; i < 0x28; ++i)
        assert(Get<uint8>(sub, i) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_pedVehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) + 0x10));
    std::free(sub);
    // Ped vehicle null: no register.
    Put<void*>(g_ped.b, 0x708, nullptr);
    sub = task->CreateSubTask(816, Ped());
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(g_registerCalls == 1);
    std::free(sub);
    delete task;

    // CreateSubTask 823: inline dragged-out, draggedBySelf
    // false, utility null, tail uninitialised.
    Reset();
    task = MakeTask(10);
    g_registerCalls = 0;
    sub = task->CreateSubTask(823, Ped());
    assert(g_allocSizes.back() == 0x30);
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<int32>(sub, 0x20) == 10);
    assert(Get<uint8>(sub, 0x24) == 0);
    assert(Get<void*>(sub, 0x28) == nullptr);
    for (int i = 0x25; i < 0x28; ++i)
        assert(Get<uint8>(sub, i) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) + 0x18));
    std::free(sub);
    delete task;
    Reset();
    task = MakeTask(8, false); // null vehicle: no register
    sub = task->CreateSubTask(823, Ped());
    assert(Get<void*>(sub, 0x18) == nullptr);
    assert(g_registerCalls == 0);
    std::free(sub);
    delete task;

    // CreateNextSubTask: 206 calls IsPlayer, discards it.
    Reset();
    task = MakeTask(8);
    g_subType = 206;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_isPlayerCalls == 1 && g_isAliveCalls == 0);
    g_subType = 704;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_isPlayerCalls == 1 && g_isAliveCalls == 0);
    delete task;

    // CreateNextSubTask: 823 + alive + health > 0 -> 206.
    Reset();
    task = MakeTask(8);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x18);
    assert(g_getUpCtorCalls == 1);
    assert(g_eventGroupAddCalls == 0);
    std::free(sub);
    delete task;

    // CreateNextSubTask: 823 + dead / health <= 0 / NaN ->
    // death event queued, nullptr.
    for (int mode = 0; mode < 4; ++mode) {
        Reset();
        task = MakeTask(8);
        if (mode == 0)
            g_isAlive = false;
        else if (mode == 1)
            Put<float>(g_ped.b, 0x6AC, 0.0f);
        else if (mode == 2)
            Put<float>(g_ped.b, 0x6AC, -5.0f);
        else
            Put<float>(g_ped.b, 0x6AC,
                       std::numeric_limits<float>::quiet_NaN());
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_getUpCtorCalls == 0);
        assert(g_eventDeathCtorCalls == 1 && !g_eventDeathArg);
        assert(g_eventGroupAddCalls == 1);
        assert(g_eventGroup == g_groupOwner.b + 0xC8);
        assert(g_eventAdded != nullptr && !g_eventGroupFlag);
        assert(g_eventDeathDtorCalls == 1);
        delete task;
    }

    // CreateFirstSubTask: player ped -> about-to-exit audio
    // on the ped vehicle's audio entity; model 15 -> 704.
    Reset();
    task = MakeTask(8);
    g_playerPed = g_ped.b;
    SetModelByte(15);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_findPlayerCalls == 1 && g_findPlayerId == 0);
    assert(g_aboutToExitCalls == 1);
    assert(g_aboutToExitArg == g_pedVehicle.b + 0x198);
    assert(g_setRadioCalls == 0 && g_audioCalls == 0);
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    assert(g_leaveCarDoor == 8);
    std::free(sub);
    delete task;

    // CreateFirstSubTask: ped is the driver (not player) ->
    // SetRadioStation; model 24 -> 704 via door 10.
    Reset();
    task = MakeTask(8);
    Put<void*>(g_pedVehicle.b, 0x5A0, g_ped.b);
    SetModelByte(24);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_aboutToExitCalls == 0);
    assert(g_setRadioCalls == 1 && g_setRadioPed == g_ped.b);
    assert(sub != nullptr && g_leaveCarDoor == 10);
    std::free(sub);
    delete task;

    // CreateFirstSubTask: neither player nor driver, model
    // 16 + door 8 -> 704; model 16 + door 10 -> 823 silent.
    Reset();
    task = MakeTask(8);
    SetModelByte(16);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_setRadioCalls == 0 && g_aboutToExitCalls == 0);
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    std::free(sub);
    delete task;
    Reset();
    task = MakeTask(10);
    SetModelByte(16);
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x30);
    assert(g_audioCalls == 0);
    std::free(sub);
    delete task;

    // CreateFirstSubTask audio: mask byte 13, door 8 -> 70,
    // door 10 -> 69, other door silent; all -> 823.
    Reset();
    task = MakeTask(8);
    SetModelByte(13);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_audioCalls == 1 && g_audioEvent == 70);
    assert(g_audioEntity == g_ped.b + 0x198);
    assert(g_audioA == 0.0f && g_audioB == 1.0f);
    assert(g_audioPhysical == nullptr && g_audioTail == 0);
    assert(sub != nullptr && g_allocSizes.back() == 0x30);
    std::free(sub);
    delete task;
    Reset();
    task = MakeTask(10);
    SetModelByte(28);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_audioCalls == 1 && g_audioEvent == 69);
    std::free(sub);
    delete task;
    Reset();
    task = MakeTask(9);
    SetModelByte(0);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_audioCalls == 0);
    assert(sub != nullptr && g_allocSizes.back() == 0x30);
    std::free(sub);
    delete task;

    // CreateFirstSubTask audio: bytes 1 -> 71, 17 -> 73,
    // byte > 28 silent; all -> 823.
    Reset();
    task = MakeTask(9);
    SetModelByte(1);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_audioCalls == 1 && g_audioEvent == 71);
    std::free(sub);
    SetModelByte(17);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_audioCalls == 2 && g_audioEvent == 73);
    std::free(sub);
    SetModelByte(29);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_audioCalls == 2);
    assert(sub != nullptr && g_allocSizes.back() == 0x30);
    std::free(sub);
    delete task;

    std::printf(
        "test_task_complex_car_slow_be_dragged_out_and_stand_up: "
        "ok\n");
    return 0;
}
