// Host tests for CPedAcquaintanceScanner (reversed, NOT
// verified on device). Stubs for already-reversed symbols are
// weak (front, out-of-line) so real definitions win when
// linked; CAcquaintance::GetAcquaintances is not reversed yet
// and is strong here. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs: the acquaintance-event vtables are only
// referenced weakly by the .cpp and their values are never
// asserted here.
#undef NDEBUG
#include "../source/game/Peds/PedAcquaintanceScanner.h"
#include "../source/game/Peds/DecisionMakerTypes.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- controllable stub state ----
static bool stubScriptedStatus = false;
static void* stubCurrentEvent = nullptr;
static bool stubComputeResponse = true;
static int computeResponseCalls = 0;
static int32 lastComputeTaskType = -1;
static bool stubFindRespected = true;
static float stubCanSee = 1.0f;
static int canSeeCalls = 0;
static bool stubLaRiots = false;
static int laRiotsCalls = 0;
static bool stubCanTarget = true;
static int canTargetCalls = 0;
static bool lastCanTargetCheckVehicle = false;
static int aliveCalls = 0;
static int decisionCtorCalls = 0;
static int eventCtorCalls = 0;
static int eventDtorCalls = 0;
static void* lastEventPed = nullptr;
static int16 lastEventLifeTime = 0;
static int32 lastEventTime = 0;
static float lastEventPos[3] = {0, 0, 0};
static bool stubEventGroupAddOk = true;
static int eventGroupAddCalls = 0;
static void* stubGroupForPed = nullptr;
static void* stubGroup = nullptr;
static bool stubGroupAddEventOk = true;
static int groupAddEventCalls = 0;
static void* stubLeader = nullptr;
static int getLeaderCalls = 0;

// ---- weak globals: defined by reversed TUs ----
extern "C" __attribute__((weak)) uint32 stubTime
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stubTime = 0;
extern "C" __attribute__((weak)) uint8 stubCheats[256]
    asm("_ZN6CCheat15m_aCheatsActiveE");
uint8 stubCheats[256] = {};
extern "C" __attribute__((weak))
    CDecisionMakerTypes* stubDecisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
CDecisionMakerTypes* stubDecisionTypes = nullptr;

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) bool stub_IsAlive(const void* ped)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_IsAlive(const void* ped) {
    aliveCalls++;
    return static_cast<const uint8*>(ped)[0x7F0] != 0;
}
extern "C" __attribute__((weak)) bool stub_IsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) bool stub_IsPlayer(const void* ped) {
    return static_cast<const uint8*>(ped)[0x7F1] != 0;
}
extern "C" __attribute__((weak)) bool stub_GetStatus(const void*)
    asm("_ZN22CPedScriptedTaskRecord9GetStatusEPK4CPed");
extern "C" __attribute__((weak)) bool stub_GetStatus(const void*) {
    return stubScriptedStatus;
}
extern "C" __attribute__((weak)) void* stub_GetCurrentEvent(
    const void*) asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void* stub_GetCurrentEvent(
    const void*) {
    return stubCurrentEvent;
}
extern "C" __attribute__((weak)) bool stub_ComputeResponse(
    const void*, void*, int32 taskType)
    asm("_ZNK22CEventEditableResponse25ComputeResponseTaskOfType"
        "EP4CPedi");
extern "C" __attribute__((weak)) bool stub_ComputeResponse(
    const void*, void*, int32 taskType) {
    computeResponseCalls++;
    lastComputeTaskType = taskType;
    return stubComputeResponse;
}
extern "C" __attribute__((weak)) bool stub_FindRespected(void*)
    asm("_ZN16CPedIntelligence32FindRespectedFriendInInformRangeEv");
extern "C" __attribute__((weak)) bool stub_FindRespected(void*) {
    return stubFindRespected;
}
extern "C" __attribute__((weak)) float stub_CanSee(const void*,
                                                   const void*,
                                                   bool)
    asm("_ZNK16CPedIntelligence22CanSeeEntityWithLightsEPK7CEntityb");
