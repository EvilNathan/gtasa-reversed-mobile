// Host tests for CTaskComplexPolicePursuit
// (source/game/Task/TaskComplexPolicePursuit.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs (the
// inline-constructed vtables are weak externs in the .cpp and
// stay null here, so those vtable pointers read as 0x10); the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexPolicePursuit.h"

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

Raw g_ped, g_player0, g_player1, g_vehicle, g_wanted, g_sub,
    g_intel, g_modelInfo, g_colModel, g_weaponInfo;
void* g_subVtable[16];
int g_subType = 999;
bool g_subAbortable = true;
int g_subAbortCalls = 0;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbortable(void*, void*, int32, const void*) {
    ++g_subAbortCalls;
    return g_subAbortable;
}

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
void* g_playerPed = nullptr;
int g_findPedCalls = 0, g_findWantedCalls = 0;
bool g_setPursuitResult = true;
int g_setPursuitCalls = 0, g_removePursuitCalls = 0;
int g_removeExcessCalls = 0, g_isInPursuitCalls = 0;
bool g_isInPursuitResult = false;
void* g_lastCop = nullptr;
int g_registerCalls = 0, g_cleanUpCalls = 0;
std::vector<void*> g_registered;
std::vector<bool> g_noPoliceSeq;
std::size_t g_noPolicePos = 0;
int g_noPoliceCalls = 0;
std::vector<int32> g_setWeaponCalls;
std::vector<int32> g_haveWeaponCalls;
bool g_haveWeapon[64] = {};
int g_weaponInfoKind = 3;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
int g_runAnimCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1, g_runAnimType = -1;
float g_runAnimBlend = 0;
const char* g_runAnimName = nullptr;
bool g_runAnimFlag = true;
int g_eventCtorCalls = 0, g_eventDtorCalls = 0, g_eventAddCalls = 0;
void* g_eventVehicle = nullptr;
void* g_eventGroup = nullptr;
bool g_eventPersistent = true;

void Reset() {
    g_ped = Raw();
    g_player0 = Raw();
    g_player1 = Raw();
    g_vehicle = Raw();
    g_wanted = Raw();
    g_sub = Raw();
    g_intel = Raw();
    g_allocSizes.clear();
    g_playerPed = g_player0.b;
    g_findPedCalls = g_findWantedCalls = 0;
    g_setPursuitResult = true;
    g_setPursuitCalls = g_removePursuitCalls = 0;
    g_removeExcessCalls = g_isInPursuitCalls = 0;
    g_isInPursuitResult = false;
    g_lastCop = nullptr;
    g_registerCalls = g_cleanUpCalls = 0;
    g_registered.clear();
    g_noPoliceSeq.clear();
    g_noPolicePos = 0;
    g_noPoliceCalls = 0;
    g_setWeaponCalls.clear();
    g_haveWeaponCalls.clear();
    std::memset(g_haveWeapon, 0, sizeof(g_haveWeapon));
    g_weaponInfoKind = 3;
    g_standStillCalls = 0;
    g_runAnimCalls = 0;
    g_eventCtorCalls = g_eventDtorCalls = g_eventAddCalls = 0;
    g_subType = 999;
    g_subAbortable = true;
    g_subAbortCalls = 0;
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbortable);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<float>(g_ped.b, 0x6AC, 100.0f); // health
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_player0.b, 3, 4, 0);
    SetPos(g_player1.b, 30, 40, 0);
    SetPos(g_vehicle.b, 1, 0, 0);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
__attribute__((weak)) char playersData[2 * 0x1D8]
    asm("_ZN6CWorld7PlayersE");
void* modelInfoPtrsData[1024]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
} // extern "C"

