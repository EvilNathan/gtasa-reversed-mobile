// Host tests for CTaskComplexKillCriminal
// (source/game/Task/TaskComplexKillCriminal.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs (the
// inline-built hate-event vtable is a weak extern in the
// .cpp and stays null here, so that vtable pointer reads as
// 0x10); the base class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexKillCriminal.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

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
void SetPed(void* ped, float health = 100.0f) {
    Put<float>(ped, 0x6AC, health);
    SetPos(ped, 0, 0, 0);
}

Raw g_cop, g_criminal, g_criminal2, g_partner, g_player,
    g_playerInfo, g_vehicle, g_criminalVehicle, g_sub, g_intel,
    g_event;
void* g_subVtable[16];
void* g_eventVtable[16];
int32 g_subType = 999;
bool g_subAbortable = true;
int g_subAbortCalls = 0;
void* g_subAbortPed = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbortable(void*, void* ped, int32, const void*) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    return g_subAbortable;
}
int32 g_eventType = 0;
void* g_eventSource = nullptr;
int32 FakeEventType(const void*) { return g_eventType; }
void* FakeEventSource(const void*) { return g_eventSource; }

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
std::vector<void*> g_registered, g_cleaned;
std::vector<void*> g_isPlayerPeds;
int g_setWeaponCalls = 0, g_giveWeaponCalls = 0;
int g_defaultDecisionCalls = 0, g_decisionTypeCalls = 0;
int g_setPartnerCalls = 0, g_addCriminalCalls = 0;
bool g_addCriminalResult = true;
void* g_lastPartner = nullptr;
int g_eventCtorCalls = 0, g_eventDtorCalls = 0, g_eventAddCalls = 0;
int16 g_lastEventTaskType = -1;
void* g_findTaskResult = nullptr;
int g_findTaskCalls = 0;
int32 g_lastFindTaskType = -1;
bool g_canJoin = false;
int32 g_currentEventType = 0;
int g_setTaskCalls = 0, g_interestingCalls = 0, g_joinCarCalls = 0;
std::vector<const char*> g_ctorCalls;
float g_lastMissionSpeed = 0;
int32 g_lastMission = -1, g_lastMissionMode = -1;

void Reset() {
    g_cop = Raw(); g_criminal = Raw(); g_criminal2 = Raw();
    g_partner = Raw(); g_player = Raw(); g_playerInfo = Raw();
    g_vehicle = Raw(); g_criminalVehicle = Raw(); g_sub = Raw();
    g_intel = Raw(); g_event = Raw();
    g_allocSizes.clear(); g_registered.clear(); g_cleaned.clear();
    g_isPlayerPeds.clear(); g_ctorCalls.clear();
    g_subType = 999; g_subAbortable = true; g_subAbortCalls = 0;
    g_subAbortPed = nullptr;
    g_eventType = 0; g_eventSource = nullptr;
    g_setWeaponCalls = g_giveWeaponCalls = 0;
    g_defaultDecisionCalls = g_decisionTypeCalls = 0;
    g_setPartnerCalls = g_addCriminalCalls = 0;
    g_addCriminalResult = true; g_lastPartner = nullptr;
    g_eventCtorCalls = g_eventDtorCalls = g_eventAddCalls = 0;
    g_lastEventTaskType = -1;
    g_findTaskResult = nullptr; g_findTaskCalls = 0;
    g_lastFindTaskType = -1;
    g_canJoin = false; g_currentEventType = 0;
    g_setTaskCalls = g_interestingCalls = g_joinCarCalls = 0;
    g_lastMissionSpeed = 0; g_lastMission = g_lastMissionMode = -1;
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbortable);
    Put<void*>(g_sub.b, 0, g_subVtable);
    std::memset(g_eventVtable, 0, sizeof(g_eventVtable));
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    g_eventVtable[11] =
        reinterpret_cast<void*>(&FakeEventSource);
    Put<void*>(g_event.b, 0, g_eventVtable);
    SetPed(g_cop.b); SetPed(g_criminal.b); SetPed(g_criminal2.b);
    SetPed(g_partner.b); SetPed(g_player.b);
    Put<void*>(g_player.b, 0x540, g_playerInfo.b);
    Put<void*>(g_cop.b, 0x538, g_intel.b);
    Put<void*>(g_criminal.b, 0x538, g_intel.b);
    Put<void*>(g_partner.b, 0x538, g_intel.b);
    Put<int32>(g_cop.b, 0x720, 6);
    Put<int32>(g_criminal.b, 0x720, 4);
    SetPos(g_vehicle.b, 0, 0, 0);
    SetPos(g_criminalVehicle.b, 0, 0, 0);
}
CTaskComplexKillCriminal* MakeTask(void* criminal = nullptr,
                                   bool randomise = false) {
    if (!criminal)
        criminal = g_criminal.b;
    return new CTaskComplexKillCriminal(
        reinterpret_cast<CPed*>(criminal), randomise);
}
void FreeAllocs() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char loadMonitorData[64] asm("g_LoadMonitor");
char interestingEventsData[64] asm("g_InterestingEvents");
__attribute__((weak)) uint32 timerMsData
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) float timerStepData
    asm("_ZN6CTimer12ms_fTimeStepE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    for (void* p : g_isPlayerPeds)
        if (p == ped)
            return true;
    return false;
}
__attribute__((weak)) void StubRegister(void* entity, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    g_registered.push_back(entity);
}
__attribute__((weak)) void StubCleanUp(void* entity, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void* entity, void**) {
    g_cleaned.push_back(entity);
}
__attribute__((weak)) void StubSetCurrentWeapon(void*, int32)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
__attribute__((weak)) void StubSetCurrentWeapon(void*, int32) {
    ++g_setWeaponCalls;
}
__attribute__((weak)) void StubGiveWeapon(void*, int32, uint32,
                                          bool)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
