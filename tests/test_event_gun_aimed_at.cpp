// Host test for CEventGunAimedAt (reversed, not verified).
#include "../source/game/Events/EventGunAimedAt.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; not-yet-reversed externals get strong
// test-only stubs. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventGunAimedAt itself: base
// vtables come from defining the base member functions below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* playerPed = nullptr; // IsPlayer true only for this
    int isAlive = 1;
    int sameGroup = 0;
    int seeingRange = 1;
    float seenX = 0, seenY = 0, seenZ = 0;
    void* seeingIntel = nullptr;
    void* activeTask = nullptr;
    int getActiveTaskCalls = 0;
    void* taskManagerArg = nullptr;
    int isPassenger = 0;
    void* findPlayerPedResult = nullptr;
    int reportCrimeCalls = 0;
    int reportCrimeType = -1;
    void* reportCrimeVictim = nullptr;
    void* reportCrimeCriminal = nullptr;
    int policeDontCareCalls = 0;
    int policeDontCarePedType = -1;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    // CEventGroup::Add recording.
    int addCalls = 0;
    void* addGroups[8] = {};
    void* addSources[8] = {};
    int addTypes[8] = {};
    bool addPersistent[8] = {};
    char* vehicleCountByte = nullptr; // mutated by Add if set
    int vehicleCountAfterAdd = -1;
};
static State S;

