// Host tests for CTaskComplexWanderCop
// (source/game/Task/TaskComplexWanderCop.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition), the
// rest are strong and live only here (they override the weak
// inert stubs in collision_stubs.cpp). No libc/libm/std:: or
// vtable/typeinfo stubs for this class (base typeinfo is weak).
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

#include "game/Task/TaskComplexWanderCop.h"

#define CHECK(x)                                                     \
    do {                                                             \
        if (!(x)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x);  \
            std::exit(1);                                            \
        }                                                            \
    } while (0)

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_ped, g_matrix, g_intel, g_sub, g_wanted, g_player,
    g_playerVeh, g_other, g_otherMatrix, g_otherIntel, g_active;
void* g_subVtable[16];
int g_subType = 900;
bool g_subAbort = true;
int g_subAbortCalls = 0;
void* g_cloneSentinel = reinterpret_cast<void*>(0xC10E);
void* g_subSentinel = reinterpret_cast<void*>(0x5E17);
void* g_baseSentinel = reinterpret_cast<void*>(0xBA5E);
int g_subCloneCalls = 0, g_subDeleteCalls = 0;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    CHECK(priority == 1);
    CHECK(event == nullptr);
    return g_subAbort;
}
void* FakeSubClone(const void*) {
    ++g_subCloneCalls;
    return g_cloneSentinel;
}
void FakeSubDelete(void*) { ++g_subDeleteCalls; }

std::size_t g_allocSizes[16];
int g_allocCount = 0;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillA = false, g_standStillB = true;
float g_standStillRadius = 0;
int g_pursuitCtorCalls = 0;
bool g_canJoin = true;
int g_canJoinCalls = 0;
void* g_playerVehicle = nullptr;
int g_setWantedCalls = 0;
int32 g_setWantedLevel = -1;
void* g_activeTask = nullptr;
bool g_los = true;
int g_losCalls = 0;
bool g_losArgs[7];
int g_chaseCtorCalls = 0, g_fleeCtorCalls = 0;
void* g_chasePed = nullptr;
void* g_fleePed = nullptr;
int g_chaseDtorCalls = 0, g_fleeDtorCalls = 0;
int g_eventAddCalls = 0;
void* g_eventGroups[4];
int g_wanderCtorCalls = 0, g_wanderDtorCalls = 0;
int g_createSubCalls = 0;
int32 g_createSubType = -1;
int g_baseNextCalls = 0, g_baseControlCalls = 0;
int g_updateDirCalls = 0, g_updatePathCalls = 0;

void Reset() {
    for (Raw* r : {&g_ped, &g_matrix, &g_intel, &g_sub, &g_wanted,
                   &g_player, &g_playerVeh, &g_other,
                   &g_otherMatrix, &g_otherIntel, &g_active})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& s : g_subVtable)
        s = nullptr;
    g_subVtable[1] = reinterpret_cast<void*>(&FakeSubDelete);
    g_subVtable[2] = reinterpret_cast<void*>(&FakeSubClone);
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_active.b, 0, g_subVtable);
    g_subType = 900;
    g_subAbort = true;
    g_subAbortCalls = g_subCloneCalls = g_subDeleteCalls = 0;
    g_allocCount = 0;
    g_standStillCalls = g_pursuitCtorCalls = 0;
    g_canJoin = true;
    g_canJoinCalls = 0;
    g_playerVehicle = nullptr;
    g_setWantedCalls = 0;
    g_setWantedLevel = -1;
    g_activeTask = nullptr;
    g_los = true;
    g_losCalls = 0;
    g_chaseCtorCalls = g_fleeCtorCalls = 0;
    g_chaseDtorCalls = g_fleeDtorCalls = 0;
    g_eventAddCalls = 0;
    g_wanderCtorCalls = g_wanderDtorCalls = 0;
    g_createSubCalls = g_baseNextCalls = g_baseControlCalls = 0;
    g_updateDirCalls = g_updatePathCalls = 0;
    // Cop ped at origin, forward +X.
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x10, CVector(1, 0, 0));
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<int32>(g_ped.b, 0x720, 6);
    Put<void*>(g_other.b, 0x18, g_otherMatrix.b);
    Put<CVector>(g_otherMatrix.b, 0x30, CVector(5, 0, 0));
    Put<void*>(g_other.b, 0x538, g_otherIntel.b);
    Put<int32>(g_other.b, 0x720, 20);
    Put<void*>(g_intel.b, 0x228, g_other.b);
    // Player: wanted level gate ptr + vehicle ptr.
    Put<void*>(g_player.b, 0x540, g_wanted.b);
    Put<void*>(g_player.b, 0x708, g_playerVeh.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
} // namespace