__attribute__((weak)) void StubGiveWeapon(void*, int32, uint32,
                                          bool) {
    ++g_giveWeaponCalls;
}
__attribute__((weak)) void StubDefaultDecision(void*)
    asm("_ZN4CPed26SetPedDefaultDecisionMakerEv");
__attribute__((weak)) void StubDefaultDecision(void*) {
    ++g_defaultDecisionCalls;
}
__attribute__((weak)) void* StubFindTaskByType(const void*,
                                                int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* StubFindTaskByType(const void*,
                                               int32 type) {
    ++g_findTaskCalls;
    g_lastFindTaskType = type;
    return g_findTaskResult;
}
__attribute__((weak)) void StubDecisionType(void*, int32)
    asm("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
__attribute__((weak)) void StubDecisionType(void*, int32) {
    ++g_decisionTypeCalls;
}
__attribute__((weak)) void StubEventGroupAdd(void*, void* event,
                                             bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void*, void* event,
                                             bool) {
    ++g_eventAddCalls;
    g_lastEventTaskType = Get<int16>(event, 0xE);
}
__attribute__((weak)) bool StubCanJoin(const void*, void*)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");
__attribute__((weak)) bool StubCanJoin(const void*, void*) {
    return g_canJoin;
}
__attribute__((weak)) int32 StubCurrentEventType(const void*)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
__attribute__((weak)) int32 StubCurrentEventType(const void*) {
    return g_currentEventType;
}
__attribute__((weak)) void StubSetTask(void*, void*, int32, bool)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void StubSetTask(void*, void*, int32, bool) {
    ++g_setTaskCalls;
}
__attribute__((weak)) void StubJoinCar(void*)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
__attribute__((weak)) void StubJoinCar(void*) {
    ++g_joinCarCalls;
}
__attribute__((weak)) void StubLeaveCar(void*, void*, int32,
                                        int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void*, int32,
                                        int32, bool, bool) {
    g_ctorCalls.push_back("leave");
}
__attribute__((weak)) void StubSimpleCarDrive(void*, void*, void*,
                                              bool)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubSimpleCarDrive(void*, void*, void*,
                                              bool) {
    g_ctorCalls.push_back("drive");
}
__attribute__((weak)) void StubKillOnFoot(void*, void*, int32,
                                          uint32, uint32, uint32,
                                          int32)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKillOnFoot(void*, void*, int32,
                                          uint32, uint32, uint32,
                                          int32) {
    g_ctorCalls.push_back("kill");
}
__attribute__((weak)) void StubGangDriveBy(void*, void*,
                                           const void*, float,
                                           int8, int8, bool)
    asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab");
__attribute__((weak)) void StubGangDriveBy(void*, void*,
                                           const void*, float,
                                           int8, int8, bool) {
    g_ctorCalls.push_back("driveby");
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    g_allocs.push_back(p);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    for (auto it = g_allocs.begin(); it != g_allocs.end(); ++it) {
        if (*it == p) {
            g_allocs.erase(it);
            break;
        }
    }
    std::free(p);
}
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
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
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
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubSetPartner(void*, void* partner)
    asm("_ZN7CCopPed10SetPartnerEPS_");
void StubSetPartner(void*, void* partner) {
    ++g_setPartnerCalls;
    g_lastPartner = partner;
}
bool StubCopAddCriminal(void*, void*)
    asm("_ZN7CCopPed17AddCriminalToKillEP4CPed");
bool StubCopAddCriminal(void*, void*) {
    ++g_addCriminalCalls;
    return g_addCriminalResult;
}
void StubEventCtor(void*, void*)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
void StubEventCtor(void*, void*) { ++g_eventCtorCalls; }
void StubEventDtor(void*) asm("_ZN21CEventAcquaintancePedD2Ev");
void StubEventDtor(void*) { ++g_eventDtorCalls; }
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return g_player.b; }
void* StubFindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
void* StubFindPlayerWanted(int32) { return g_playerInfo.b; }
void StubInterestingAdd(void*, int32, void*)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void*, int32, void*) {
    ++g_interestingCalls;
}
void StubEnterPassenger(void*, void*, int32, bool)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void StubEnterPassenger(void*, void*, int32, bool) {
    g_ctorCalls.push_back("passenger");
}
void StubEnterDriver(void*, void*)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void StubEnterDriver(void*, void*) {
    g_ctorCalls.push_back("driver");
}
void StubCarDriveMission(void*, void*, void*, int32 mission,
                         int32 mode, float speed)
    asm("_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif");
