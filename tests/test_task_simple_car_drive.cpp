// Host tests for CTaskSimpleCarDrive
// (source/game/Task/TaskSimpleCarDrive.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), the rest are strong and live only
// here. No libc/libm/std::/global new/delete stubs; the base
// class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarDrive.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// Find a seed whose first rand() scales into [lo, hi].
void SeedRand(float scale, int lo, int hi) {
    for (unsigned seed = 1;; seed++) {
        std::srand(seed);
        int v = static_cast<int>((std::rand() & 0xFFFF) *
                                 1.52587890625e-05f * scale);
        if (v >= lo && v <= hi) {
            std::srand(seed);
            return;
        }
    }
}

Raw g_ped, g_ped2, g_vehicle, g_vehicle2, g_intel, g_intel2;
Raw g_handling, g_anim, g_anim2, g_node, g_node2, g_quat;
Raw g_group, g_held, g_modelInfo, g_modelData, g_rideData;
void* g_vtable[64] = {};
void* g_modelInfos[1024] = {};

int g_registerRef = 0, g_cleanUpRef = 0;
int g_utilityCtor = 0, g_utilityDtor = 0, g_utilityProcess = 0;
int32 g_utilityArgs[3] = {};
void* g_utilityAnim = nullptr;
void* g_player = nullptr;
bool g_isLooking = false;
int g_lookAt = 0, g_abortLookAt = 0;
int32 g_lookAtBone = -99;
void* g_lookAtEntity = nullptr;
char g_lookAtName[32] = {};
int32 g_doorToExit = 10;
bool g_carHasDoorToClose = false;
int g_setPedOutCtor = 0, g_setPedOutProcess = 0;
uint8 g_setPedOutByte = 0;
int32 g_retune = 0;
void* g_pedsGroup = nullptr;
bool g_isLeader = false;
bool g_upsideDown = false;
std::vector<int> g_sayIds;
std::vector<void*> g_players;
void* g_heldEntity = nullptr;
int g_setPedPosInCar = 0;
bool g_lawEnforcement = false;
bool g_canLeanOut = false;
bool g_isPassenger = false;
int g_setGettingOut = 0, g_clearGettingOut = 0;
std::vector<int> g_setWindow, g_clearWindow;
char g_pad[64] = {};
int32 g_padAccel = 0, g_padSteer = 0, g_padBrake = 0;
int g_gangDriveBy = 0;
bool g_gangDriveByFlag = false;
bool g_doorClosed = true;
int32 g_doorStatusEnum = 0, g_doorStatusInt = 0;
void* g_assocById[1024] = {};
int g_blendAnim = 0, g_addAnim = 0;
int32 g_blendGroup = -1, g_blendId = -1;
float g_blendDelta = 0;
int g_finishCb = 0;
void* g_finishCbFn = nullptr;
bool g_coop = false;
// FindActiveTaskByType / FindTaskByType results by type.
void* g_activeTask[2048] = {};
void* g_taskByType = nullptr;
int g_holdPlayAnim = 0;
int32 g_holdAnimId = -1;
int g_eventAdd = 0;
void* g_eventGroupUsed = nullptr;
int g_scriptCommand = 0;
void* g_scriptTask = nullptr;
int g_sequenceAdd = 0;
void* g_sequenceTasks[4] = {};
std::vector<float> g_quatAngles;
std::vector<float> g_quatAxisX;
int32 g_poolRef = 4242;
int g_serializeError[2] = {-1, -1};
std::vector<char> g_saved;
int g_slot29 = 0, g_slot47 = 0;
int32 g_slot29Group = -1, g_slot47Arg = -1;
float g_slot29Time = 0;
bool g_slot34 = false;

void Slot29(void*, void*, int32, int32 group, int32, float time) {
    g_slot29++;
    g_slot29Group = group;
    g_slot29Time = time;
}
bool Slot34(void*, int32) { return g_slot34; }
void Slot47(void*, void*, int32 arg) {
    g_slot47++;
    g_slot47Arg = arg;
}
void* Slot48(void*) { return g_rideData.b; }

