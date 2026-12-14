// Host tests for CTaskComplexProstituteSolicit
// (source/game/Task/TaskComplexProstituteSolicit.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs (the
// inline-constructed vtables are weak externs in the .cpp and
// stay null here, so those vtable pointers read as +0x10);
// the base class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskComplexProstituteSolicit.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_F(a, b) Check((a) == (b), #a " == " #b, __LINE__)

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
void SetPos(void* entity, float x, float y, float z) {
    Put<void*>(entity, 0x18, nullptr);
    Put<float>(entity, 0x8, x);
    Put<float>(entity, 0xC, y);
    Put<float>(entity, 0x10, z);
}

Raw g_ped, g_punter, g_vehicle, g_intel, g_pedIntel, g_sub,
    g_simplest, g_model, g_wanted, g_info, g_other;
void* g_subVtable[16];
int g_subType = 999;
bool g_subAbortable = true;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeAbortable(void*, void*, int32, const void*) {
    return g_subAbortable;
}
int32 FakeSimplestType(const void*) { return 709; }
void* g_simplestVtable[16];

using Task = CTaskComplexProstituteSolicit;
struct TestTask : Task {
    using Task::Task;
    using Task::CreateSubTask;
};
struct BadTask : Task {
    using Task::Task;
    int32 GetTaskType() const override { return 999; }
};

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_player = nullptr;
void* g_wantedPtr = nullptr;
int g_appearance = 1;
bool g_upsideDown = false, g_onSide = false;
bool g_onMission = false, g_coop = false;
void* g_findTask = nullptr;
std::vector<uint16> g_sayPhrases;
std::vector<std::string> g_messages;
int g_clearMessages = 0;
bool g_padYes = false, g_padNo = false;
int32 g_accelerate = 0, g_brake = 0;
int g_lookAtCalls = 0, g_lookAtTime = -1;
int g_standStillCalls = 0, g_passengerCalls = 0,
    g_leaveCalls = 0, g_carDriveCalls = 0, g_turnCalls = 0;
int32 g_passengerSeat = -1;
void* g_lastVehicle = nullptr;
float g_turnA = 0, g_turnB = 0;
void* g_turnEntity = nullptr;
CVector g_door8{100, 0, 0}, g_door10{1, 0, 0};
int g_invertCalls = 0, g_matrixDtorCalls = 0;
bool g_losClear = true;
int g_losCalls = 0;
std::vector<uint16> g_stats;
int g_moodCalls = 0;
int g_wantedLevel = -1;
int g_shakeCalls = 0;
int g_turnForceCalls = 0;
CVector g_force, g_forcePoint;
int g_audioCalls = 0, g_audioEvent = -1;
int g_healthAdded = 0;
std::vector<uint8> g_saved;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_pedRef = 42;

void ResetFakes() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_registerCalls = g_cleanUpCalls = 0;
    g_appearance = 1;
    g_upsideDown = g_onSide = g_onMission = g_coop = false;
    g_findTask = nullptr;
    g_sayPhrases.clear();
    g_messages.clear();
    g_clearMessages = 0;
    g_padYes = g_padNo = false;
    g_accelerate = g_brake = 0;
    g_lookAtCalls = 0;
    g_standStillCalls = g_passengerCalls = g_leaveCalls =
        g_carDriveCalls = g_turnCalls = 0;
    g_invertCalls = g_matrixDtorCalls = 0;
    g_losClear = true;
    g_losCalls = 0;
    g_stats.clear();
    g_moodCalls = 0;
    g_wantedLevel = -1;
    g_shakeCalls = 0;
    g_turnForceCalls = 0;
    g_audioCalls = 0;
    g_healthAdded = 0;
    g_saved.clear();
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_subType = 999;
    g_subAbortable = true;
    for (Raw* r : {&g_ped, &g_punter, &g_vehicle, &g_intel,
                   &g_pedIntel, &g_sub, &g_simplest, &g_model,
                   &g_wanted, &g_info, &g_other})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_simplest.b, 0, g_simplestVtable);
    // Valid solicitation setup (IsTaskValid true).
    g_player = g_punter.b;
    g_wantedPtr = g_wanted.b;
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_punter.b, 1, 0, 0);
    SetPos(g_vehicle.b, 2, 0, 0);
    Put<void*>(g_ped.b, 0x538, g_pedIntel.b);
    Put<void*>(g_punter.b, 0x538, g_intel.b);
    Put<void*>(g_punter.b, 0x540, g_intel.b);
    Put<uint8>(g_punter.b, 0x585, 1);
    Put<void*>(g_punter.b, 0x708, g_vehicle.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_punter.b);
    Put<uint8>(g_vehicle.b, 0x5EC, 1);
    Put<void*>(g_vehicle.b, 0x4A8, g_model.b);
    Put<int32>(g_info.b, 0xF0, 100);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Punter() { return reinterpret_cast<CPed*>(g_punter.b); }