namespace {
void SetPlayers(void* p0, void* p1) {
    Put<void*>(playersData, 0, p0);
    Put<void*>(playersData, 0x1D8, p1);
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) bool StubSetPursuitCop(void*, void* cop)
    asm("_ZN7CWanted13SetPursuitCopEP7CCopPed");
__attribute__((weak)) bool StubSetPursuitCop(void*, void* cop) {
    ++g_setPursuitCalls;
    g_lastCop = cop;
    return g_setPursuitResult;
}
__attribute__((weak)) void StubRemovePursuitCop(void*, void* cop)
    asm("_ZN7CWanted16RemovePursuitCopEP7CCopPed");
__attribute__((weak)) void StubRemovePursuitCop(void*, void* cop) {
    ++g_removePursuitCalls;
    g_lastCop = cop;
}
__attribute__((weak)) void StubRemoveExcess(void*)
    asm("_ZN7CWanted23RemoveExcessPursuitCopsEv");
__attribute__((weak)) void StubRemoveExcess(void*) {
    ++g_removeExcessCalls;
}
__attribute__((weak)) bool StubIsInPursuit(void*, void* cop)
    asm("_ZN7CWanted11IsInPursuitEP7CCopPed");
__attribute__((weak)) bool StubIsInPursuit(void*, void* cop) {
    ++g_isInPursuitCalls;
    g_lastCop = cop;
    return g_isInPursuitResult;
}
__attribute__((weak)) void StubRegister(void* entity, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    ++g_registerCalls;
    g_registered.push_back(entity);
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) bool StubNoPolice()
    asm("_ZN10CCullZones8NoPoliceEv");
__attribute__((weak)) bool StubNoPolice() {
    ++g_noPoliceCalls;
    if (g_noPolicePos < g_noPoliceSeq.size())
        return g_noPoliceSeq[g_noPolicePos++];
    return false;
}
__attribute__((weak)) void StubSetCurrentWeapon(void*, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
__attribute__((weak)) void StubSetCurrentWeapon(void*, int32 type) {
    g_setWeaponCalls.push_back(type);
}
__attribute__((weak)) bool StubDoWeHave(void*, int32 type)
    asm("_ZN4CPed23DoWeHaveWeaponAvailableE11eWeaponType");
__attribute__((weak)) bool StubDoWeHave(void*, int32 type) {
    g_haveWeaponCalls.push_back(type);
    return type >= 0 && type < 64 && g_haveWeapon[type];
}
__attribute__((weak)) void StubEventGroupAdd(void* group, void*,
                                             bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group, void*,
                                             bool persistent) {
    ++g_eventAddCalls;
    g_eventGroup = group;
    g_eventPersistent = persistent;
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

void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) {
    ++g_findPedCalls;
    return g_playerPed;
}
void* StubFindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
void* StubFindPlayerWanted(int32) {
    ++g_findWantedCalls;
    return g_wanted.b;
}
void* StubGetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32, int8) {
    Put<int32>(g_weaponInfo.b, 0, g_weaponInfoKind);
    return g_weaponInfo.b;
}
void StubStandStill(void*, int32 time, bool a, bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
void StubRunAnim(void*, int32 group, int32 anim, float blend,
                 int32 type, const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnim(void*, int32 group, int32 anim, float blend,
                 int32 type, const char* name, bool flag) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimType = type;
    g_runAnimName = name;
    g_runAnimFlag = flag;
}
void StubEventCtor(void*, void* vehicle)
    asm("_ZN20CEventVehicleToStealC1EP8CVehicle");
void StubEventCtor(void*, void* vehicle) {
    ++g_eventCtorCalls;
    g_eventVehicle = vehicle;
}
void StubEventDtor(void*) asm("_ZN20CEventVehicleToStealD1Ev");
void StubEventDtor(void*) { ++g_eventDtorCalls; }
} // extern "C"

namespace {
using Pursuit = CTaskComplexPolicePursuit;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }

void TestCtorClone() {
    Reset();
    SetPlayers(nullptr, nullptr);
    alignas(8) char buf[0x30];
    std::memset(buf, 0xFF, sizeof(buf));
    Pursuit* t = ::new (buf) Pursuit();
    // Other flag bits preserved (quirk): 0xFF & 0xF8 | 0x04.
    CHECK(Get<uint8>(t, 0x18) == 0xFC);
    CHECK(t->m_bRoadBlockCop == 0);
    CHECK(t->m_bPlayerInCullZone == 0);
    CHECK(t->m_bCouldJoinPursuit == 1);
    CHECK(t->m_pCopPed == nullptr);
    CHECK(t->m_pClosestPlayer == nullptr);
    CHECK(t->GetTaskType() == 1103);
    CHECK(t->CreateNextSubTask(Ped()) == nullptr);
    t->m_pCopPed = Ped();
    CTask* clone = t->Clone();
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
    // Clone copies nothing: 0xAB & 0xF8 | 0x04, pointers null.
    CHECK(Get<uint8>(clone, 0x18) == 0xAC);
    CHECK(Get<void*>(clone, 0x20) == nullptr);
    CHECK(Get<void*>(clone, 0x28) == nullptr);
    delete clone;
    t->m_pCopPed = nullptr;
    t->~Pursuit();
}

void TestMakeAbortableAndDtor() {
    Reset();
    SetPlayers(g_player0.b, nullptr);
    Pursuit t;
    t.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    CHECK(t.MakeAbortable(Ped(), 1, nullptr));
    CHECK(g_subAbortCalls == 1);
    t.m_pCopPed = Ped();
    t.m_pClosestPlayer =
        reinterpret_cast<CPlayerPed*>(g_player0.b);
    // Destructor (scope exit below via explicit call pattern):
    t.~Pursuit();
    CHECK(g_removePursuitCalls == 1);
    CHECK(g_lastCop == g_ped.b);
    CHECK(g_cleanUpCalls == 1);
    // No player ped: no removal.
    Reset();
    g_playerPed = nullptr;
    Pursuit t2;
    t2.m_pCopPed = Ped();
    t2.~Pursuit();
    CHECK(g_removePursuitCalls == 0);
    CHECK(g_cleanUpCalls == 0);
}

void TestSetPursuit() {
    Reset();
    SetPlayers(g_player0.b, g_player1.b);
    Pursuit t;
    CHECK(t.SetPursuit(Ped()));
    CHECK(t.m_pClosestPlayer ==
          reinterpret_cast<CPlayerPed*>(g_player0.b));
    CHECK(g_setPursuitCalls == 1 && g_lastCop == g_ped.b);
    CHECK(g_registerCalls == 1 &&
          g_registered[0] == g_player0.b);
    // Player 1 nearer wins.
    SetPos(g_player1.b, 1, 0, 0);
    CHECK(t.SetPursuit(Ped()));
    CHECK(t.m_pClosestPlayer ==
          reinterpret_cast<CPlayerPed*>(g_player1.b));
    CHECK(g_cleanUpCalls == 1); // old closest cleaned up
    // Fast vehicle player 0 rejected (distSq 25 * speedSq
    // 100 >= 16), slower player 1 farther still chosen.
    Reset();
    SetPlayers(g_player0.b, g_player1.b);
    Put<uint8>(g_player0.b, 0x585, 0x01); // in vehicle
    Put<void*>(g_player0.b, 0x708, g_vehicle.b);
    Put<float>(g_vehicle.b, 0x68, 10.0f);
    Pursuit t2;
    CHECK(t2.SetPursuit(Ped()));
    CHECK(t2.m_pClosestPlayer ==
          reinterpret_cast<CPlayerPed*>(g_player1.b));
    // SetPursuitCop refusal clears closest.
    g_setPursuitResult = false;
    CHECK(!t2.SetPursuit(Ped()));
    CHECK(t2.m_pClosestPlayer == nullptr);
    // No players at all: no SetPursuitCop call.
    Reset();
    SetPlayers(nullptr, nullptr);
    Pursuit t3;
    CHECK(!t3.SetPursuit(Ped()));
    CHECK(g_setPursuitCalls == 0);
}

void TestCreateFirstAndClear() {
    Reset();
    SetPlayers(g_player0.b, nullptr);
    Pursuit t;
    CTask* sub = t.CreateFirstSubTask(Ped());
    CHECK(t.m_pCopPed == Ped());
    CHECK(sub != nullptr);
    CHECK(g_allocSizes.back() == 0x40); // arrest ped
    CHECK(Get<void*>(sub, 0x20) == g_player0.b);
    CHECK(Get<void*>(sub, 0x38) == nullptr);
    CHECK(Get<uint8>(sub, 0x18) == 0xAB); // untouched (quirk)
    CHECK(Get<void*>(sub, 0) ==
          reinterpret_cast<void*>(0x10)); // weak vtable null
    // Failure: couldJoin cleared, nullptr subtask.
    Reset();
    SetPlayers(nullptr, nullptr);
    Pursuit t2;
    CHECK(t2.CreateFirstSubTask(Ped()) == nullptr);
    CHECK(t2.m_bCouldJoinPursuit == 0);
    // ClearPursuit removes the given ped, ignores `this`.
    Reset();
    Pursuit t3;
    t3.ClearPursuit(Ped());
    CHECK(g_removePursuitCalls == 1 && g_lastCop == g_ped.b);
    g_playerPed = nullptr;
    t3.ClearPursuit(Ped());
    CHECK(g_removePursuitCalls == 1);
}

void TestPersist() {
    // Dead cop: removed, then excess/is-in-pursuit.
    Reset();
    Put<float>(g_ped.b, 0x6AC, 0.0f);
    g_isInPursuitResult = true;
    Pursuit t;
    CHECK(t.PersistPursuit(Ped()));
    CHECK(g_removePursuitCalls == 1);
    CHECK(g_removeExcessCalls == 1 && g_isInPursuitCalls == 1);
    // NoPolice + hit-something: flags |= 3, removed.
    Reset();
    g_noPoliceSeq = {true};
    Put<uint8>(g_ped.b, 0x585, 0x08);
    Pursuit t2;
    CHECK(!t2.PersistPursuit(Ped()));
    CHECK(Get<uint8>(&t2, 0x18) & 0x03);
    CHECK((Get<uint8>(&t2, 0x18) & 0x03) == 0x03);
    CHECK(g_removePursuitCalls == 1);
    CHECK(g_noPoliceCalls == 1);
    // NoPolice, no hit, not roadblock: kept, no removal.
    Reset();
    g_noPoliceSeq = {true};
    Pursuit t3;
    CHECK(!t3.PersistPursuit(Ped()));
    CHECK(g_removePursuitCalls == 0);
    // In cull zone and police allowed again: flags cleared,
    // removed; NoPolice consulted twice.
    Reset();
    g_noPoliceSeq = {false, false};
    Pursuit t4;
    t4.m_bPlayerInCullZone = 1;
    CHECK(!t4.PersistPursuit(Ped()));
    CHECK((Get<uint8>(&t4, 0x18) & 0x03) == 0);
    CHECK(g_removePursuitCalls == 1);
    CHECK(g_noPoliceCalls == 2);
    // Wanted level 0 and roadblock-only flag: cleared.
    Reset();
    g_noPoliceSeq = {false};
    Put<int32>(g_wanted.b, 0x2C, 0);
    Pursuit t5;
    t5.m_bRoadBlockCop = 1;
    CHECK(!t5.PersistPursuit(Ped()));
    CHECK((Get<uint8>(&t5, 0x18) & 0x03) == 0);
    CHECK(g_removePursuitCalls == 1);
    // Wanted level > 0: kept.
    Reset();
    g_noPoliceSeq = {false};
    Put<int32>(g_wanted.b, 0x2C, 2);
    Pursuit t6;
    t6.m_bRoadBlockCop = 1;
    CHECK(!t6.PersistPursuit(Ped()));
    CHECK(g_removePursuitCalls == 0);
}

void TestSetWeapon() {
    Reset();
    Pursuit t;
    Put<int32>(g_wanted.b, 0x2C, 2);
    g_haveWeapon[25] = true;
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.size() == 1 &&
          g_setWeaponCalls[0] == 25);
    // Already armed: nothing.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 3);
    Put<int8>(g_ped.b, 0x8DC, 1);
    Put<int32>(g_ped.b, 0x730 + 0x20, 22);
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.empty());
    // No pistol available: baton.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 2);
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.size() == 1 &&
          g_setWeaponCalls[0] == 22);
    // Level 0: nothing.
    Reset();
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.empty());
    // Level 1, player on a ground physical: nothing.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    Put<void*>(g_player0.b, 0x6D8, g_vehicle.b);
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.empty());
    // Level 1, ped state 49: nothing.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    Put<int32>(g_ped.b, 0x54C, 49);
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.empty());
    // Level 1, nightstick available, player weapon kind 3.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    g_haveWeapon[3] = true;
    g_weaponInfoKind = 3;
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.size() == 1 &&
          g_setWeaponCalls[0] == 3);
    // Player weapon kind 1: pistol/baton path instead.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    g_haveWeapon[3] = true;
    g_haveWeapon[25] = true;
    g_weaponInfoKind = 1;
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.size() == 1 &&
          g_setWeaponCalls[0] == 25);
    // No nightstick: pistol/baton path.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    t.SetWeapon(Ped());
    CHECK(g_setWeaponCalls.size() == 1 &&
          g_setWeaponCalls[0] == 22);
}

