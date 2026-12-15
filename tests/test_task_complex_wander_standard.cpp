// Host tests for CTaskComplexWanderStandard
// (source/game/Task/TaskComplexWanderStandard.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (they override the
// weak inert stubs in collision_stubs.cpp). No libc/libm/std::
// or vtable/typeinfo stubs for this class (base typeinfo and
// the Dislike event vtable are weak). Reversed != verified:
// these tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

#include "game/Task/TaskComplexWanderStandard.h"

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

Raw g_ped, g_matrix, g_intel, g_other, g_otherMatrix,
    g_otherIntel, g_vehicle, g_vehMatrix, g_vehInfo, g_player,
    g_playerVeh, g_group, g_active, g_active2, g_otherActive,
    g_taskBuf;
void* g_activeVtable[16];
int32 g_activeType = 912, g_otherActiveType = 912;
int32 g_activeWander = 0;
int32 FakeActiveType(const void* self) {
    return self == g_otherActive.b ? g_otherActiveType
                                   : g_activeType;
}
int32 FakeActiveWander(const void*) { return g_activeWander; }

int g_wanderCtorCalls = 0, g_wanderDtorCalls = 0;
std::size_t g_allocSize = 0;
int g_allocCount = 0, g_freeCount = 0;
void* g_pedGroup = nullptr;
void* g_otherGroup = nullptr;
int g_groupCalls = 0;
int32 g_memberCount = 1;
int g_countCalls = 0;
CVector g_target(0, 0, 0);
int g_takeWidthCalls = 0;
CNodeAddress g_takeWidthNode;
uint16 g_takeWidthLink = 0;
bool g_pavementPed = true, g_pavementOther = true;
bool g_busy = false, g_riots = false;
void* g_activeTask = nullptr;
void* g_activeSeq[2] = {nullptr, nullptr};
bool g_useActiveSeq = false;
int g_activeCallsPed = 0;
void* g_otherActiveTask = nullptr;
void* g_findResult[2][2] = {};
void* g_event19[2] = {};
int g_findCalls = 0, g_eventCalls = 0;
bool g_isPlayerPed = false, g_isPlayerOther = false;
bool g_friends = true;
int g_friendsCalls = 0;
bool g_los = true;
int g_losCalls = 0;
bool g_losArgs[7];
CVector g_losFrom, g_losTo;
int g_eventAddCalls = 0;
void* g_eventGroups[4];
bool g_eventFlags[4];
uint16 g_lastEventU16 = 0;
int g_acqCtorCalls = 0, g_acqDtorCalls = 0;
void* g_acqPed = nullptr;
int g_chatCtorCalls = 0;
bool g_chatCtorFlag[2];
void* g_chatCtorPed[2];
int g_chatDtorOrder[2];
int g_chatDtorCalls = 0;
int g_sexyCtorCalls = 0, g_sexyDtorCalls = 0;
void* g_sexyVehicle = nullptr;

extern "C" {
extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) char wanderTypeInfo[32]
    asm("_ZTI18CTaskComplexWander");
__attribute__((weak)) extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
__attribute__((weak)) char thePathsStub[64] asm("ThePaths");
__attribute__((weak)) char surfaceInfosStub[64]
    asm("g_surfaceInfos");
__attribute__((weak)) char worldPlayersStub[0x1D8 * 2]
    asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) uint8 playerInFocusStub
    asm("_ZN6CWorld13PlayerInFocusE") = 0;
} // extern "C"