void ResetCounts() {
    g_registerRef = g_cleanUpRef = 0;
    g_utilityCtor = g_utilityDtor = g_utilityProcess = 0;
    g_isLooking = false;
    g_lookAt = g_abortLookAt = 0;
    g_setPedOutCtor = g_setPedOutProcess = 0;
    g_setPedOutByte = 0;
    g_retune = 0;
    g_pedsGroup = nullptr;
    g_isLeader = false;
    g_upsideDown = false;
    g_sayIds.clear();
    g_players.clear();
    g_heldEntity = nullptr;
    g_setPedPosInCar = 0;
    g_lawEnforcement = false;
    g_canLeanOut = false;
    g_isPassenger = false;
    g_setGettingOut = g_clearGettingOut = 0;
    g_setWindow.clear();
    g_clearWindow.clear();
    g_padAccel = g_padSteer = g_padBrake = 0;
    g_gangDriveBy = 0;
    g_doorClosed = true;
    g_doorStatusEnum = g_doorStatusInt = 0;
    std::memset(g_assocById, 0, sizeof(g_assocById));
    g_blendAnim = g_addAnim = 0;
    g_finishCb = 0;
    g_coop = false;
    std::memset(g_activeTask, 0, sizeof(g_activeTask));
    g_taskByType = nullptr;
    g_holdPlayAnim = 0;
    g_eventAdd = 0;
    g_scriptCommand = 0;
    g_sequenceAdd = 0;
    g_quatAngles.clear();
    g_quatAxisX.clear();
    g_saved.clear();
    g_slot29 = g_slot47 = 0;
    g_slot34 = false;
    g_carHasDoorToClose = false;
}