extern "C" {
extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) char wanderTypeInfo[32]
    asm("_ZTI18CTaskComplexWander");
__attribute__((weak)) extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius) {
    ++g_wanderCtorCalls;
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, moveState);
    Put<uint8>(self, 0x1C, dir);
    Put<float>(self, 0x20, radius);
    Put<uint16>(self, 0x24, 0xFFFF);
    Put<uint16>(self, 0x28, 0xFFFF);
    Put<int32>(self, 0x2C, 0);
    Put<uint8>(self, 0x30, sensibly ? 1 : 0);
}
__attribute__((weak)) void StubWanderDtor(void*)
    asm("_ZN18CTaskComplexWanderD2Ev");
__attribute__((weak)) void StubWanderDtor(void*) {
    ++g_wanderDtorCalls;
}
__attribute__((weak)) int32 StubWanderTaskType(const void*)
    asm("_ZNK18CTaskComplexWander11GetTaskTypeEv");
__attribute__((weak)) int32 StubWanderTaskType(const void*) {
    return 912;
}
__attribute__((weak)) void* StubCreateSubTask(void*, const void*,
                                              int32 type)
    asm("_ZN18CTaskComplexWander13CreateSubTaskEPK4CPedi");
__attribute__((weak)) void* StubCreateSubTask(void*, const void*,
                                              int32 type) {
    ++g_createSubCalls;
    g_createSubType = type;
    return g_subSentinel;
}
__attribute__((weak)) void* StubWanderNext(void*, void*)
    asm("_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderNext(void*, void*) {
    ++g_baseNextCalls;
    return g_baseSentinel;
}
__attribute__((weak)) void* StubWanderControl(void*, void*)
    asm("_ZN18CTaskComplexWander14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderControl(void*, void*) {
    ++g_baseControlCalls;
    return g_baseSentinel;
}
__attribute__((weak)) void StubUpdateDir(void*, const void*)
    asm("_ZN18CTaskComplexWander9UpdateDirEPK4CPed");
__attribute__((weak)) void StubUpdateDir(void*, const void*) {
    ++g_updateDirCalls;
}
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                         uint8, void*, void*,
                                         uint8& dirOut)
    asm("_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh");
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                         uint8, void*, void*,
                                         uint8& dirOut) {
    ++g_updatePathCalls;
    dirOut = 3;
}
__attribute__((weak)) void StubPursuitCtor(void*)
    asm("_ZN25CTaskComplexPolicePursuitC1Ev");
__attribute__((weak)) void StubPursuitCtor(void*) {
    ++g_pursuitCtorCalls;
}
__attribute__((weak)) void* StubFindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
__attribute__((weak)) void* StubFindPlayerVehicle(int32, bool) {
    return g_playerVehicle;
}
__attribute__((weak)) void* StubGetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
__attribute__((weak)) void* StubGetActiveTask(const void*) {
    return g_activeTask;
}
} // extern "C"

// --- strong fakes (not yet reversed) ----------------------------
extern "C" {
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    g_allocSizes[g_allocCount++] = size;
    return std::malloc(size);
}
void FakeTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* p) { std::free(p); }
void FakeStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void FakeStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
void* FakeFindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
void* FakeFindPlayerWanted(int32) { return g_wanted.b; }
bool FakeCanJoin(const void*, void*)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");
bool FakeCanJoin(const void*, void*) {
    ++g_canJoinCalls;
    return g_canJoin;
}
void* FakeFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FakeFindPlayerPed(int32) { return g_player.b; }
void FakeSetWanted(void*, int32 level)
    asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");
