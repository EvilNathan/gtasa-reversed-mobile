// Host test for CEventPedToChase (reversed, not verified).
#include "../source/game/Events/EventPedToChase.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>

// Every external used by EventPedToChase.cpp is already
// reversed elsewhere (CEntity reference bookkeeping,
// CPed::IsAlive, CEvent), so all stubs here are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventPedToChase itself: the base
// vtable comes from defining the base member functions below.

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
    void* lastRegisterThis = nullptr;
    void* lastRegisterSlot = nullptr;
    void* lastCleanUpThis = nullptr;
    void* lastCleanUpSlot = nullptr;
    int isAliveCalls = 0;
    const void* lastIsAlivePed = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// Fake ped: raw IsAlive result stored at +0x600.
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakePed(bool alive) {
    char* p = static_cast<char*>(std::calloc(1, 0x1000));
    at<int>(p, 0x600) = alive ? 1 : 0;
    return p;
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* slot) {
    ++S.registerRef;
    S.lastRegisterThis = self;
    S.lastRegisterSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void* slot) {
    ++S.cleanUpRef;
    S.lastCleanUpThis = self;
    S.lastCleanUpSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) bool stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    S.lastIsAlivePed = ped;
    return at<int>(const_cast<void*>(ped), 0x600) != 0;
}

// CEvent is reversed in Events/Event.cpp: weak definitions here
// so this test links standalone, real ones win when linked
// together.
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

int main() {
    char* chased = fakePed(true);
    char* alive = fakePed(true);
    char* dead = fakePed(false);
    CPed* chasedPtr = reinterpret_cast<CPed*>(chased);
    CPed* alivePtr = reinterpret_cast<CPed*>(alive);
    CPed* deadPtr = reinterpret_cast<CPed*>(dead);

    // ---- ctor / dtor / accessors ----
    {
        CEventPedToChase ev(chasedPtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterThis == chased);
        CHECK(S.lastRegisterSlot == &ev.m_pPedToChase);
        CHECK(ev.m_pPedToChase == chasedPtr);
        CHECK(ev.GetPedToChase() == chasedPtr);
        // GetSourceEntity not overridden: nullptr quirk.
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 25);
        CHECK(ev.GetEventPriority() == 1);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(!ev.HasEditableResponse()); // inherited slot

        // ---- AffectsPed: IsAlive(ped) only, this ignored ----
        CHECK(ev.AffectsPed(alivePtr));
        CHECK(S.lastIsAlivePed == alive);
        CHECK(!ev.AffectsPed(deadPtr));
        CHECK(S.lastIsAlivePed == dead);
        // The chased ped itself is affected too (quirk).
        CHECK(ev.AffectsPed(chasedPtr));
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.lastCleanUpThis == chased);
    {
        CEventPedToChase ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null
        CHECK(ev.GetPedToChase() == nullptr);
        // Null member changes nothing (quirk).
        CHECK(ev.AffectsPed(alivePtr));
        CHECK(!ev.AffectsPed(deadPtr));
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null

    // ---- Clone resets base fields, registers afresh ----
    {
        CEventPedToChase ev(chasedPtr);
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        const int newsBefore = S.eventNewCalls;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == newsBefore + 1);
        CHECK(S.registerRef == refsBefore + 1);
        CHECK(S.lastRegisterThis == chased);
        CEventPedToChase* typed =
            static_cast<CEventPedToChase*>(clone);
        CHECK(typed->m_pPedToChase == chasedPtr);
        CHECK(typed->m_iAccumulatedTime == 0);
        CHECK(!typed->m_bIsPersistent);
        CHECK(typed->GetEventType() == 25);
        const int cleanBefore = S.cleanUpRef;
        const int deletesBefore = S.eventDeleteCalls;
        delete clone;
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == deletesBefore + 1);
    }
    {
        CEventPedToChase ev(nullptr);
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.registerRef == refsBefore); // null: no register
        CHECK(static_cast<CEventPedToChase*>(clone)->m_pPedToChase ==
              nullptr);
        delete clone;
    }

    std::free(chased);
    std::free(alive);
    std::free(dead);
    if (failures == 0)
        std::printf("test_event_ped_to_chase: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
