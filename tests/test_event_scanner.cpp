// Host tests for CEventScanner (reversed, NOT verified on
// device). Stubs for already-reversed symbols are weak (front,
// out-of-line) so real definitions win when linked; the
// unreversed sub-scanners / CMentalState and the globals no
// reversed TU defines yet are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs: the
// CEventOnFire / CEventEscalator vtables are only referenced
// weakly by the implementation and their values are never
// asserted here (events are identified by a tag byte the ctor
// stubs plant in the stack buffer).
#undef NDEBUG
#include "../source/game/Peds/EventScanner.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- controllable stub state ----
static std::vector<std::string> calls;
static bool stubIsInAir = false;
static bool stubIsPlayer = false;
static bool stubIsAlive = true;
static bool stubScanPermitted = true;
static bool stubHasEventOfType = false;
static bool stubMakeAbortable = true;
static void* stubCurrentEvent = nullptr;
static int32 stubCurrentEventType = 0;
static void* stubSimplestTask = nullptr;
static void* stubTaskBySlot[8] = {};
static int findPlayerPedCalls = 0;
static void* lastPedCollisionSelf = nullptr;
static void* lastClosestPed = nullptr;
static void* lastFindClosestEntities = nullptr;
static int32 lastFindClosestType = 0, lastFindClosestCount = 0;
static CPed* lastFindClosestOutPed = nullptr;
static int32 lastFindClosestOutType = 0;
static std::vector<char> addedEventTags;
static int16 lastAddedTaskType = 0;
static struct DamageCall {
    void* entity;
    int32 weapon, damage, piece, arg;
} lastDamage{};
static int damageCalls = 0;
static const CPed* lastEnteredPed = nullptr;
static const void* lastEnteredVehicle = nullptr;
static int32 lastEnteredDoor = 0;

// ---- weak globals: defined by reversed TUs ----
extern "C" __attribute__((weak)) uint32 stubTimeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
extern "C" __attribute__((weak)) const float stubSearchDistance
    asm("_ZN20CPedAttractorManager18ms_fSearchDistanceE") = 15.0f;

// ---- strong globals: no reversed TU defines them yet ----
extern "C" int32 stubAcquaintancePeriod
    asm("_ZN23CPedAcquaintanceScanner26ms_iAcquaintanceScanPeriodE");
int32 stubAcquaintancePeriod = 28;
extern "C" uint16 stubMiEscalatorStep asm("MI_ESCALATORSTEP");
uint16 stubMiEscalatorStep = 0;
extern "C" uint16 stubMiEscalatorStep8 asm("MI_ESCALATORSTEP8");
uint16 stubMiEscalatorStep8 = 0;

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) void stub_AttractorClear(void*)
    asm("_ZN17CAttractorScanner5ClearEv");
extern "C" __attribute__((weak)) void stub_AttractorClear(void* self) {
    auto* scanner = static_cast<CAttractorScanner*>(self);
    const float searchSqr = stubSearchDistance * stubSearchDistance;
    for (int i = 0; i < 10; i++) {
        scanner->m_entities[i] = nullptr;
        scanner->m_effects[i] = nullptr;
        scanner->m_minDistanceSquared[i] =
            (i == 4 || i == 7) ? searchSqr : 25.0f;
    }
}
extern "C" __attribute__((weak)) void stub_AttractorCtor(void*)
    asm("_ZN17CAttractorScannerC1Ev");
extern "C" __attribute__((weak)) void stub_AttractorCtor(void* self) {
    auto* scanner = static_cast<CAttractorScanner*>(self);
    scanner->m_bActivated = true;
    scanner->m_timer.m_iStartTime = 0;
    scanner->m_timer.m_iDuration = 0;
    scanner->m_timer.m_bIsActive = 0;
    scanner->m_timer.m_bIsStopped = 0;
    scanner->m_pPreviousEffect = nullptr;
    scanner->m_pPreviousEntity = nullptr;
    stub_AttractorClear(self);
}
extern "C" __attribute__((weak)) void stub_AttractorDtor(void*)
    asm("_ZN17CAttractorScannerD1Ev");
