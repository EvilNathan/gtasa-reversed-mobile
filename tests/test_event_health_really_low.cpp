// Host test for CEventHealthReallyLow (reversed, not verified).
#include "../source/game/Events/EventHealthReallyLow.h"

#undef NDEBUG
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere
// (CPed::IsAlive in Peds/Ped.cpp, CEvent in Events/Event.cpp,
// CEventEditableResponse in Events/EventEditableResponse.cpp),
// so all stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs: the base vtables come from defining
// the base member functions below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    uintptr_t isAliveWord = 1;
    int isAliveCalls = 0;
    const void* isAlivePed = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

// ---- weak stub: already reversed elsewhere -----------------------
// Returns a raw word so the bit-0 passthrough quirk is testable.
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(
    const void* ped) {
    ++S.isAliveCalls;
    S.isAlivePed = ped;
    return reinterpret_cast<void*>(S.isAliveWord);
}

// ---- weak base definitions: reversed in Event.cpp /
// EventEditableResponse.cpp, mirrored here so this test links
// standalone ------------------------------------------------------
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
    auto* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    return clone;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}

int main() {
    char pedStorage[0x40] = {};
    CPed* ped = reinterpret_cast<CPed*>(pedStorage);

    // ---- ctor / accessors / layout ----
    {
        CEventHealthReallyLow ev;
        CHECK(sizeof(CEventHealthReallyLow) == 0x18);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand);
        CHECK(ev.m_iTaskType == 200 && ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 52);
        CHECK(ev.GetEventPriority() == 69);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited editable base
        CHECK(!ev.CanBeInterruptedBySameEvent()); // inherited
    }

    // ---- AffectsPed: exactly IsAlive(ped), bit 0 only ----
    {
        CEventHealthReallyLow ev;
        S.isAliveCalls = 0;
        S.isAliveWord = 1;
        CHECK(ev.AffectsPed(ped));
        CHECK(S.isAliveCalls == 1 && S.isAlivePed == ped);
        S.isAliveWord = 0;
        CHECK(!ev.AffectsPed(ped));
        // Raw word passthrough: bit 0 decides, higher bits do not.
        S.isAliveWord = 2;
        CHECK(!ev.AffectsPed(ped));
        S.isAliveWord = 3;
        CHECK(ev.AffectsPed(ped));
        // ped is passed unchecked, nullptr included (stub does
        // not dereference it).
        S.isAliveWord = 1;
        CHECK(ev.AffectsPed(nullptr));
        CHECK(S.isAlivePed == nullptr);
    }

    // ---- CloneEditable resets everything (quirk) ----
    {
        CEventHealthReallyLow ev;
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iTaskType = 1234;
        ev.m_iFacialTaskType = 56;
        S.eventNewCalls = 0;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.eventNewSize == 0x18);
        auto* editable = static_cast<CEventEditableResponse*>(clone);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(editable->m_bWitnessedFirstHand);
        CHECK(editable->m_iTaskType == 200);
        CHECK(editable->m_iFacialTaskType == -1);
        CHECK(clone->GetEventType() == 52);
        CHECK(clone->GetEventPriority() == 69);
        S.eventDeleteCalls = 0;
        delete clone; // virtual dtor + pool delete
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- inherited Clone copies editable fields back over ----
    {
        CEventHealthReallyLow ev;
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iTaskType = 1234;
        ev.m_iFacialTaskType = 56;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        auto* editable = static_cast<CEventEditableResponse*>(clone);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(!editable->m_bWitnessedFirstHand);
        CHECK(editable->m_iTaskType == 1234);
        CHECK(editable->m_iFacialTaskType == 56);
        S.eventDeleteCalls = 0;
        delete clone;
        CHECK(S.eventDeleteCalls == 1);
    }

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