void FakeSetWanted(void*, int32 level) {
    ++g_setWantedCalls;
    g_setWantedLevel = level;
}
bool FakeLos(const CVector&, const CVector&, bool a, bool b,
             bool c, bool d, bool e, bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
bool FakeLos(const CVector&, const CVector&, bool a, bool b,
             bool c, bool d, bool e, bool f, bool g) {
    ++g_losCalls;
    g_losArgs[0] = a; g_losArgs[1] = b; g_losArgs[2] = c;
    g_losArgs[3] = d; g_losArgs[4] = e; g_losArgs[5] = f;
    g_losArgs[6] = g;
    return g_los;
}
void FakeChaseCtor(void*, void* ped)
    asm("_ZN16CEventPedToChaseC1EP4CPed");
void FakeChaseCtor(void*, void* ped) {
    ++g_chaseCtorCalls;
    g_chasePed = ped;
}
void FakeChaseDtor(void*) asm("_ZN16CEventPedToChaseD1Ev");
void FakeChaseDtor(void*) { ++g_chaseDtorCalls; }
void FakeFleeCtor(void*, void* ped)
    asm("_ZN15CEventPedToFleeC1EP4CPed");
void FakeFleeCtor(void*, void* ped) {
    ++g_fleeCtorCalls;
    g_fleePed = ped;
}
void FakeFleeDtor(void*) asm("_ZN15CEventPedToFleeD1Ev");
void FakeFleeDtor(void*) { ++g_fleeDtorCalls; }
void FakeEventAdd(void* group, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void FakeEventAdd(void* group, void*, bool) {
    g_eventGroups[g_eventAddCalls++] = group;
}
// CTask/CTaskComplex vtable slots only.
void FakeSerialize(void*) asm("_ZN5CTask9SerializeEv");
void FakeSerialize(void*) {}
void FakeStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void FakeStopTimer(void*, const void*) {}
void FakeSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void FakeSetSubTask(void*, void*) {}
bool FakeComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool FakeComplexAbort(void*, void*, int32, const void*) {
    return false;
}
void* FakeGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* FakeGetSubTask(const void*) { return nullptr; }
bool FakeIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool FakeIsSimple(const void*) { return false; }
} // extern "C"

int main() {
    // Statics + ctor quirk: timer durations untouched.
    CHECK(CTaskComplexWanderCop::ms_iScanPeriod == 50);
    CHECK(CTaskComplexWanderCop::ms_fCriminalRange == 30.0f);
    CHECK(CTaskComplexWanderCop::ms_fHasslePedRange == 10.0f);
    CHECK(CTaskComplexWanderCop::ms_fCrimeDetectionRange ==
          20.0f);
    CHECK(CTaskComplexWanderCop::ms_iCriminalScanFreeTime ==
          30000);
    CHECK(CTaskComplexWanderCop::ms_iHasslePedFreeTime == 30000);
    Reset();
    alignas(8) char buf[0x70];
    std::memset(buf, 0xAB, sizeof(buf));
    auto* cop = ::new (buf) CTaskComplexWanderCop(4, 7);
    CHECK(cop->m_iMoveState == 4 && cop->m_iDir == 7);
    CHECK(cop->m_targetRadius == 0.5f);
    CHECK(cop->m_pTaskToPerform == nullptr);
    CHECK(cop->m_timer.m_iStartTime == 0);
    CHECK(cop->m_timer.m_bIsActive == 0);
    CHECK(cop->m_timer.m_iDuration ==
          static_cast<int32>(0xABABABAB)); // quirk
    CHECK(cop->m_pursuitWaitTimer.m_iDuration ==
          static_cast<int32>(0xABABABAB)); // quirk
    CHECK(cop->m_iMinNextCriminalScanTime == 0);
    CHECK(cop->m_iMinNextCrimeScanTime == 0);
    CHECK(cop->m_pLastPed == nullptr);
    CHECK(cop->GetWanderType() == 1);
    CHECK(cop->GetTaskType() == 912);

    // Clone: fresh state, only move state/dir carry over.
    cop->m_pTaskToPerform = Sub();
    cop->m_iMinNextCrimeScanTime = 999;
    cop->m_targetRadius = 9.0f;
    auto* clone =
        static_cast<CTaskComplexWanderCop*>(cop->Clone());
    CHECK(g_allocSizes[g_allocCount - 1] == 0x70);
    CHECK(clone->m_iMoveState == 4 && clone->m_iDir == 7);
    CHECK(clone->m_targetRadius == 0.5f);
    CHECK(clone->m_pTaskToPerform == nullptr);
    CHECK(clone->m_iMinNextCrimeScanTime == 0);
    delete clone;
    // Dtor deletes m_pTaskToPerform via its deleting dtor.
    cop->~CTaskComplexWanderCop();
    CHECK(g_subDeleteCalls == 1);
    CHECK(g_wanderDtorCalls >= 1);

    CTaskComplexWanderCop task(4, 0);
    task.m_pSubTask = Sub();

    // ShouldPursuePlayer branches.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 0);
    CHECK(!task.ShouldPursuePlayer(Ped()));
    CHECK(g_canJoinCalls == 0);
    Put<int32>(g_wanted.b, 0x2C, 2);
    g_subType = 1103;
    CHECK(!task.ShouldPursuePlayer(Ped()));
    g_subType = 900;
    g_canJoin = false;
    CHECK(!task.ShouldPursuePlayer(Ped()));
    g_canJoin = true;
    CHECK(task.ShouldPursuePlayer(Ped()));

    // CreateFirstSubTask: stand still / pursuit / clone / wander.
    Reset();
    Put<uint8>(g_ped.b, 0x984, 1);
    CTask* r = task.CreateFirstSubTask(Ped());
    CHECK(g_standStillCalls == 1 && g_standStillTime == 100000);
    CHECK(g_standStillA && !g_standStillB);
    CHECK(g_standStillRadius == 8.0f);
    CHECK(g_allocSizes[g_allocCount - 1] == 0x28);
    std::free(r);
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    r = task.CreateFirstSubTask(Ped());
    CHECK(g_allocSizes[g_allocCount - 1] == 0x30);
    std::free(r);
    Reset();
    task.m_pTaskToPerform = Sub();
    r = task.CreateFirstSubTask(Ped());
    CHECK(r == reinterpret_cast<CTask*>(g_cloneSentinel));
    CHECK(g_subCloneCalls == 1);
    task.m_pTaskToPerform = nullptr;
    Reset();
    r = task.CreateFirstSubTask(Ped());
    CHECK(r == reinterpret_cast<CTask*>(g_subSentinel));
    CHECK(g_createSubType == 900);
    CHECK(g_updateDirCalls == 1 && g_updatePathCalls == 1);
    CHECK(task.m_iDir == 3); // dirOut written back
    Reset();
    Put<uint8>(g_ped.b, 0x585, 1);
    r = task.CreateFirstSubTask(Ped());
    CHECK(g_createSubType == 704 && g_updateDirCalls == 0);
    Reset();
    Put<int32>(g_ped.b, 0x720, 4); // not a cop: wander start
    Put<uint8>(g_ped.b, 0x984, 1);
    r = task.CreateFirstSubTask(Ped());
    CHECK(g_createSubType == 900 && g_standStillCalls == 0);

    // CreateNextSubTask.
    Reset();
    Put<uint8>(g_ped.b, 0x984, 1);
    CHECK(task.CreateNextSubTask(Ped()) == nullptr);
    Reset();
    g_subType = 1103;
    timerNow = 5000;
    task.m_pursuitWaitTimer.m_bIsStopped = 1;
    r = task.CreateNextSubTask(Ped());
    CHECK(g_createSubType == 900);
    CHECK(task.m_pursuitWaitTimer.m_bIsActive == 1);
    CHECK(task.m_pursuitWaitTimer.m_iStartTime == 5000);
    CHECK(task.m_pursuitWaitTimer.m_iDuration == 3000);
    CHECK(task.m_pursuitWaitTimer.m_bIsStopped == 1); // quirk
    task.m_pursuitWaitTimer.m_bIsStopped = 0;
    Reset();
    g_subType = 1103;
    task.m_pTaskToPerform = Sub();
    r = task.CreateNextSubTask(Ped());
    CHECK(r == reinterpret_cast<CTask*>(g_cloneSentinel));
    Reset();
    g_subType = 900; // subtask type == task-to-perform type
    r = task.CreateNextSubTask(Ped());
    CHECK(r == nullptr);
    task.m_pTaskToPerform = nullptr;
    Reset();
    r = task.CreateNextSubTask(Ped());
    CHECK(r == reinterpret_cast<CTask*>(g_baseSentinel));
    CHECK(g_baseNextCalls == 1);
    Reset();
    Put<int32>(g_ped.b, 0x720, 4);
    r = task.CreateNextSubTask(Ped());
    CHECK(g_baseNextCalls == 1);

    // ControlSubTask.
    Reset();
    Put<int32>(g_ped.b, 0x720, 4);
    r = task.ControlSubTask(Ped());
    CHECK(g_baseControlCalls == 1);
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    timerNow = 10000;
    task.m_pursuitWaitTimer.m_bIsActive = 1;
    task.m_pursuitWaitTimer.m_iStartTime = 9000;
    task.m_pursuitWaitTimer.m_iDuration = 3000;
    r = task.ControlSubTask(Ped()); // still waiting
    CHECK(r == Sub() && g_subAbortCalls == 0);
    timerNow = 12000; // start+duration == now: expired
    r = task.ControlSubTask(Ped());
    CHECK(g_subAbortCalls == 1);
    CHECK(g_allocSizes[g_allocCount - 1] == 0x30);
    std::free(r);
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    task.m_pursuitWaitTimer.m_bIsActive = 0;
    g_subAbort = false;
    r = task.ControlSubTask(Ped());
    CHECK(r == Sub());
    Reset(); // wanted level 0: keep pursuit subtask
    g_subType = 1103;
    r = task.ControlSubTask(Ped());
    CHECK(r == Sub() && g_baseControlCalls == 0);
    Reset();
    task.m_pTaskToPerform = Sub();
    r = task.ControlSubTask(Ped());
    CHECK(r == Sub());
    task.m_pTaskToPerform = nullptr;
    Reset();
    r = task.ControlSubTask(Ped());
    CHECK(g_baseControlCalls == 1);

    // ScanForStuff timer gating.
    Reset();
    timerNow = 1000;
    task.m_timer.m_bIsActive = 0;
    task.ScanForStuff(Ped()); // starts timer, not out of time
    CHECK(task.m_timer.m_bIsActive == 1);
    CHECK(task.m_timer.m_iStartTime == 1000);
    CHECK(task.m_timer.m_iDuration == 50);
    CHECK(g_setWantedCalls == 0 && g_chaseCtorCalls == 0);
    g_subType = 1103;
    timerNow = 5000;
    task.ScanForStuff(Ped()); // pursuit: no scan
    CHECK(task.m_timer.m_iStartTime == 1000);
    g_subType = 900;
    task.m_iMinNextCrimeScanTime = 999999;
    task.m_iMinNextCriminalScanTime = 999999;
    task.ScanForStuff(Ped()); // expired, both scans gated off
    CHECK(task.m_timer.m_iStartTime == 5000);
    CHECK(g_chaseCtorCalls == 0);

    // LookForStolenCopCars.
    Reset();
    Put<int32>(g_wanted.b, 0x2C, 1);
    Put<uint8>(g_playerVeh.b, 0x568, 1);
    task.LookForStolenCopCars(Ped());
    CHECK(g_setWantedCalls == 0);
    Put<int32>(g_wanted.b, 0x2C, 0);
    task.LookForStolenCopCars(Ped());
    CHECK(g_setWantedCalls == 1 && g_setWantedLevel == 1);
    Put<uint8>(g_playerVeh.b, 0x568, 0);
    task.LookForStolenCopCars(Ped());
    CHECK(g_setWantedCalls == 1);

    // LookForCarAlarms.
    Reset();
    task.LookForCarAlarms(Ped()); // no player vehicle
    CHECK(g_setWantedCalls == 0);
    g_playerVehicle = g_playerVeh.b;
    Put<uint16>(g_playerVeh.b, 0x59C, 7);
    Put<CVector>(g_playerVeh.b, 0x8, CVector(10, 0, 0));
    task.LookForCarAlarms(Ped());
    CHECK(g_setWantedCalls == 1);
    Put<int32>(g_playerVeh.b, 0x734, 1);
    task.LookForCarAlarms(Ped());
    CHECK(g_setWantedCalls == 1);
    Put<int32>(g_playerVeh.b, 0x734, 0);
    Put<uint16>(g_playerVeh.b, 0x59C, 0xFFFF);
    task.LookForCarAlarms(Ped());
    CHECK(g_setWantedCalls == 1);
    Put<uint16>(g_playerVeh.b, 0x59C, 7);
    Put<uint8>(g_playerVeh.b, 0x5A, 0x28);
    task.LookForCarAlarms(Ped());
    CHECK(g_setWantedCalls == 1);
    Put<uint8>(g_playerVeh.b, 0x5A, 0);
    Put<CVector>(g_playerVeh.b, 0x8, CVector(20, 0, 0));
    task.LookForCarAlarms(Ped()); // distSq == 400: too far
    CHECK(g_setWantedCalls == 1);

    // LookForCriminals: found.
    Reset();
    timerNow = 7000;
    g_activeTask = g_active.b;
    g_subType = 912;
    task.m_pLastPed = nullptr;
    CHECK(task.LookForCriminals(Ped()));
    CHECK(g_chaseCtorCalls == 1 &&
          g_chasePed == static_cast<void*>(g_other.b));
    CHECK(g_fleeCtorCalls == 1 &&
          g_fleePed == static_cast<void*>(g_ped.b));
    CHECK(g_eventAddCalls == 2);
    CHECK(g_eventGroups[0] ==
          static_cast<void*>(g_intel.b + 0xC8));
    CHECK(g_eventGroups[1] ==
          static_cast<void*>(g_otherIntel.b + 0xC8));
    CHECK(task.m_pLastPed ==
          reinterpret_cast<CPed*>(g_other.b));
    CHECK(task.m_iMinNextCriminalScanTime == 37000);
    CHECK(g_chaseDtorCalls == 1 && g_fleeDtorCalls == 1);
    CHECK(g_losArgs[0] && !g_losArgs[1] && !g_losArgs[2] &&
          g_losArgs[3] && !g_losArgs[4] && !g_losArgs[5] &&
          !g_losArgs[6]);
    // Same ped again: m_pLastPed skips.
    CHECK(!task.LookForCriminals(Ped()));
    task.m_pLastPed = nullptr;
    // Rejections: type, no active task, wrong task type,
    // distance, behind, no line of sight.
    Put<int32>(g_other.b, 0x720, 4);
    CHECK(!task.LookForCriminals(Ped()));
    Put<int32>(g_other.b, 0x720, 9); // gang range passes type
    g_activeTask = nullptr;
    CHECK(!task.LookForCriminals(Ped()));
    g_activeTask = g_active.b;
    g_subType = 900;
    CHECK(!task.LookForCriminals(Ped()));
    g_subType = 912;
    Put<CVector>(g_otherMatrix.b, 0x30, CVector(10, 0, 0));
    CHECK(!task.LookForCriminals(Ped())); // distSq == 100
    Put<CVector>(g_otherMatrix.b, 0x30, CVector(-5, 0, 0));
    CHECK(!task.LookForCriminals(Ped())); // behind
    Put<CVector>(g_otherMatrix.b, 0x30, CVector(5, 0, 0));
    g_los = false;
    CHECK(!task.LookForCriminals(Ped()));

    std::printf("all ok\n");
    return 0;
}