void AttachSub(Task& task, int type) {
    // Ctor leaves most flag bits uninitialised (quirk);
    // pin them to the ctor-set bits for deterministic tests.
    Put<uint16>(&task, 0x3C, 0x2C0);
    g_subType = type;
    task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
char theText[64] asm("TheText");
char pads[64] asm("Pads");
char theCamera[0x100] asm("TheCamera");
char ikChainMan[64] asm("g_ikChainMan");
uint8 cheatsActive[128] asm("_ZN6CCheat15m_aCheatsActiveE");
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 50.0f;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
float headingRate asm("_ZN25CTaskSimpleAchieveHeading"
                      "25ms_fHeadingChangeRateFracE") = 0.25f;
float headingTol asm("_ZN25CTaskSimpleAchieveHeading"
                     "20ms_fHeadingToleranceE") = 0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) void* StubFindTask(const void*, int32)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* StubFindTask(const void*, int32) {
    return g_findTask;
}
__attribute__((weak)) int32 StubAppearance(const void*)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
__attribute__((weak)) int32 StubAppearance(const void*) {
    return g_appearance;
}
__attribute__((weak)) bool StubUpside(const void*)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
__attribute__((weak)) bool StubUpside(const void*) {
    return g_upsideDown;
}
__attribute__((weak)) bool StubSide(const void*)
    asm("_ZNK8CVehicle11IsOnItsSideEv");
__attribute__((weak)) bool StubSide(const void*) {
    return g_onSide;
}
__attribute__((weak)) void* StubSimplest(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
__attribute__((weak)) void* StubSimplest(const void*) {
    return g_simplest.b;
}
__attribute__((weak)) bool StubMission()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
__attribute__((weak)) bool StubMission() { return g_onMission; }
__attribute__((weak)) bool StubCoop()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
__attribute__((weak)) bool StubCoop() { return g_coop; }
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                   float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                   float, uint8, uint8, uint8) {
    g_sayPhrases.push_back(phrase);
}
__attribute__((weak)) void* StubPlayerInfo(void*)
    asm("_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv");
__attribute__((weak)) void* StubPlayerInfo(void*) {
    return g_info.b;
}
__attribute__((weak)) void StubLookAt(void*, char*, void*, void*,
                                      int32 time, int32, void*,
                                      uint8, float, int32, int32,
                                      uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, char*, void*, void*,
                                      int32 time, int32, void*,
                                      uint8, float, int32, int32,
                                      uint8) {
    ++g_lookAtCalls;
    g_lookAtTime = time;
}
__attribute__((weak)) void StubAddMessage(const char* key,
                                          uint16*, uint32,
                                          uint16, bool)
    asm("_ZN9CMessages10AddMessageEPKcPtjtb");
__attribute__((weak)) void StubAddMessage(const char* key,
                                          uint16*, uint32,
                                          uint16, bool) {
    g_messages.emplace_back(key);
}
__attribute__((weak)) void StubClearMessages(uint8)
    asm("_ZN9CMessages13ClearMessagesEh");
__attribute__((weak)) void StubClearMessages(uint8) {
    ++g_clearMessages;
}
__attribute__((weak)) bool StubPadYes(void*)
    asm("_ZN4CPad23ConversationYesJustDownEv");
__attribute__((weak)) bool StubPadYes(void*) { return g_padYes; }
__attribute__((weak)) bool StubPadNo(void*)
    asm("_ZN4CPad22ConversationNoJustDownEv");
__attribute__((weak)) bool StubPadNo(void*) { return g_padNo; }
__attribute__((weak)) int32 StubAccel(void*)
    asm("_ZN4CPad13GetAccelerateEv");
