// Host tests for CTaskComplexKillPedOnFootArmed
// (source/game/Task/TaskComplexKillPedOnFootArmed.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std::/global new/delete stubs (rand
// is the real libc one, seeded); subtask vtables are weak
// externs in the .cpp and stay null here, so those vtable
// pointers read as 0x10. The base-class typeinfo is provided
// like the other task tests. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexKillPedOnFootArmed.h"

namespace {
struct Raw {
    alignas(8) char b[0xA00];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
void SetPos(void* p, float x, float y, float z) {
    Put<float>(p, 0x08, x);
    Put<float>(p, 0x0C, y);
    Put<float>(p, 0x10, z);
    Put<void*>(p, 0x18, nullptr);
}

Raw g_ped, g_target, g_leader, g_leaderTarget, g_cover,
    g_vehicle, g_wanted, g_sub, g_group, g_intelligence,
    g_useGun, g_duckTask, g_info;
void* g_subVtable[16];
void* g_eventVtable[8];
int32 g_subType = 999;
bool g_subAbortable = true;
int32 g_eventType = 0;

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
bool g_targetIsPlayer = false, g_leaderIsPlayer = false;
bool g_melee = false;
bool g_losResult = true;
int g_losCalls = 0;
uint64 g_vehicleBitDuringLos = 99;
std::vector<uint16> g_sayIds;
std::vector<void*> g_sayWho;
int16 g_sayReturn = 0;
void* g_groupPtr = nullptr;
void* g_leaderPtr = nullptr;
void* g_coverPtr = nullptr;
bool g_doesCover = true, g_findCoords = true;
float g_coverPos[3] = {0, 0, 0};
int g_releaseCoverCalls = 0, g_findReserveCalls = 0;
bool g_findReserveFlag = false;
int g_setDuckSecCalls = 0, g_clearDuckSecCalls = 0;
uint16 g_setDuckSecTime = 0;
void* g_duckPtr = nullptr;
void* g_useGunPtr = nullptr;
void* g_secondaryPtr = nullptr;
int g_setDuckTimerCalls = 0, g_controlDuckCalls = 0;
float g_controlDuck[2] = {0, 0};
int g_goToCalls = 0, g_goToStandCalls = 0;
float g_goToPos[3] = {0, 0, 0};
int g_duckCtorCalls = 0;
uint16 g_duckCtorTime = 0;
int g_standCtor = 0, g_standProcess = 0, g_standDtor = 0;
int32 g_standTime = -1;
int g_weaponInfoCalls = 0;
float g_bonePos[3] = {1, 2, 3};

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_targetIsPlayer = g_leaderIsPlayer = false;
    g_melee = false;
    g_losResult = true;
    g_losCalls = 0;
    g_vehicleBitDuringLos = 99;
    g_sayIds.clear();
    g_sayWho.clear();
    g_sayReturn = 0;
    g_groupPtr = nullptr;
    g_leaderPtr = nullptr;
    g_coverPtr = nullptr;
    g_doesCover = g_findCoords = true;
    g_coverPos[0] = g_coverPos[1] = g_coverPos[2] = 0;
    g_releaseCoverCalls = g_findReserveCalls = 0;
    g_setDuckSecCalls = g_clearDuckSecCalls = 0;
    g_duckPtr = nullptr;
    g_useGunPtr = nullptr;
    g_secondaryPtr = nullptr;
    g_setDuckTimerCalls = g_controlDuckCalls = 0;
    g_goToCalls = g_goToStandCalls = 0;
    g_duckCtorCalls = 0;
    g_standCtor = g_standProcess = g_standDtor = 0;
    g_weaponInfoCalls = 0;
    g_subType = 999;
    g_subAbortable = true;
    for (Raw* r : {&g_ped, &g_target, &g_leader, &g_leaderTarget,
                   &g_cover, &g_vehicle, &g_wanted, &g_sub,
                   &g_group, &g_intelligence, &g_useGun,
                   &g_duckTask, &g_info})
        std::memset(r->b, 0, sizeof(r->b));
    SetPos(g_ped.b, 0, 0, 0);
    SetPos(g_target.b, 10, 0, 0);
    Put<float>(g_target.b, 0x6AC, 100.0f);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<float>(g_info.b, 0x04, 40.0f); // weapon range
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void*, int32, const void*) {
            return g_subAbortable;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
    for (void*& slot : g_eventVtable)
        slot = nullptr;
    g_eventVtable[2] = reinterpret_cast<void*>(
        +[](const void*) { return g_eventType; });
}
// Seed so the first rand() satisfies pred, then re-seed.
template <typename Pred>
void SeedFirstRand(Pred pred) {
    for (unsigned seed = 1;; ++seed) {
        std::srand(seed);
        if (pred(std::rand())) {
            std::srand(seed);
            return;
        }
    }
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
using Task = CTaskComplexKillPedOnFootArmed;
Task* MakeTask(uint32 ducking = 0, int32 competence = 2) {
    return new Task(Target(), ducking, 2000, 50, competence);
}
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
float g_timeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
int32 g_currArea asm("_ZN5CGame8currAreaE") = 0;
alignas(8) char g_loadMonitor[64] asm("g_LoadMonitor");
int32 g_standStillTime
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE") =
        777;
float g_goToRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "16ms_fTargetRadiusE") = 0.5f;
float g_goToSlow
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE") = 2.0f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    if (ped == g_target.b)
        return g_targetIsPlayer;
    if (ped == g_leader.b)
        return g_leaderIsPlayer;
    return false;
}
__attribute__((weak)) int16 StubSay(void* ped, uint16 id,
                                    uint32, float, uint8, uint8,
                                    uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 id,
                                    uint32, float, uint8, uint8,
                                    uint8) {
    g_sayIds.push_back(id);
    g_sayWho.push_back(ped);
    return g_sayReturn;
}
__attribute__((weak)) bool StubMelee(const void*)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) bool StubMelee(const void*) {
    return g_melee;
}
__attribute__((weak)) int32 StubSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int32 StubSkill(void*) { return 1; }
__attribute__((weak)) void StubReleaseCover(void*)
    asm("_ZN4CPed17ReleaseCoverPointEv");
