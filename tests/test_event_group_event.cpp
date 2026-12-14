// Host test for CEventGroupEvent (reversed, not verified).
#include "../source/game/Events/EventGroupEvent.h"

#include <cstdio>
#include <cstdlib>
#include <initializer_list>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together. No libc/libm/std::/global new/delete
// stubs, and no vtable/typeinfo stubs for CEventGroupEvent
// itself: the base vtable comes from defining the base members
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
    void* registerThis = nullptr;
    void* registerSlot = nullptr;
    void* cleanUpThis = nullptr;
    void* cleanUpSlot = nullptr;
    int isMemberCalls = 0;
    const void* isMemberThis = nullptr;
    const void* isMemberPed = nullptr;
    int isMemberResult = 0;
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
                                                          void* slot) {
    ++S.registerRef;
    S.registerThis = self;
    S.registerSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void* slot) {
    ++S.cleanUpRef;
    S.cleanUpThis = self;
    S.cleanUpSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_member(const void*,
                                                       const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_member(const void* self,
                                                       const void* ped) {
    ++S.isMemberCalls;
    S.isMemberThis = self;
    S.isMemberPed = ped;
    return asBool(S.isMemberResult);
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

// ---- fake inner event ---------------------------------------------
struct FakeEvent : CEvent {
    int32 type;
    int32 priority;
    static int alive;
    static int cloneCalls;
    static int takesCalls;
    FakeEvent(int32 t, int32 p = 0) : type(t), priority(p) { ++alive; }
    ~FakeEvent() override { --alive; }
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override {
        ++cloneCalls;
        return new FakeEvent(type, priority);
    }
    bool TakesPriorityOver(const CEvent& other) const override {
        ++takesCalls;
        return priority >= other.GetEventPriority();
    }
};
int FakeEvent::alive = 0;
int FakeEvent::cloneCalls = 0;
int FakeEvent::takesCalls = 0;

static CPed* fakePed() {
    return reinterpret_cast<CPed*>(std::calloc(1, 0x100));
}

int main() {
    CPed* ped = fakePed();

    // Ctor / getters / dtor deletes the owned inner event.
    {
        S = State{};
        FakeEvent::alive = 0;
        CEventGroupEvent e(ped, new FakeEvent(15));
        CHECK(e.m_pDistressedPed == ped);
        CHECK(e.m_pEvent && e.m_pEvent->GetEventType() == 15);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(S.registerRef == 1 && S.registerThis == ped);
        CHECK(S.registerSlot == &e.m_pDistressedPed);
        CHECK(e.GetEventType() == 47);
        CHECK(e.GetEventPriority() == 41);
        CHECK(e.GetLifeTime() == 0);
        CHECK(e.GetLocalSoundLevel() == 100.0f);
        CHECK(!e.AffectsPed(ped)); // always false (quirk)
        CHECK(!e.AffectsPed(nullptr));
        CHECK(FakeEvent::alive == 1);
    }
    CHECK(S.cleanUpRef == 1 && S.cleanUpThis == ped);
    CHECK(FakeEvent::alive == 0); // inner deleted by dtor
    CHECK(S.eventDeleteCalls == 1);

    // Null ped and null inner event are tolerated.
    {
        S = State{};
        CEventGroupEvent e(nullptr, nullptr);
        CHECK(!e.m_pDistressedPed && !e.m_pEvent);
        CHECK(S.registerRef == 0);
    }
    CHECK(S.cleanUpRef == 0);

    // AffectsPedGroup forwards to membership at group+0x10.
    {
        S = State{};
        char* group = static_cast<char*>(std::calloc(1, 0x100));
        CEventGroupEvent e(ped, new FakeEvent(15));
        S.isMemberResult = 1;
        CHECK(e.AffectsPedGroup(reinterpret_cast<CPedGroup*>(group)));
        CHECK(S.isMemberCalls == 1);
        CHECK(S.isMemberThis == group + 0x10);
        CHECK(S.isMemberPed == ped);
        S.isMemberResult = 0;
        CHECK(!e.AffectsPedGroup(reinterpret_cast<CPedGroup*>(group)));
        std::free(group);
    }

    // Clone: pool allocation, inner cloned, base fields reset,
    // distressed ped re-registered.
    {
        S = State{};
        FakeEvent::alive = 0;
        FakeEvent::cloneCalls = 0;
        CEventGroupEvent e(ped, new FakeEvent(54, 9));
        e.m_iAccumulatedTime = 99;
        e.m_bIsPersistent = true;
        CEvent* clone = e.Clone();
        CHECK(clone && clone != &e);
        CHECK(S.eventNewCalls == 3); // original inner + clone alloc
                                     // + cloned inner
        CHECK(FakeEvent::cloneCalls == 1);
        CHECK(S.registerRef == 2); // ctor + clone ctor
        auto* c = static_cast<CEventGroupEvent*>(clone);
        CHECK(c->m_pDistressedPed == ped);
        CHECK(c->m_pEvent && c->m_pEvent != e.m_pEvent);
        CHECK(c->m_pEvent->GetEventType() == 54);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        delete clone;
        CHECK(S.cleanUpRef == 1);
        CHECK(FakeEvent::alive == 1); // only the original inner
    }

    // BaseEventTakesPriorityOverBaseEvent truth table. Special
    // inner types {7,54,55,57,71,76,77}; neither special delegates
    // to inner TakesPriorityOver (priority compare here).
    {
        auto result = [](int32 thisType, int32 otherType,
                         int32 thisPrio = 0, int32 otherPrio = 0) {
            CEventGroupEvent a(nullptr, new FakeEvent(thisType, thisPrio));
            CEventGroupEvent b(nullptr,
                               new FakeEvent(otherType, otherPrio));
            FakeEvent::takesCalls = 0;
            bool r = a.BaseEventTakesPriorityOverBaseEvent(b);
            return r;
        };
        // This special, other not: true, no delegation.
        for (int32 t : {7, 54, 55, 57, 71, 76, 77}) {
            CHECK(result(t, 15));
            CHECK(FakeEvent::takesCalls == 0);
        }
        // Other special, this not: false, no delegation.
        for (int32 t : {7, 54, 55, 57, 71, 76, 77}) {
            CHECK(!result(15, t));
            CHECK(FakeEvent::takesCalls == 0);
        }
        // Both special: true.
        CHECK(result(7, 54));
        CHECK(result(77, 7));
        CHECK(FakeEvent::takesCalls == 0);
        // Neither special: delegate (priority decides here).
        CHECK(result(15, 16, 10, 5));
        CHECK(FakeEvent::takesCalls == 1);
        CHECK(!result(15, 16, 5, 10));
        CHECK(FakeEvent::takesCalls == 1);
        // Mask boundaries just outside the special set delegate.
        for (int32 t : {6, 8, 53, 56, 58, 70, 72, 75, 78}) {
            CHECK(result(t, 15, 10, 5));
            CHECK(FakeEvent::takesCalls == 1);
            CHECK(!result(15, t, 5, 10));
            CHECK(FakeEvent::takesCalls == 1);
        }
    }

    if (failures == 0)
        std::printf("test_event_group_event: all checks passed\n");
    return failures ? 1 : 0;
}
