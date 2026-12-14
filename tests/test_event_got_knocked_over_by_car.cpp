// Host test for CEventGotKnockedOverByCar (reversed, not
// verified).
#undef NDEBUG
#include "../source/game/Events/EventGotKnockedOverByCar.h"

#include <cstdio>
#include <cstdlib>

// Symbols already reversed elsewhere get weak stubs (attribute
// in front of the out-of-line definition) so the real
// definitions win when linked together. Every external this TU
// needs is already reversed, so no strong stubs are needed. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventGotKnockedOverByCar itself:
// base vtables come from defining the base member functions
// below.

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
    void* registerSelf = nullptr;
    void** registerSlot = nullptr;
    int isAlive = 1, isPlayer = 0;
    int isAliveCalls = 0, isPlayerCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void** slot) {
    ++S.registerRef;
    S.registerSelf = self;
    S.registerSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void**) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void*) {
    ++S.isAliveCalls;
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(const void*) {
    ++S.isPlayerCalls;
    return asBool(S.isPlayer);
}

// CEvent / CEventEditableResponse are reversed in Events/Event.cpp
// and Events/EventEditableResponse.cpp: weak definitions here so
// this test links standalone, real ones win when linked together.
// Field values and Clone behaviour mimic the originals (TERAMATI).
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const {
    return 0;
}
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const {
    return false;
}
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
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::
    ~CEventEditableResponse() = default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    auto* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    return clone;
}
__attribute__((weak)) bool CEventEditableResponse::
    HasEditableResponse() const {
    return true;
}

// ---- fake objects -------------------------------------------------
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}

int main() {
    char* vehicle = fakeObj();
    char* driver = fakeObj(0x10);
    char* ped = fakeObj();
    CVehicle* vehiclePtr = reinterpret_cast<CVehicle*>(vehicle);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    at<void*>(vehicle, 0x5A0) = driver; // driver (INFERENSI)

    // ---- ctor / dtor / accessors ----
    {
        CEventGotKnockedOverByCar ev(vehiclePtr);
        CHECK(S.registerRef == 1);
        CHECK(S.registerSelf == vehicle);
        CHECK(S.registerSlot ==
              reinterpret_cast<void**>(&ev.m_pVehicle));
        CHECK(ev.m_pVehicle == vehiclePtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 43);
        CHECK(ev.GetEventPriority() == 37);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.GetLocalSoundLevel() == 55.0f);
        // Source entity is the driver, not the vehicle (quirk).
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(driver));
        at<void*>(vehicle, 0x5A0) = nullptr;
        CHECK(ev.GetSourceEntity() == nullptr); // null driver as-is
        at<void*>(vehicle, 0x5A0) = driver;
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventGotKnockedOverByCar ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null vehicle
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(!ev.AffectsPed(pedPtr));
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null vehicle

    // ---- AffectsPed: vehicle, then IsPlayer, then IsAlive ----
    {
        CEventGotKnockedOverByCar ev(vehiclePtr);
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.isPlayerCalls == 1 && S.isAliveCalls == 1);

        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        S.isAlive = 1;

        // Player ped: false, IsAlive not called (quirk).
        S.isPlayer = 1;
        S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 0);
        S.isPlayer = 0;
    }
    {
        // No vehicle: false before either ped query (quirk).
        CEventGotKnockedOverByCar ev(nullptr);
        S.isPlayerCalls = S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isPlayerCalls == 0 && S.isAliveCalls == 0);
    }

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventGotKnockedOverByCar ev(vehiclePtr);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        auto* c = static_cast<CEventGotKnockedOverByCar*>(clone);
        CHECK(c->m_pVehicle == vehiclePtr);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand && c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- inherited Clone copies editable fields over the reset ----
    {
        CEventGotKnockedOverByCar ev(vehiclePtr);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        auto* c = static_cast<CEventGotKnockedOverByCar*>(clone);
        CHECK(c->m_pVehicle == vehiclePtr);
        CHECK(c->m_iTaskType == 7 && c->m_iFacialTaskType == 8);
        CHECK(!c->m_bWitnessedFirstHand);
        delete clone;
    }

    std::free(vehicle);
    std::free(driver);
    std::free(ped);
    if (failures == 0)
        std::printf(
            "test_event_got_knocked_over_by_car: all checks passed\n");
    return failures ? 1 : 0;
}