__attribute__((weak)) int32 StubAccel(void*) {
    return g_accelerate;
}
__attribute__((weak)) int32 StubBrake(void*)
    asm("_ZN4CPad8GetBrakeEv");
__attribute__((weak)) int32 StubBrake(void*) { return g_brake; }
__attribute__((weak)) void* StubGetPad(int32)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32) { return pads; }
__attribute__((weak)) void StubShake(void*, int16, uint8, uint32)
    asm("_ZN4CPad10StartShakeEshj");
__attribute__((weak)) void StubShake(void*, int16, uint8, uint32) {
    ++g_shakeCalls;
}
__attribute__((weak)) void StubMood(int16, uint32, int16, int16,
                                    int16)
    asm("_ZN23CAEPedSpeechAudioEntity9SetCJMoodEsjsss");
__attribute__((weak)) void StubMood(int16, uint32, int16, int16,
                                    int16) {
    ++g_moodCalls;
}
__attribute__((weak)) void StubWantedLevel(void*, int32 level)
    asm("_ZN7CWanted14SetWantedLevelEi");
__attribute__((weak)) void StubWantedLevel(void*, int32 level) {
    g_wantedLevel = level;
}
__attribute__((weak)) bool StubLos(const CVector&, const CVector&,
                                   bool, bool, bool, bool, bool,
                                   bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool StubLos(const CVector&, const CVector&,
                                   bool, bool, bool, bool, bool,
                                   bool, bool) {
    ++g_losCalls;
    return g_losClear;
}
__attribute__((weak)) void StubStat(uint16 stat, float)
    asm("_ZN6CStats13IncrementStatEtf");
__attribute__((weak)) void StubStat(uint16 stat, float) {
    g_stats.push_back(stat);
}
__attribute__((weak)) void StubTurnForce(void*, CVector force,
                                         CVector point)
    asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
__attribute__((weak)) void StubTurnForce(void*, CVector force,
                                         CVector point) {
    ++g_turnForceCalls;
    g_force = force;
    g_forcePoint = point;
}
__attribute__((weak)) void StubAudio(void*, int32 event, float)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
__attribute__((weak)) void StubAudio(void*, int32 event, float) {
    ++g_audioCalls;
    g_audioEvent = event;
}
__attribute__((weak)) void StubHealth(void*, int32 amount)
    asm("_ZN11CPlayerInfo9AddHealthEi");
__attribute__((weak)) void StubHealth(void*, int32 amount) {
    g_healthAdded += amount;
}
__attribute__((weak)) void StubLeave(void*, void* vehicle, int32,
                                     int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeave(void*, void* vehicle, int32,
                                     int32, bool, bool) {
    ++g_leaveCalls;
    g_lastVehicle = vehicle;
}
__attribute__((weak)) void StubTurn(void*, void* entity, float a,
                                    float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
__attribute__((weak)) void StubTurn(void*, void* entity, float a,
                                    float b) {
    ++g_turnCalls;
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
}
__attribute__((weak)) void StubCarDrive(void*, void* vehicle)
    asm("_ZN20CTaskComplexCarDriveC1EP8CVehicle");
__attribute__((weak)) void StubCarDrive(void*, void* vehicle) {
    ++g_carDriveCalls;
    g_lastVehicle = vehicle;
}
__attribute__((weak)) void StubInvert(const CMatrix&, CMatrix&)
    asm("_Z6InvertRK7CMatrixRS_");
__attribute__((weak)) void StubInvert(const CMatrix&, CMatrix&) {
    ++g_invertCalls;
}
} // extern "C"
extern "C++" {
__attribute__((weak)) CVector StubDoor(const void*, int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");
} // extern "C"
extern "C++" {
__attribute__((weak)) CVector StubDoor(const void*, int32 door) {
    return door == 10 ? g_door10 : g_door8;
}
__attribute__((weak)) CVector StubMatrixVec(const CMatrix&,
                                            const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMatrixVec(const CMatrix&,
                                            const CVector& vec) {
    return vec;
}
} // extern "C++"
extern "C" {
__attribute__((weak)) void StubMatrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
} // extern "C++"
extern "C" {
__attribute__((weak)) void StubMatrixDtor(void*) {
    ++g_matrixDtorCalls;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    void* p = std::malloc(size);
    std::memset(p, 0, size);
    g_allocSizes.push_back(size);
    g_allocs.push_back(p);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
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
bool StubComplexAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerializeBase(void*) asm("_ZN5CTask9SerializeEv");
void StubSerializeBase(void*) {}
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return g_player; }
void* StubFindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
void* StubFindPlayerWanted(int32) { return g_wantedPtr; }
void StubStandStill(void*, int32, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32, bool, bool, float) {
    ++g_standStillCalls;
}
void StubPassenger(void*, void* vehicle, int32 seat, bool)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void StubPassenger(void*, void* vehicle, int32 seat, bool) {
    ++g_passengerCalls;
    g_lastVehicle = vehicle;
    g_passengerSeat = seat;
}
uint16* StubTextGet(void*, const char*) asm("_ZN5CText3GetEPKc");
uint16* StubTextGet(void*, const char*) {
    static uint16 text[2] = {0, 0};
    return text;
}
int32 StubPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubPedRef(void*) { return g_pedRef; }
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeAbortable);
    std::memset(g_simplestVtable, 0, sizeof(g_simplestVtable));
    g_simplestVtable[5] =
        reinterpret_cast<void*>(&FakeSimplestType);
    std::memset(theCamera, 0, sizeof(theCamera));
    std::memset(cheatsActive, 0, sizeof(cheatsActive));
    timerTimeStep = 50.0f; // timeStepMs = 1000
    timerMs = 100000;

    // Ctor quirks: top flag bits + initial pos untouched.
    ResetFakes();
    {
        alignas(8) char storage[sizeof(Task)];
        std::memset(storage, 0xFF, sizeof(storage));
        Task* task = ::new (storage) Task(Punter());
        CHECK(task->m_pPunterPed == Punter());
        CHECK(task->m_iLastTimeCarMoving == 0);
        CHECK(task->m_iShaggingFreq == 850);
        CHECK(task->m_iShagTimeLeft == 0);
        CHECK(task->m_bFirstTime && task->m_bWaitAfterEnteringCar &&
              task->m_bDoSexAudio);
        CHECK((Get<uint16>(task, 0x3C) & 0xE000) == 0xE000);
        CHECK(Get<uint32>(task, 0x20) == 0xFFFFFFFFu);
        CHECK(g_registerCalls == 1);
        CHECK(task->GetTaskType() == 1309);
        task->~Task();
    }
    // Dtor clears player intel slot + sex cam.
    ResetFakes();
    {
        TestTask task(Punter());
        Put<void*>(g_intel.b, 0xC8, g_ped.b);
        task.m_bSexCamModeEnabled = 1;
        task.~TestTask();
        CHECK(Get<void*>(g_intel.b, 0xC8) == nullptr);
        CHECK(g_cleanUpCalls == 1);
        CHECK(!task.m_bSexCamModeEnabled);
        // placement-new again to balance the scope dtor
        ::new (&task) TestTask(Punter());
    }
    // Clone + MakeAbortable.
    ResetFakes();
    {
        TestTask task(Punter());
        CTask* clone = task.Clone();
        CHECK(clone != nullptr);
        CHECK(g_allocSizes.back() == sizeof(Task));
        CHECK(static_cast<Task*>(clone)->m_pPunterPed ==
              Punter());
        AttachSub(task, 203);
        task.m_bSexCamModeEnabled = 1;
        CHECK(task.MakeAbortable(Ped(), 1, nullptr));
        CHECK(!task.m_bSexCamModeEnabled);
        g_subAbortable = false;
        task.m_bSexCamModeEnabled = 1;
        CHECK(!task.MakeAbortable(Ped(), 1, nullptr));
        CHECK(task.m_bSexCamModeEnabled);
    }
    // IsTaskValid.
    ResetFakes();
    CHECK(Task::IsTaskValid(Ped(), Punter()));
    g_appearance = 2;
    CHECK(!Task::IsTaskValid(Ped(), Punter()));
    ResetFakes();
    SetPos(g_ped.b, 100, 0, 0);
    CHECK(!Task::IsTaskValid(Ped(), Punter()));
    ResetFakes();
    Put<void*>(g_intel.b, 0xC8, g_other.b);
    CHECK(!Task::IsTaskValid(Ped(), Punter()));
    ResetFakes();
    g_coop = true;
    CHECK(!Task::IsTaskValid(Ped(), Punter()));
    ResetFakes();
    Put<uint8>(g_vehicle.b, 0x5E8, 1); // ped not in car
    CHECK(!Task::IsTaskValid(Ped(), Punter()));
    // GetRidOfPlayerProstitute.
    ResetFakes();
    {
        alignas(8) char storage[sizeof(Task)];
        std::memset(storage, 0, sizeof(storage));
        g_findTask = storage;
        Put<void*>(g_intel.b, 0xC8, g_ped.b);
        Put<uint16>(storage, 0x3A, 500);
        Task::GetRidOfPlayerProstitute();
        CHECK(Get<uint16>(storage, 0x3A) == 0);
        CHECK((Get<uint16>(storage, 0x3C) & 4) != 0);
    }
    // CreateFirstSubTask valid/invalid.
    ResetFakes();
    {
        TestTask task(Punter());
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK_F(task.m_InitialVehiclePos.x, 2.0f);
        CHECK(Get<void*>(g_intel.b, 0xC8) == g_ped.b);
        CHECK(Get<void*>(g_intel.b, 0xD0) == g_ped.b);
        CHECK(g_invertCalls == 1 && g_matrixDtorCalls == 1);
        // 907 inline layout: nearer door10 offset stored.
        CHECK(Get<uint32>(sub, 0x20) == 50000);
        CHECK(Get<uint32>(sub, 0x68) == 6);
        CHECK_F(Get<float>(sub, 0x58), 1.0f);
    }
    ResetFakes();
    g_onMission = true;
    {
        TestTask task(Punter());
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(task.m_bHadEnough);
    }
    // CreateSubTask types.
    ResetFakes();
    {
        TestTask task(Punter());
        CHECK(task.CreateSubTask(1302, Ped()) == nullptr);
        CHECK(task.CreateSubTask(999, Ped()) == nullptr);
        CHECK(task.CreateSubTask(203, Ped()) != nullptr);
        CHECK(g_standStillCalls == 1);
        CHECK(task.CreateSubTask(700, Ped()) != nullptr);
        CHECK(g_passengerSeat == 8);
        CHECK(task.CreateSubTask(704, Ped()) != nullptr);
        CHECK(g_leaveCalls == 1);
        task.m_bHavingSex = 1;
        CHECK(task.CreateSubTask(725, Ped()) != nullptr);
        CHECK(g_carDriveCalls == 1);
        CHECK(task.m_bWaitingToStopInSecludedSpot &&
              !task.m_bHavingSex);
        CHECK(task.CreateSubTask(920, Ped()) != nullptr);
        CHECK(g_turnEntity == g_punter.b);
        CHECK_F(g_turnA, 0.25f);
        CHECK_F(g_turnB, 0.5f);
    }
    // CreateNextSubTask branches.
    ResetFakes();
    {
        TestTask task(Punter());
        AttachSub(task, 704);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_lookAtCalls == 1 && g_lookAtTime == 2500);
        AttachSub(task, 907);
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_turnCalls == 1 && g_lookAtTime == 5000);
        AttachSub(task, 920);
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_standStillCalls == 1);
        CHECK(!g_sayPhrases.empty() && g_sayPhrases.back() == 192);
        CHECK(!g_messages.empty() &&
              g_messages.back() == "PROS_04");
        AttachSub(task, 203);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        task.m_bAgreedToSex = 1;
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_passengerCalls == 1);
        Put<int32>(g_info.b, 0xF0, 10); // cannot afford
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_messages.size() >= 2 &&
              g_messages[g_messages.size() - 2] == "PROS_06" &&
              g_messages.back() == "PROS_09");
        AttachSub(task, 700);
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_carDriveCalls == 1);
        CHECK_F(task.m_InitialVehiclePos.x, 2.0f);
        AttachSub(task, 725);
        CHECK(task.CreateNextSubTask(Ped()) != nullptr);
        CHECK(g_leaveCalls == 1);
        AttachSub(task, 999);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
    }
    // Control: 203 yes/no.
    ResetFakes();
    {
        TestTask task(Punter());
        AttachSub(task, 203);
        g_padYes = true;
        task.ControlSubTask(Ped());
        CHECK(task.m_bAgreedToSex);
        CHECK(!g_sayPhrases.empty() && g_sayPhrases.back() == 196);
    }
    ResetFakes();
    {
        TestTask task(Punter());
        AttachSub(task, 203);
        g_padNo = true;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task.m_bHadEnough);
    }
    // Control: hadEnough countdown -> mood + say.
    ResetFakes();
    {
        TestTask task(Punter());
        AttachSub(task, 725);
        task.m_bHadEnough = 1;
        task.m_iShagTimeLeft = 500;
        task.ControlSubTask(Ped()); // -1000ms -> expires
        CHECK(g_moodCalls == 1);
        CHECK(task.m_iShagTimeLeft == 0);
        CHECK(!g_sayPhrases.empty() && g_sayPhrases.back() == 11);
    }
    // Control: 725 waiting -> having sex; then per-second pay.
    ResetFakes();
    timerMs = 100000;
    {
        TestTask task(Punter());
        AttachSub(task, 725);
        task.m_bWaitingToStopInSecludedSpot = 1;
        task.m_bWaitAfterEnteringCar = 0;
        task.m_iLastTimeCarMoving = 90000;
        task.m_iNextTimeToScanForPeds = 200000;
        task.ControlSubTask(Ped());
        CHECK(task.m_bHavingSex);
        CHECK(!g_messages.empty() &&
              g_messages.back() == "PROS_02");
        // Next frame: firstTime stat, freq expiry shake,
        // seconds counter pay.
        task.m_iShaggingFreq = 500;
        task.m_iSecondsCounter = 90000;
        timerMs = 101000;
        std::srand(12345);
        task.ControlSubTask(Ped());
        CHECK(!task.m_bFirstTime);
        CHECK(task.m_iShagTimeLeft == 14000);
        CHECK(g_turnForceCalls == 1);
        CHECK(g_audioCalls == 1 && g_audioEvent == 108);
        CHECK(Get<int32>(g_info.b, 0xF0) == 98);
        CHECK(g_healthAdded == 2);
        CHECK(Get<uint16>(g_ped.b, 0x932) == 1);
    }
    // Control: camera mode 1 resets wait state.
    ResetFakes();
    Put<int32>(theCamera, 0xB4, 1);
    {
        TestTask task(Punter());
        AttachSub(task, 725);
        task.ControlSubTask(Ped());
        CHECK(task.m_bWaitAfterEnteringCar &&
              task.m_bNoMoreHealth && !task.m_bDoSexAudio);
        CHECK(task.m_iShagTimeLeft == 8000);
    }
    Put<int32>(theCamera, 0xB4, 0);
    // Control: scan finds cop -> wanted level set.
    ResetFakes();
    timerMs = 100000;
    {
        TestTask task(Punter());
        AttachSub(task, 725);
        task.m_bHavingSex = 1;
        task.m_bFirstTime = 0;
        task.m_bWaitAfterEnteringCar = 0;
        task.m_iNextTimeToScanForPeds = 0;
        task.m_iSecondsCounter = 100000;
        task.m_iShagTimeLeft = 10000;
        SetPos(g_other.b, 3, 0, 0);
        Put<int32>(g_other.b, 0x720, 6);
        Put<void*>(g_pedIntel.b, 0x228, g_other.b);
        task.ControlSubTask(Ped());
        CHECK(task.m_bPedsNearby && task.m_bPedsReallyNear);
        CHECK(task.m_bCopNearby);
        CHECK(g_wantedLevel == 1);
        CHECK(task.m_bWaitingToStopInSecludedSpot);
    }
    // Serialize.
    ResetFakes();
    useDataFence = 1;
    {
        TestTask task(Punter());
        task.Serialize();
        CHECK(g_saved.size() == 8);
        CHECK(Get<int32>(g_saved.data(), 0) == 1309);
        CHECK(Get<int32>(g_saved.data(), 4) == 42);
        CHECK(g_fenceCalls == 2);
        BadTask bad(Punter());
        bad.Serialize();
        CHECK(g_serializeErrors == 1);
    }
    useDataFence = 0;

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