void Reset() {
    for (Raw* r : {&g_ped, &g_matrix, &g_intel, &g_other,
                   &g_otherMatrix, &g_otherIntel, &g_vehicle,
                   &g_vehMatrix, &g_vehInfo, &g_player,
                   &g_playerVeh, &g_group, &g_active, &g_active2,
                   &g_otherActive, &g_taskBuf})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(worldPlayersStub, 0, sizeof(worldPlayersStub));
    playerInFocusStub = 1;
    Put<void*>(worldPlayersStub, 0x1D8, g_player.b);
    for (void*& s : g_activeVtable)
        s = nullptr;
    g_activeVtable[5] = reinterpret_cast<void*>(&FakeActiveType);
    g_activeVtable[13] =
        reinterpret_cast<void*>(&FakeActiveWander);
    Put<void*>(g_active.b, 0, g_activeVtable);
    Put<void*>(g_active2.b, 0, g_activeVtable);
    Put<void*>(g_otherActive.b, 0, g_activeVtable);
    Put<int32>(g_active.b, 0x40, 7);
    Put<int32>(g_active2.b, 0x40, 8);
    Put<int32>(g_otherActive.b, 0x40, 9);
    g_activeType = g_otherActiveType = 912;
    g_activeWander = 0;
    timerNow = 1000;
    g_wanderCtorCalls = g_wanderDtorCalls = 0;
    g_allocSize = 0;
    g_allocCount = g_freeCount = 0;
    g_pedGroup = nullptr;
    g_otherGroup = g_group.b;
    g_groupCalls = 0;
    g_memberCount = 1;
    g_countCalls = 0;
    g_target = CVector(0, 0, 0);
    g_takeWidthCalls = 0;
    g_pavementPed = g_pavementOther = true;
    g_busy = g_riots = false;
    g_activeTask = g_active.b;
    g_activeSeq[0] = g_activeSeq[1] = nullptr;
    g_useActiveSeq = false;
    g_activeCallsPed = 0;
    g_otherActiveTask = g_otherActive.b;
    std::memset(g_findResult, 0, sizeof(g_findResult));
    std::memset(g_event19, 0, sizeof(g_event19));
    g_findCalls = g_eventCalls = 0;
    g_isPlayerPed = g_isPlayerOther = false;
    g_friends = true;
    g_friendsCalls = 0;
    g_los = true;
    g_losCalls = 0;
    g_eventAddCalls = 0;
    g_lastEventU16 = 0;
    g_acqCtorCalls = g_acqDtorCalls = 0;
    g_acqPed = nullptr;
    g_chatCtorCalls = g_chatDtorCalls = 0;
    g_sexyCtorCalls = g_sexyDtorCalls = 0;
    g_sexyVehicle = nullptr;
    // Ped at origin facing +X, civilian type, pavement surface.
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x10, CVector(1, 0, 0));
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<uint16>(g_ped.b, 0x30, 0x1234);
    Put<uint8>(g_ped.b, 0xEA, 1);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<int32>(g_ped.b, 0x720, 4);
    Put<void*>(g_other.b, 0x18, g_otherMatrix.b);
    Put<CVector>(g_otherMatrix.b, 0x10, CVector(-1, 0, 0));
    Put<CVector>(g_otherMatrix.b, 0x30, CVector(5, 0, 0));
    Put<uint8>(g_other.b, 0xEA, 2);
    Put<void*>(g_other.b, 0x538, g_otherIntel.b);
    Put<int32>(g_other.b, 0x720, 5);
    Put<void*>(g_intel.b, 0x228, g_other.b);
    // Vehicle at (3,0,0), passes the sexy-car gates.
    Put<void*>(g_vehicle.b, 0x18, g_vehMatrix.b);
    Put<CVector>(g_vehMatrix.b, 0x30, CVector(3, 0, 0));
    Put<void*>(g_vehicle.b, 0x4A8, g_vehInfo.b);
    Put<int32>(g_vehInfo.b, 0xD8, 40001);
    Put<float>(g_vehicle.b, 0x634, 501.0f);
    Put<void*>(g_intel.b, 0x190, g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Other() { return reinterpret_cast<CPed*>(g_other.b); }
CTaskComplexWanderStandard* MakeTask(int32 moveState = 4) {
    auto* task = ::new (g_taskBuf.b)
        CTaskComplexWanderStandard(moveState, 3, true);
    g_wanderCtorCalls = 0;
    return task;
}
CTaskComplexWanderStandardTail& Tail(
    CTaskComplexWanderStandard* task) {
    return *reinterpret_cast<CTaskComplexWanderStandardTail*>(
        task);
}
void SetOtherPos(float x, float y, float z) {
    Put<CVector>(g_otherMatrix.b, 0x30, CVector(x, y, z));
}
} // namespace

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
__attribute__((weak)) void* StubWanderNext(void*, void*)
    asm("_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubWanderFirst(void*, void*)
    asm("_ZN18CTaskComplexWander18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubWanderControl(void*, void*)
    asm("_ZN18CTaskComplexWander14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void StubUpdateDir(void*, const void*)
    asm("_ZN18CTaskComplexWander9UpdateDirEPK4CPed");
__attribute__((weak)) void StubUpdateDir(void*, const void*) {}
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                         uint8, void*, void*,
                                         uint8&)
    asm("_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh");
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                         uint8, void*, void*,
                                         uint8&) {}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSize = size;
    ++g_allocCount;
    return std::malloc(size);
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_freeCount;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void* StubGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetPedsGroup(const void* ped) {
    ++g_groupCalls;
    if (ped == g_ped.b)
        return g_pedGroup;
    if (ped == g_other.b)
        return g_otherGroup;
    return nullptr;
}
__attribute__((weak)) int32 StubCountMembers(const void* m)
    asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");
__attribute__((weak)) int32 StubCountMembers(const void* m) {
    ++g_countCalls;
    CHECK(m == g_group.b + 0x10);
    return g_memberCount;
}
__attribute__((weak)) void* StubEventGroupAdd(void* group,
                                              void* event,
                                              bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void* StubEventGroupAdd(void* group,
                                              void* event,
                                              bool flag) {
    g_eventGroups[g_eventAddCalls] = group;
    g_eventFlags[g_eventAddCalls] = flag;
    ++g_eventAddCalls;
    g_lastEventU16 = Get<uint16>(event, 0xE);
    return nullptr;
}
__attribute__((weak)) void* StubGetActiveTask(const void* mgr)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
__attribute__((weak)) void* StubGetActiveTask(const void* mgr) {
    if (mgr == g_intel.b + 0x8) {
        if (g_useActiveSeq) {
            int i = g_activeCallsPed < 1 ? g_activeCallsPed : 1;
            ++g_activeCallsPed;
            return g_activeSeq[i];
        }
        return g_activeTask;
    }
    if (mgr == g_otherIntel.b + 0x8)
        return g_otherActiveTask;
    return nullptr;
}
__attribute__((weak)) uint8 StubIsPavement(void*, uint32 surface)
    asm("_ZN14SurfaceInfos_c10IsPavementEj");
__attribute__((weak)) uint8 StubIsPavement(void*,
                                            uint32 surface) {
    return (surface == 1 ? g_pavementPed : g_pavementOther)
        ? 1
        : 0;
}
__attribute__((weak)) bool StubIsVeryBusy()
    asm("_ZN10CStreaming10IsVeryBusyEv");
__attribute__((weak)) bool StubIsVeryBusy() { return g_busy; }
__attribute__((weak)) bool StubLaRiots()
    asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
__attribute__((weak)) bool StubLaRiots() { return g_riots; }
__attribute__((weak)) void* StubFindTaskByType(const void* intel,
                                               int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* StubFindTaskByType(const void* intel,
                                               int32 type) {
    ++g_findCalls;
    int who = intel == g_otherIntel.b ? 1 : 0;
    return g_findResult[who][type == 1215 ? 1 : 0];
}
__attribute__((weak)) void* StubGetEventOfType(const void* group,
                                               int32 type)
    asm("_ZNK11CEventGroup14GetEventOfTypeEi");
__attribute__((weak)) void* StubGetEventOfType(const void* group,
                                               int32 type) {
    ++g_eventCalls;
    CHECK(type == 19);
    return g_event19[group == g_otherIntel.b + 0xC8 ? 1 : 0];
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    return ped == g_ped.b ? g_isPlayerPed : g_isPlayerOther;
}
__attribute__((weak)) bool StubAreFriends(const void* a,
                                         const void* b)
    asm("_ZN16CPedIntelligence10AreFriendsERK4CPedS2_");
__attribute__((weak)) bool StubAreFriends(const void* a,
                                         const void* b) {
    ++g_friendsCalls;
    CHECK(a == g_ped.b && b == g_other.b);
    return g_friends;
}
__attribute__((weak)) bool StubLos(const CVector& from,
                                   const CVector& to, bool a,
                                   bool b, bool c, bool d, bool e,
                                   bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool StubLos(const CVector& from,
                                   const CVector& to, bool a,
                                   bool b, bool c, bool d, bool e,
                                   bool f, bool g) {
    ++g_losCalls;
    g_losFrom = from;
    g_losTo = to;
    g_losArgs[0] = a; g_losArgs[1] = b; g_losArgs[2] = c;
    g_losArgs[3] = d; g_losArgs[4] = e; g_losArgs[5] = f;
    g_losArgs[6] = g;
    return g_los;
}
} // extern "C"

__attribute__((weak)) CVector StubTakeWidth(void* paths,
                                            CNodeAddress node,
                                            uint16 link)
    asm("_ZN9CPathFind32TakeWidthIntoAccountForWanderingE12CNodeAddresst");
__attribute__((weak)) CVector StubTakeWidth(void* paths,
                                            CNodeAddress node,
                                            uint16 link) {
    ++g_takeWidthCalls;
    CHECK(paths == thePathsStub);
    g_takeWidthNode = node;
    g_takeWidthLink = link;
    return g_target;
}

// --- strong fakes (not yet reversed) ----------------------------
extern "C" {
void FakeAcquaintanceCtor(void*, void* ped)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
void FakeAcquaintanceCtor(void*, void* ped) {
    ++g_acqCtorCalls;
    g_acqPed = ped;
}
void FakeAcquaintanceDtor(void*)
    asm("_ZN21CEventAcquaintancePedD2Ev");
void FakeAcquaintanceDtor(void*) { ++g_acqDtorCalls; }
void FakeChatPartnerCtor(void* self, bool flag, void* ped)
    asm("_ZN17CEventChatPartnerC1EbP4CPed");
void FakeChatPartnerCtor(void* self, bool flag, void* ped) {
    g_chatCtorFlag[g_chatCtorCalls] = flag;
    g_chatCtorPed[g_chatCtorCalls] = ped;
    Put<uint8>(self, 0x10,
               static_cast<uint8>(++g_chatCtorCalls));
}
void FakeChatPartnerDtor(void* self)
    asm("_ZN17CEventChatPartnerD1Ev");
void FakeChatPartnerDtor(void* self) {
    g_chatDtorOrder[g_chatDtorCalls++] = Get<uint8>(self, 0x10);
}
void FakeSexyVehicleCtor(void*, void* vehicle)
    asm("_ZN17CEventSexyVehicleC1EP8CVehicle");
void FakeSexyVehicleCtor(void*, void* vehicle) {
    ++g_sexyCtorCalls;
    g_sexyVehicle = vehicle;
}
void FakeSexyVehicleDtor(void*)
    asm("_ZN17CEventSexyVehicleD1Ev");
void FakeSexyVehicleDtor(void*) { ++g_sexyDtorCalls; }
// CTaskComplex vtable slots only.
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
    // Statics.
    CHECK(CTaskComplexWanderStandard::ms_iScanPeriod == 50);
    CHECK(CTaskComplexWanderStandard::ms_fChatRange == 10.0f);
    CHECK(CTaskComplexWanderStandard::ms_fSexyVehicleRange ==
          5.0f);
    CHECK(CTaskComplexWanderStandard::ms_iScanFreeTime == 100000);

    // Ctor: timer/scan zeroed, pad bytes untouched (quirk).
    Reset();
    std::memset(g_taskBuf.b, 0xAA, 0x48);
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderStandard(4, 3, true);
        CHECK(g_wanderCtorCalls == 1);
        CHECK(task->m_iMoveState == 4 && task->m_iDir == 3);
        CHECK(task->m_targetRadius == 0.5f);
        CHECK(Tail(task).m_timer.m_iStartTime == 0);
        CHECK(Tail(task).m_timer.m_iDuration == 0);
        CHECK(Tail(task).m_timer.m_bIsActive == 0);
        CHECK(Tail(task).m_timer.m_bIsStopped == 0);
        CHECK(Tail(task).m_iMinNextScanTime == 0);
        // Pad bytes 0x3E..0x3F/0x44..0x47 are indeterminate
        // (original leaves allocation contents; not asserted).
        CHECK(task->GetWanderType() == 0);
        task->SetNextScanTime(4242);
        CHECK(Tail(task).m_iMinNextScanTime == 4242);
        task->ScanForEffects(Ped()); // empty, must not crash
        task->~CTaskComplexWanderStandard();
        CHECK(g_wanderDtorCalls == 1);
    }

    // Clone: fresh ctor state, radius/timer/scan reset.
    Reset();
    {
        auto* task = MakeTask(6);
        task->m_targetRadius = 9.0f;
        Tail(task).m_timer.m_iStartTime = 55;
        Tail(task).m_iMinNextScanTime = 66;
        CTask* clone = task->Clone();
        CHECK(g_allocCount == 1 && g_allocSize == 0x48);
        auto* c = static_cast<CTaskComplexWanderStandard*>(clone);
        CHECK(c->m_iMoveState == 6 && c->m_iDir == 3);
        CHECK(c->m_targetRadius == 0.5f);
        CHECK(Tail(c).m_timer.m_iStartTime == 0);
        CHECK(Tail(c).m_iMinNextScanTime == 0);
        CHECK(c->GetWanderType() == 0);
        delete clone;
        CHECK(g_freeCount == 1 && g_wanderDtorCalls == 1);
    }

    // SetNextMinScanTime gates + re-fetched write target.
    Reset();
    {
        auto* task = MakeTask();
        Tail(task).m_iMinNextScanTime = 5;
        g_activeTask = nullptr;
        task->SetNextMinScanTime(Ped());
        CHECK(Get<int32>(g_active.b, 0x40) == 7);
        g_activeTask = g_active.b;
        g_activeType = 913;
        task->SetNextMinScanTime(Ped());
        CHECK(Get<int32>(g_active.b, 0x40) == 7);
        g_activeType = 912;
        g_activeWander = 1;
        task->SetNextMinScanTime(Ped());
        CHECK(Get<int32>(g_active.b, 0x40) == 7);
        g_activeWander = 0;
        g_useActiveSeq = true;
        g_activeSeq[0] = g_active.b;
        g_activeSeq[1] = g_active2.b;
        task->SetNextMinScanTime(Ped());
        CHECK(Get<int32>(g_active.b, 0x40) == 7);
        CHECK(Get<int32>(g_active2.b, 0x40) == 101000);
        CHECK(Tail(task).m_iMinNextScanTime == 5);
    }

    // WillChat gates.
    Reset();
    {
        auto* task = MakeTask();
        CHECK(task->WillChat(*Ped(), *Other()));
        Put<int32>(g_ped.b, 0x720, 20);
        CHECK(!task->WillChat(*Ped(), *Other()));
        Put<int32>(g_ped.b, 0x720, 6);
        CHECK(!task->WillChat(*Ped(), *Other()));
        Put<int32>(g_ped.b, 0x720, 7);
        CHECK(!task->WillChat(*Ped(), *Other()));
        Put<int32>(g_ped.b, 0x720, 16);
        CHECK(!task->WillChat(*Ped(), *Other()));
        Put<int32>(g_ped.b, 0x720, 17);
        CHECK(task->WillChat(*Ped(), *Other()));
        Put<int32>(g_other.b, 0x720, 10);
        CHECK(!task->WillChat(*Ped(), *Other()));
        Put<int32>(g_other.b, 0x720, 5);
        g_isPlayerOther = true;
        CHECK(!task->WillChat(*Ped(), *Other()));
        g_isPlayerOther = false;
        g_friends = false;
        CHECK(!task->WillChat(*Ped(), *Other()));
    }

    // LookForGangMembers success path.
    Reset();
    {
        auto* task = MakeTask();
        task->m_NextNode = CNodeAddress(2, 9);
        Put<CVector>(g_matrix.b, 0x30, CVector(10, 0, 1));
        SetOtherPos(3, 0, 1);
        CHECK(task->LookForGangMembers(Ped()));
        CHECK(g_takeWidthCalls == 1);
        CHECK(g_takeWidthNode.Region == 2 &&
              g_takeWidthNode.Index == 9);
        CHECK(g_takeWidthLink == 0x1234);
        CHECK(g_acqCtorCalls == 1 && g_acqPed == g_other.b);
        CHECK(g_eventAddCalls == 1);
        CHECK(g_eventGroups[0] == g_intel.b + 0xC8);
        CHECK(!g_eventFlags[0]);
        CHECK(g_lastEventU16 == 940);
        CHECK(g_acqDtorCalls == 1);
        CHECK(Get<int32>(g_active.b, 0x40) == 101000);
    }
    // Gang gates.
    Reset();
    {
        auto* task = MakeTask();
        g_pedGroup = g_group.b;
        CHECK(!task->LookForGangMembers(Ped()));
        CHECK(g_takeWidthCalls == 0);
    }
    Reset();
    {
        auto* task = MakeTask();
        Put<CVector>(g_matrix.b, 0x30, CVector(10, 0, 1));
        SetOtherPos(-3, 0, 1); // dot < 0
        CHECK(!task->LookForGangMembers(Ped()));
        SetOtherPos(5, 0, 1); // distSq == 25 boundary
        CHECK(!task->LookForGangMembers(Ped()));
        SetOtherPos(3, 0, 1);
        g_otherGroup = nullptr;
        CHECK(!task->LookForGangMembers(Ped()));
        g_otherGroup = g_group.b;
        g_memberCount = 0;
        CHECK(!task->LookForGangMembers(Ped()));
        // Second array entry can be the match.
        g_memberCount = 2;
        Put<void*>(g_intel.b, 0x228, nullptr);
        Put<void*>(g_intel.b, 0x230, g_other.b);
        CHECK(task->LookForGangMembers(Ped()));
    }

    // LookForChatPartners success path.
    Reset();
    {
        auto* task = MakeTask();
        CHECK(task->LookForChatPartners(Ped()));
        CHECK(g_chatCtorCalls == 2);
        CHECK(g_chatCtorFlag[0] && g_chatCtorPed[0] == g_other.b);
        CHECK(!g_chatCtorFlag[1] && g_chatCtorPed[1] == g_ped.b);
        CHECK(g_eventAddCalls == 2);
        CHECK(g_eventGroups[0] == g_intel.b + 0xC8);
        CHECK(g_eventGroups[1] == g_otherIntel.b + 0xC8);
        CHECK(g_chatDtorCalls == 2);
        CHECK(g_chatDtorOrder[0] == 2 && g_chatDtorOrder[1] == 1);
        CHECK(Get<int32>(g_active.b, 0x40) == 101000);
        CHECK(Get<int32>(g_otherActive.b, 0x40) == 101000);
        CHECK(g_losCalls == 1);
        CHECK(g_losArgs[0] && !g_losArgs[1] && !g_losArgs[2] &&
              g_losArgs[3] && !g_losArgs[4] && !g_losArgs[5] &&
              !g_losArgs[6]);
        CHECK(g_losFrom.x == 0 && g_losTo.x == 5);
    }
    // Chat gates, one at a time.
    auto chatGate = [](auto&& mutate) {
        Reset();
        auto* task = MakeTask();
        mutate(task);
        CHECK(!task->LookForChatPartners(Ped()));
        CHECK(g_chatCtorCalls == 0);
    };
    chatGate([](CTaskComplexWanderStandard*) {
        g_pavementPed = false;
    });
    chatGate([](CTaskComplexWanderStandard* t) {
        t->m_iMoveState = 5;
    });
    chatGate([](CTaskComplexWanderStandard*) { g_busy = true; });
    chatGate([](CTaskComplexWanderStandard*) { g_riots = true; });
    chatGate([](CTaskComplexWanderStandard*) {
        g_pavementOther = false;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_otherActiveTask = nullptr;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_otherActiveType = 913;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_findResult[0][0] = g_active.b;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_findResult[1][0] = g_active.b;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_event19[0] = g_active.b;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_event19[1] = g_active.b;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_findResult[0][1] = g_active.b;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_findResult[1][1] = g_active.b;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        Put<int32>(g_other.b, 0x720, 6);
    });
    chatGate([](CTaskComplexWanderStandard*) {
        g_friends = false;
    });
    chatGate([](CTaskComplexWanderStandard*) {
        SetOtherPos(10, 0, 0); // distSq == 100 boundary
    });
    chatGate([](CTaskComplexWanderStandard*) {
        SetOtherPos(-5, 0, 0); // behind ped
    });
    chatGate([](CTaskComplexWanderStandard*) {
        Put<CVector>(g_otherMatrix.b, 0x10, CVector(1, 0, 0));
    });
    chatGate([](CTaskComplexWanderStandard*) { g_los = false; });
    // Player-vehicle speed gate (bit8 + velocity magnitude).
    Reset();
    {
        auto* task = MakeTask();
        Put<void*>(g_player.b, 0x708, g_playerVeh.b);
        Put<uint64>(g_player.b, 0x584, 0x100);
        Put<CVector>(g_playerVeh.b, 0x68, CVector(1, 0, 0));
        CHECK(!task->LookForChatPartners(Ped()));
        Put<CVector>(g_playerVeh.b, 0x68, CVector(0.1f, 0, 0));
        CHECK(task->LookForChatPartners(Ped()));
    }
    Reset();
    {
        auto* task = MakeTask();
        Put<void*>(g_player.b, 0x708, g_playerVeh.b);
        Put<CVector>(g_playerVeh.b, 0x68, CVector(1, 0, 0));
        CHECK(task->LookForChatPartners(Ped())); // bit8 clear
    }

    // LookForSexyCars success + gates.
    Reset();
    {
        auto* task = MakeTask();
        CHECK(task->LookForSexyCars(Ped()));
        CHECK(g_sexyCtorCalls == 1 &&
              g_sexyVehicle == g_vehicle.b);
        CHECK(g_eventAddCalls == 1);
        CHECK(g_eventGroups[0] == g_intel.b + 0xC8);
        CHECK(g_sexyDtorCalls == 1);
        CHECK(Get<int32>(g_active.b, 0x40) == 101000);
    }
    auto sexyGate = [](auto&& mutate) {
        Reset();
        auto* task = MakeTask();
        mutate(task);
        CHECK(!task->LookForSexyCars(Ped()));
        CHECK(g_sexyCtorCalls == 0);
    };
    sexyGate([](CTaskComplexWanderStandard*) {
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    });
    sexyGate([](CTaskComplexWanderStandard*) {
        Put<int32>(g_vehInfo.b, 0xD8, 40000);
    });
    sexyGate([](CTaskComplexWanderStandard*) {
        Put<float>(g_vehicle.b, 0x634, 500.0f);
    });
    sexyGate([](CTaskComplexWanderStandard*) {
        Put<CVector>(g_vehMatrix.b, 0x30, CVector(5, 0, 0));
    });
    sexyGate([](CTaskComplexWanderStandard*) {
        Put<CVector>(g_vehMatrix.b, 0x30, CVector(-3, 0, 0));
    });
    sexyGate([](CTaskComplexWanderStandard*) { g_los = false; });

    // ScanForStuff timer behaviour.
    Reset();
    {
        auto* task = MakeTask();
        Tail(task).m_iMinNextScanTime = 2000;
        task->ScanForStuff(Ped()); // starts timer, then gated
        CHECK(Tail(task).m_timer.m_iStartTime == 1000);
        CHECK(Tail(task).m_timer.m_iDuration == 50);
        CHECK(Tail(task).m_timer.m_bIsActive == 1);
        CHECK(g_groupCalls == 0);
    }
    Reset();
    {
        auto* task = MakeTask();
        Tail(task).m_iMinNextScanTime = -1; // unsigned gate
        task->ScanForStuff(Ped());
        CHECK(g_groupCalls == 0);
    }
    Reset();
    {
        auto* task = MakeTask();
        Tail(task).m_timer.m_bIsActive = 1;
        Tail(task).m_timer.m_iStartTime = 1000;
        Tail(task).m_timer.m_iDuration = 50;
        task->ScanForStuff(Ped()); // not out of time yet
        CHECK(g_groupCalls == 0);
        Tail(task).m_timer.m_bIsStopped = 1;
        Tail(task).m_timer.m_iStartTime = 0;
        task->ScanForStuff(Ped()); // stopped: resumed, waits
        CHECK(Tail(task).m_timer.m_iStartTime == 1000);
        CHECK(Tail(task).m_timer.m_bIsStopped == 0);
        CHECK(g_groupCalls == 0);
    }
    Reset();
    {
        // Due: gang succeeds, chat/sexy never run.
        auto* task = MakeTask();
        Tail(task).m_timer.m_bIsActive = 1;
        Tail(task).m_timer.m_iStartTime = 900;
        Tail(task).m_timer.m_iDuration = 50;
        Put<CVector>(g_matrix.b, 0x30, CVector(10, 0, 1));
        SetOtherPos(3, 0, 1);
        task->ScanForStuff(Ped());
        CHECK(Tail(task).m_timer.m_iStartTime == 1000);
        CHECK(g_acqCtorCalls == 1);
        CHECK(g_chatCtorCalls == 0 && g_sexyCtorCalls == 0);
    }
    Reset();
    {
        // Due: gang fails (ped grouped), chat succeeds.
        auto* task = MakeTask();
        Tail(task).m_timer.m_bIsActive = 1;
        Tail(task).m_timer.m_iStartTime = 900;
        Tail(task).m_timer.m_iDuration = 50;
        g_pedGroup = g_group.b;
        task->ScanForStuff(Ped());
        CHECK(g_chatCtorCalls == 2);
        CHECK(g_sexyCtorCalls == 0);
    }
    Reset();
    {
        // Due: gang + chat fail, sexy runs.
        auto* task = MakeTask();
        Tail(task).m_timer.m_bIsActive = 1;
        Tail(task).m_timer.m_iStartTime = 900;
        Tail(task).m_timer.m_iDuration = 50;
        g_pedGroup = g_group.b;
        g_pavementPed = false;
        task->ScanForStuff(Ped());
        CHECK(g_sexyCtorCalls == 1);
    }

    std::printf("all CTaskComplexWanderStandard tests passed\n");
    return 0;
}
