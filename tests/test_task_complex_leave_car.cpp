// Host tests for CTaskComplexLeaveCar
// (source/game/Task/TaskComplexLeaveCar.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here. No libc/libm/std:: stubs (malloc/free/sqrtf and the
// global new/delete are the real ones). The base-class
// typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexLeaveCar.h"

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

Raw g_ped, g_vehicle, g_sub, g_event, g_group, g_handling;
void* g_subVtable[16];
void* g_eventVtable[8];
void* g_vehicleVtable[64];
int g_subType = 719;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
int g_eventType = 9;
bool g_vehicleSlot56 = false, g_vehicleSlot58 = true;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbort;
}
int32 FakeEventType(const void*) { return g_eventType; }
bool FakeSlot56(const void*) { return g_vehicleSlot56; }
bool FakeSlot58(const void*, int32) { return g_vehicleSlot58; }

struct Call {
    const char* name;
    void* self;
    void* vehicle;
    int32 a;
    int32 b;
    float f1;
    float f2;
    void* lineUp;
};
std::vector<Call> g_calls;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
bool g_isPlayer = false;
int g_setPedStateCalls = 0, g_setPedStateArg = -1;
int g_radioCalls = 0, g_audioCalls = 0;
int32 g_computeDoor = 10, g_doorFlag = 0x2A;
bool g_isRoom = true, g_hasDoorToClose = true;
std::vector<bool> g_isRoomSeq;
int g_isRoomCalls = 0, g_hasDoorCalls = 0;
bool g_doorsFreeA = false, g_doorsFreeB = false;
int g_clearFlagsCalls = 0, g_setFlagsCalls = 0;
uint8 g_clearFlagsArg = 0, g_setFlagsArg = 0;
bool g_isDriver = false, g_isPassenger = false;
int32 g_doorStatus = 0;
int g_getDoorStatusCalls = 0, g_setDoorStatusCalls = 0;
uint32 g_setDoorStatusArg = 0;
int g_blendCalls = 0;
int32 g_blendAnim = -1;
float g_blendDelta = 0;
bool g_verticalHit = false;
int g_verticalCalls = 0;
float g_verticalDist = 0;
bool g_verticalBools[6] = {};
int32 g_vehicleRef = 7;
void* g_poolVehicle = nullptr;
int g_getVehicleCalls = 0;
void* g_groupPtr = nullptr;
bool g_isLeader = false;
int g_addEventCalls = 0, g_groupEventCtorCalls = 0;
int g_groupEventDtorCalls = 0, g_editableCtorCalls = 0;
int g_lineUpDtorCalls = 0;
float g_lineUpVec[3] = {};
int32 g_lineUpArgs[3] = {};
int g_closeAbortCalls = 0, g_setPedOutProcessCalls = 0;
int g_closeDtorCalls = 0, g_setPedOutDtorCalls = 0;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;