__attribute__((weak)) void StubReleaseCover(void*) {
    ++g_releaseCoverCalls;
}
__attribute__((weak)) void* StubFindReserve(void*, float*,
                                            bool flag)
    asm("_ZN6CCover23FindAndReserveCoverPointEP4CPedR7CVectorb");
__attribute__((weak)) void* StubFindReserve(void*, float*,
                                            bool flag) {
    ++g_findReserveCalls;
    g_findReserveFlag = flag;
    return g_coverPtr;
}
__attribute__((weak)) bool StubFindCoords(void*, void*, float*,
                                          float* out)
    asm("_ZN6CCover25FindCoordinatesCoverPointEP11CCoverPoint"
        "P4CPedR7CVectorS5_");
__attribute__((weak)) bool StubFindCoords(void*, void*, float*,
                                          float* out) {
    out[0] = g_coverPos[0];
    out[1] = g_coverPos[1];
    out[2] = g_coverPos[2];
    return g_findCoords;
}
__attribute__((weak)) bool StubDoesCover(void*, float, float,
                                         float)
    asm("_ZN6CCover31DoesCoverPointStillProvideCover"
        "EP11CCoverPoint7CVector");
__attribute__((weak)) bool StubDoesCover(void*, float, float,
                                         float) {
    return g_doesCover;
}
__attribute__((weak)) bool StubLos(const float*, const float*,
                                   bool, bool, bool, bool, bool,
                                   bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool StubLos(const float*, const float*,
                                   bool, bool, bool, bool, bool,
                                   bool, bool) {
    ++g_losCalls;
    g_vehicleBitDuringLos = Get<uint64>(g_vehicle.b, 0x28) & 1;
    return g_losResult;
}
__attribute__((weak)) void StubSetDuckSec(void*, uint16 time)
    asm("_ZN16CPedIntelligence20SetTaskDuckSecondaryEt");
__attribute__((weak)) void StubSetDuckSec(void*, uint16 time) {
    ++g_setDuckSecCalls;
    g_setDuckSecTime = time;
}
__attribute__((weak)) void StubClearDuckSec(void*)
    asm("_ZN16CPedIntelligence22ClearTaskDuckSecondaryEv");
__attribute__((weak)) void StubClearDuckSec(void*) {
    ++g_clearDuckSecCalls;
}
__attribute__((weak)) void* StubGetDuck(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
__attribute__((weak)) void* StubGetDuck(const void*, bool) {
    return g_duckPtr;
}
__attribute__((weak)) void* StubGetUseGun(const void*)
    asm("_ZNK16CPedIntelligence12GetTaskUseGunEv");
__attribute__((weak)) void* StubGetUseGun(const void*) {
    return g_useGunPtr;
}
__attribute__((weak)) void StubGoToStandCtor(void*, int32,
                                             const float* pos,
                                             float, float, bool,
                                             bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
__attribute__((weak)) void StubGoToStandCtor(void*, int32,
                                             const float* pos,
                                             float, float, bool,
                                             bool) {
    ++g_goToStandCalls;
    g_goToPos[0] = pos[0];
    g_goToPos[1] = pos[1];
    g_goToPos[2] = pos[2];
}
__attribute__((weak)) void StubDuckCtor(void*, uint8,
                                        uint16 time, int16)
    asm("_ZN15CTaskSimpleDuckC1Ehts");
__attribute__((weak)) void StubDuckCtor(void*, uint8,
                                        uint16 time, int16) {
    ++g_duckCtorCalls;
    g_duckCtorTime = time;
}
__attribute__((weak)) bool StubControlDuck(void*, float x,
                                           float y)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
__attribute__((weak)) bool StubControlDuck(void*, float x,
                                           float y) {
    ++g_controlDuckCalls;
    g_controlDuck[0] = x;
    g_controlDuck[1] = y;
    return true;
}
__attribute__((weak)) void StubSetDuckTimer(void*, uint16)
    asm("_ZN15CTaskSimpleDuck12SetDuckTimerEt");
__attribute__((weak)) void StubSetDuckTimer(void*, uint16) {
    ++g_setDuckTimerCalls;
}
__attribute__((weak)) void* StubGetGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetGroup(const void*) {
    return g_groupPtr;
}
__attribute__((weak)) void* StubGetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void*) {
    return g_leaderPtr;
}
__attribute__((weak)) void StubBone(void*, float* out, uint32,
                                    bool)
    asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb");
__attribute__((weak)) void StubBone(void*, float* out, uint32,
                                    bool) {
    out[0] = g_bonePos[0];
    out[1] = g_bonePos[1];
    out[2] = g_bonePos[2];
}
__attribute__((weak)) void StubNormalise(float* v)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(float* v) {
    const float mag =
        std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (mag > 0) {
        v[0] /= mag;
        v[1] /= mag;
        v[2] /= mag;
    }
}
} // extern "C"

// --- strong stubs (not yet reversed / base) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0, nullptr);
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubStandCtor(void*, int32 time, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandCtor(void*, int32 time, bool, bool, float) {
    ++g_standCtor;
    g_standTime = time;
}
void StubStandDtor(void*) asm("_ZN21CTaskSimpleStandStillD1Ev");
void StubStandDtor(void*) { ++g_standDtor; }
bool StubStandProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
bool StubStandProcess(void*, void*) {
    ++g_standProcess;
    return true;
}
void StubGoToCtor(void*, int32, const float* pos, float, bool,
                  bool)
    asm("_ZN21CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoToCtor(void*, int32, const float* pos, float, bool,
                  bool) {
    ++g_goToCalls;
    g_goToPos[0] = pos[0];
    g_goToPos[1] = pos[1];
    g_goToPos[2] = pos[2];
}
void* StubWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubWeaponInfo(int32, int8) {
    ++g_weaponInfoCalls;
    return g_info.b;
}
void* StubFindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
void* StubFindPlayerWanted(int32) { return g_wanted.b; }
void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* StubGetSecondary(const void*, int32) {
    return g_secondaryPtr;
}
} // extern "C"

int main() {
    std::srand(12345);

    // Ctor / dtor / Clone / GetTaskType.
    ResetFakes();
    g_timeMs = 100000;
    Task* task = MakeTask(5, 2);
    assert(g_allocSizes.back() == 0x70);
    assert(task->m_pTargetPed == Target());
    assert(task->m_nDuckingConditions == 5);
    assert(task->m_nTimeToDuck == 2000);
    assert(task->m_nPercentageDuckChance == 50);
    assert(task->m_nCompetence == 2);
    assert(task->m_nShootTimer == 0 && task->m_nDuckTimer == 0);
    assert(task->m_vecLosBlockedOurPos.z == -9999.0f);
    assert(task->m_vecLosBlockedTargetPos.z == -9999.0f);
    assert(task->m_iNeedToMoveInCloserTime == 0);
    assert(g_registerCalls == 1);
    assert(task->GetTaskType() == 1002);
    task->m_bAimImmediate = 1;
    task->m_bShotFiredByPlayerFlag = true;
    task->m_nShootTimer = 42;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_bAimImmediate == 1); // only this survives
    assert(!clone->m_bShotFiredByPlayerFlag);
    assert(clone->m_nShootTimer == 0);
    assert(clone->m_nDuckingConditions == 5);
    delete clone;
    delete task;
    assert(g_cleanupCalls == 2);

    // MakeAbortable.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1020);
    Raw event;
    Put<void*>(event.b, 0, g_eventVtable);
    Put<void*>(event.b, 0x18, Target());
    g_eventType = 31;
    assert(!task->MakeAbortable(
        Ped(), 1, reinterpret_cast<CEvent*>(event.b)));
    Put<void*>(event.b, 0x18, Ped());
    g_subAbortable = true;
    assert(task->MakeAbortable(
        Ped(), 1, reinterpret_cast<CEvent*>(event.b)));
    assert(task->MakeAbortable(Ped(), 2, nullptr));
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(!task->MakeAbortable(Ped(), 3, nullptr));
    delete task;

    // CreateFirstSubTask: no target.
    ResetFakes();
    task = new Task(nullptr, 0, 0, 0, 1);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    delete task;

    // CreateFirst: close + LOS clear -> gun control 1020.
    ResetFakes();
    Put<uint8>(g_ped.b, 0x586, 0x20); // skip cover attempt
    task = MakeTask();
    task->m_bAimImmediate = 1;
    task->m_bNewTarget = true;
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<void*>(sub, 0x18) == Target());
    assert(Get<uint8>(sub, 0x3E) == 3); // LOS clear mode
    assert(Get<uint8>(sub, 0x4A) == 1); // aim immediate
    assert(task->m_bAimImmediate == 0);
    assert(!task->m_bNewTarget);
    assert(task->m_nShootTimer >= g_timeMs + 4000);
    assert(task->m_nShootTimer < g_timeMs + 8000);
    assert(task->m_nLastAttackTime == g_timeMs);
    std::free(sub);
    delete task;

    // CreateFirst: far, flags clear -> seek 907.
    ResetFakes();
    SetPos(g_target.b, 100, 0, 0);
    task = MakeTask(0, 0); // incompetent: no cover attempt
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x60);
    assert(Get<float>(sub, 0x28) == 6.0f);
    assert(Get<int32>(sub, 0x20) == 50000);
    assert(Get<uint8>(sub, 0x5C) == 0xA3); // poison high nibble
    std::free(sub);
    delete task;

    // CreateFirst: cover attempt succeeds -> go to point 900.
    ResetFakes();
    SetPos(g_target.b, 100, 0, 0);
    g_coverPtr = g_cover.b;
    g_coverPos[0] = 5;
    SeedFirstRand([](int r) { return (r & 1) != 0; });
    task = MakeTask();
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_goToCalls == 1);
    assert(g_goToPos[0] == 5 && g_goToPos[2] == 1.0f);
    assert(g_setDuckSecCalls == 1 && g_setDuckSecTime == 6000);
    assert(Get<void*>(g_ped.b, 0x968) == g_cover.b);
    std::free(sub);
    delete task;

    // LineOfSightClearForAttack caches.
    ResetFakes();
    task = MakeTask();
    task->m_nLosClearTime = g_timeMs - 100;
    assert(task->LineOfSightClearForAttack(Ped()));
    assert(g_losCalls == 0);
    task->m_nLosClearTime = 0;
    task->m_nLosBlockedTime = g_timeMs - 100;
    task->m_vecLosBlockedOurPos = {0, 0, 0};
    task->m_vecLosBlockedTargetPos = {10, 0, 0};
    assert(!task->LineOfSightClearForAttack(Ped()));
    assert(g_losCalls == 0);
    // Recompute, clear: vehicle bit cleared during, restored.
    task->m_nLosBlockedTime = 0;
    Put<uint8>(g_target.b, 0x585, 1);
    Put<void*>(g_target.b, 0x708, g_vehicle.b);
    Put<uint64>(g_vehicle.b, 0x28, 1);
    g_losResult = true;
    assert(task->LineOfSightClearForAttack(Ped()));
    assert(g_vehicleBitDuringLos == 0);
    assert(Get<uint64>(g_vehicle.b, 0x28) == 1);
    assert(task->m_nLosClearTime == g_timeMs);
    assert(task->m_nLosBlockedTime == 0);
    // Recompute, blocked: positions stamped.
    task->m_nLosClearTime = 0;
    g_losResult = false;
    assert(!task->LineOfSightClearForAttack(Ped()));
    assert(task->m_nLosBlockedTime == g_timeMs);
    assert(task->m_vecLosBlockedTargetPos.x == 10.0f);
    assert(task->m_vecLosBlockedOurPos.x == 0.0f);
    delete task;

    // CreateSubTask types.
    ResetFakes();
    task = MakeTask();
    sub = task->CreateSubTask(202, Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(Get<int32>(sub, 0x1C) == 100);
    assert(g_standCtor == 1 && g_standProcess == 1);
    std::free(sub);
    sub = task->CreateSubTask(203, Ped());
    assert(g_allocSizes.back() == 0x28 && g_standTime == 777);
    std::free(sub);
    sub = task->CreateSubTask(415, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(g_duckCtorCalls == 1 && g_duckCtorTime == 2000);
    std::free(sub);
    assert(task->CreateSubTask(999, Ped()) == nullptr);
    // 1020 throw variant.
    Put<uint8>(g_info.b, 0x19, 1);
    sub = task->CreateSubTask(1020, Ped());
    assert(g_allocSizes.back() == 0x30);
    assert(Get<void*>(sub, 0x18) == Target());
    std::free(sub);
    delete task;

    // CreateSubTask 907 elapsed window + speech tail.
    ResetFakes();
    g_targetIsPlayer = true;
    Put<int32>(g_ped.b, 0x720, 6); // cop
    Put<uint8>(g_wanted.b, 0x18, 1);
    task = MakeTask();
    task->m_iNeedToMoveInCloserTime =
        static_cast<int32>(g_timeMs - 5500);
    sub = task->CreateSubTask(907, Ped());
    assert(Get<float>(sub, 0x28) == 3.5f); // 6 - 2.5
    assert(Get<uint8>(sub, 0x30) == 0xAB); // garbage quirk
    assert(g_sayIds.size() == 2 && g_sayIds[0] == 0xC7 &&
           g_sayIds[1] == 0x2C);
    assert(g_sayWho[1] == Target());
    std::free(sub);
    // Elapsed > 8000, side point LOS clear -> go-to-stand.
    task->m_iNeedToMoveInCloserTime =
        static_cast<int32>(g_timeMs - 9000);
    g_losResult = true;
    sub = task->CreateSubTask(907, Ped());
    assert(g_goToStandCalls == 1);
    assert(g_goToPos[0] == 10.0f && g_goToPos[1] == 1.5f);
    std::free(sub);
    // Both sides blocked -> seek radius 1.
    g_losResult = false;
    sub = task->CreateSubTask(907, Ped());
    assert(Get<float>(sub, 0x28) == 1.0f);
    assert(Get<float>(sub, 0x30) == 0.0f);
    std::free(sub);
    delete task;

    // CreateNextSubTask dispatch.
    ResetFakes();
    task = MakeTask();
    task->m_pTargetPed = nullptr;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    ResetFakes();
    task = MakeTask(0, 0);
    SetSub(task, 202);
    sub = task->CreateNextSubTask(Ped()); // flags clear: 907
    assert(sub != nullptr && g_allocSizes.back() == 0x60);
    assert(g_sayIds.size() == 1 && g_sayIds[0] == 0x90);
    assert(task->m_iNeedToMoveInCloserTime ==
           static_cast<int32>(g_timeMs));
    std::free(sub);
    delete task;

    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, uint64(1) << 26);
    task = MakeTask();
    SetSub(task, 415);
    sub = task->CreateNextSubTask(Ped()); // LOS clear -> 1020
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    assert((Get<uint64>(g_ped.b, 0x584) &
            (uint64(1) << 26)) == 0);
    std::free(sub);
    delete task;

    ResetFakes();
    g_losResult = false;
    task = MakeTask();
    SetSub(task, 900);
    sub = task->CreateNextSubTask(Ped()); // pause + stamp
    assert(sub != nullptr && g_allocSizes.back() == 0x20);
    assert(task->m_iNeedToMoveInCloserTime ==
           static_cast<int32>(g_timeMs));
    std::free(sub);
    SetSub(task, 902);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->m_iNeedToMoveInCloserTime == 0);
    delete task;

    // CreateNext 1020: very close -> gun; far -> seek.
    ResetFakes();
    SetPos(g_target.b, 2, 0, 0);
    SeedFirstRand([](int r) { return (r & 1) == 0; });
    task = MakeTask();
    SetSub(task, 1020);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    std::free(sub);
    delete task;

    ResetFakes();
    SetPos(g_target.b, 100, 0, 0);
    SeedFirstRand([](int r) { return (r & 1) == 0; });
    task = MakeTask();
    SetSub(task, 1020);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x60);
    assert(Get<float>(sub, 0x28) == 20.0f); // min(40*.6,20)
    std::free(sub);
    delete task;

    // CreateNext 1020 in range at cover -> gun + strafe set.
    ResetFakes();
    Put<void*>(g_ped.b, 0x968, g_cover.b);
    Put<uint8>(g_cover.b, 0x01, 2);
    g_coverPos[0] = 0;
    SeedFirstRand([](int r) { return (r & 1) == 0; });
    task = MakeTask();
    SetSub(task, 1020);
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    assert(Get<uint8>(sub, 0x3E) == 3);
    assert(task->m_StrafeDirection == 1 && task->m_bStrafeBack);
    assert(task->m_nShootTimer == g_timeMs + 5000);
    assert(g_clearDuckSecCalls == 1);
    std::free(sub);
    delete task;

    // IsPedInLeaderFiringLine.
    ResetFakes();
    g_groupPtr = g_group.b;
    g_leaderPtr = g_leader.b;
    g_leaderIsPlayer = true;
    SetPos(g_leader.b, 0, 0, 0);
    SetPos(g_leaderTarget.b, 10, 0, 0);
    Put<void*>(g_leader.b, 0x8E0, g_leaderTarget.b);
    SetPos(g_ped.b, 5, 1, 0);
    task = MakeTask();
    assert(task->IsPedInLeaderFiringLine(Ped()));
    SetPos(g_ped.b, 5, 3, 0);
    assert(!task->IsPedInLeaderFiringLine(Ped()));
    g_groupPtr = nullptr;
    SetPos(g_ped.b, 5, 1, 0);
    assert(!task->IsPedInLeaderFiringLine(Ped()));
    delete task;

    // ControlSubTask: dead target -> nullptr.
    ResetFakes();
    Put<float>(g_target.b, 0x6AC, 0.0f);
    task = MakeTask();
    SetSub(task, 1020);
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    // Control: duck-randomly timer + duck flagging.
    ResetFakes();
    g_duckPtr = g_duckTask.b;
    task = new Task(Target(), 4, 2000, 100, 2);
    SetSub(task, 999);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_setDuckSecCalls == 1 && g_setDuckSecTime == 2000);
    assert(task->m_nDuckTimer == g_timeMs);
    assert(Get<uint8>(g_duckTask.b, 0x2B) == 1);
    delete task;

    // Control: shot-fired ducking extends existing duck.
    ResetFakes();
    g_duckPtr = g_duckTask.b;
    task = new Task(Target(), 1, 2000, 100, 2);
    task->m_bShotFiredByPlayerFlag = true;
    SetSub(task, 999);
    task->ControlSubTask(Ped());
    assert(g_setDuckTimerCalls == 1);
    assert(g_setDuckSecCalls == 0);
    delete task;

    // Control 907: LOS clear via flag path -> gun control.
    ResetFakes();
    Put<uint8>(g_ped.b, 0x586, 0x20);
    task = MakeTask();
    SetSub(task, 907);
    sub = task->ControlSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x50);
    std::free(sub);
    delete task;

    // Control 1020: out of range aborts gun, eases use-gun.
    ResetFakes();
    SetPos(g_target.b, 100, 0, 0);
    g_useGunPtr = g_useGun.b;
    task = MakeTask();
    SetSub(task, 1020);
    Put<uint8>(g_sub.b, 0x3E, 3);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(Get<uint8>(g_sub.b, 0x3E) == 6);
    assert(Get<int32>(g_sub.b, 0x44) == 0);
    assert(Get<uint8>(g_useGun.b, 0x12) == 1);
    delete task;

    // Control 1020: strafe ease + duck move.
    ResetFakes();
    g_useGunPtr = g_useGun.b;
    task = MakeTask();
    SetSub(task, 1020);
    task->m_nStrafeTimer = g_timeMs + 1000;
    task->m_StrafeDirection = 1; // moveX = 1
    task->m_nShootTimer = g_timeMs + 10000;
    task->m_nLastAttackTime = g_timeMs;
    task->ControlSubTask(Ped());
    assert(std::fabs(Get<float>(g_useGun.b, 0x1C) - 0.07f) <
           0.001f);
    g_duckPtr = g_duckTask.b;
    task->m_nTimeOfLastRoll = 0;
    task->ControlSubTask(Ped());
    assert(g_controlDuckCalls == 1);
    assert(g_controlDuck[0] == 1.0f && g_controlDuck[1] == 0.0f);
    assert(task->m_nTimeOfLastRoll == g_timeMs);
    delete task;

    std::printf("all armed tests passed\n");
    return 0;
}