void StubCarDriveMission(void*, void*, void*, int32 mission,
                         int32 mode, float speed) {
    g_ctorCalls.push_back("mission");
    g_lastMission = mission;
    g_lastMissionMode = mode;
    g_lastMissionSpeed = speed;
}
} // extern "C"

int main() {
    std::srand(12345);
    // Ctor: registers a normal criminal, drops player/type 6/19,
    // type > 23 and created-by 2 (quirk).
    Reset();
    {
        auto* task = MakeTask(nullptr, true);
        CHECK(task->m_pCriminal ==
              reinterpret_cast<CPed*>(g_criminal.b));
        CHECK(task->m_pCopPed == nullptr);
        CHECK(task->m_timeToGetOutOfCar == 3.0f);
        CHECK(task->m_bRandomise && !task->m_bIAmFinished &&
              !task->m_bCantGetInCar && !task->m_bSetUp);
        CHECK(g_registered.size() == 1);
        CHECK(task->GetTaskType() == 1105);
        CHECK(task->GetCriminal() ==
              reinterpret_cast<CPed*>(g_criminal.b));
        delete task;
        CHECK(g_cleaned.size() == 1);
    }
    for (int32 pedType : {6, 18, 19, 24}) {
        Reset();
        Put<int32>(g_criminal.b, 0x720, pedType);
        auto* task = MakeTask();
        CHECK(task->m_pCriminal == nullptr);
        CHECK(g_registered.empty());
        delete task;
    }
    Reset();
    g_isPlayerPeds.push_back(g_criminal.b);
    {
        auto* task = MakeTask();
        CHECK(task->m_pCriminal == nullptr);
        delete task;
    }
    Reset();
    Put<uint8>(g_criminal.b, 0x548, 2);
    {
        auto* task = MakeTask();
        CHECK(task->m_pCriminal == nullptr);
        delete task;
    }
    // Clone drops bRandomise.
    Reset();
    {
        auto* task = MakeTask(nullptr, true);
        CTask* clone = task->Clone();
        auto* cloned =
            static_cast<CTaskComplexKillCriminal*>(clone);
        CHECK(cloned->m_pCriminal ==
              reinterpret_cast<CPed*>(g_criminal.b));
        CHECK(!cloned->m_bRandomise);
        CHECK(!g_allocSizes.empty() &&
              g_allocSizes.back() == 0x38);
        delete cloned;
        delete task;
        FreeAllocs();
    }
    // Dtor restores the cop's vehicle when he is the driver.
    Reset();
    timerMsData = 777;
    {
        auto* task = MakeTask();
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        Put<void*>(g_cop.b, 0x708, g_vehicle.b);
        Put<void*>(g_vehicle.b, 0x5A0, g_cop.b);
        Put<uint64>(g_cop.b, 0x584, 0x4000000000ull);
        Put<uint64>(g_vehicle.b, 0x568,
                    0x4000000000ull | 0x800000000000ull);
        delete task;
        CHECK(Get<uint32>(g_cop.b, 0x6B8) == 777);
        CHECK(Get<uint64>(g_cop.b, 0x584) == 0);
        CHECK(Get<float>(g_cop.b, 0x978) == 1.0f);
        CHECK(Get<uint8>(g_vehicle.b, 0x4E9) == 2);
        CHECK(Get<uint8>(g_vehicle.b, 0x4EA) == 1);
        CHECK(Get<uint8>(g_vehicle.b, 0x500) == 10);
        CHECK(Get<uint64>(g_vehicle.b, 0x568) == 0);
        CHECK(g_joinCarCalls == 1);
        CHECK(g_cleaned.size() == 2);
    }
    // MakeAbortable: refused types from the criminal, and the
    // event+0x8 increment; other events reach the subtask.
    Reset();
    {
        auto* task = MakeTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_eventSource = g_criminal.b;
        for (int32 type : {9, 15, 31, 36, 41, 73}) {
            g_eventType = type;
            Put<int32>(g_event.b, 0x8, 0);
            CHECK(!task->MakeAbortable(
                reinterpret_cast<CPed*>(g_cop.b), 1,
                reinterpret_cast<CEvent*>(g_event.b)));
            CHECK(Get<int32>(g_event.b, 0x8) == 1);
        }
        CHECK(g_subAbortCalls == 0);
        g_eventType = 10;
        CHECK(task->MakeAbortable(
            reinterpret_cast<CPed*>(g_cop.b), 1,
            reinterpret_cast<CEvent*>(g_event.b)));
        CHECK(g_subAbortCalls == 1);
        // Foreign source, type 9: cop list add + ChangeTarget
        // when close; criminal2 must be listed for the change.
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        Put<void*>(g_cop.b, 0x998, g_criminal2.b);
        Put<uint8>(g_criminal2.b, 0x5A, 3);
        g_eventSource = g_criminal2.b;
        g_eventType = 9;
        CHECK(!task->MakeAbortable(
            reinterpret_cast<CPed*>(g_cop.b), 1,
            reinterpret_cast<CEvent*>(g_event.b)));
        CHECK(g_addCriminalCalls == 1);
        CHECK(task->m_pCriminal ==
              reinterpret_cast<CPed*>(g_criminal2.b));
        delete task;
    }
    // ChangeTarget guards.
    Reset();
    {
        auto* task = MakeTask();
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        CHECK(task->ChangeTarget(
            reinterpret_cast<CPed*>(g_criminal.b)));
        CHECK(!task->ChangeTarget(
            reinterpret_cast<CPed*>(g_criminal2.b))); // not listed
        Put<void*>(g_cop.b, 0x9A0, g_criminal2.b);
        task->m_bIAmFinished = true;
        CHECK(task->ChangeTarget(
            reinterpret_cast<CPed*>(g_criminal2.b)));
        CHECK(!task->m_bIAmFinished);
        Put<uint8>(g_criminal2.b, 0x585, 1); // in vehicle
        CHECK(!task->ChangeTarget(
            reinterpret_cast<CPed*>(g_criminal.b)));
        delete task;
    }
    // CreateSubTask dispatch + same-type shortcut.
    Reset();
    {
        auto* task = MakeTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 700;
        CHECK(task->CreateSubTask(
                  700, reinterpret_cast<CPed*>(g_cop.b), false) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task->CreateSubTask(
                  999, reinterpret_cast<CPed*>(g_cop.b), false) ==
              nullptr);
        CHECK(task->CreateSubTask(
                  1302, reinterpret_cast<CPed*>(g_cop.b), false) ==
              nullptr);
        CHECK(g_defaultDecisionCalls == 1);
        CTask* kill = task->CreateSubTask(
            1000, reinterpret_cast<CPed*>(g_cop.b), false);
        CHECK(kill != nullptr && g_setWeaponCalls == 1);
        CHECK(g_allocSizes.back() == 0x50);
        // 724 without a vehicle is nullptr; with one, mission
        // speed is cruise+10 when the criminal is in a car.
        CHECK(task->CreateSubTask(
                  724, reinterpret_cast<CPed*>(g_cop.b), false) ==
              nullptr);
        Put<void*>(g_cop.b, 0x708, g_vehicle.b);
        Put<int32>(g_vehicle.b, 0x734, 9);
        Put<void*>(g_criminal.b, 0x708, g_criminalVehicle.b);
        Put<uint8>(g_criminal.b, 0x585, 1);
        Put<uint8>(g_criminalVehicle.b, 0x500, 30);
        CHECK(task->CreateSubTask(
                  724, reinterpret_cast<CPed*>(g_cop.b), false) !=
              nullptr);
        CHECK(g_lastMission == 0x35 && g_lastMissionMode == 2);
        CHECK(g_lastMissionSpeed == 40.0f);
        delete task;
        FreeAllocs();
    }
    // FindNextCriminalToKill: best distance never updates, so
    // the last closer candidate wins (quirk).
    Reset();
    {
        auto* task = MakeTask();
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        SetPos(g_criminal.b, 100, 0, 0);
        Raw near1, near2;
        SetPed(near1.b); SetPed(near2.b);
        SetPos(near1.b, 1, 0, 0);
        SetPos(near2.b, 50, 0, 0);
        Put<void*>(g_cop.b, 0x998, near1.b);
        Put<void*>(g_cop.b, 0x9A0, near2.b);
        CHECK(task->FindNextCriminalToKill(
                  reinterpret_cast<CPed*>(g_cop.b), false) ==
              reinterpret_cast<CPed*>(near2.b));
        Put<float>(near2.b, 0x6AC, 0.0f);
        CHECK(task->FindNextCriminalToKill(
                  reinterpret_cast<CPed*>(g_cop.b), false) ==
              reinterpret_cast<CPed*>(near1.b));
        delete task;
    }
    // CreateFirstSubTask: on-foot criminal -> kill task, cop
    // registered, timestamp/flags set.
    Reset();
    loadMonitorData[0x1C] = 1;
    timerMsData = 1000;
    {
        auto* task = MakeTask();
        CTask* sub = task->CreateFirstSubTask(
            reinterpret_cast<CPed*>(g_cop.b));
        CHECK(sub != nullptr);
        CHECK(task->m_pCopPed ==
              reinterpret_cast<CCopPed*>(g_cop.b));
        CHECK(Get<uint32>(g_cop.b, 0x6B8) == 301000);
        CHECK(Get<float>(g_cop.b, 0x978) == 0.3f);
        CHECK(g_interestingCalls == 1);
        CHECK(g_addCriminalCalls == 1);
        delete task;
        FreeAllocs();
    }
    // CreateFirstSubTask early outs.
    Reset();
    loadMonitorData[0x1C] = 0;
    {
        auto* task = MakeTask();
        CHECK(task->CreateFirstSubTask(
                  reinterpret_cast<CPed*>(g_cop.b)) == nullptr);
        delete task;
    }
    // CreateNextSubTask: 701 not in vehicle -> cantGetInCar,
    // then kill check; 1000 with dead criminal and no listed
    // replacement -> 1302 + finished.
    Reset();
    {
        auto* task = MakeTask();
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 701;
        CTask* sub = task->CreateNextSubTask(
            reinterpret_cast<CPed*>(g_cop.b));
        CHECK(task->m_bCantGetInCar);
        CHECK(sub != nullptr); // kill-on-foot task
        delete task;
        FreeAllocs();
    }
    Reset();
    {
        auto* task = MakeTask();
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 1000;
        Put<float>(g_criminal.b, 0x6AC, 0.0f);
        CTask* sub = task->CreateNextSubTask(
            reinterpret_cast<CPed*>(g_cop.b));
        CHECK(sub == nullptr);
        CHECK(task->m_bIAmFinished);
        CHECK(g_defaultDecisionCalls == 1);
        delete task;
        FreeAllocs();
    }
    // ControlSubTask: load monitor off -> nullptr; on, with a
    // dead criminal and a 1000 subtask -> keep subtask (200).
    Reset();
    loadMonitorData[0x1C] = 0;
    {
        auto* task = MakeTask();
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task->ControlSubTask(
                  reinterpret_cast<CPed*>(g_cop.b)) == nullptr);
        delete task;
    }
    Reset();
    loadMonitorData[0x1C] = 1;
    {
        auto* task = MakeTask();
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        Put<uint8>(g_cop.b, 0x9C0, 1);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 1000;
        Put<float>(g_criminal.b, 0x6AC, 0.0f);
        CHECK(task->ControlSubTask(
                  reinterpret_cast<CPed*>(g_cop.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
        FreeAllocs();
    }
    // ControlSubTask: criminal in a slow car, cop on foot far
    // away -> hate event (704) then vehicle mission check
    // keeps the current subtask type path (200 -> subtask).
    Reset();
    loadMonitorData[0x1C] = 1;
    {
        auto* task = MakeTask();
        task->m_pCopPed =
            reinterpret_cast<CCopPed*>(g_cop.b);
        Put<uint8>(g_cop.b, 0x9C0, 1);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 709;
        Put<void*>(g_criminal.b, 0x708, g_criminalVehicle.b);
        Put<uint8>(g_criminal.b, 0x585, 1);
        Put<float>(g_criminalVehicle.b, 0x634, 100.0f);
        SetPos(g_criminal.b, 100, 0, 0);
        CTask* sub = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_cop.b));
        CHECK(g_eventAddCalls >= 1);
        CHECK(g_lastEventTaskType == 704);
        CHECK(sub == reinterpret_cast<CTask*>(g_sub.b));
        delete task;
        FreeAllocs();
    }
    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