struct Vec3 {
    float x, y, z;
};

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) {
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_player(void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(void* p) {
    return asBool(p == S.playerPed);
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_get_active_task(void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_get_active_task(void* p) {
    ++S.getActiveTaskCalls;
    S.taskManagerArg = p;
    return S.activeTask;
}
extern "C" __attribute__((weak)) void* stub_seeing_range(void*,
                                                          const Vec3*)
    asm("_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector");
extern "C" __attribute__((weak)) void* stub_seeing_range(void* intel,
                                                          const Vec3* v) {
    S.seeingIntel = intel;
    S.seenX = v->x;
    S.seenY = v->y;
    S.seenZ = v->z;
    return asBool(S.seeingRange);
}
extern "C" __attribute__((weak)) void* stub_is_passenger(void*, void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_passenger(void*, void*) {
    return asBool(S.isPassenger);
}
extern "C" __attribute__((weak)) void* stub_event_group_add(void*,
                                                             CEvent&,
                                                             bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void* stub_event_group_add(void* group,
                                                             CEvent& event,
                                                             bool persistent) {
    if (S.addCalls < 8) {
        S.addGroups[S.addCalls] = group;
        S.addSources[S.addCalls] = event.GetSourceEntity();
        S.addTypes[S.addCalls] = event.GetEventType();
        S.addPersistent[S.addCalls] = persistent;
    }
    ++S.addCalls;
    if (S.vehicleCountByte && S.vehicleCountAfterAdd >= 0)
        *S.vehicleCountByte = static_cast<char>(S.vehicleCountAfterAdd);
    return nullptr;
}

// CEvent is reversed in Events/Event.cpp: weak definitions here so
// this test links standalone, real ones win when linked together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const { return 0; }
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const { return false; }
__attribute__((weak)) void CEvent::ReportCriminalEvent(CPed*) const {}
__attribute__((weak)) bool CEvent::HasEditableResponse() const {
    return false;
}
__attribute__((weak)) CEntity* CEvent::GetSourceEntity() const {
    return nullptr;
}
__attribute__((weak)) bool CEvent::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// ---- strong stubs: not yet reversed ------------------------------
extern "C" void* stub_same_group(void*, void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" void* stub_same_group(void*, void*) {
    return asBool(S.sameGroup);
}
extern "C" void* stub_find_player_ped(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int) {
    return S.findPlayerPedResult;
}
extern "C" void* stub_report_crime(int, void*, void*)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
extern "C" void* stub_report_crime(int type, void* victim,
                                    void* criminal) {
    ++S.reportCrimeCalls;
    S.reportCrimeType = type;
    S.reportCrimeVictim = victim;
    S.reportCrimeCriminal = criminal;
    return nullptr;
}
extern "C" void* stub_police_dont_care(int)
    asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi");
extern "C" void* stub_police_dont_care(int pedType) {
    ++S.policeDontCareCalls;
    S.policeDontCarePedType = pedType;
    return asBool(1);
}

// CEventEditableResponse is not reversed yet: strong test-only
// definitions; ctor field values mimic the original base ctor as
// inlined in CEventGunAimedAt's constructor (TERAMATI).
CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
CEventEditableResponse::~CEventEditableResponse() = default;
CEvent* CEventEditableResponse::Clone() const { return CloneEditable(); }
bool CEventEditableResponse::HasEditableResponse() const { return true; }
CEvent* CEventEditableResponse::CloneEditable() const { return nullptr; }

// ---- fake objects -------------------------------------------------
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
// Ped with intelligence pointer and simple-transform position.
static char* fakePed(float x, float y, float z, char** intelOut) {
    char* ped = fakeObj();
    char* intel = fakeObj(0x200);
    at<void*>(ped, 0x538) = intel;
    at<float>(ped, 0x08) = x;
    at<float>(ped, 0x0C) = y;
    at<float>(ped, 0x10) = z;
    if (intelOut)
        *intelOut = intel;
    return ped;
}

// Task whose vtable slot 5 (offset 0x28) returns the task type.
struct FakeTask {
    int32 type;
    explicit FakeTask(int32 t) : type(t) {}
    virtual int32 s0() { return 0; }
    virtual int32 s1() { return 0; }
    virtual int32 s2() { return 0; }
    virtual int32 s3() { return 0; }
    virtual int32 s4() { return 0; }
    virtual int32 s5() { return type; }
};

// Different-type event for TakesPriorityOver.
struct FakeEvent : CEventEditableResponse {
    int32 type, priority;
    CEntity* source;
    FakeEvent(int32 t, int32 p, CEntity* s = nullptr)
        : type(t), priority(p), source(s) {}
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEntity* GetSourceEntity() const override { return source; }
    CEvent* CloneEditable() const override { return nullptr; }
};

int main() {
    char* aggressorIntel = nullptr;
    char* aggressor = fakePed(1, 2, 3, &aggressorIntel);
    char* pedIntel = nullptr;
    char* ped = fakePed(10, 0, 0, &pedIntel);
    CPed* aggressorPtr = reinterpret_cast<CPed*>(aggressor);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);

    // ---- ctor / dtor / accessors ----
    {
        CEventGunAimedAt ev(aggressorPtr);
        CHECK(S.registerRef == 1);
        CHECK(ev.m_pAggressorPed == aggressorPtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 31);
        CHECK(ev.GetEventPriority() == 50);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(aggressor));
        CHECK(!ev.IsCriminalEvent()); // aggressor not player
        S.playerPed = aggressor;
        CHECK(ev.IsCriminalEvent());
        S.playerPed = nullptr;
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventGunAimedAt ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null aggressor
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(!ev.IsCriminalEvent());
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null aggressor

    // ---- ReportCriminalEvent: result discarded, no crime ----
    {
        CEventGunAimedAt ev(aggressorPtr);
        at<int32>(ped, 0x720) = 7;
        ev.ReportCriminalEvent(pedPtr); // aggressor not player
        CHECK(S.policeDontCareCalls == 0);
        S.playerPed = aggressor;
        ev.ReportCriminalEvent(pedPtr);
        CHECK(S.policeDontCareCalls == 1);
        CHECK(S.policeDontCarePedType == 7);
        CHECK(S.reportCrimeCalls == 0);
        S.playerPed = nullptr;
        at<int32>(ped, 0x720) = 0;
    }

    // ---- TakesPriorityOver ----
    {
        CEventGunAimedAt ev(aggressorPtr);
        FakeEvent lower(9, 49), equal(9, 50), higher(9, 51);
        // Aggressor not player: plain priority >= fallback.
        CHECK(ev.TakesPriorityOver(lower));
        CHECK(ev.TakesPriorityOver(equal));
        CHECK(!ev.TakesPriorityOver(higher));
        S.playerPed = aggressor;
        // Mask types {9, 36, 39} win regardless of priority.
        for (int32 t : {9, 36, 39}) {
            FakeEvent other(t, 999);
            CHECK(ev.TakesPriorityOver(other));
        }
        // Non-mask types and dead bit 41 fall back to priority.
        for (int32 t : {8, 10, 40, 41, -1}) {
            FakeEvent other(t, 51);
            CHECK(!ev.TakesPriorityOver(other));
            FakeEvent weaker(t, 49);
            CHECK(ev.TakesPriorityOver(weaker));
        }
        // Other event sourced from the aggressor: fallback.
        FakeEvent ownSource(9, 51,
                            reinterpret_cast<CEntity*>(aggressor));
        CHECK(!ev.TakesPriorityOver(ownSource));
        S.playerPed = nullptr;
        CEventGunAimedAt noAggressor(nullptr);
        FakeEvent maskType(9, 51);
        CHECK(!noAggressor.TakesPriorityOver(maskType));
    }

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventGunAimedAt ev(aggressorPtr);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventGunAimedAt* c = static_cast<CEventGunAimedAt*>(clone);
        CHECK(c->m_pAggressorPed == aggressorPtr);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand && c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- AffectsPed ----
    {
        CEventGunAimedAt ev(aggressorPtr);
        S.playerPed = nullptr;
        S.getActiveTaskCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.getActiveTaskCalls == 1); // null task: one call
        CHECK(S.taskManagerArg == pedIntel + 0x08);
        CHECK(S.seeingIntel == pedIntel);
        CHECK(S.seenX == 1 && S.seenY == 2 && S.seenZ == 3);

        S.playerPed = ped; // player ped never affected
        CHECK(!ev.AffectsPed(pedPtr));
        S.playerPed = nullptr;

        FakeTask task601(601), taskOther(600);
        S.activeTask = &task601;
        S.getActiveTaskCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.getActiveTaskCalls == 2); // called twice (quirk)
        S.activeTask = &taskOther;
        CHECK(ev.AffectsPed(pedPtr));
        S.activeTask = nullptr;

        // Task check runs before the null-aggressor check.
        CEventGunAimedAt noAggressor(nullptr);
        S.activeTask = &task601;
        S.getActiveTaskCalls = 0;
        CHECK(!noAggressor.AffectsPed(pedPtr));
        CHECK(S.getActiveTaskCalls == 2);
        S.activeTask = nullptr;
        CHECK(!noAggressor.AffectsPed(pedPtr));

        // Matrix position wins over the simple transform.
        char* matrix = fakeObj(0x100);
        at<float>(matrix, 0x30) = 4;
        at<float>(matrix, 0x34) = 5;
        at<float>(matrix, 0x38) = 6;
        at<void*>(aggressor, 0x18) = matrix;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.seenX == 4 && S.seenY == 5 && S.seenZ == 6);
        at<void*>(aggressor, 0x18) = nullptr;
        std::free(matrix);

        S.seeingRange = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        S.seeingRange = 1;
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        S.isAlive = 1;
        S.sameGroup = 1;
        CHECK(!ev.AffectsPed(pedPtr));
        S.sameGroup = 0;

        // Passenger with a driver present is not affected.
        char* vehicle = fakeObj();
        at<void*>(vehicle, 0x5A0) = aggressor; // driver (INFERENSI)
        at<void*>(ped, 0x708) = vehicle;
        at<uint8>(ped, 0x585) = 1;
        S.isPassenger = 1;
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(vehicle, 0x5A0) = nullptr; // no driver
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(vehicle, 0x5A0) = aggressor;
        S.isPassenger = 0;
        CHECK(ev.AffectsPed(pedPtr));
        at<uint8>(ped, 0x585) = 0;
        at<void*>(ped, 0x708) = nullptr;
        std::free(vehicle);

        // Cop ped: crime 22 reported against the player ped,
        // whoever the aggressor is (quirk).
        char* playerSentinel = fakeObj(0x10);
        S.findPlayerPedResult = playerSentinel;
        at<int32>(ped, 0x720) = 6;
        const int crimesBefore = S.reportCrimeCalls;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.reportCrimeCalls == crimesBefore + 1);
        CHECK(S.reportCrimeType == 22);
        CHECK(S.reportCrimeVictim == ped);
        CHECK(S.reportCrimeCriminal == playerSentinel);
        at<int32>(ped, 0x720) = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.reportCrimeCalls == crimesBefore + 1); // no more
        std::free(playerSentinel);
    }

    // ---- AddGunAimedAtEventToVehicleOccupants ----
    {
        char* intel1 = nullptr;
        char* passenger1 = fakePed(0, 0, 0, &intel1);
        char* intel2 = nullptr;
        char* passenger2 = fakePed(0, 0, 0, &intel2);
        char* driverIntel = nullptr;
        char* driver = fakePed(0, 0, 0, &driverIntel);
        char* vehicle = fakeObj();
        at<void*>(vehicle, 0x5A8) = passenger1;
        at<void*>(vehicle, 0x5B0) = nullptr; // null slot skipped
        at<void*>(vehicle, 0x5B8) = passenger2;
        at<uint8>(vehicle, 0x5EC) = 3;
        at<void*>(vehicle, 0x5A0) = driver;

        S.addCalls = 0;
        const int refsBefore = S.registerRef;
        const int cleanBefore = S.cleanUpRef;
        CEventGunAimedAt::AddGunAimedAtEventToVehicleOccupants(
            *reinterpret_cast<CVehicle*>(vehicle), aggressorPtr);
        CHECK(S.addCalls == 3); // passenger1, passenger2, driver
        CHECK(S.addGroups[0] == intel1 + 0xC8);
        CHECK(S.addGroups[1] == intel2 + 0xC8);
        CHECK(S.addGroups[2] == driverIntel + 0xC8);
        for (int i = 0; i < 3; ++i) {
            CHECK(S.addTypes[i] == 31);
            CHECK(S.addSources[i] == aggressor);
            CHECK(!S.addPersistent[i]);
        }
        // Each stack event registered and cleaned up its reference.
        CHECK(S.registerRef == refsBefore + 3);
        CHECK(S.cleanUpRef == cleanBefore + 3);

        // Count byte re-read after a non-null passenger (quirk):
        // shrinking it to 1 during Add stops the passenger loop,
        // but the driver still gets the event.
        S.addCalls = 0;
        S.vehicleCountByte = vehicle + 0x5EC;
        S.vehicleCountAfterAdd = 1;
        CEventGunAimedAt::AddGunAimedAtEventToVehicleOccupants(
            *reinterpret_cast<CVehicle*>(vehicle), aggressorPtr);
        CHECK(S.addCalls == 2); // passenger1 + driver
        CHECK(S.addGroups[0] == intel1 + 0xC8);
        CHECK(S.addGroups[1] == driverIntel + 0xC8);
        S.vehicleCountByte = nullptr;
        S.vehicleCountAfterAdd = -1;

        // No passengers, no driver, null aggressor: nothing added.
        at<uint8>(vehicle, 0x5EC) = 0;
        at<void*>(vehicle, 0x5A0) = nullptr;
        S.addCalls = 0;
        CEventGunAimedAt::AddGunAimedAtEventToVehicleOccupants(
            *reinterpret_cast<CVehicle*>(vehicle), nullptr);
        CHECK(S.addCalls == 0);

        // Driver only, null aggressor: event with null source,
        // no reference registration.
        at<void*>(vehicle, 0x5A0) = driver;
        S.addCalls = 0;
        const int refs2 = S.registerRef;
        CEventGunAimedAt::AddGunAimedAtEventToVehicleOccupants(
            *reinterpret_cast<CVehicle*>(vehicle), nullptr);
        CHECK(S.addCalls == 1);
        CHECK(S.addSources[0] == nullptr);
        CHECK(S.registerRef == refs2);

        std::free(passenger1);
        std::free(intel1);
        std::free(passenger2);
        std::free(intel2);
        std::free(driver);
        std::free(driverIntel);
        std::free(vehicle);
    }

    std::free(aggressor);
    std::free(aggressorIntel);
    std::free(ped);
    std::free(pedIntel);
    if (failures == 0)
        std::printf("test_event_gun_aimed_at: all checks passed\n");
    return failures ? 1 : 0;
}