void TestCreateSubTask() {
    Reset();
    Pursuit t;
    CTask* sub = t.CreateSubTask(203, Ped());
    CHECK(sub != nullptr && g_allocSizes.back() == 0x28);
    CHECK(g_standStillCalls == 1 && g_standStillTime == 0 &&
          !g_standStillA && !g_standStillB &&
          g_standStillRadius == 8.0f);
    sub = t.CreateSubTask(421, Ped());
    CHECK(sub != nullptr && g_allocSizes.back() == 0x30);
    CHECK(g_runAnimCalls == 1 && g_runAnimGroup == 0 &&
          g_runAnimAnim == 0x87 && g_runAnimBlend == 4.0f &&
          g_runAnimType == 421 && !g_runAnimFlag &&
          std::strcmp(g_runAnimName, "ScratchHead") == 0);
    CHECK(Get<void*>(sub, 0) == reinterpret_cast<void*>(0x10));
    // 907 seek entity.
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<int16>(g_vehicle.b, 0x32, 7);
    modelInfoPtrsData[7] = g_modelInfo.b;
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 2.5f);
    sub = t.CreateSubTask(907, Ped());
    CHECK(sub != nullptr && g_allocSizes.back() == 0x60);
    CHECK(Get<void*>(sub, 0x18) == g_vehicle.b);
    CHECK(Get<int32>(sub, 0x20) == 50000);
    CHECK(Get<int32>(sub, 0x24) == 1000);
    CHECK(Get<float>(sub, 0x28) == 3.5f);
    CHECK(Get<float>(sub, 0x2C) == 2.0f);
    CHECK(Get<int32>(sub, 0x30) == 0);
    CHECK(Get<float>(sub, 0x34) == 2.0f);
    CHECK(Get<void*>(sub, 0x38) == nullptr);
    CHECK(Get<int16>(sub, 0x40) == 0);
    CHECK(Get<uint64>(sub, 0x44) == 0);
    CHECK(Get<int16>(sub, 0x4C) == 0);
    CHECK(Get<void*>(sub, 0x50) == reinterpret_cast<void*>(0x10));
    CHECK(Get<int32>(sub, 0x58) == 6);
    CHECK(Get<uint8>(sub, 0x5C) == 0xA3); // 0xAB & 0xF0 | 3
    CHECK(g_registerCalls == 1 &&
          g_registered.back() == g_vehicle.b);
    // 1101 without a closest player, and unknown types.
    CHECK(t.CreateSubTask(1101, Ped()) == nullptr);
    CHECK(t.CreateSubTask(1302, Ped()) == nullptr);
    CHECK(t.CreateSubTask(701, Ped()) == nullptr);
    CHECK(t.CreateSubTask(0, Ped()) == nullptr);
}