void MakeVehicle(Raw& veh) {
    std::memset(veh.b, 0, sizeof(veh.b));
    Put<void*>(veh.b, 0, g_vtable);
    Put<void*>(veh.b, 0x4A8, g_handling.b);
    Put<uint8>(g_handling.b, 0xDE, 2);
}
void MakePed(Raw& ped, Raw& intel, void* vehicle) {
    std::memset(ped.b, 0, sizeof(ped.b));
    std::memset(intel.b, 0, sizeof(intel.b));
    Put<void*>(ped.b, 0x538, intel.b);
    Put<void*>(ped.b, 0x708, vehicle);
    Put<uint64>(ped.b, 0x584, 0x100);
    Put<uint8>(ped.b, 0x585, 1);
    Put<void*>(ped.b, 0x20, ped.b + 0x800); // clump stand-in
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char ikChainMan[64] asm("g_ikChainMan");
char audioEngine[64] asm("AudioEngine");
char upsideDownCars[64] asm("_ZN11CTheScripts14UpsideDownCarsE");
char theCamera[0x1000] asm("TheCamera");
uint8 cheatActive[0x60] asm("_ZN6CCheat15m_aCheatsActiveE");
char vehicleAnimGroups[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
int32 testAnimList[12] asm("aTestAnimList") = {10, 11, 12, 13,
                                               14, 15, 16, 17,
                                               18, 19, 20, 21};
uint16 modelGangSmoke asm("MI_GANG_SMOKE") = 1234;
float weatherRain asm("_ZN8CWeather4RainE") = 0.0f;
void** modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE") =
    g_modelInfos;
uint8 useDataFence asm("UseDataFence") = 0;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
int32 timerFrameCounter asm("_ZN6CTimer14m_FrameCounterE") = 1;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegisterRef(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegisterRef(void*, void**) {
    g_registerRef++;
}
__attribute__((weak)) void StubCleanUpRef(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUpRef(void*, void**) {
    g_cleanUpRef++;
}
__attribute__((weak)) int32 StubComputeDoor(const void*,
                                            const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
__attribute__((weak)) int32 StubComputeDoor(const void*,
                                            const void*) {
    return g_doorToExit;
}
__attribute__((weak)) bool StubCarHasDoorToClose(const void*,
                                                 int32)
    asm("_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei");
__attribute__((weak)) bool StubCarHasDoorToClose(const void*,
                                                 int32) {
    return g_carHasDoorToClose;
}
__attribute__((weak)) int32 StubRetune(void*)
    asm("_ZN12CAudioEngine25HasRadioRetuneJustStartedEv");
__attribute__((weak)) int32 StubRetune(void*) { return g_retune; }
__attribute__((weak)) void StubSay(void*, uint16 id, uint32,
                                   float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32,
                                   float, uint8, uint8, uint8) {
    g_sayIds.push_back(id);
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    for (void* p : g_players)
        if (p == ped)
            return true;
    return false;
}
__attribute__((weak)) void* StubHeld(void*)
    asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv");
__attribute__((weak)) void* StubHeld(void*) {
    return g_heldEntity;
}
__attribute__((weak)) void StubSetPedPosInCar(void*)
    asm("_ZN4CPed19SetPedPositionInCarEv");
__attribute__((weak)) void StubSetPedPosInCar(void*) {
    g_setPedPosInCar++;
}
__attribute__((weak)) bool StubLaw(const void*)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
__attribute__((weak)) bool StubLaw(const void*) {
    return g_lawEnforcement;
}
__attribute__((weak)) bool StubLean(const void*, void*)
    asm("_ZNK8CVehicle13CanPedLeanOutEP4CPed");
__attribute__((weak)) bool StubLean(const void*, void*) {
    return g_canLeanOut;
}
__attribute__((weak)) bool StubPassenger(const void*, const void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
__attribute__((weak)) bool StubPassenger(const void*,
                                         const void*) {
    return g_isPassenger;
}
__attribute__((weak)) void StubSetGettingOut(void*, uint8)
    asm("_ZN8CVehicle18SetGettingOutFlagsEh");
__attribute__((weak)) void StubSetGettingOut(void*, uint8) {
    g_setGettingOut++;
}
__attribute__((weak)) void StubClearGettingOut(void*, uint8)
    asm("_ZN8CVehicle20ClearGettingOutFlagsEh");
__attribute__((weak)) void StubClearGettingOut(void*, uint8) {
    g_clearGettingOut++;
}
__attribute__((weak)) void StubSetWindow(void*, uint8 door)
    asm("_ZN8CVehicle17SetWindowOpenFlagEh");
__attribute__((weak)) void StubSetWindow(void*, uint8 door) {
    g_setWindow.push_back(door);
}
__attribute__((weak)) void StubClearWindow(void*, uint8 door)
    asm("_ZN8CVehicle19ClearWindowOpenFlagEh");
__attribute__((weak)) void StubClearWindow(void*, uint8 door) {
    g_clearWindow.push_back(door);
}
__attribute__((weak)) void* StubPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubPad(void*) { return g_pad; }
__attribute__((weak)) int32 StubAccel(void*)
    asm("_ZN4CPad13GetAccelerateEv");
__attribute__((weak)) int32 StubAccel(void*) {
    return g_padAccel;
}
__attribute__((weak)) int32 StubSteer(void*)
    asm("_ZN4CPad20GetSteeringLeftRightEv");
__attribute__((weak)) int32 StubSteer(void*) {
    return g_padSteer;
}
__attribute__((weak)) int32 StubBrake(void*)
    asm("_ZN4CPad8GetBrakeEv");
__attribute__((weak)) int32 StubBrake(void*) {
    return g_padBrake;
}
__attribute__((weak)) bool StubDoorClosed(const void*)
    asm("_ZNK5CDoor8IsClosedEv");
__attribute__((weak)) bool StubDoorClosed(const void*) {
    return g_doorClosed;
}
__attribute__((weak)) int32 StubDoorStatusEnum(const void*, int32)
    asm("_ZNK14CDamageManager13GetDoorStatusE6eDoors");
__attribute__((weak)) int32 StubDoorStatusEnum(const void*,
                                               int32) {
    return g_doorStatusEnum;
}
__attribute__((weak)) int32 StubDoorStatusInt(const void*, int32)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
__attribute__((weak)) int32 StubDoorStatusInt(const void*, int32) {
    return g_doorStatusInt;
}
__attribute__((weak)) int32 StubGetGroup(void*, int32)
    asm("_ZN17CVehicleAnimGroup8GetGroupEi");
__attribute__((weak)) int32 StubGetGroup(void*, int32) {
    return 77;
}
__attribute__((weak)) void* StubBlend(void*, int32 group,
                                      int32 anim, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int32 group,
                                      int32 anim, float delta) {
    g_blendAnim++;
    g_blendGroup = group;
    g_blendId = anim;
    g_blendDelta = delta;
    return g_anim.b;
}
__attribute__((weak)) void* StubAddAnim(void*, int32, int32)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
__attribute__((weak)) void* StubAddAnim(void*, int32, int32) {
    g_addAnim++;
    return g_anim.b;
}
__attribute__((weak)) void StubSetFinishCb(void*, void* cb, void*)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void*, void* cb,
                                           void*) {
    g_finishCb++;
    g_finishCbFn = cb;
}
__attribute__((weak)) void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
__attribute__((weak)) void StubDefaultCb(void*, void*) {}
__attribute__((weak)) bool StubCoop()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
__attribute__((weak)) bool StubCoop() { return g_coop; }
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    return std::malloc(size);
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubUtilityCtor(void*, const CVector&, int32 a, int32 b,
                     int32 c)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void StubUtilityCtor(void*, const CVector&, int32 a, int32 b,
                     int32 c) {
    g_utilityCtor++;
    g_utilityArgs[0] = a;
    g_utilityArgs[1] = b;
    g_utilityArgs[2] = c;
}
void StubUtilityDtor(void*)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
void StubUtilityDtor(void*) { g_utilityDtor++; }
void StubUtilityProcess(void*, void*, void*, void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPedP8CVehicleP21CAnimBlendAssociation");
void StubUtilityProcess(void*, void*, void*, void* anim) {
    g_utilityProcess++;
    g_utilityAnim = anim;
}
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return g_player; }
bool StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
bool StubIsLooking(void*, void*) { return g_isLooking; }
void StubLookAt(void*, const char* name, void*, void* entity,
                int32, int32 bone, void*, uint8, float, int32,
                int32, uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void StubLookAt(void*, const char* name, void*, void* entity,
                int32, int32 bone, void*, uint8, float, int32,
                int32, uint8) {
    g_lookAt++;
    g_lookAtBone = bone;
    g_lookAtEntity = entity;
    std::strncpy(g_lookAtName, name, sizeof(g_lookAtName) - 1);
}
void StubAbortLookAt(void*, void*, int32)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void StubAbortLookAt(void*, void*, int32) { g_abortLookAt++; }
void StubSetPedOutCtor(void* self, void*, int32, bool)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void StubSetPedOutCtor(void* self, void*, int32, bool) {
    g_setPedOutCtor++;
    std::memset(self, 0, 0x28);
}
void StubSetPedOutProcess(void*, void*)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
void StubSetPedOutProcess(void* self, void*) {
    g_setPedOutProcess++;
    g_setPedOutByte = Get<uint8>(self, 0x1E);
}
void StubSetPedOutDtor(void*)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
void StubSetPedOutDtor(void*) {}
void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* StubGetPedsGroup(const void*) { return g_pedsGroup; }
bool StubIsLeader(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
bool StubIsLeader(const void*, const void*) { return g_isLeader; }
bool StubUpsideDown(void*, const void*)
    asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
bool StubUpsideDown(void*, const void*) { return g_upsideDown; }
void StubGangDriveBy(void*, void*, const CVector*, float, int8,
                     int8, bool flag)
    asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab");
void StubGangDriveBy(void*, void*, const CVector*, float, int8,
                     int8, bool flag) {
    g_gangDriveBy++;
    g_gangDriveByFlag = flag;
}
void* StubGetAssoc(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* StubGetAssoc(void*, uint32 id) {
    return id < 1024 ? g_assocById[id] : nullptr;
}
void* StubFindActive(const void*, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* StubFindActive(const void*, int32 type) {
    return (type >= 0 && type < 2048) ? g_activeTask[type]
                                      : nullptr;
}
void* StubFindTask(const void*, int32, int32)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
void* StubFindTask(const void*, int32, int32) {
    return g_taskByType;
}
void StubHoldPlay(void*, int32 anim, int32)
    asm("_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId");
void StubHoldPlay(void*, int32 anim, int32) {
    g_holdPlayAnim++;
    g_holdAnimId = anim;
}
void StubEventUpsideCtor(void*, void*)
    asm("_ZN19CEventCarUpsideDownC1EP8CVehicle");
void StubEventUpsideCtor(void*, void*) {}
void StubEventUpsideDtor(void*)
    asm("_ZN19CEventCarUpsideDownD1Ev");
void StubEventUpsideDtor(void*) {}
void StubEventCopCtor(void*, void*, void*)
    asm("_ZN23CEventCopCarBeingStolenC1EP4CPedP8CVehicle");
void StubEventCopCtor(void*, void*, void*) {}
void StubEventCopDtor(void*)
    asm("_ZN23CEventCopCarBeingStolenD1Ev");
void StubEventCopDtor(void*) {}
void StubEventScriptCtor(void*, int32, void* task, bool)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
void StubEventScriptCtor(void*, int32, void* task, bool) {
    g_scriptCommand++;
    g_scriptTask = task;
}
void StubEventScriptDtor(void*)
    asm("_ZN19CEventScriptCommandD1Ev");
void StubEventScriptDtor(void*) {}
void StubEventAdd(void* group, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventAdd(void* group, void*, bool) {
    g_eventAdd++;
    g_eventGroupUsed = group;
}
void* StubGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGlobalGroup() { return g_group.b; }
void StubSequenceCtor(void*) asm("_ZN20CTaskComplexSequenceC1Ev");
void StubSequenceCtor(void*) {}
void StubSequenceAdd(void*, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void StubSequenceAdd(void*, void* task) {
    g_sequenceTasks[g_sequenceAdd++] = task;
}
void StubTaskComplexCtor(void*) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x10, nullptr);
}
void StubRtQuatRotate(void*, const float* axis, float angle,
                      int32)
    asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
void StubRtQuatRotate(void*, const float* axis, float angle,
                      int32) {
    g_quatAngles.push_back(angle);
    g_quatAxisX.push_back(axis[0]);
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() {}
void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSaveData(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
int32 StubPoolRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubPoolRef(void*) { return g_poolRef; }
} // extern "C"

int main() {
    g_vtable[29] = reinterpret_cast<void*>(&Slot29);
    g_vtable[34] = reinterpret_cast<void*>(&Slot34);
    g_vtable[47] = reinterpret_cast<void*>(&Slot47);
    g_vtable[48] = reinterpret_cast<void*>(&Slot48);
    std::memset(theCamera, 0, sizeof(theCamera));
    std::memset(cheatActive, 0, sizeof(cheatActive));
    std::memset(vehicleAnimGroups, 0, sizeof(vehicleAnimGroups));

    // --- ctor / dtor / clone / serialize -----------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    Raw utilitySrc;
    Put<int32>(utilitySrc.b, 0x14, 111);
    Put<int32>(utilitySrc.b, 0x18, 222);
    auto* task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b),
        reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
            utilitySrc.b),
        true);
    assert(task->m_pTargetVehicle ==
           reinterpret_cast<CVehicle*>(g_vehicle.b));
    assert(task->m_pUtility != nullptr);
    assert(g_utilityCtor == 1 && g_utilityArgs[0] == 0 &&
           g_utilityArgs[1] == 111 && g_utilityArgs[2] == 222);
    assert(g_registerRef == 1);
    assert(task->m_bDriveAnyCar && task->m_bFirstTime);
    assert(!task->m_isHeadBopActive && !task->m_isArmBopActive);
    assert(task->m_bopStartTime == -1 && !task->IsBopping());
    assert(task->m_passengerTimer.m_bIsActive == 0);
    assert(task->GetTaskType() == 709);
    task->Serialize();
    assert(g_saved.size() == 8);
    assert(Get<int32>(g_saved.data(), 0) == 709);
    assert(Get<int32>(g_saved.data(), 4) == 4242);

    CTask* clone = task->Clone();
    auto* cloneDrive =
        static_cast<CTaskSimpleCarDrive*>(clone);
    assert(cloneDrive->m_pTargetVehicle ==
           task->m_pTargetVehicle);
    assert(cloneDrive->m_bDriveAnyCar && cloneDrive->m_bFirstTime);
    assert(cloneDrive->m_pUtility == nullptr);
    delete clone;

    // Clone with null vehicle: flags byte is garbage & 0xF8 |
    // drive bit (quirk); only the low three bits are pinned.
    auto* nullTask = new CTaskSimpleCarDrive(nullptr, nullptr,
                                             true);
    CTask* nullClone = nullTask->Clone();
    assert((Get<uint8>(nullClone, 0x70) & 7) == 4);
    delete nullClone;
    delete nullTask;

    // Dtor with getting-in flag: default callback + clear flags.
    task->m_bSetGettingInFlag = 1;
    task->m_pAnimCloseDoor =
        reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
    delete task;
    assert(g_cleanUpRef == 2); // clone + task
    assert(g_utilityDtor == 1);
    assert(g_finishCb == 1);
    assert(g_clearGettingOut == 1);

    // --- TriggerIK / AbortIK -----------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    g_player = g_ped2.b;
    Put<uint8>(g_vehicle.b, 0x4EA, 4); // kind 2..7
    SeedRand(100.0f, 0, 4);
    task->TriggerIK(reinterpret_cast<CPed*>(g_ped.b));
    assert(g_lookAt == 1 && g_lookAtBone == 5);
    assert(g_lookAtEntity == g_ped2.b);
    assert(std::strcmp(g_lookAtName, "DriveCar") == 0);
    SeedRand(100.0f, 5, 99); // rand gate fails
    task->TriggerIK(reinterpret_cast<CPed*>(g_ped.b));
    assert(g_lookAt == 1);
    g_isLooking = true;
    SeedRand(100.0f, 0, 4);
    task->TriggerIK(reinterpret_cast<CPed*>(g_ped.b));
    assert(g_lookAt == 1);
    task->AbortIK(reinterpret_cast<CPed*>(g_ped.b));
    assert(g_abortLookAt == 1);
    g_isLooking = false;
    task->AbortIK(reinterpret_cast<CPed*>(g_ped.b));
    assert(g_abortLookAt == 1);
    // Kind 15..17: look at the other vehicle's driver, else
    // the vehicle itself with bone -1.
    Put<uint8>(g_vehicle.b, 0x4EA, 16);
    MakeVehicle(g_vehicle2);
    Put<uint8>(g_vehicle2.b, 0x5A, 2);
    Put<void*>(g_vehicle.b, 0x550, g_vehicle2.b);
    Put<void*>(g_vehicle2.b, 0x5A0, g_ped2.b);
    SeedRand(100.0f, 0, 4);
    task->TriggerIK(reinterpret_cast<CPed*>(g_ped.b));
    assert(g_lookAt == 2 && g_lookAtEntity == g_ped2.b &&
           g_lookAtBone == 5);
    Put<void*>(g_vehicle2.b, 0x5A0, nullptr);
    SeedRand(100.0f, 0, 4);
    task->TriggerIK(reinterpret_cast<CPed*>(g_ped.b));
    assert(g_lookAt == 3 && g_lookAtEntity == g_vehicle2.b &&
           g_lookAtBone == -1);
    Put<uint8>(g_vehicle.b, 0x4EA, 9); // neither range
    task->TriggerIK(reinterpret_cast<CPed*>(g_ped.b));
    assert(g_lookAt == 3);

    // --- MakeAbortable ------------------------------------------
    task->m_bFirstTime = 0;
    assert(task->MakeAbortable(
        reinterpret_cast<CPed*>(g_ped.b), 1, nullptr));
    assert(task->m_bFirstTime == 1);
    task->m_bSetGettingInFlag = 1;
    assert(!task->MakeAbortable(
        reinterpret_cast<CPed*>(g_ped.b), 1, nullptr));
    task->m_bSetGettingInFlag = 0;
    Put<int32>(g_vehicle.b, 0x734, 9);
    Raw event;
    assert(task->MakeAbortable(
        reinterpret_cast<CPed*>(g_ped.b), 2,
        reinterpret_cast<const CEvent*>(event.b)));
    assert(g_setPedOutCtor == 1 && g_setPedOutProcess == 1);
    assert(g_setPedOutByte == 1); // vehicle type 9 + event
    Put<int32>(g_vehicle.b, 0x734, 0);
    delete task;

    // --- ProcessPed early-out -----------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    task = new CTaskSimpleCarDrive(nullptr, nullptr, false);
    assert(task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert((Get<uint64>(g_ped.b, 0x584) & 0x100) == 0);
    delete task;
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    Put<uint64>(g_ped.b, 0x584, 0); // not in vehicle
    assert(task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));

    // --- ProcessPed passenger + broadcast + upside down ---------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_ped2.b); // driver is other
    Put<int32>(g_rideData.b, 0, 55);
    g_isPassenger = true;
    g_players = {g_ped.b};
    g_lawEnforcement = true;
    timerFrameCounter = 1; // skip the say tail
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    // Broadcast stolen-car event into the global group.
    assert(g_eventAdd == 1 && g_eventGroupUsed == g_group.b);
    assert(task->m_broadcastStolenCarTimer.m_bIsActive == 1);
    assert(task->m_broadcastStolenCarTimer.m_iDuration == 2000);
    // Passenger anim added once (FirstTime still set blocks it
    // on the first pass; clear and retry).
    assert(g_blendAnim == 0);
    task->m_bFirstTime = 0;
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_blendAnim == 1 && g_blendGroup == 55 &&
           g_blendId == 0xCD && Near(g_blendDelta, 8.0f));
    assert(task->m_bAddedPassengerAnim == 1);
    assert(g_eventAdd == 1); // timer not out of time now

    // Upside-down counter reaches the event threshold.
    ResetCounts();
    g_upsideDown = true;
    g_player = g_ped2.b;
    MakePed(g_ped2, g_intel2, g_vehicle.b);
    timerTimeStep = 50.0f; // +1000 per call
    task->m_nUpsideDownCounter = 0;
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(task->m_nUpsideDownCounter == 1000);
    assert(g_eventAdd == 0);
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_eventAdd == 0); // 2000 < 0x7D1 threshold
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_eventAdd == 1);
    assert(!g_sayIds.empty() && g_sayIds[0] == 0x22);
    g_upsideDown = false;
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(task->m_nUpsideDownCounter == 0);
    timerTimeStep = 1.0f;
    delete task;

    // --- ProcessPed driver door-close-rolling -------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b); // ped drives
    g_players = {g_ped.b};
    g_doorStatusEnum = 1;
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    // No pad input, no anim: start close-door rolling.
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_setGettingOut == 1);
    assert(task->m_bSetGettingInFlag == 1);
    assert(g_addAnim == 1 && g_finishCb == 1);
    assert(task->m_pAnimCloseDoor ==
           reinterpret_cast<CAnimBlendAssociation*>(g_anim.b));
    // Finish callback clears flag and replays the door anim.
    CTaskSimpleCarDrive::FinishAnimCloseDoorRollingCB(
        reinterpret_cast<CAnimBlendAssociation*>(g_anim.b), task);
    assert(task->m_pAnimCloseDoor == nullptr);
    assert(task->m_bSetGettingInFlag == 0);
    assert(g_clearGettingOut == 1);
    assert(g_slot29 == 1 && g_slot29Group == 77 &&
           Near(g_slot29Time, 1.0f));
    // With pad input the rolling anim is not started.
    ResetCounts();
    g_players = {g_ped.b};
    g_doorStatusEnum = 1;
    g_padAccel = 100;
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_addAnim == 0 && g_setGettingOut == 0);
    delete task;

    // --- ProcessPed passenger timer sequence --------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    Put<uint8>(g_ped.b, 0x548, 1);
    Put<void*>(g_vehicle.b, 0x5A8, g_ped.b); // front passenger
    g_isPassenger = true;
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    timerMs = 100000;
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(task->m_passengerTimer.m_bIsActive == 1);
    assert(task->m_passengerTimer.m_iDuration == 4000);
    assert(g_scriptCommand == 0);
    timerMs += 4000; // out of time (<= comparison)
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_scriptCommand == 1 && g_sequenceAdd == 2);
    void* leave = g_sequenceTasks[0];
    void* wander = g_sequenceTasks[1];
    assert(Get<void*>(leave, 0x18) == g_vehicle.b);
    assert(Get<int32>(leave, 0x3C) == 15);
    assert(Near(Get<float>(leave, 0x40), 4.0f));
    assert(Near(Get<float>(leave, 0x44), 1.0f));
    assert(Get<void*>(wander, 0x18) == g_vehicle.b);
    assert(Near(Get<float>(wander, 0x20), 10.0f));
    assert(Get<int32>(wander, 0x24) == -1);
    std::free(g_scriptTask);
    std::free(leave);
    std::free(wander);
    delete task;

    // --- ProcessPed say tail ------------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    MakePed(g_ped2, g_intel2, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_ped2.b);
    g_players = {g_ped2.b};
    g_isPassenger = true;
    timerFrameCounter = 0;
    Put<float>(g_vehicle.b, 0x68, 1.0f); // speed 1 > 0.7
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    task->m_bFirstTime = 0;
    task->m_bAddedPassengerAnim = 1;
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_sayIds.size() == 2 && g_sayIds[0] == 0x20 &&
           g_sayIds[1] == 0x29);
    Put<float>(g_vehicle.b, 0x68, 0.0f); // stopped: 0x27 + 0x29
    g_sayIds.clear();
    assert(!task->ProcessPed(reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_sayIds.size() == 2 && g_sayIds[0] == 0x27 &&
           g_sayIds[1] == 0x29);
    timerFrameCounter = 1;
    delete task;

    // --- SetPedPosition -----------------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    // Steal the utility from the other drive task.
    Raw other;
    void* stolen = std::malloc(0x1C);
    Put<void*>(other.b, 0x20, stolen);
    g_taskByType = other.b;
    g_assocById[11] = g_anim.b; // second test anim matches
    assert(task->SetPedPosition(
        reinterpret_cast<CPed*>(g_ped.b)));
    assert(Get<void*>(other.b, 0x20) == nullptr);
    assert(g_utilityProcess == 1 && g_utilityAnim == g_anim.b);
    assert(g_utilityDtor == 1);
    assert(task->m_pUtility == nullptr && !task->m_bFirstTime);
    // No utility: snap into the car.
    assert(task->SetPedPosition(
        reinterpret_cast<CPed*>(g_ped.b)));
    assert(g_setPedPosInCar == 1);
    delete task;

    // --- StartAnimDoorCloseRolling ------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    task->StartAnimDoorCloseRolling(
        reinterpret_cast<const CPed*>(g_ped.b));
    assert(g_addAnim == 1 && g_finishCb == 1);
    delete task;

    // --- Bopping basics -----------------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    timerMs = 10000;
    task->m_bopStartTime = 9000;
    task->m_bopPhase = 500;
    task->UpdateBopping();
    assert(Near(task->m_currBop, 0.0f));
    assert(task->m_currBopSide == 0);
    timerMs = 10250;
    task->UpdateBopping();
    assert(Near(task->m_currBop, 0.5f));
    assert(task->m_currBopSide == 0);
    timerMs = 10750;
    task->UpdateBopping();
    assert(task->m_currBopSide == 1);
    // Negative elapsed: parity quirk gives -1.
    timerMs = 8500;
    task->UpdateBopping();
    assert(task->m_currBopSide == -1);
    assert(Near(task->m_currBop, 0.0f));
    task->StopBopping();
    assert(!task->IsBopping());

    // GetPedsBopInfo / StartBopping copy from another occupant.
    Raw otherTask;
    Put<int32>(otherTask.b, 0x34, 9000);
    Put<int32>(otherTask.b, 0x3C, 500);
    g_activeTask[0x2C5] = otherTask.b;
    int32 start = -7, phase = -7;
    task->GetPedsBopInfo(reinterpret_cast<CPed*>(g_ped.b),
                         &start, &phase);
    assert(start == 9000 && phase == 500);
    MakePed(g_ped2, g_intel2, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_ped2.b); // driver bops
    timerMs = 10000;
    task->StartBopping(reinterpret_cast<CPed*>(g_ped.b));
    assert(task->m_bopStartTime == 9000);
    assert(task->m_bopPhase == 500);
    // Fresh start when nobody bops.
    g_activeTask[0x2C5] = nullptr;
    Put<void*>(g_vehicle.b, 0x5A0, nullptr);
    task->StartBopping(reinterpret_cast<CPed*>(g_ped.b));
    assert(task->m_bopStartTime == timerMs);
    assert(task->m_bopPhase >= 500 && task->m_bopPhase <= 1000);
    assert(Near(task->m_currBop, 0.0f));
    delete task;

    // --- ProcessBopping gates -----------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_ped2.b);
    g_player = g_ped2.b; // driver is the player: no bopping
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    task->ProcessBopping(reinterpret_cast<CPed*>(g_ped.b), 1);
    assert(g_quatAngles.empty());
    g_player = nullptr;
    Put<int32>(g_vehicle.b, 0x734, 1); // vehicle type gate
    task->ProcessBopping(reinterpret_cast<CPed*>(g_ped.b), 1);
    assert(g_quatAngles.empty());
    Put<int32>(g_vehicle.b, 0x734, 0);
    delete task;

    // --- Head bopping -------------------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    Put<void*>(g_ped.b, 0x5A8, g_node.b);
    Put<void*>(g_node.b, 0x10, g_quat.b);
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    timerMs = 50000;
    SeedRand(1000.0f, 996, 999); // start gate
    task->ProcessHeadBopping(reinterpret_cast<CPed*>(g_ped.b), 1,
                             10.0f);
    assert(task->m_isHeadBopActive == 1);
    assert(task->m_headBopStartTime == timerMs);
    assert(task->m_headBopType == 1 || task->m_headBopType == 2);
    assert(task->m_headBopDepth >= 3.0f &&
           task->m_headBopDepth <= 8.0f);
    assert(task->IsBopping()); // StartBopping ran
    // Blend ramps up; currHeadBop follows sin(currBop * pi).
    task->m_currBop = 0.5f;
    task->m_currBopSide = 0;
    task->ProcessHeadBopping(reinterpret_cast<CPed*>(g_ped.b), 1,
                             10.0f);
    assert(Near(task->m_headBopBlend, 0.10f)); // 0.05 on start call
    assert(task->m_currHeadBop > 0.0f);
    assert(g_quatAngles.size() == 2); // x then z rotation
    assert(Near(g_quatAxisX[0], 1.0f));
    assert(Near(g_quatAxisX[1], 0.0f));
    assert((Get<uint64>(g_ped.b, 0x584) >> 46 & 1) == 1);
    // Far away: no rotation.
    g_quatAngles.clear();
    task->ProcessHeadBopping(reinterpret_cast<CPed*>(g_ped.b), 1,
                             100.0f);
    assert(g_quatAngles.empty());
    // Arg off: blend ramps down and the flag clears.
    task->ProcessHeadBopping(reinterpret_cast<CPed*>(g_ped.b), 0,
                             10.0f);
    assert(task->m_isHeadBopActive == 0);
    assert(Near(task->m_headBopBlend, 0.10f));
    delete task;

    // --- Arm bopping --------------------------------------------
    ResetCounts();
    MakeVehicle(g_vehicle);
    MakePed(g_ped, g_intel, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b); // driver
    Put<void*>(g_ped.b, 0x5C0, g_node.b);
    Put<void*>(g_node.b, 0x10, g_quat.b);
    task = new CTaskSimpleCarDrive(
        reinterpret_cast<CVehicle*>(g_vehicle.b), nullptr, false);
    timerMs = 60000;
    // Rain: all windows cleared, arg forced off.
    weatherRain = 1.0f;
    task->ProcessArmBopping(reinterpret_cast<CPed*>(g_ped.b), 1,
                            10.0f);
    assert(g_clearWindow.size() == 4);
    assert(task->m_isArmBopActive == 0);
    weatherRain = 0.0f;
    // Dry: driver window opened; start gate with type 2 vehicle
    // sub-type nonzero skips the door/model checks.
    Put<int32>(g_vehicle.b, 0x738, 1);
    SeedRand(1000.0f, 996, 999);
    task->ProcessArmBopping(reinterpret_cast<CPed*>(g_ped.b), 1,
                            10.0f);
    assert(g_setWindow.size() == 1 && g_setWindow[0] == 10);
    assert(g_blendAnim == 1 && g_blendId == 0xA2 &&
           Near(g_blendDelta, 4.0f));
    assert(task->m_isArmBopActive == 1);
    assert(task->m_armBopStartTime == timerMs);
    // Active: arm rotates when currBop >= 0.75.
    g_assocById[0xA2] = g_anim.b;
    task->m_currBop = 1.0f;
    task->ProcessArmBopping(reinterpret_cast<CPed*>(g_ped.b), 1,
                            10.0f);
    assert(g_quatAngles.size() == 1);
    assert(Near(g_quatAngles[0], -11.25f));
    // Arg off: blend delta -1 and flag clears.
    Put<float>(g_anim.b, 0x34, 0.5f);
    task->ProcessArmBopping(reinterpret_cast<CPed*>(g_ped.b), 0,
                            10.0f);
    assert(Near(Get<float>(g_anim.b, 0x34), -1.0f));
    assert(task->m_isArmBopActive == 0);
    // Player never arm-bops.
    g_players = {g_ped.b};
    g_setWindow.clear();
    task->ProcessArmBopping(reinterpret_cast<CPed*>(g_ped.b), 1,
                            10.0f);
    assert(g_setWindow.empty());
    delete task;

    std::printf("test_task_simple_car_drive OK\n");
    return 0;
}