extern "C" __attribute__((weak)) float stub_CanSee(const void*,
                                                   const void*,
                                                   bool) {
    canSeeCalls++;
    return stubCanSee;
}
extern "C" __attribute__((weak)) uint32 stub_GetPedFlag(int32 type)
    asm("_ZN8CPedType10GetPedFlagEi");
extern "C" __attribute__((weak)) uint32 stub_GetPedFlag(int32 type) {
    return (type >= 0 && type < 32) ? (1u << type) : 0u;
}
extern "C" __attribute__((weak)) bool stub_LaRiots()
    asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
extern "C" __attribute__((weak)) bool stub_LaRiots() {
    laRiotsCalls++;
    return stubLaRiots;
}
extern "C" __attribute__((weak)) bool stub_CanTarget(void*, void*,
                                                     bool check)
    asm("_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b");
extern "C" __attribute__((weak)) bool stub_CanTarget(void*, void*,
                                                     bool check) {
    canTargetCalls++;
    lastCanTargetCheckVehicle = check;
    return stubCanTarget;
}
extern "C" __attribute__((weak)) void stub_Normalise(float* vec)
    asm("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) void stub_Normalise(float* vec) {
    const float mag = std::sqrt(vec[0] * vec[0] + vec[1] * vec[1] +
                                vec[2] * vec[2]);
    if (mag > 0.0f) {
        vec[0] /= mag;
        vec[1] /= mag;
        vec[2] /= mag;
    } else {
        vec[0] = 1.0f;
    }
}
extern "C" __attribute__((weak)) void stub_DecisionCtor(void* self)
    asm("_ZN19CDecisionMakerTypesC2Ev");
extern "C" __attribute__((weak)) void stub_DecisionCtor(void* self) {
    decisionCtorCalls++;
    std::memset(self, 0, sizeof(CDecisionMakerTypes));
}
extern "C" __attribute__((weak)) void stub_EventCtor(void* self,
                                                     void* ped)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
extern "C" __attribute__((weak)) void stub_EventCtor(void* self,
                                                     void* ped) {
    eventCtorCalls++;
    std::memset(self, 0, 0x30);
    *reinterpret_cast<void**>(static_cast<uint8*>(self) + 0x18) = ped;
}
extern "C" __attribute__((weak)) void stub_EventDtor(void*)
    asm("_ZN21CEventAcquaintancePedD2Ev");