void TestControl() {
    // Persisting pursuit: keep current subtask (200).
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 2);
    g_noPoliceSeq = {false};
    g_isInPursuitResult = true;
    Pursuit t;
    t.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    CHECK(t.ControlSubTask(Ped()) ==
          reinterpret_cast<CTask*>(g_sub.b));
    CHECK(g_subAbortCalls == 0);
    // Roadblock cop not staying put: given baton + stay flag,
    // then arrest subtask.
    Reset();
    // Wanted level > 0 so PersistPursuit does not clear the
    // roadblock flag before ControlSubTask reads it.
    Put<int32>(g_wanted.b, 0x2C, 2);
    Put<int32>(g_ped.b, 0x730, 22); // already armed: SetWeapon no-op
    g_noPoliceSeq = {false};
    g_subType = 999;
    Pursuit t2;
    t2.m_bRoadBlockCop = 1;
    t2.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    t2.m_pClosestPlayer =
        reinterpret_cast<CPlayerPed*>(g_player0.b);
    CTask* sub = t2.ControlSubTask(Ped());
    CHECK(g_setWeaponCalls.size() == 1 &&
          g_setWeaponCalls[0] == 22);
    CHECK((Get<uint64>(g_ped.b, 0x584) & 0x200000) != 0);
    CHECK(sub != nullptr && g_allocSizes.back() == 0x40);
    CHECK(g_subAbortCalls == 1);
    // Subtask not arrest: keep it (200).
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 2);
    g_noPoliceSeq = {false};
    Pursuit t3;
    t3.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    CHECK(t3.ControlSubTask(Ped()) ==
          reinterpret_cast<CTask*>(g_sub.b));
    // Arrest subtask but ped in vehicle: 1302 -> nullptr.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 2);
    g_noPoliceSeq = {false};
    g_subType = 1101;
    Put<uint8>(g_ped.b, 0x585, 0x01);
    Pursuit t4;
    t4.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    CHECK(t4.ControlSubTask(Ped()) == nullptr);
    CHECK(g_subAbortCalls == 1);
    // Not abortable: keep subtask.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 2);
    g_noPoliceSeq = {false};
    g_subType = 1101;
    g_subAbortable = false;
    Pursuit t5;
    t5.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    CHECK(t5.ControlSubTask(Ped()) ==
          reinterpret_cast<CTask*>(g_sub.b));
    // 701: steal-vehicle event + scratch head.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 0);
    g_noPoliceSeq = {false};
    g_subType = 1101;
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Pursuit t6;
    t6.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    sub = t6.ControlSubTask(Ped());
    CHECK(sub != nullptr && g_allocSizes.back() == 0x30);
    CHECK(g_eventCtorCalls == 1 &&
          g_eventVehicle == g_vehicle.b);
    CHECK(g_eventAddCalls == 1 &&
          g_eventGroup == g_intel.b + 0xC8 &&
          !g_eventPersistent);
    CHECK(g_eventDtorCalls == 1);
    CHECK(g_runAnimCalls == 1);
    // 907: vehicle close. 203: vehicle far.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 2);
    g_noPoliceSeq = {false, false};
    g_subType = 1101;
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<int16>(g_vehicle.b, 0x32, 7);
    modelInfoPtrsData[7] = g_modelInfo.b;
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 1.0f);
    SetPos(g_vehicle.b, 3, 0, 0); // distSq 9 < 25
    Pursuit t7;
    t7.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    sub = t7.ControlSubTask(Ped());
    CHECK(sub != nullptr && g_allocSizes.back() == 0x60);
    SetPos(g_vehicle.b, 10, 0, 0); // distSq 100 >= 25
    sub = t7.ControlSubTask(Ped());
    CHECK(sub != nullptr && g_allocSizes.back() == 0x28);
    CHECK(g_standStillCalls == 1);
}
} // namespace

int main() {
    TestCtorClone();
    TestMakeAbortableAndDtor();
    TestSetPursuit();
    TestCreateFirstAndClear();
    TestPersist();
    TestSetWeapon();
    TestCreateSubTask();
    TestControl();
    if (g_failures) {
        std::printf("%d failures\n", g_failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
