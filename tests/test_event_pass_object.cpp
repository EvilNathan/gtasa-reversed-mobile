// Host test for CEventPassObject (reversed, not verified).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventPassObject.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external this class uses is already reversed elsewhere
// (CEntity Register/CleanUpOldReference, CPed IsAlive, the
// CEvent base), so all stubs are weak (attribute in front of
// the out-of-line definition) and the real definitions win
// when linked together. No libc/libm/std::/global new/delete
// stubs, and no vtable/typeinfo stubs for CEventPassObject
// itself: the base vtable comes from defining the base
// members below.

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
    void* registerArg = nullptr;
    void** registerSlot = nullptr;
    void* cleanUpArg = nullptr;
    void** cleanUpSlot = nullptr;
    bool isAliveVal = true;
    int isAliveCalls = 0;
    const void* isAliveArg = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* e,
                                                          void* slot) {
    ++S.registerRef;
    S.registerArg = e;
    S.registerSlot = static_cast<void**>(slot);
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* e,
                                                         void* slot) {
    ++S.cleanUpRef;
    S.cleanUpArg = e;
    S.cleanUpSlot = static_cast<void**>(slot);
    return nullptr;
}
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
__attribute__((weak)) bool CEvent::IsValid(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

int main() {
    char pedStorage[0x40] = {};
    char otherStorage[0x40] = {};
    auto* ped = reinterpret_cast<CPed*>(pedStorage);
    auto* other = reinterpret_cast<CPed*>(otherStorage);

    // Ctor / getters / dtor; m_isPasser stored verbatim.
    {
        S = State();
        CEventPassObject event(ped, 0xAB);
        CHECK(event.m_pPed == ped);
        CHECK(event.m_isPasser == 0xAB);
        CHECK(event.m_iAccumulatedTime == 0 && !event.m_bIsPersistent);
        CHECK(S.registerRef == 1 && S.registerArg == pedStorage &&
              S.registerSlot ==
                  reinterpret_cast<void**>(&event.m_pPed));
        CHECK(event.GetEventType() == 89);
        CHECK(event.GetEventPriority() == 11);
        CHECK(event.GetLifeTime() == 0);
        // Inherited base behaviour (vtable slots 7..14, 16).
        CHECK(!event.HasEditableResponse());
        CHECK(event.GetSourceEntity() == nullptr); // not m_pPed
        CHECK(!event.IsCriminalEvent());
        CHECK(!event.CanBeInterruptedBySameEvent());
        CHECK(event.AffectsPedGroup(nullptr));
    }
    CHECK(S.cleanUpRef == 1 && S.cleanUpArg == pedStorage);

    // Null ped: no register, no cleanup.
    {
        S = State();
        CEventPassObject event(nullptr, 1);
        CHECK(event.m_pPed == nullptr && event.m_isPasser == 1);
        CHECK(S.registerRef == 0);
    }
    CHECK(S.cleanUpRef == 0);

    // AffectsPed: always true, ped never inspected (quirk).
    {
        S = State();
        S.isAliveVal = false;
        CEventPassObject event(ped, 0);
        CHECK(event.AffectsPed(ped));
        CHECK(event.AffectsPed(other));
        CHECK(event.AffectsPed(nullptr));
        CHECK(S.isAliveCalls == 0);
    }

    // IsValid(ped) is exactly ped->IsAlive(): m_pPed,
    // persistent and lifetime are ignored (quirk).
    {
        S = State();
        CEventPassObject event(ped, 0);
        event.m_iAccumulatedTime = 9999; // long past lifetime 0
        event.m_bIsPersistent = false;
        S.isAliveVal = true;
        CHECK(event.IsValid(other));
        CHECK(S.isAliveCalls == 1 && S.isAliveArg == otherStorage);
        S.isAliveVal = false;
        CHECK(!event.IsValid(other));
        event.m_bIsPersistent = true; // still ignored with a ped
        CHECK(!event.IsValid(other));
        CHECK(S.isAliveCalls == 3);
    }

    // IsValid(nullptr): base rule, lifetime 0.
    {
        S = State();
        CEventPassObject event(ped, 0);
        CHECK(event.IsValid(nullptr)); // accumulated 0 <= 0
        event.m_iAccumulatedTime = 1;
        CHECK(!event.IsValid(nullptr));
        event.m_iAccumulatedTime = -5;
        CHECK(event.IsValid(nullptr));
        event.m_iAccumulatedTime = 9999;
        event.m_bIsPersistent = true;
        CHECK(event.IsValid(nullptr));
        CHECK(S.isAliveCalls == 0); // ped path never taken
    }

    // Clone resets base fields, copies m_pPed/m_isPasser raw,
    // registers a fresh reference; delete cleans up once.
    {
        S = State();
        CEventPassObject event(ped, 0xAB);
        event.m_iAccumulatedTime = 99;
        event.m_bIsPersistent = true;
        S.registerRef = 0;
        auto* clone =
            static_cast<CEventPassObject*>(event.Clone());
        CHECK(clone != nullptr && clone != &event);
        CHECK(clone->m_pPed == ped && clone->m_isPasser == 0xAB);
        CHECK(clone->m_iAccumulatedTime == 0 &&
              !clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 89);
        CHECK(S.registerRef == 1 && S.registerArg == pedStorage &&
              S.registerSlot ==
                  reinterpret_cast<void**>(&clone->m_pPed));
        CHECK(S.eventNewCalls == 1);
        delete clone;
        CHECK(S.cleanUpRef == 1 && S.eventDeleteCalls == 1);
    }

    // Clone of a null-ped event: no register/cleanup.
    {
        S = State();
        CEventPassObject event(nullptr, 0);
        auto* clone =
            static_cast<CEventPassObject*>(event.Clone());
        CHECK(clone->m_pPed == nullptr && clone->m_isPasser == 0);
        CHECK(S.registerRef == 0);
        delete clone;
        CHECK(S.cleanUpRef == 0 && S.eventDeleteCalls == 1);
    }

    if (failures == 0)
        std::printf("test_event_pass_object: OK\n");
    return failures ? 1 : 0;
}
