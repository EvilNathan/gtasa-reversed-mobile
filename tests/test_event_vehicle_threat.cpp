// Host test for CEventVehicleThreat (reversed, not verified).
#include "../source/game/Events/EventVehicleThreat.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventVehicleThreat itself: base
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
    const void* registerRefThis = nullptr;
    const void* registerRefAddr = nullptr;
    const void* cleanUpRefThis = nullptr;
    const void* cleanUpRefAddr = nullptr;
    int isAlive = 1, isAliveCalls = 0;
    const void* isAlivePed = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* ref) {
    ++S.registerRef;
    S.registerRefThis = self;
    S.registerRefAddr = ref;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void* ref) {
    ++S.cleanUpRef;
    S.cleanUpRefThis = self;
    S.cleanUpRefAddr = ref;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    S.isAlivePed = ped;
    return asBool(S.isAlive);
}

// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone.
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
    CEventEditableResponse* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    return clone;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}

int main() {
    char* vehicle = static_cast<char*>(std::calloc(1, 0x100));
    char* ped = static_cast<char*>(std::calloc(1, 0x100));
    CVehicle* vehiclePtr = reinterpret_cast<CVehicle*>(vehicle);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);

    // ---- ctor / dtor / accessors ----
    {
        CEventVehicleThreat ev(vehiclePtr);
        CHECK(S.registerRef == 1);
        CHECK(S.registerRefThis == vehicle);
        CHECK(S.registerRefAddr == &ev.m_pThreatVehicle);
        CHECK(ev.m_pThreatVehicle == vehiclePtr);
        CHECK(ev.GetThreatVehicle() == vehiclePtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 30);
        CHECK(ev.GetEventPriority() == 19);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited
        CHECK(ev.GetSourceEntity() == nullptr); // inherited
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.cleanUpRefThis == vehicle);
    {
        CEventVehicleThreat ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null vehicle
        CHECK(ev.GetThreatVehicle() == nullptr);
        // Quirk: null vehicle still affects a live ped —
        // AffectsPed is just CPed::IsAlive.
        S.isAlive = 1;
        S.isAliveCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 1);
        CHECK(S.isAlivePed == ped);
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        // Result returned untested: any nonzero counts (no
        // bit-0 test as in CEventSexyVehicle).
        S.isAlive = 2;
        CHECK(ev.AffectsPed(pedPtr));
        S.isAlive = 1;
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null vehicle

    // ---- AffectsPed ignores the vehicle entirely ----
    {
        CEventVehicleThreat ev(vehiclePtr);
        S.isAlive = 1;
        CHECK(ev.AffectsPed(pedPtr));
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        S.isAlive = 1;
    }

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventVehicleThreat ev(vehiclePtr);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventVehicleThreat* c =
            static_cast<CEventVehicleThreat*>(clone);
        CHECK(c->m_pThreatVehicle == vehiclePtr);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        CHECK(c->GetEventType() == 30);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // virtual dtor + pool delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- Clone (inherited) copies editable fields back ----
    {
        CEventVehicleThreat ev(nullptr);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CEventVehicleThreat* c =
            static_cast<CEventVehicleThreat*>(clone);
        CHECK(c->m_pThreatVehicle == nullptr);
        CHECK(c->m_iTaskType == 7 && c->m_iFacialTaskType == 8);
        CHECK(!c->m_bWitnessedFirstHand);
        delete clone;
    }

    std::free(vehicle);
    std::free(ped);
    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