extern "C" __attribute__((weak)) void stub_EventDtor(void*) {
    eventDtorCalls++;
}
static void RecordEvent(void* event) {
    uint8* bytes = static_cast<uint8*>(event);
    lastEventPed = *reinterpret_cast<void**>(bytes + 0x18);
    lastEventLifeTime = *reinterpret_cast<int16*>(bytes + 0xE);
    lastEventTime = *reinterpret_cast<int32*>(bytes + 0x20);
    std::memcpy(lastEventPos, bytes + 0x24, sizeof(lastEventPos));
}
extern "C" __attribute__((weak)) void* stub_EventGroupAdd(void*,
                                                          void* event,
                                                          bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void* stub_EventGroupAdd(void*,
                                                          void* event,
                                                          bool) {
    eventGroupAddCalls++;
    RecordEvent(event);
    return stubEventGroupAddOk ? event : nullptr;
}
extern "C" __attribute__((weak)) void* stub_GetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" __attribute__((weak)) void* stub_GetPedsGroup(
    const void* ped) {
    return ped == stubGroupForPed ? stubGroup : nullptr;
}
extern "C" __attribute__((weak)) bool stub_GroupAddEvent(void*,
                                                          void* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
extern "C" __attribute__((weak)) bool stub_GroupAddEvent(void*,
                                                          void* event) {
    groupAddEventCalls++;
    RecordEvent(event);
    return stubGroupAddEventOk;
}
extern "C" __attribute__((weak)) void* stub_GetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
extern "C" __attribute__((weak)) void* stub_GetLeader(const void*) {
    getLeaderCalls++;
    return stubLeader;
}

// ---- strong stub: not reversed yet ----
extern "C" uint32 stub_GetAcquaintances(const void* acquaintance,
                                        int32 slot)
    asm("_ZNK13CAcquaintance16GetAcquaintancesEi");
extern "C" uint32 stub_GetAcquaintances(const void* acquaintance,
                                        int32 slot) {
    if (slot < 0 || slot > 4)
        return 0;
    return static_cast<const uint32*>(acquaintance)[slot];
}

// ---- fake ped ----
struct FakePed {
    alignas(16) uint8 buf[0x800];
    alignas(16) uint8 intel[0x440];
    alignas(16) uint8 matrix[0x50];

    FakePed() {
        std::memset(buf, 0, sizeof(buf));
        std::memset(intel, 0, sizeof(intel));
        std::memset(matrix, 0, sizeof(matrix));
        *reinterpret_cast<void**>(buf + 0x18) = matrix;
        *reinterpret_cast<void**>(buf + 0x538) = intel;
        *reinterpret_cast<void**>(intel) = buf;
        *reinterpret_cast<int32*>(intel + 0x160) = -1;
        buf[0x548] = 1;    // CharCreatedBy: not mission
        buf[0x7F0] = 1;    // alive (stub flag)
        SetType(4);        // civ male
        SetForward(0, 1, 0);
        SetPos(0, 0, 0);
    }
    CPed* Ped() { return reinterpret_cast<CPed*>(buf); }
    void SetType(int32 type) {
        *reinterpret_cast<int32*>(buf + 0x720) = type;
    }
    void SetPos(float x, float y, float z) {
        float* placement = reinterpret_cast<float*>(buf + 0x8);
        float* matPos = reinterpret_cast<float*>(matrix + 0x30);
        placement[0] = matPos[0] = x;
        placement[1] = matPos[1] = y;
        placement[2] = matPos[2] = z;
    }
    void SetForward(float x, float y, float z) {
        float* forward = reinterpret_cast<float*>(matrix + 0x10);
        forward[0] = x;
        forward[1] = y;
        forward[2] = z;
    }
    void SetAcquaintance(int32 slot, uint32 value) {
        reinterpret_cast<uint32*>(buf + 0x63C)[slot] = value;
    }
    void SetInVehicle(bool inVehicle) {
        buf[0x585] = inVehicle ? 1 : 0;
    }
};

static void ResetStubs() {
    stubTime = 10000;
    std::memset(stubCheats, 0, sizeof(stubCheats));
    stubScriptedStatus = false;
    stubCurrentEvent = nullptr;
    stubComputeResponse = true;
    computeResponseCalls = 0;
    stubFindRespected = true;
    stubCanSee = 1.0f;
    canSeeCalls = 0;
    stubLaRiots = false;
    laRiotsCalls = 0;
    stubCanTarget = true;
    canTargetCalls = 0;
    aliveCalls = 0;
    eventCtorCalls = 0;
    eventDtorCalls = 0;
    lastEventPed = nullptr;
    lastEventLifeTime = 0;
    stubEventGroupAddOk = true;
    eventGroupAddCalls = 0;
    stubGroupForPed = nullptr;
    stubGroup = nullptr;
    stubGroupAddEventOk = true;
    groupAddEventCalls = 0;
    stubLeader = nullptr;
    getLeaderCalls = 0;
    CPedAcquaintanceScanner::ms_fThresholdDotProduct = 0.0f;
}

int main() {
    // Layout and statics.
    CHECK(sizeof(CPedAcquaintanceScanner) == 0x10);
    CHECK(CPedAcquaintanceScanner::ms_iAcquaintanceScanPeriod == 500);
    CHECK(CPedAcquaintanceScanner::
              ms_iAcquaintanceLatencyPeriodDefinite == 3000);
    CHECK(CPedAcquaintanceScanner::
              ms_iAcquaintanceLatencyPeriodMaybe == 200);
    CHECK(CPedAcquaintanceScanner::ms_fThresholdDotProduct == 0.0f);

    CPedAcquaintanceScanner scanner;
    std::memset(&scanner, 0, sizeof(scanner));

    // SetTimer: starts now, stopped flag untouched.
    ResetStubs();
    scanner.m_timer.m_bIsStopped = 1;
    scanner.SetTimer(1234);
    CHECK(scanner.m_timer.m_bIsActive == 1);
    CHECK(scanner.m_timer.m_iStartTime == 10000);
    CHECK(scanner.m_timer.m_iDuration == 1234);
    CHECK(scanner.m_timer.m_bIsStopped == 1);

    // ScanForPedAcquaintanceEvents timer gate.
    {
        ResetStubs();
        std::memset(&scanner, 0, sizeof(scanner));
        FakePed ped;
        CEntity* entities[1] = {nullptr};
        scanner.ScanForPedAcquaintanceEvents(*ped.Ped(), entities, 1);
        // Inactive timer was started; no scan this call.
        CHECK(scanner.m_timer.m_bIsActive == 1);
        CHECK(scanner.m_timer.m_iStartTime == 10000);
        CHECK(scanner.m_timer.m_iDuration == 500);
        CHECK(aliveCalls == 0);
        // Not yet expired.
        stubTime = 10499;
        scanner.ScanForPedAcquaintanceEvents(*ped.Ped(), entities, 1);
        CHECK(aliveCalls == 0);
        // Expired: scan runs (permitted, no current event) and
        // the timer restarts.
        stubTime = 10500;
        scanner.ScanForPedAcquaintanceEvents(*ped.Ped(), entities, 1);
        CHECK(aliveCalls > 0);
        CHECK(scanner.m_timer.m_iStartTime == 10500);
        CHECK(scanner.m_timer.m_iDuration == 500);
        // Stopped timer: cleared, restarted, scan skipped.
        scanner.m_timer.m_bIsStopped = 1;
        scanner.m_timer.m_iStartTime = 0;
        scanner.m_timer.m_iDuration = 500;
        aliveCalls = 0;
        scanner.ScanForPedAcquaintanceEvents(*ped.Ped(), entities, 1);
        CHECK(scanner.m_timer.m_bIsStopped == 0);
        CHECK(scanner.m_timer.m_iStartTime == 10500);
        CHECK(aliveCalls == 0);
    }

    // IsScanPermitted.
    {
        ResetStubs();
        std::memset(&scanner, 0, sizeof(scanner));
        FakePed ped;
        CHECK(scanner.IsScanPermitted(*ped.Ped()));
        ped.buf[0x7F0] = 0;
        CHECK(!scanner.IsScanPermitted(*ped.Ped()));
        ped.buf[0x7F0] = 1;
        // Mission ped, not activated everywhere.
        ped.buf[0x548] = 2;
        CHECK(!scanner.IsScanPermitted(*ped.Ped()));
        scanner.m_bActivatedInVehicle = true;
        CHECK(!scanner.IsScanPermitted(*ped.Ped())); // on foot
        ped.SetInVehicle(true);
        CHECK(scanner.IsScanPermitted(*ped.Ped()));
        ped.SetInVehicle(false);
        stubScriptedStatus = true;
        CHECK(!scanner.IsScanPermitted(*ped.Ped()));
        scanner.m_bActivatedDuringScriptCommands = true;
        CHECK(scanner.IsScanPermitted(*ped.Ped()));
        scanner.m_bActivatedEverywhere = true;
        scanner.m_bActivatedDuringScriptCommands = false;
        CHECK(scanner.IsScanPermitted(*ped.Ped()));
        // Current hate event gates.
        static int32 eventType = 35;
        static void* vtable[3] = {nullptr, nullptr, nullptr};
        vtable[2] = reinterpret_cast<void*>(
            +[](void*) -> int32 { return eventType; });
        static void* eventObj = vtable;
        stubCurrentEvent = &eventObj;
        CHECK(scanner.IsScanPermitted(*ped.Ped())); // type 35
        eventType = 36;
        CHECK(!scanner.IsScanPermitted(*ped.Ped())); // no friends
        *reinterpret_cast<int32*>(ped.intel + 0x170) = 3;
        stubComputeResponse = false;
        CHECK(!scanner.IsScanPermitted(*ped.Ped()));
        CHECK(lastComputeTaskType == 1700);
        stubComputeResponse = true;
        stubFindRespected = false;
        CHECK(!scanner.IsScanPermitted(*ped.Ped()));
        stubFindRespected = true;
        CHECK(scanner.IsScanPermitted(*ped.Ped()));
    }

    // CanJoinLARiot.
    {
        ResetStubs();
        FakePed ped, other;
        CHECK(CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                     *other.Ped()));
        for (int32 type : {6, 18, 19}) {
            ped.SetType(type);
            CHECK(!CPedAcquaintanceScanner::CanJoinLARiot(
                *ped.Ped(), *other.Ped()));
        }
        ped.SetType(4);
        ped.buf[0x7F1] = 1; // player
        CHECK(!CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                      *other.Ped()));
        ped.buf[0x7F1] = 0;
        ped.buf[0x548] = 2; // mission
        CHECK(!CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                      *other.Ped()));
        ped.buf[0x548] = 1;
        // Other is a player: respect slot decides.
        other.buf[0x7F1] = 1;
        other.SetType(0);
        CHECK(CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                     *other.Ped()));
        ped.SetAcquaintance(0, 1u << 0);
        CHECK(!CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                      *other.Ped()));
        ped.SetAcquaintance(0, 0);
        other.buf[0x7F1] = 0;
        // Same gang cannot join against itself; different can.
        ped.SetType(7);
        other.SetType(7);
        CHECK(!CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                      *other.Ped()));
        other.SetType(8);
        CHECK(CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                     *other.Ped()));
        // Group leader is a player: respect slot vs leader type.
        ped.SetType(4);
        other.SetType(4);
        FakePed leader;
        leader.buf[0x7F1] = 1;
        leader.SetType(0);
        alignas(16) static uint8 group[0x100];
        stubGroupForPed = other.Ped();
        stubGroup = group;
        stubLeader = leader.Ped();
        ped.SetAcquaintance(0, 1u << 0);
        CHECK(!CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                      *other.Ped()));
        CHECK(getLeaderCalls == 3);
        ped.SetAcquaintance(0, 0);
        CHECK(CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                     *other.Ped()));
        // Leader not a player: gang logic.
        leader.buf[0x7F1] = 0;
        ped.SetType(7);
        other.SetType(7);
        CHECK(!CPedAcquaintanceScanner::CanJoinLARiot(*ped.Ped(),
                                                      *other.Ped()));
    }

    // AddAcquaintanceEvent.
    {
        ResetStubs();
        std::memset(&scanner, 0, sizeof(scanner));
        FakePed ped, other;
        CHECK(!scanner.AddAcquaintanceEvent(*ped.Ped(), 5,
                                            other.Ped()));
        CHECK(!scanner.AddAcquaintanceEvent(*ped.Ped(), -1,
                                            other.Ped()));
        CHECK(eventCtorCalls == 0);
        CHECK(scanner.AddAcquaintanceEvent(*ped.Ped(), 0,
                                           other.Ped()));
        CHECK(lastEventPed == other.Ped());
        CHECK(eventCtorCalls == 1 && eventDtorCalls == 1);
        CHECK(!scanner.AddAcquaintanceEvent(*ped.Ped(), 2,
                                            other.Ped())); // not cop
        other.SetType(6);
        CHECK(scanner.AddAcquaintanceEvent(*ped.Ped(), 2,
                                           other.Ped()));
        other.SetType(4);
        // Hate, cannot see: no event. Badly lit: stamped event.
        stubCanSee = 0.0f;
        CHECK(!scanner.AddAcquaintanceEvent(*ped.Ped(), 4,
                                            other.Ped()));
        stubCanSee = -1.0f;
        other.SetPos(1, 2, 3);
        CHECK(scanner.AddAcquaintanceEvent(*ped.Ped(), 4,
                                           other.Ped()));
        CHECK(lastEventTime == 10000);
        CHECK(lastEventPos[0] == 1 && lastEventPos[1] == 2 &&
              lastEventPos[2] == 3);
        // Hate, seen, no riot: plain event-group add.
        stubCanSee = 1.0f;
        eventGroupAddCalls = 0;
        CHECK(scanner.AddAcquaintanceEvent(*ped.Ped(), 4,
                                           other.Ped()));
        CHECK(eventGroupAddCalls == 1);
        // Riot join, no group: lifetime 1000 on event group.
        stubLaRiots = true;
        CHECK(scanner.AddAcquaintanceEvent(*ped.Ped(), 4,
                                           other.Ped()));
        CHECK(lastEventLifeTime == 1000);
        // Riot join with group: group intelligence, lifetime 1502.
        alignas(16) static uint8 group[0x100];
        stubGroupForPed = ped.Ped();
        stubGroup = group;
        CHECK(scanner.AddAcquaintanceEvent(*ped.Ped(), 4,
                                           other.Ped()));
        CHECK(groupAddEventCalls == 1);
        CHECK(lastEventLifeTime == 1502);
        // Cheat 0x16 active: group path without the riot check.
        stubLaRiots = false;
        laRiotsCalls = 0;
        stubCheats[0x16] = 1;
        CHECK(scanner.AddAcquaintanceEvent(*ped.Ped(), 4,
                                           other.Ped()));
        CHECK(groupAddEventCalls == 2);
        CHECK(laRiotsCalls == 0);
        // Event-group add failure propagates.
        stubCheats[0x16] = 0;
        stubGroupForPed = nullptr;
        stubEventGroupAddOk = false;
        CHECK(!scanner.AddAcquaintanceEvent(*ped.Ped(), 1,
                                            other.Ped()));
    }

    // ScanAcquaintanceTypes.
    {
        ResetStubs();
        std::memset(&scanner, 0, sizeof(scanner));
        FakePed ped, other;
        CPed* out = nullptr;
        int32 index = -7;
        // currentType 4: early -1, but CanSee still called.
        CHECK(scanner.ScanAcquaintanceTypes(*ped.Ped(), -1, 4,
                                            other.Ped(), out,
                                            index) == -1);
        CHECK(canSeeCalls == 1);
        // Hate match, seen: recorded, event queued, definite
        // latency.
        ped.SetAcquaintance(4, 1u << 4);
        CHECK(scanner.ScanAcquaintanceTypes(*ped.Ped(), -1, -1,
                                            other.Ped(), out,
                                            index) == 4);
        CHECK(out == other.Ped() && index == 4);
        CHECK(scanner.m_timer.m_iDuration == 3000);
        CHECK(scanner.m_timer.m_bIsActive == 1);
        CHECK(eventGroupAddCalls == 1);
        // Hate match, badly lit: maybe latency.
        stubCanSee = -1.0f;
        CHECK(scanner.ScanAcquaintanceTypes(*ped.Ped(), -1, -1,
                                            other.Ped(), out,
                                            index) == 4);
        CHECK(scanner.m_timer.m_iDuration == 200);
        // Hate match, not seen at all: nothing recorded.
        stubCanSee = 0.0f;
        out = nullptr;
        index = -7;
        CHECK(scanner.ScanAcquaintanceTypes(*ped.Ped(), -1, -1,
                                            other.Ped(), out,
                                            index) == -1);
        CHECK(out == nullptr && index == -7);
        // Lower slot only: falls through (quirk).
        stubCanSee = 1.0f;
        ped.SetAcquaintance(4, 0);
        ped.SetAcquaintance(3, 1u << 4);
        CHECK(scanner.ScanAcquaintanceTypes(*ped.Ped(), -1, -1,
                                            other.Ped(), out,
                                            index) == -1);
        CHECK(out == nullptr);
        // Specific type 4: recorded, no event, timer untouched.
        ped.SetAcquaintance(4, 1u << 4);
        scanner.m_timer.m_iDuration = 42;
        eventGroupAddCalls = 0;
        CHECK(scanner.ScanAcquaintanceTypes(*ped.Ped(), 4, -1,
                                            other.Ped(), out,
                                            index) == 4);
        CHECK(out == other.Ped() && index == 4);
        CHECK(eventGroupAddCalls == 0);
        CHECK(scanner.m_timer.m_iDuration == 42);
        // Riot match without acquaintance.
        ped.SetAcquaintance(4, 0);
        stubLaRiots = true;
        out = nullptr;
        CHECK(scanner.ScanAcquaintanceTypes(*ped.Ped(), -1, -1,
                                            other.Ped(), out,
                                            index) == 4);
        CHECK(out == other.Ped());
    }

    // FindClosestAcquaintance.
    {
        ResetStubs();
        std::memset(&scanner, 0, sizeof(scanner));
        FakePed ped, other;
        other.SetPos(0, 5, 0); // in front (forward +Y)
        ped.SetAcquaintance(4, 1u << 4);
        CEntity* entities[2] = {
            reinterpret_cast<CEntity*>(other.Ped()), nullptr};
        CPed* out = other.Ped();
        int32 index = -7;
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 0,
                                        out, index);
        CHECK(out == nullptr && index == -7);
        // Decision maker with a response to event 36.
        alignas(16) static uint8 decisionStorage[sizeof(
            CDecisionMakerTypes)];
        CDecisionMakerTypes& decisionTypes =
            *reinterpret_cast<CDecisionMakerTypes*>(decisionStorage);
        std::memset(decisionStorage, 0, sizeof(decisionStorage));
        for (auto& maker : decisionTypes.m_decisionMakers)
            for (auto& decision : maker.m_decisions)
                for (int32& task : decision.m_tasks)
                    task = 200;
        for (auto* maker :
             {&decisionTypes.m_defaultRandomPedDecisionMaker,
              &decisionTypes.m_defaultMissionPedDecisionMaker,
              &decisionTypes.m_defaultPlayerPedDecisionMaker})
            for (auto& decision : maker->m_decisions)
                for (int32& task : decision.m_tasks)
                    task = 200;
        decisionTypes.m_eventIndices[36] = 0;
        decisionTypes.m_eventIndices[37] = 1;
        decisionTypes.m_eventIndices[39] = 2;
        decisionTypes.m_eventIndices[40] = 3;
        decisionTypes.m_defaultRandomPedDecisionMaker.m_decisions[0]
            .m_tasks[0] = 201;
        stubDecisionTypes = &decisionTypes;
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 2,
                                        out, index);
        CHECK(out == other.Ped() && index == 4);
        CHECK(lastCanTargetCheckVehicle == true);
        // Behind the ped with a positive threshold: skipped,
        // unless in a vehicle.
        CPedAcquaintanceScanner::ms_fThresholdDotProduct = 0.5f;
        other.SetPos(0, -5, 0);
        out = nullptr;
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 1,
                                        out, index);
        CHECK(out == nullptr);
        other.SetInVehicle(true);
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 1,
                                        out, index);
        CHECK(out == other.Ped());
        CHECK(lastCanTargetCheckVehicle == false);
        other.SetInVehicle(false);
        other.SetPos(0, 5, 0);
        CPedAcquaintanceScanner::ms_fThresholdDotProduct = 0.0f;
        // No decision response at all: candidate filtered out.
        decisionTypes.m_defaultRandomPedDecisionMaker.m_decisions[0]
            .m_tasks[0] = 200;
        out = nullptr;
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 1,
                                        out, index);
        CHECK(out == nullptr);
        // A cop bypasses the decision filter.
        other.SetType(6);
        ped.SetAcquaintance(4, 1u << 6);
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 1,
                                        out, index);
        CHECK(out == other.Ped() && index == 4);
        other.SetType(4);
        ped.SetAcquaintance(4, 1u << 4);
        // Dead acquaintance skipped.
        other.buf[0x7F0] = 0;
        out = nullptr;
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 1,
                                        out, index);
        CHECK(out == nullptr);
        other.buf[0x7F0] = 1;
        // CanPedTargetPed refusal leaves out null.
        decisionTypes.m_defaultRandomPedDecisionMaker.m_decisions[0]
            .m_tasks[0] = 201;
        stubCanTarget = false;
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 1,
                                        out, index);
        CHECK(out == nullptr);
        stubCanTarget = true;
        // Lazy decision-types singleton construction.
        stubDecisionTypes = nullptr;
        decisionCtorCalls = 0;
        out = nullptr;
        scanner.FindClosestAcquaintance(*ped.Ped(), -1, entities, 1,
                                        out, index);
        CHECK(decisionCtorCalls == 1);
        CHECK(stubDecisionTypes != nullptr);
        CHECK(out == other.Ped());
        stubDecisionTypes = &decisionTypes;
    }

    if (failures == 0)
        std::printf("all ped acquaintance scanner tests passed\n");
    return failures == 0 ? 0 : 1;
}