void Record(const char* name, void* self, void* vehicle, int32 a,
            int32 b = 0, void* lineUp = nullptr) {
    g_calls.push_back(
        {name, self, vehicle, a, b, 0.0f, 0.0f, lineUp});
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
    std::memset(g_event.b, 0, sizeof(g_event.b));
    std::memset(g_group.b, 0, sizeof(g_group.b));
    std::memset(g_handling.b, 0, sizeof(g_handling.b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_vehicle.b, 0, g_vehicleVtable);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    g_subType = 719;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_eventType = 9;
    g_vehicleSlot56 = false;
    g_vehicleSlot58 = true;
    g_calls.clear();
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_isPlayer = false;
    g_setPedStateCalls = 0;
    g_setPedStateArg = -1;
    g_radioCalls = g_audioCalls = 0;
    g_computeDoor = 10;
    g_doorFlag = 0x2A;
    g_isRoom = true;
    g_isRoomSeq.clear();
    g_hasDoorToClose = true;
    g_isRoomCalls = g_hasDoorCalls = 0;
    g_doorsFreeA = g_doorsFreeB = false;
    g_clearFlagsCalls = g_setFlagsCalls = 0;
    g_clearFlagsArg = g_setFlagsArg = 0;
    g_isDriver = g_isPassenger = false;
    g_doorStatus = 0;
    g_getDoorStatusCalls = g_setDoorStatusCalls = 0;
    g_setDoorStatusArg = 0;
    g_blendCalls = 0;
    g_blendAnim = -1;
    g_blendDelta = 0;
    g_verticalHit = false;
    g_verticalCalls = 0;
    g_vehicleRef = 7;
    g_poolVehicle = g_vehicle.b;
    g_getVehicleCalls = 0;
    g_groupPtr = nullptr;
    g_isLeader = false;
    g_addEventCalls = g_groupEventCtorCalls = 0;
    g_groupEventDtorCalls = g_editableCtorCalls = 0;
    g_lineUpDtorCalls = 0;
    g_closeAbortCalls = g_setPedOutProcessCalls = 0;
    g_closeDtorCalls = g_setPedOutDtorCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_fenceCalls = g_serializeErrors = 0;
}

using Task = CTaskComplexLeaveCar;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(int32 door = 8, int32 delay = 100,
               bool sensible = true, bool force = false,
               bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr, door,
                          delay, sensible, force);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void FreeTask(CTask* task) { std::free(task); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*,
                                        void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void StubSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void*, int32 state) {
    ++g_setPedStateCalls;
    g_setPedStateArg = state;
}
__attribute__((weak)) void StubRadio(void*)
    asm("_ZN4CPed15SetRadioStationEv");
__attribute__((weak)) void StubRadio(void*) { ++g_radioCalls; }
__attribute__((weak)) bool StubIsLeader(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
__attribute__((weak)) bool StubIsLeader(const void*, const void*) {
    return g_isLeader;
}
__attribute__((weak)) void StubAddEvent(void*, void*)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
__attribute__((weak)) void StubAddEvent(void*, void*) {
    ++g_addEventCalls;
}
__attribute__((weak)) void StubAudio(void*)
    asm("_ZN21CAEVehicleAudioEntity32PlayerAboutToExitVehicleAsDriver"
        "Ev");
__attribute__((weak)) void StubAudio(void*) { ++g_audioCalls; }
__attribute__((weak)) int32 StubComputeDoor(const void*,
                                            const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
__attribute__((weak)) int32 StubComputeDoor(const void*,
                                            const void*) {
    return g_computeDoor;
}
__attribute__((weak)) int32 StubDoorFlag(const void*, int32, bool)
    asm("_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib");
__attribute__((weak)) int32 StubDoorFlag(const void*, int32, bool) {
    return g_doorFlag;
}
__attribute__((weak)) bool StubIsRoom(const void*, int32, void*)
    asm("_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehicleiP7CVector");
__attribute__((weak)) bool StubIsRoom(const void*, int32, void*) {
    ++g_isRoomCalls;
    if (!g_isRoomSeq.empty()) {
        const bool r = g_isRoomSeq.front();
        g_isRoomSeq.erase(g_isRoomSeq.begin());
        return r;
    }
    return g_isRoom;
}
__attribute__((weak)) bool StubHasDoor(const void*, int32)
    asm("_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei");
__attribute__((weak)) bool StubHasDoor(const void*, int32) {
    ++g_hasDoorCalls;
    return g_hasDoorToClose;
}
void StubCheckDoors(const void*, int32,
                                          bool& a, bool& b)
    asm("_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse20CheckDoorsFreeOfPeds"
        "ERK8CVehicleiRbS3_");
void StubCheckDoors(const void*, int32,
                                          bool& a, bool& b) {
    a = g_doorsFreeA;
    b = g_doorsFreeB;
}
__attribute__((weak)) void StubClearFlags(void*, uint8 flags)
    asm("_ZN8CVehicle20ClearGettingOutFlagsEh");
__attribute__((weak)) void StubClearFlags(void*, uint8 flags) {
    ++g_clearFlagsCalls;
    g_clearFlagsArg = flags;
}
__attribute__((weak)) void StubSetFlags(void*, uint8 flags)
    asm("_ZN8CVehicle18SetGettingOutFlagsEh");
__attribute__((weak)) void StubSetFlags(void*, uint8 flags) {
    ++g_setFlagsCalls;
    g_setFlagsArg = flags;
}
__attribute__((weak)) bool StubIsDriver(const void*, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) bool StubIsDriver(const void*, const void*) {
    return g_isDriver;
}
__attribute__((weak)) bool StubIsPassenger(const void*,
                                           const void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
__attribute__((weak)) bool StubIsPassenger(const void*,
                                           const void*) {
    return g_isPassenger;
}
__attribute__((weak)) int32 StubGetDoorStatus(const void*, int32)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
__attribute__((weak)) int32 StubGetDoorStatus(const void*, int32) {
    ++g_getDoorStatusCalls;
    return g_doorStatus;
}
__attribute__((weak)) void StubSetDoorStatus(void*, int32,
                                             uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
__attribute__((weak)) void StubSetDoorStatus(void*, int32,
                                             uint32 status) {
    ++g_setDoorStatusCalls;
    g_setDoorStatusArg = status;
}
__attribute__((weak)) void* StubBlend(void*, int32, int32 anim,
                                       float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int32, int32 anim,
                                       float delta) {
    ++g_blendCalls;
    g_blendAnim = anim;
    g_blendDelta = delta;
    return nullptr;
}
__attribute__((weak)) bool StubVertical(const void*, float dist,
                                        void*, void** entity,
                                        bool a, bool b, bool c,
                                        bool d, bool e, bool f,
                                        void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntity"
        "bbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool StubVertical(const void*, float dist,
                                        void*, void** entity,
                                        bool a, bool b, bool c,
                                        bool d, bool e, bool f,
                                        void*) {
    ++g_verticalCalls;
    g_verticalDist = dist;
    g_verticalBools[0] = a;
    g_verticalBools[1] = b;
    g_verticalBools[2] = c;
    g_verticalBools[3] = d;
    g_verticalBools[4] = e;
    g_verticalBools[5] = f;
    *entity = nullptr;
    return g_verticalHit;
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
void StubTaskDelete(void* p) { std::free(p); }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) { Put<void*>(self, 0x8, nullptr); }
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
void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* StubGetPedsGroup(const void*) { return g_groupPtr; }
void* StubEventNew(std::size_t size) asm("_ZN6CEventnwEm");
void* StubEventNew(std::size_t size) {
    g_allocSizes.push_back(size);
    return std::malloc(size);
}
void StubEditableCtor(void*)
    asm("_ZN22CEventEditableResponseC2Ev");
void StubEditableCtor(void*) { ++g_editableCtorCalls; }
void StubGroupEventCtor(void*, void*, void*)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
void StubGroupEventCtor(void*, void*, void*) {
    ++g_groupEventCtorCalls;
}
void StubGroupEventDtor(void*) asm("_ZN16CEventGroupEventD1Ev");
void StubGroupEventDtor(void*) { ++g_groupEventDtorCalls; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }

void StubCloseDoor(void* s, void* v, int32 d, void* l)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutsideC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void StubCloseDoor(void* s, void* v, int32 d, void* l) {
    Record("CloseDoor", s, v, d, 0, l);
}
void StubCloseDoorDtor(void*)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutsideD1Ev");
void StubCloseDoorDtor(void*) { ++g_closeDtorCalls; }
bool StubCloseAbort(void*, void*, int32, const void*)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutside13MakeAbortableEP4CPedi"
        "PK6CEvent");
bool StubCloseAbort(void*, void*, int32, const void*) {
    ++g_closeAbortCalls;
    return true;
}
void StubGetOut(void* s, void* v, int32 d, void* l)
    asm("_ZN20CTaskSimpleCarGetOutC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void StubGetOut(void* s, void* v, int32 d, void* l) {
    Record("GetOut", s, v, d, 0, l);
}
void StubJumpOut(void* s, void* v, int32 d, void* l)
    asm("_ZN21CTaskSimpleCarJumpOutC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void StubJumpOut(void* s, void* v, int32 d, void* l) {
    Record("JumpOut", s, v, d, 0, l);
}
void StubSetPedOut(void* s, void* v, int32 d, bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void StubSetPedOut(void* s, void* v, int32 d, bool sensible) {
    Record("SetPedOut", s, v, d, sensible ? 1 : 0);
}
void StubSetPedOutDtor(void*)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
void StubSetPedOutDtor(void*) { ++g_setPedOutDtorCalls; }
bool StubSetPedOutProcess(void*, void*)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
bool StubSetPedOutProcess(void*, void*) {
    ++g_setPedOutProcessCalls;
    return true;
}
void StubForcePedOut(void* s, void* v, int32 d)
    asm("_ZN25CTaskSimpleCarForcePedOutC1EP8CVehiclei");
void StubForcePedOut(void* s, void* v, int32 d) {
    Record("ForcePedOut", s, v, d);
}
void StubWaitForDoor(void* s, void* v, int32 d, int32 a)
    asm("_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC1EP8CVehicleii");
void StubWaitForDoor(void* s, void* v, int32 d, int32 a) {
    Record("WaitForDoor", s, v, d, a);
}
void StubWaitToSlow(void* s, void* v, int32 a)
    asm("_ZN28CTaskSimpleCarWaitToSlowDownC1EP8CVehiclei");
void StubWaitToSlow(void* s, void* v, int32 a) {
    Record("WaitToSlowDown", s, v, a);
}
void StubDragged(void* s, void* v, int32 d, bool b)
    asm("_ZN31CTaskComplexCarSlowBeDraggedOutC1EP8CVehicleib");
void StubDragged(void* s, void* v, int32 d, bool b) {
    Record("SlowBeDraggedOut", s, v, d, b ? 1 : 0);
}
void StubDie(void* s, int32 group, int32 anim, float blend,
             float speed)
    asm("_ZN14CTaskSimpleDieC1E12AssocGroupId11AnimationIdff");
void StubDie(void* s, int32 group, int32 anim, float blend,
             float speed) {
    g_calls.push_back(
        {"Die", s, nullptr, group, anim, blend, speed, nullptr});
}
void StubGetUp(void* s)
    asm("_ZN30CTaskComplexGetUpAndStandStillC1Ev");
void StubGetUp(void* s) { Record("GetUp", s, nullptr, 0); }
void StubLineUp(void*, const void* vec, int32 a, int32 b, int32 d)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void StubLineUp(void*, const void* vec, int32 a, int32 b,
                int32 d) {
    std::memcpy(g_lineUpVec, vec, sizeof(g_lineUpVec));
    g_lineUpArgs[0] = a;
    g_lineUpArgs[1] = b;
    g_lineUpArgs[2] = d;
    Record("LineUp", nullptr, nullptr, d);
}
void StubLineUpDtor(void*)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
void StubLineUpDtor(void*) { ++g_lineUpDtorCalls; }
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    Task* task = MakeTask(8, 100, true, false);
    assert(task->GetTaskType() == 704);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTargetDoor == 8 && task->m_iDelayTime == 100);
    assert(task->m_bSensibleLeaveCar && !task->m_bForceGetOut);
    assert(!task->m_bDie && !task->m_pTaskUtilityLineUpPedWithCar);
    assert(task->m_nDoorFlagsSet == 0 &&
           task->m_nNumGettingInSet == 0);
    assert(task->m_dieAnim == 15 && task->m_fDieAnimBlendDelta == 4.0f);
    assert(task->m_fDieAnimSpeed == 1.0f && task->m_bIsInAir == 0);
    assert(g_registerCalls == 1);
    // Clone preserves bool bytes > 1 (halfword copy quirk).
    Put<uint8>(task, 0x28, 3);
    Put<uint8>(task, 0x29, 5);
    task->m_bDie = true;
    CTask* clone = task->Clone();
    assert(Get<uint8>(clone, 0x28) == 3);
    assert(Get<uint8>(clone, 0x29) == 5);
    assert(Get<uint8>(clone, 0x2A) == 0);
    assert(g_registerCalls == 2);
    FreeTask(clone);
    // Dtor clears flags/count, cleans reference, deletes line-up.
    task->CreateTaskUtilityLineUpPedWithCar(Ped());
    assert(task->m_pTaskUtilityLineUpPedWithCar != nullptr);
    assert(g_lineUpVec[0] == 0 && g_lineUpArgs[2] == 8);
    task->m_nDoorFlagsSet = 0x11;
    task->m_nNumGettingInSet = 2;
    Put<uint8>(g_vehicle.b, 0x5E9, 5);
    delete task;
    assert(g_clearFlagsCalls == 1 && g_clearFlagsArg == 0x11);
    assert(Get<uint8>(g_vehicle.b, 0x5E9) == 3);
    assert(g_cleanupCalls == 1 && g_lineUpDtorCalls == 1);
    // Null vehicle: no register, no cleanup.
    ResetFakes();
    Task* bare = MakeTask(0, 0, false, false, false);
    assert(g_registerCalls == 0);
    delete bare;
    assert(g_cleanupCalls == 0 && g_clearFlagsCalls == 0);
}

void TestCreateSubTask() {
    ResetFakes();
    Task* task = MakeTask(9, 250, true, false);
    CTask* sub = task->CreateSubTask(202, Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<int32>(sub, 0x1C) == -1);
    FreeTask(sub);
    sub = task->CreateSubTask(206, Ped());
    assert(FindCall("GetUp") && g_allocSizes.back() == 0x18);
    FreeTask(sub);
    task->m_dieAnim = 36;
    task->m_fDieAnimBlendDelta = 1000.0f;
    task->m_fDieAnimSpeed = 0.5f;
    sub = task->CreateSubTask(212, Ped());
    const Call* die = FindCall("Die");
    assert(die && die->a == 0 && die->b == 36);
    assert(die->f1 == 1000.0f && die->f2 == 0.5f);
    FreeTask(sub);
    sub = task->CreateSubTask(716, Ped());
    assert(g_allocSizes.back() == 0x28);
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<int32>(sub, 0x20) == 0);
    FreeTask(sub);
    sub = task->CreateSubTask(719, Ped());
    assert(g_allocSizes.back() == 0x88);
    assert(Get<void*>(sub, 0x10) == g_vehicle.b);
    assert(Get<int32>(sub, 0x74) == 250);
    assert(Get<int32>(sub, 0x34) == -1);
    assert((Get<uint8>(sub, 0x70) & 0xF) == 0x8);
    FreeTask(sub);
    struct Case {
        int32 type;
        const char* name;
        std::size_t size;
    };
    const Case cases[] = {{806, "CloseDoor", 0x38},
                          {810, "WaitForDoor", 0x20},
                          {813, "GetOut", 0x40},
                          {814, "JumpOut", 0x40},
                          {815, "ForcePedOut", 0x20},
                          {816, "SetPedOut", 0x28},
                          {823, "SlowBeDraggedOut", 0x30}};
    for (const Case& c : cases) {
        g_calls.clear();
        sub = task->CreateSubTask(c.type, Ped());
        const Call* call = FindCall(c.name);
        assert(call && call->vehicle == g_vehicle.b);
        assert(call->a == 9);
        assert(g_allocSizes.back() == c.size);
        FreeTask(sub);
    }
    // 809 argument selection.
    auto waitArg = [&]() {
        g_calls.clear();
        CTask* s = task->CreateSubTask(809, Ped());
        const Call* call = FindCall("WaitToSlowDown");
        assert(call);
        const int32 arg = call->a;
        FreeTask(s);
        return arg;
    };
    task->m_bDie = true;
    assert(waitArg() == 2);
    task->m_bDie = false;
    task->m_bSensibleLeaveCar = false;
    assert(waitArg() == 2);
    task->m_bSensibleLeaveCar = true;
    g_isPlayer = true;
    assert(waitArg() == 0);
    g_isPlayer = false;
    assert(waitArg() == 1);
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    FreeTask(task);
}

void TestPrepare() {
    ResetFakes();
    Task* task = MakeTask(0, 0, true, false);
    task->ComputeTargetDoor(Ped());
    assert(task->m_iTargetDoor == 10);
    g_computeDoor = 11;
    task->ComputeTargetDoor(Ped()); // nonzero: untouched
    assert(task->m_iTargetDoor == 10);
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
    Put<uint8>(g_vehicle.b, 0x500, 9);
    Put<uint8>(g_vehicle.b, 0x4EA, 9);
    Put<uint8>(g_vehicle.b, 0x5A, 0xFF);
    Put<uint8>(g_vehicle.b, 0x5E9, 4);
    task->PrepareVehicleForPedExit(Ped());
    assert(task->m_nDoorFlagsSet == 0x2A && g_setFlagsArg == 0x2A);
    assert(task->m_nNumGettingInSet == 1);
    assert(Get<uint8>(g_vehicle.b, 0x5E9) == 5);
    assert(Get<uint8>(g_vehicle.b, 0x500) == 0);
    assert(Get<uint8>(g_vehicle.b, 0x4EA) == 0);
    // Not player: the 0x5A byte is untouched.
    assert(Get<uint8>(g_vehicle.b, 0x5A) == 0xFF);
    g_isPlayer = true;
    task->PrepareVehicleForPedExit(Ped());
    assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x4F);
    task->PreparePedForVehicleExit(Ped());
    assert(g_setPedStateCalls == 1 && g_setPedStateArg == 0);
    FreeTask(task);
}

void TestMakeAbortable() {
    ResetFakes();
    Task* bare = MakeTask(8, 0, true, false, false);
    assert(bare->MakeAbortable(Ped(), 3, nullptr));
    FreeTask(bare);
    Task* task = MakeTask(8, 0, true, false);
    assert(!task->MakeAbortable(Ped(), 3, nullptr));
    // Priority 2, ped not in vehicle: just clears flags.
    task->m_nDoorFlagsSet = 0x22;
    task->m_nNumGettingInSet = 1;
    Put<uint8>(g_vehicle.b, 0x5E9, 3);
    assert(task->MakeAbortable(Ped(), 2, nullptr));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 2);
    assert(g_clearFlagsArg == 0x22 && task->m_nDoorFlagsSet == 0);
    assert(Get<uint8>(g_vehicle.b, 0x5E9) == 2);
    assert(CountCalls("CloseDoor") == 0);
    // Priority 2, ped in vehicle: stack close-door + set-ped-out.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    Put<uint8>(g_ped.b, 0x585, 1);
    assert(task->MakeAbortable(Ped(), 2, nullptr));
    assert(CountCalls("CloseDoor") == 1 && g_closeAbortCalls == 1);
    assert(CountCalls("SetPedOut") == 1);
    assert(g_setPedOutProcessCalls == 1);
    assert(g_closeDtorCalls == 1 && g_setPedOutDtorCalls == 1);
    FreeTask(task);
    // Priority 1, subtask 212 then 719 check / abort path.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 212;
    task->m_nDoorFlagsSet = 0x33;
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    assert(g_subAbortPriority == 1 && g_clearFlagsArg == 0x33);
    g_subAbort = false;
    assert(!task->MakeAbortable(Ped(), 1, nullptr));
    FreeTask(task);
    // Priority 1, subtask 809 with event type 9 flags.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 809;
    Put<uint8>(g_event.b, 0x48, 1);
    Put<uint8>(g_event.b, 0xD, 1);
    assert(task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
    Put<uint8>(g_event.b, 0xD, 0);
    assert(!task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
    FreeTask(task);
    // Priority 1, subtask 719: tail abort.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 719;
    assert(task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
    assert(g_subAbortCalls == 1);
    assert(!task->MakeAbortable(Ped(), 1, nullptr));
    FreeTask(task);
    // Priority 1, subtask 814, event 66, ped float below -0.3.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 814;
    g_eventType = 66;
    Put<float>(g_ped.b, 0x70, -1.0f);
    assert(!task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
    assert(g_blendCalls == 1 && g_blendAnim == 125);
    assert(g_blendDelta == 16.0f);
    Put<float>(g_ped.b, 0x70, 0.0f);
    assert(!task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
    assert(g_blendCalls == 1);
    FreeTask(task);
    // 814, event 33: isInAir set; record 46 + slot56 false +
    // slow vehicle + player + no ground hit -> blend 8.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 814;
    g_eventType = 33;
    Put<int32>(g_ped.b, 0x730, 46);
    Put<int32>(g_vehicle.b, 0x738, 4);
    g_isPlayer = true;
    g_verticalHit = false;
    assert(!task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
    assert(task->m_bIsInAir == 1);
    assert(g_verticalCalls == 1 && g_verticalDist == -10.0f);
    assert(g_verticalBools[0] && !g_verticalBools[1] &&
           g_verticalBools[4] && !g_verticalBools[5]);
    assert(g_blendCalls == 1 && g_blendDelta == 8.0f);
    FreeTask(task);
}

void TestCreateNext() {
    ResetFakes();
    Task* task = MakeTask(8, 0, true, false);
    g_subType = 206;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    Put<uint8>(g_ped.b, 0x585, 1);
    CTask* sub = task->CreateNextSubTask(Ped());
    assert(FindCall("SetPedOut"));
    FreeTask(sub);
    g_subType = 999;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    // 716/816 die gate.
    g_subType = 716;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    task->m_bDie = true;
    sub = task->CreateNextSubTask(Ped());
    assert(FindCall("Die"));
    FreeTask(sub);
    task->m_bDie = false;
    // 806 resets die anim, set ped out.
    g_subType = 806;
    task->m_dieAnim = 99;
    sub = task->CreateNextSubTask(Ped());
    assert(task->m_dieAnim == 15 && FindCall("SetPedOut"));
    FreeTask(sub);
    // 823 die anim 36 + vehicle 684 5->1.
    g_subType = 823;
    Put<int32>(g_vehicle.b, 0x684, 5);
    sub = task->CreateNextSubTask(Ped());
    assert(task->m_dieAnim == 36);
    assert(task->m_fDieAnimBlendDelta == 1000.0f);
    assert(task->m_fDieAnimSpeed == 0.5f);
    assert(Get<int32>(g_vehicle.b, 0x684) == 1);
    FreeTask(sub);
    FreeTask(task);
    // 719: not in vehicle / neither driver nor passenger.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 719;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<uint64>(g_ped.b, 0x584, uint64(1) << 8);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert((Get<uint64>(g_ped.b, 0x584) & 0x100) == 0);
    // Passenger, doors not free, no force -> wait (810->809 is
    // only via 810; here doorsFreeB gives 810 task).
    Put<uint8>(g_ped.b, 0x585, 1); // cleared above (same bit)
    g_isPassenger = true;
    g_doorsFreeB = true;
    sub = task->CreateNextSubTask(Ped());
    assert(FindCall("WaitForDoor"));
    FreeTask(sub);
    // Force + doorsFreeA -> 809 wait-to-slow-down.
    g_calls.clear();
    task->m_bForceGetOut = true;
    g_doorsFreeA = true;
    sub = task->CreateNextSubTask(Ped());
    assert(FindCall("WaitToSlowDown"));
    FreeTask(sub);
    // Neither -> 1302 -> nullptr.
    g_doorsFreeA = false;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    FreeTask(task);
}

void TestCreateNext809() {
    ResetFakes();
    Task* task = MakeTask(8, 0, true, false);
    g_subType = 809;
    // Slot 58 false: prepare + jump out.
    g_vehicleSlot58 = false;
    CTask* sub = task->CreateNextSubTask(Ped());
    assert(FindCall("JumpOut") && g_setFlagsCalls == 1);
    assert(g_setPedStateCalls == 1);
    FreeTask(sub);
    // Room at door, alive: line-up + get out.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 809;
    sub = task->CreateNextSubTask(Ped());
    assert(FindCall("LineUp") && FindCall("GetOut"));
    assert(task->m_pTaskUtilityLineUpPedWithCar != nullptr);
    FreeTask(sub);
    FreeTask(task);
    // No room at door 8, driver seat taken: blocked -> force
    // ped out (815) after prepare.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 809;
    g_isRoom = false;
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
    sub = task->CreateNextSubTask(Ped());
    assert(FindCall("ForcePedOut"));
    assert(task->m_iTargetDoor == 8);
    FreeTask(sub);
    FreeTask(task);
    // No room at 8 but room at 10: door switches, get out.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 809;
    g_isRoomSeq = {false, true};
    sub = task->CreateNextSubTask(Ped());
    assert(task->m_iTargetDoor == 10);
    assert(FindCall("GetOut") && FindCall("GetOut")->a == 10);
    FreeTask(sub);
    FreeTask(task);
}

void TestCreateNext813_814() {
    ResetFakes();
    Task* task = MakeTask(8, 0, true, false);
    task->CreateTaskUtilityLineUpPedWithCar(Ped());
    g_subType = 813;
    CTask* sub = task->CreateNextSubTask(Ped());
    assert(FindCall("CloseDoor"));
    assert(Get<int32>(task->m_pTaskUtilityLineUpPedWithCar,
                      0x14) == 2);
    FreeTask(sub);
    // No door to close, vehicle 734 == 0, status 0 -> set 1.
    g_calls.clear();
    g_hasDoorToClose = false;
    g_doorStatus = 0;
    // Second CarHasDoor call also false -> no status change.
    sub = task->CreateNextSubTask(Ped());
    assert(FindCall("SetPedOut") && g_setDoorStatusCalls == 0);
    FreeTask(sub);
    FreeTask(task);
    // 814 alive, vehicle state allows get-up path.
    ResetFakes();
    task = MakeTask(8, 0, true, false);
    g_subType = 814;
    Put<int32>(g_vehicle.b, 0x738, 1);
    task->m_nDoorFlagsSet = 0x44;
    sub = task->CreateNextSubTask(Ped());
    assert(FindCall("GetUp") && g_clearFlagsArg == 0x44);
    FreeTask(sub);
    // 814 in air -> set ped out.
    g_calls.clear();
    task->m_bIsInAir = 1;
    sub = task->CreateNextSubTask(Ped());
    assert(FindCall("SetPedOut"));
    FreeTask(sub);
    // 814 die -> die task with anim 15/1000/0.5.
    task->m_bDie = true;
    sub = task->CreateNextSubTask(Ped());
    const Call* die = FindCall("Die");
    assert(die && die->b == 15 && die->f1 == 1000.0f);
    FreeTask(sub);
    FreeTask(task);
}

void TestCreateFirstControl() {
    ResetFakes();
    Task* task = MakeTask(8, 0, true, false);
    // No in-vehicle flag bit8 -> pause (202).
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    FreeTask(sub);
    // In vehicle, not driver, not player: radio + 719 task.
    Put<uint64>(g_ped.b, 0x584, uint64(1) << 8);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_radioCalls == 1);
    assert(Get<int32>(sub, 0x74) == 0); // car-drive-timed delay
    FreeTask(sub);
    // Vehicle 734 == 5 -> leave boat (716).
    Put<int32>(g_vehicle.b, 0x734, 5);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x28);
    FreeTask(sub);
    Put<int32>(g_vehicle.b, 0x734, 0);
    // Driver + group leader: leader event added.
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
    g_groupPtr = g_group.b;
    g_isLeader = true;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_editableCtorCalls == 1 && g_groupEventCtorCalls == 1);
    assert(g_addEventCalls == 1 && g_groupEventDtorCalls == 1);
    FreeTask(sub);
    // Player driver: audio, no radio.
    g_isPlayer = true;
    const int radioBefore = g_radioCalls;
    sub = task->CreateFirstSubTask(Ped());
    assert(g_audioCalls == 1 && g_radioCalls == radioBefore);
    FreeTask(sub);
    FreeTask(task);
    // ControlSubTask.
    ResetFakes();
    Task* bare = MakeTask(8, 0, true, false, false);
    assert(bare->ControlSubTask(Ped()) == nullptr);
    FreeTask(bare);
    task = MakeTask(8, 0, false, false);
    g_subType = 719; // not in vehicle, type not exempt
    sub = task->ControlSubTask(Ped());
    assert(FindCall("SetPedOut"));
    FreeTask(sub);
    g_subType = 809; // in vehicle; not sensible -> abort sub
    Put<uint8>(g_ped.b, 0x585, 1);
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 0);
    task->m_bSensibleLeaveCar = true;
    sub = task->ControlSubTask(Ped());
    assert(g_subAbortCalls == 1);
    FreeTask(task);
}

void TestSerializeCreateTask() {
    ResetFakes();
    Task* task = MakeTask(9, 250, true, false);
    task->Serialize();
    // type, ref, door, delay, sensible, force = 4*4+2 bytes.
    assert(g_save.size() == 18);
    assert(Get<int32>(g_save.data(), 0) == 704);
    assert(Get<int32>(g_save.data(), 4) == 7);
    assert(Get<int32>(g_save.data(), 8) == 9);
    assert(Get<int32>(g_save.data(), 12) == 250);
    assert(g_save[16] == 1 && g_save[17] == 0);
    FreeTask(task);
    // CreateTask loads delay/door and force/sensible swapped
    // (quirk): feeding the Serialize bytes back swaps them.
    g_load = g_save;
    g_loadPos = 4; // skip type, as the factory dispatch does
    CTask* created = Task::CreateTask();
    assert(g_getVehicleCalls == 1);
    assert(Get<int32>(created, 0x20) == 250); // door <- delay
    assert(Get<int32>(created, 0x24) == 9);   // delay <- door
    assert(Get<uint8>(created, 0x28) == 0);   // sensible <- force
    assert(Get<uint8>(created, 0x29) == 1);   // force <- sensible
    FreeTask(created);
    // Ref -1 -> null vehicle, no pool call.
    ResetFakes();
    g_load = {0xFF, 0xFF, 0xFF, 0xFF, 1, 0, 0, 0, 2, 0, 0, 0, 0, 1};
    CTask* bare = Task::CreateTask();
    assert(g_getVehicleCalls == 0);
    assert(Get<void*>(bare, 0x18) == nullptr);
    FreeTask(bare);
}

} // namespace

int main() {
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    std::memset(g_eventVtable, 0, sizeof(g_eventVtable));
    std::memset(g_vehicleVtable, 0, sizeof(g_vehicleVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    g_vehicleVtable[56] = reinterpret_cast<void*>(&FakeSlot56);
    g_vehicleVtable[58] = reinterpret_cast<void*>(&FakeSlot58);
    TestCtorCloneDtor();
    TestCreateSubTask();
    TestPrepare();
    TestMakeAbortable();
    TestCreateNext();
    TestCreateNext809();
    TestCreateNext813_814();
    TestCreateFirstControl();
    TestSerializeCreateTask();
    std::printf("test_task_complex_leave_car: OK\n");
    return 0;
}
