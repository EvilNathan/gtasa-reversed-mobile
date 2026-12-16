// Host test for CEventHealthLow (reversed, not verified).
#include "../source/game/Events/EventHealthLow.h"

#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventHealthLow itself: base
// vtables come from defining the base member functions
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
    int isAlive = 1, isAliveCalls = 0;
    const void* isAlivePed = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

// ---- weak stub: already reversed elsewhere -----------------------
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(
    const void* ped) {
    ++S.isAliveCalls;
    S.isAlivePed = ped;
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(S.isAlive));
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
    S.eventNewSize = size;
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
    char* ped = static_cast<char*>(std::calloc(1, 0x100));
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);

    // ---- ctor / accessors / layout ----
    {
        CEventHealthLow ev;
        CHECK(sizeof(CEventHealthLow) == 0x18);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 53);
        CHECK(ev.GetEventPriority() == 68);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited editable
        CHECK(!ev.IsCriminalEvent());    // inherited CEvent
        CHECK(ev.GetSourceEntity() == nullptr); // inherited
        // Virtual dispatch through the bases.
        const CEvent& base = ev;
        CHECK(base.GetEventType() == 53);
        CHECK(base.GetEventPriority() == 68);
        CHECK(base.GetLifeTime() == 0);
    }

    // ---- AffectsPed is exactly IsAlive (no health check) ----
    {
        CEventHealthLow ev;
        S.isAlive = 1;
        S.isAliveCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 1);
        CHECK(S.isAlivePed == ped);
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        // Bit-0 test, never normalised (quirk): 2 reads false,
        // 3 reads true.
        S.isAlive = 2;
        CHECK(!ev.AffectsPed(pedPtr));
        S.isAlive = 3;
        CHECK(ev.AffectsPed(pedPtr));
        S.isAlive = 1;
    }

    // ---- CloneEditable resets every field (quirk) ----
    {
        CEventHealthLow ev;
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        S.eventNewCalls = 0;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.eventNewSize == 0x18);
        CEventHealthLow* c = static_cast<CEventHealthLow*>(clone);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        CHECK(c->m_bWitnessedFirstHand && c->m_iTaskType == 200 &&
              c->m_iFacialTaskType == -1);
        CHECK(c->GetEventType() == 53);
        CHECK(c->GetEventPriority() == 68);
        S.eventDeleteCalls = 0;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- Inherited Clone copies the editable fields back ----
    {
        CEventHealthLow ev;
        ev.m_iAccumulatedTime = 99;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CEventHealthLow* c = static_cast<CEventHealthLow*>(clone);
        CHECK(c->m_iAccumulatedTime == 0); // still reset
        CHECK(!c->m_bWitnessedFirstHand && c->m_iTaskType == 7 &&
              c->m_iFacialTaskType == 8);
        S.eventDeleteCalls = 0;
        delete clone;
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(ped);
    if (failures == 0)
        std::printf("test_event_health_low: all checks passed\n");
    return failures ? 1 : 0;
}