extern "C" __attribute__((weak)) void stub_AttractorDtor(void*) {}
extern "C" __attribute__((weak)) void stub_AttractorScan(void*,
                                                          const CPed&)
    asm("_ZN17CAttractorScanner24ScanForAttractorsInRangeERK4CPed");
extern "C" __attribute__((weak)) void stub_AttractorScan(void*,
                                                          const CPed&) {
    calls.push_back("attractor");
}
extern "C" __attribute__((weak)) bool stub_IsInAir(const CPed&)
    asm("_ZN20CPedGeometryAnalyser7IsInAirERK4CPed");
extern "C" __attribute__((weak)) bool stub_IsInAir(const CPed&) {
    calls.push_back("isInAir");
    return stubIsInAir;
}
extern "C" __attribute__((weak)) bool stub_IsPlayer(const CPed*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) bool stub_IsPlayer(const CPed*) {
    return stubIsPlayer;
}
extern "C" __attribute__((weak)) bool stub_IsAlive(const CPed*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_IsAlive(const CPed*) {
    return stubIsAlive;
}
alignas(16) static char fakePlayer[0x988];
extern "C" __attribute__((weak)) CPed* stub_FindPlayerPed(int32)
    asm("_Z13FindPlayerPedi");
extern "C" __attribute__((weak)) CPed* stub_FindPlayerPed(int32 player) {
    CHECK(player == -1);
    findPlayerPedCalls++;
    return reinterpret_cast<CPed*>(fakePlayer);
}
extern "C" __attribute__((weak)) bool stub_EventGroupAdd(void*, void*,
                                                          bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) bool stub_EventGroupAdd(void*,
                                                          void* event,
                                                          bool priority) {
    CHECK(!priority);
    calls.push_back("add");
    addedEventTags.push_back(static_cast<char*>(event)[0x48]);
    std::memcpy(&lastAddedTaskType, static_cast<char*>(event) + 0xE, 2);
    return true;
}
extern "C" __attribute__((weak)) bool stub_HasEventOfType(const void*,
                                                           const void*)
    asm("_ZNK11CEventGroup14HasEventOfTypeEPK6CEvent");
extern "C" __attribute__((weak)) bool stub_HasEventOfType(const void*,
                                                           const void*) {
    return stubHasEventOfType;
}
extern "C" __attribute__((weak)) void* stub_GetCurrentEvent(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void* stub_GetCurrentEvent(const void*) {
    calls.push_back("currentEvent");
    return stubCurrentEvent;
}
extern "C" __attribute__((weak)) void* stub_GetSimplestTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_GetSimplestTask(const void*) {
    calls.push_back("simplestTask");
    return stubSimplestTask;
}
extern "C" __attribute__((weak)) void* stub_FindTaskByType(const void*,
                                                            int32, int32)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
extern "C" __attribute__((weak)) void* stub_FindTaskByType(const void*,
                                                            int32 slot,
                                                            int32 type) {
    CHECK(type == 1000);
    calls.push_back("findTask" + std::to_string(slot));
    return stubTaskBySlot[slot];
}
extern "C" __attribute__((weak)) void stub_GenerateDamage(
    CPed*, void*, int32, int32, int32, int32)
    asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi");
extern "C" __attribute__((weak)) void stub_GenerateDamage(
    CPed*, void* entity, int32 weapon, int32 damage, int32 piece,
    int32 arg) {
    calls.push_back("damage");
    damageCalls++;
    lastDamage = {entity, weapon, damage, piece, arg};
}
static void TagEvent(void* self, char tag) {
    std::memset(self, 0, 0x50);
    static_cast<char*>(self)[0x48] = tag;
}
extern "C" __attribute__((weak)) void stub_EventInAirCtor(void*)
    asm("_ZN11CEventInAirC1Ev");
extern "C" __attribute__((weak)) void stub_EventInAirCtor(void* self) {
    TagEvent(self, 'I');
}
extern "C" __attribute__((weak)) void stub_EventInAirDtor(void*)
    asm("_ZN11CEventInAirD1Ev");
extern "C" __attribute__((weak)) void stub_EventInAirDtor(void*) {
    calls.push_back("dtorInAir");
}
extern "C" __attribute__((weak)) void stub_EventBaseCtor(void*)
    asm("_ZN6CEventC2Ev");
extern "C" __attribute__((weak)) void stub_EventBaseCtor(void* self) {
    TagEvent(self, 'B');
}
extern "C" __attribute__((weak)) void stub_EventBaseDtor(void*)
    asm("_ZN6CEventD2Ev");
extern "C" __attribute__((weak)) void stub_EventBaseDtor(void*) {
    calls.push_back("dtorBase");
}
extern "C" __attribute__((weak)) void stub_EventAreaCodesCtor(void*,
                                                               CPed*)
    asm("_ZN15CEventAreaCodesC1EP4CPed");
extern "C" __attribute__((weak)) void stub_EventAreaCodesCtor(void* self,
                                                               CPed*) {
    TagEvent(self, 'A');
}
extern "C" __attribute__((weak)) void stub_EventAreaCodesDtor(void*)
    asm("_ZN15CEventAreaCodesD1Ev");
extern "C" __attribute__((weak)) void stub_EventAreaCodesDtor(void*) {
    calls.push_back("dtorArea");
}
extern "C" __attribute__((weak)) void stub_EventEnteredCtor(
    void*, const CPed*, const void*, int32)
    asm("_ZN25CEventPedEnteredMyVehicleC1EPK4CPedPK8CVehiclei");
extern "C" __attribute__((weak)) void stub_EventEnteredCtor(
    void* self, const CPed* ped, const void* vehicle, int32 door) {
    TagEvent(self, 'E');
    lastEnteredPed = ped;
    lastEnteredVehicle = vehicle;
    lastEnteredDoor = door;
}
extern "C" __attribute__((weak)) void stub_EventEnteredDtor(void*)
    asm("_ZN25CEventPedEnteredMyVehicleD1Ev");
extern "C" __attribute__((weak)) void stub_EventEnteredDtor(void*) {
    calls.push_back("dtorEntered");
}
extern "C" __attribute__((weak)) void stub_EventDamageCtor(
    void*, void*, uint32, int32, int32, uint8, bool, bool)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
extern "C" __attribute__((weak)) void stub_EventDamageCtor(
    void* self, void* inflictor, uint32, int32 weapon, int32 piece,
    uint8, bool, bool) {
    TagEvent(self, 'D');
    CHECK(inflictor == nullptr);
    CHECK(weapon == 55);
    CHECK(piece == 3);
}
extern "C" __attribute__((weak)) void stub_EventDamageDtor(void*)
    asm("_ZN12CEventDamageD1Ev");
extern "C" __attribute__((weak)) void stub_EventDamageDtor(void*) {
    calls.push_back("dtorDamage");
}

// ---- strong stubs: unreversed sub-scanners / mental state ----
extern "C" void stub_VehicleScan(void*, const CPed&, void**, int32)
    asm("_ZN33CVehiclePotentialCollisionScanner38ScanForVehiclePotentialCollisionEventsERK4CPedPP7CEntityi");
extern "C" void stub_VehicleScan(void*, const CPed&, void** entities,
                                 int32 count) {
    calls.push_back("vehicle");
    CHECK(entities == nullptr);
    CHECK(count == 0);
}
extern "C" void stub_PedCollisionScan(const void*, const CPed&, CPed*)
    asm("_ZNK29CPedPotentialCollisionScanner34ScanForPedPotentialCollisionEventsERK4CPedPS0_");
extern "C" void stub_PedCollisionScan(const void* self, const CPed&,
                                      CPed* closest) {
    calls.push_back("pedCollision");
    lastPedCollisionSelf = const_cast<void*>(self);
    lastClosestPed = closest;
}
extern "C" void stub_ObjectScan(void*, const CPed&)
    asm("_ZN32CObjectPotentialCollisionScanner37ScanForObjectPotentialCollisionEventsERK4CPed");
extern "C" void stub_ObjectScan(void*, const CPed&) {
    calls.push_back("object");
}
extern "C" bool stub_AcqPermitted(const void*, const CPed&)
    asm("_ZNK23CPedAcquaintanceScanner15IsScanPermittedERK4CPed");
extern "C" bool stub_AcqPermitted(const void*, const CPed&) {
    calls.push_back("acqPermitted");
    return stubScanPermitted;
}
extern "C" void stub_AcqFindClosest(void*, CPed&, int32, void**, int32,
                                    CPed*&, int32&)
    asm("_ZN23CPedAcquaintanceScanner23FindClosestAcquaintanceER4CPediPP7CEntityiRPS0_Ri");
extern "C" void stub_AcqFindClosest(void*, CPed&, int32 type,
                                    void** entities, int32 count,
                                    CPed*& outPed, int32& outType) {
    calls.push_back("acqFind");
    lastFindClosestType = type;
    lastFindClosestEntities = entities;
    lastFindClosestCount = count;
    lastFindClosestOutPed = outPed;
    lastFindClosestOutType = outType;
}
extern "C" void stub_SexyScan(void*, const CPed&, void**, int32)
    asm("_ZN15CSexyPedScanner20ScanForSexyPedEventsERK4CPedPP7CEntityi");
extern "C" void stub_SexyScan(void*, const CPed&, void** entities,
                              int32 count) {
    calls.push_back("sexy");
    CHECK(count == 16);
    CHECK(entities != nullptr);
}
extern "C" void stub_FireScan(void*, const CPed&)
    asm("_ZN18CNearbyFireScanner18ScanForNearbyFiresERK4CPed");
extern "C" void stub_FireScan(void*, const CPed&) {
    calls.push_back("fire");
}
extern "C" void stub_MentalProcess(void*, const CPed&)
    asm("_ZN12CMentalState7ProcessERK4CPed");
extern "C" void stub_MentalProcess(void*, const CPed&) {
    calls.push_back("mental");
}

// ---- fake ped / intelligence ----
alignas(16) static char pedBuf[0x988];
alignas(16) static char intelBuf[0x440];
static CPed& Ped() { return *reinterpret_cast<CPed*>(pedBuf); }
template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static bool HasCall(const char* name) {
    for (const auto& c : calls)
        if (c == name)
            return true;
    return false;
}
static void ResetState() {
    calls.clear();
    addedEventTags.clear();
    damageCalls = 0;
    findPlayerPedCalls = 0;
    stubIsInAir = false;
    stubIsPlayer = false;
    stubIsAlive = true;
    stubScanPermitted = true;
    stubHasEventOfType = false;
    stubMakeAbortable = true;
    stubCurrentEvent = nullptr;
    stubSimplestTask = nullptr;
    std::memset(stubTaskBySlot, 0, sizeof(stubTaskBySlot));
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(intelBuf, 0, sizeof(intelBuf));
    std::memset(fakePlayer, 0, sizeof(fakePlayer));
    At<void*>(pedBuf, 0x538) = intelBuf;
    At<float>(pedBuf, 0x6AC) = 100.0f;      // health
    At<uint64>(pedBuf, 0x584) = 0x1;        // bIsStanding
    stubTimeMs = 1000;
    stubAcquaintancePeriod = 28;
    stubMiEscalatorStep = 9998;
    stubMiEscalatorStep8 = 9999;
    CEventScanner::m_sDeadPedWalkingTimer = 0;
}

int main() {
    // ---- ctor: poison fill, untouched pads, staggered start ----
    ResetState();
    CHECK(CEventScanner::m_sDeadPedWalkingTimer == 0);
    {
        stubTimeMs = 5000;
        std::srand(42);
        const int expectedRand = std::rand();
        std::srand(42);
        alignas(16) char storage[sizeof(CEventScanner)];
        std::memset(storage, 0xAA, sizeof(storage));
        auto* scanner = new (storage) CEventScanner();
        const int32 expectedStart =
            5000 + static_cast<int32>(
                       static_cast<float>(expectedRand & 0xFFFF) *
                       1.52587890625e-05f * 3000.0f);
        CHECK(scanner->m_startTime == expectedStart);
        CHECK(scanner->m_vehicleCollisionScanner.m_timer.m_iStartTime ==
              0);
        CHECK(scanner->m_vehicleCollisionScanner.m_timer.m_bIsActive ==
              0);
        CHECK(scanner->m_objectCollisionScanner.m_timer.m_iDuration ==
              0);
        CHECK(scanner->m_attractorScanner.m_bActivated);
        CHECK(scanner->m_attractorScanner.m_minDistanceSquared[0] ==
              25.0f);
        CHECK(scanner->m_attractorScanner.m_minDistanceSquared[4] ==
              225.0f);
        CHECK(scanner->m_attractorScanner.m_minDistanceSquared[7] ==
              225.0f);
        CHECK(scanner->m_acquaintanceScanner.m_bActivatedEverywhere);
        CHECK(!scanner->m_acquaintanceScanner.m_bActivatedInVehicle);
        CHECK(!scanner->m_acquaintanceScanner
                   .m_bActivatedDuringScriptCommands);
        CHECK(scanner->m_sexyPedScanner.m_timer.m_iStartTime == 0);
        CHECK(scanner->m_fireScanner.m_timer.m_iStartTime == 0);
        // Padding the original ctor never writes stays poisoned.
        CHECK(static_cast<uint8>(storage[0x1C]) == 0xAA);
        CHECK(static_cast<uint8>(storage[0x117]) == 0xAA);
        CHECK(static_cast<uint8>(storage[0xE]) == 0xAA);
        scanner->~CEventScanner();
    }

    // ---- Clear: only the attractor scanner resets ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 777;
        scanner.m_vehicleCollisionScanner.m_timer.m_iStartTime = 555;
        scanner.m_attractorScanner.m_entities[0] =
            reinterpret_cast<CEntity*>(pedBuf);
        scanner.m_attractorScanner.m_minDistanceSquared[0] = 1.0f;
        scanner.Clear();
        CHECK(scanner.m_startTime == 777);
        CHECK(scanner.m_vehicleCollisionScanner.m_timer.m_iStartTime ==
              555);
        CHECK(scanner.m_attractorScanner.m_entities[0] == nullptr);
        CHECK(scanner.m_attractorScanner.m_minDistanceSquared[0] ==
              25.0f);
    }

    // ---- ScanForEventsNow ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.ScanForEventsNow(Ped(), 1); // non-zero: no-op
        CHECK(calls.empty());
        scanner.ScanForEventsNow(Ped(), 0); // inactive timer
        CHECK(HasCall("vehicle"));
        CHECK(scanner.m_vehicleCollisionScanner.m_timer.m_iDuration ==
              0);
        auto& timer = scanner.m_vehicleCollisionScanner.m_timer;
        timer.m_bIsActive = 1;
        timer.m_bIsStopped = 1;
        timer.m_iStartTime = 1;
        timer.m_iDuration = 99;
        scanner.ScanForEventsNow(Ped(), 0);
        CHECK(timer.m_iStartTime == 1000);
        CHECK(timer.m_iDuration == -1);
        CHECK(timer.m_bIsStopped == 1); // quirk: not cleared
    }

    // ---- ScanForEvents gate + happy-path order ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 1000;
        scanner.ScanForEvents(Ped()); // time <= start: gated
        CHECK(calls.empty());
        scanner.m_startTime = 999;
        At<void*>(intelBuf, 0x2A8) = pedBuf; // closest ped
        scanner.ScanForEvents(Ped());
        const std::vector<std::string> expected = {
            "vehicle", "pedCollision", "object", "attractor", "fire",
            "mental",  "sexy",         "findTask4", "findTask3",
            "findTask1", "findTask2"};
        CHECK(calls == expected);
        CHECK(lastPedCollisionSelf ==
              &scanner.m_vehicleCollisionScanner);
        CHECK(lastClosestPed == pedBuf);
        // Inactive acquaintance timer was armed, not fired.
        CHECK(scanner.m_acquaintanceScanner.m_timer.m_bIsActive == 1);
        CHECK(scanner.m_acquaintanceScanner.m_timer.m_iStartTime ==
              1000);
        CHECK(scanner.m_acquaintanceScanner.m_timer.m_iDuration == 28);
    }

    // ---- acquaintance due / not permitted / stopped ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 0;
        auto& timer = scanner.m_acquaintanceScanner.m_timer;
        timer.m_bIsActive = 1;
        timer.m_iStartTime = 0;
        timer.m_iDuration = 10;
        scanner.ScanForEvents(Ped());
        CHECK(HasCall("acqFind"));
        CHECK(lastFindClosestType == -1);
        CHECK(lastFindClosestCount == 16);
        CHECK(lastFindClosestEntities ==
              reinterpret_cast<void**>(intelBuf + 0x228));
        CHECK(lastFindClosestOutPed == nullptr);
        CHECK(lastFindClosestOutType == -1);
        CHECK(timer.m_iStartTime == 1000);
        CHECK(timer.m_iDuration == 28);

        ResetState();
        scanner.m_startTime = 0;
        timer.m_bIsActive = 1;
        timer.m_iStartTime = 0;
        timer.m_iDuration = 10;
        stubScanPermitted = false;
        scanner.ScanForEvents(Ped());
        CHECK(HasCall("acqPermitted"));
        CHECK(!HasCall("acqFind"));

        ResetState();
        scanner.m_startTime = 0;
        timer.m_bIsActive = 1;
        timer.m_bIsStopped = 1;
        timer.m_iStartTime = 0;
        timer.m_iDuration = 10;
        scanner.ScanForEvents(Ped());
        CHECK(!HasCall("acqPermitted")); // resumed, not yet due
        CHECK(timer.m_bIsStopped == 0);
        CHECK(timer.m_iStartTime == 1000);
    }

    // ---- in-air event + bIsInTheAir clearing ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 0;
        At<uint64>(pedBuf, 0x584) = 0x200; // airborne, not standing
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags == std::vector<char>{'I'});
        CHECK(!HasCall("isInAir")); // already flagged: no query

        ResetState();
        scanner.m_startTime = 0;
        At<uint64>(pedBuf, 0x584) = 0;
        stubIsInAir = true;
        scanner.ScanForEvents(Ped());
        CHECK(HasCall("isInAir"));
        CHECK(addedEventTags == std::vector<char>{'I'});

        ResetState();
        scanner.m_startTime = 0;
        At<uint64>(pedBuf, 0x584) = 0;
        stubIsInAir = false;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags.empty());

        // Standing with the flag set: current event type 33
        // keeps it, anything else (or none) clears it.
        static void* eventVtable[4] = {};
        static void* fakeEvent[2] = {eventVtable, nullptr};
        eventVtable[2] = reinterpret_cast<void*>(
            +[](const void*) -> int32 { return stubCurrentEventType; });
        ResetState();
        scanner.m_startTime = 0;
        At<uint64>(pedBuf, 0x584) = 0x201;
        stubCurrentEvent = fakeEvent;
        stubCurrentEventType = 33;
        scanner.ScanForEvents(Ped());
        CHECK(At<uint64>(pedBuf, 0x584) & 0x200);
        int currentCalls = 0;
        for (const auto& c : calls)
            if (c == "currentEvent")
                currentCalls++;
        CHECK(currentCalls == 2); // quirk: queried twice

        ResetState();
        scanner.m_startTime = 0;
        At<uint64>(pedBuf, 0x584) = 0x201;
        stubCurrentEvent = fakeEvent;
        stubCurrentEventType = 7;
        scanner.ScanForEvents(Ped());
        CHECK(!(At<uint64>(pedBuf, 0x584) & 0x200));

        ResetState();
        scanner.m_startTime = 0;
        At<uint64>(pedBuf, 0x584) = 0x201;
        stubCurrentEvent = nullptr;
        scanner.ScanForEvents(Ped());
        CHECK(!(At<uint64>(pedBuf, 0x584) & 0x200));
    }

    // ---- on fire ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 0;
        alignas(16) static char fire[0x38];
        alignas(16) static char starter[0x100];
        std::memset(fire, 0, sizeof(fire));
        At<void*>(fire, 0x18) = starter;
        At<void*>(pedBuf, 0x900) = fire;
        static void* taskVtable[8] = {};
        static void* fakeTask[2] = {taskVtable, nullptr};
        taskVtable[7] = reinterpret_cast<void*>(
            +[](void*, CPed*, int32 priority, const void*) -> bool {
                CHECK(priority == 1);
                return stubMakeAbortable;
            });
        stubSimplestTask = fakeTask;
        stubMakeAbortable = false;
        scanner.ScanForEvents(Ped());
        CHECK(damageCalls == 1);
        CHECK(lastDamage.entity == starter);
        CHECK(lastDamage.weapon == 37);
        CHECK(lastDamage.damage == 5);
        CHECK(lastDamage.piece == 3);
        CHECK(addedEventTags.empty()); // damage instead of event

        ResetState();
        scanner.m_startTime = 0;
        At<void*>(pedBuf, 0x900) = fire;
        stubSimplestTask = fakeTask;
        stubMakeAbortable = true;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags == std::vector<char>{'B'});
        CHECK(damageCalls == 0);

        ResetState();
        scanner.m_startTime = 0;
        At<void*>(pedBuf, 0x900) = fire;
        stubIsPlayer = true;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags == std::vector<char>{'B'});
        CHECK(!HasCall("simplestTask"));
    }

    // ---- area codes ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 0;
        alignas(16) static char task[0x40];
        alignas(16) static char taskPed[0x988];
        alignas(16) static char taskStanding[0x100];
        alignas(16) static char standing[0x100];
        std::memset(task, 0, sizeof(task));
        std::memset(taskPed, 0, sizeof(taskPed));
        std::memset(taskStanding, 0, sizeof(taskStanding));
        std::memset(standing, 0, sizeof(standing));
        At<void*>(task, 0x20) = taskPed;
        At<void*>(taskPed, 0x6F8) = taskStanding;
        At<uint8>(taskStanding, 0x4B) = 2;
        At<void*>(pedBuf, 0x6F8) = standing;
        At<uint8>(standing, 0x4B) = 1;
        stubTaskBySlot[3] = task;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags == std::vector<char>{'A'});
        CHECK(HasCall("findTask4")); // slot 4 tried first
        CHECK(!HasCall("findTask1")); // stopped at slot 3

        ResetState();
        scanner.m_startTime = 0;
        At<void*>(pedBuf, 0x6F8) = standing;
        At<uint8>(standing, 0x4B) = 2; // same area now
        stubTaskBySlot[3] = task;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags.empty());
    }

    // ---- escalator ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 0;
        alignas(16) static char standing[0x100];
        std::memset(standing, 0, sizeof(standing));
        At<int16>(standing, 0x32) = 1234;
        At<void*>(pedBuf, 0x6F8) = standing;
        stubMiEscalatorStep = 1234;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags == std::vector<char>{'B'});

        ResetState();
        scanner.m_startTime = 0;
        At<void*>(pedBuf, 0x6F8) = standing;
        stubMiEscalatorStep = 99;
        stubMiEscalatorStep8 = 1234;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags == std::vector<char>{'B'});

        ResetState();
        scanner.m_startTime = 0;
        At<void*>(pedBuf, 0x6F8) = standing;
        stubMiEscalatorStep = 99;
        stubMiEscalatorStep8 = 98;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags.empty());
    }

    // ---- player entered my vehicle ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 0;
        alignas(16) static char vehicle[0x800];
        std::memset(vehicle, 0, sizeof(vehicle));
        At<int32>(vehicle, 0x734) = 5;
        At<uint64>(pedBuf, 0x584) = 0x101; // standing + in vehicle
        At<void*>(pedBuf, 0x708) = vehicle;
        At<void*>(fakePlayer, 0x6F8) = vehicle;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags == std::vector<char>{'E'});
        CHECK(lastEnteredDoor == 10);
        CHECK(lastEnteredVehicle == vehicle);
        CHECK(lastEnteredPed ==
              reinterpret_cast<const CPed*>(fakePlayer));
        CHECK(lastAddedTaskType == 706); // quirk overwrite
        CHECK(findPlayerPedCalls == 2);  // quirk: queried twice

        ResetState();
        scanner.m_startTime = 0;
        At<uint64>(pedBuf, 0x584) = 0x101;
        At<void*>(pedBuf, 0x708) = vehicle;
        At<int32>(vehicle, 0x734) = 4; // wrong base type
        At<void*>(fakePlayer, 0x6F8) = vehicle;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags.empty());
        At<int32>(vehicle, 0x734) = 5;
    }

    // ---- dead ped walking ----
    ResetState();
    {
        CEventScanner scanner;
        scanner.m_startTime = 0;
        At<float>(pedBuf, 0x6AC) = 0.0f;
        stubIsAlive = true;
        scanner.ScanForEvents(Ped());
        CHECK(addedEventTags.empty()); // damage event not added
        CHECK(HasCall("dtorDamage"));
        CHECK(damageCalls == 1);
        CHECK(lastDamage.entity == nullptr);
        CHECK(lastDamage.weapon == 54);
        CHECK(lastDamage.damage == 10);
        CHECK(lastDamage.piece == 3);
        CHECK(CEventScanner::m_sDeadPedWalkingTimer == 3000);

        // Throttled by the static timer.
        ResetState();
        CEventScanner::m_sDeadPedWalkingTimer = 3000;
        scanner.m_startTime = 0;
        At<float>(pedBuf, 0x6AC) = 0.0f;
        scanner.ScanForEvents(Ped());
        CHECK(!HasCall("dtorDamage"));
        CHECK(damageCalls == 0);

        // Existing damage event: no new damage, timer untouched.
        ResetState();
        scanner.m_startTime = 0;
        At<float>(pedBuf, 0x6AC) = -1.0f;
        stubHasEventOfType = true;
        scanner.ScanForEvents(Ped());
        CHECK(HasCall("dtorDamage"));
        CHECK(damageCalls == 0);
        CHECK(CEventScanner::m_sDeadPedWalkingTimer == 0);

        // Not alive / still healthy: nothing.
        ResetState();
        scanner.m_startTime = 0;
        At<float>(pedBuf, 0x6AC) = 0.0f;
        stubIsAlive = false;
        scanner.ScanForEvents(Ped());
        CHECK(!HasCall("dtorDamage"));
    }

    if (failures == 0)
        std::printf("test_event_scanner: all checks passed\n");
    return failures ? 1 : 0;
}
