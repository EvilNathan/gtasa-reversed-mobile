// Host test for CEventSignalAtPed::IsValid (reversed, not
// verified; the class's only ledger function).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventSignalAtPed.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Externals already reversed elsewhere (CPed::IsAlive, the
// CEvent base) get weak stubs, attribute in front of the
// out-of-line definition, so the real definitions win when
// linked together. The class's own DWARF-declared ctor/dtor/
// other virtuals have no symbols in the locked build (BELUM
// TERBUKTI), so they get strong inert test-only definitions
// below purely to instantiate the class; their values are
// NOT original behaviour and are not asserted as such
// (GetLifeTime is test-controlled to prove the virtual
// dispatch in IsValid(nullptr)). No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs, and no vptr asserts.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    bool isAliveVal = true;
    int isAliveCalls = 0;
    const void* isAliveArg = nullptr;
    int32 lifeTime = 0;
    int lifeTimeCalls = 0;
};
static State S;

// ---- weak stub: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) bool stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    S.isAliveArg = ped;
    return S.isAliveVal;
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together. Field values mimic the reversed original.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
// Class-specific reversed operator delete (Events/Event.cpp),
// needed by the deleting destructors; not a global stub.
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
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
__attribute__((weak)) bool CEvent::IsValid(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// ---- strong inert definitions: NOT reversed, test-only ----------
CEventSignalAtPed::CEventSignalAtPed(CPed* pPed, int32 initialPause,
                                     uint8 playAnimAtEnd)
    : m_pPed(pPed),
      m_initialPause(initialPause),
      m_playAnimAtEnd(playAnimAtEnd) {}
CEventSignalAtPed::~CEventSignalAtPed() = default;
int32 CEventSignalAtPed::GetEventType() const { return -1; }
int32 CEventSignalAtPed::GetEventPriority() const { return 0; }
int32 CEventSignalAtPed::GetLifeTime() const {
    ++S.lifeTimeCalls;
    return S.lifeTime;
}
CEvent* CEventSignalAtPed::Clone() const { return nullptr; }
bool CEventSignalAtPed::AffectsPed(CPed*) const { return false; }

int main() {
    char pedStorage[0x40] = {};
    char otherStorage[0x40] = {};
    auto* ped = reinterpret_cast<CPed*>(pedStorage);
    auto* other = reinterpret_cast<CPed*>(otherStorage);

    // Layout fields are stored as laid out (test ctor only;
    // original ctor body is BELUM TERBUKTI).
    {
        S = State();
        CEventSignalAtPed event(ped, -1, 0xAB);
        CHECK(event.m_pPed == ped);
        CHECK(event.m_initialPause == -1);
        CHECK(event.m_playAnimAtEnd == 0xAB); // raw uint8
        CHECK(event.m_iAccumulatedTime == 0 && !event.m_bIsPersistent);
    }

    // IsValid(ped) is exactly ped->IsAlive() on the argument:
    // m_pPed, persistent and lifetime are ignored (quirk).
    {
        S = State();
        CEventSignalAtPed event(ped, 0, 0);
        event.m_iAccumulatedTime = 9999; // long past any lifetime
        event.m_bIsPersistent = false;
        S.lifeTime = 0;
        S.isAliveVal = true;
        CHECK(event.IsValid(other));
        CHECK(S.isAliveCalls == 1 && S.isAliveArg == otherStorage);
        S.isAliveVal = false;
        CHECK(!event.IsValid(other));
        event.m_bIsPersistent = true; // still ignored with a ped
        CHECK(!event.IsValid(other));
        CHECK(S.isAliveCalls == 3);
        CHECK(S.lifeTimeCalls == 0); // lifetime never consulted
    }

    // IsValid(nullptr): base rule, GetLifeTime dispatched
    // virtually (test-controlled here; original value BELUM
    // TERBUKTI), signed <= comparison.
    {
        S = State();
        S.lifeTime = 100;
        CEventSignalAtPed event(ped, 0, 0);
        CHECK(event.IsValid(nullptr)); // 0 <= 100
        event.m_iAccumulatedTime = 100;
        CHECK(event.IsValid(nullptr)); // boundary, <=
        event.m_iAccumulatedTime = 101;
        CHECK(!event.IsValid(nullptr));
        event.m_iAccumulatedTime = -5;
        CHECK(event.IsValid(nullptr));
        S.lifeTime = -10; // signed, not unsigned, comparison
        CHECK(!event.IsValid(nullptr)); // -5 > -10
        event.m_iAccumulatedTime = 9999;
        event.m_bIsPersistent = true; // short-circuits
        const int callsBefore = S.lifeTimeCalls;
        CHECK(event.IsValid(nullptr));
        CHECK(S.lifeTimeCalls == callsBefore);
        CHECK(S.isAliveCalls == 0); // ped path never taken
    }

    if (failures == 0)
        std::printf("test_event_signal_at_ped: OK\n");
    return failures ? 1 : 0;
}
