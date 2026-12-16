// Host test for CEventPedToFlee (reversed, not verified).
#include "../source/game/Events/EventPedToFlee.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external used by EventPedToFlee.cpp is already
// reversed elsewhere (CEntity reference bookkeeping,
// CPed::IsAlive, CEvent), so all stubs here are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. Note
// tests/collision_stubs.cpp also has weak inert stubs for
// this class's own ctor/dtor (integration conflict, see
// header). No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventPedToFlee itself: the
// base vtable comes from defining the base member functions
// below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* lastRegisterThis = nullptr;
    void* lastRegisterSlot = nullptr;
    void* lastCleanUpSlot = nullptr;
    int isAliveCalls = 0;
    const void* lastIsAlivePed = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// Fake ped: raw IsAlive result (bool) at +0x600.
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
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*,
                                                         void* slot) {
    ++S.cleanUpRef;
    S.lastCleanUpSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    S.lastIsAlivePed = ped;
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(at<int>(const_cast<void*>(ped), 0x600)));
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together. Pure-virtual slots of CEvent itself
// (GetEventType/GetEventPriority/GetLifeTime/Clone) get weak
// bodies too so the base vtable can be emitted.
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
    char* fleeing = fakePed(true);
    char* alive = fakePed(true);
    char* dead = fakePed(false);
    CPed* fleeingPtr = reinterpret_cast<CPed*>(fleeing);
    CPed* alivePtr = reinterpret_cast<CPed*>(alive);
    CPed* deadPtr = reinterpret_cast<CPed*>(dead);

    // ---- ctor / dtor / accessors ----
    {
        CEventPedToFlee ev(fleeingPtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterThis == fleeing);
        CHECK(S.lastRegisterSlot == &ev.m_pPedToFlee);
        CHECK(ev.m_pPedToFlee == fleeingPtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 26);
        CHECK(ev.GetEventPriority() == 2);
        CHECK(ev.GetLifeTime() == 0);
        // Not overridden: inherited CEvent body (quirk).
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(!ev.HasEditableResponse());
        // Virtual dispatch through the base.
        CEvent* base = &ev;
        CHECK(base->GetEventType() == 26);
        CHECK(base->AffectsPed(alivePtr));
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventPedToFlee ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null
        CHECK(ev.m_pPedToFlee == nullptr);
        CHECK(ev.GetSourceEntity() == nullptr);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null

    // ---- AffectsPed: bare IsAlive of the argument (quirk) ----
    {
        CEventPedToFlee ev(fleeingPtr);
        const int callsBefore = S.isAliveCalls;
        CHECK(ev.AffectsPed(alivePtr));
        CHECK(S.lastIsAlivePed == alive);
        CHECK(!ev.AffectsPed(deadPtr));
        CHECK(S.lastIsAlivePed == dead);
        // Even the fleeing ped itself, and a null-m_pPedToFlee
        // event, only consult the argument's aliveness.
        CHECK(ev.AffectsPed(fleeingPtr));
        CHECK(S.isAliveCalls == callsBefore + 3);
        CEventPedToFlee evNull(nullptr);
        CHECK(evNull.AffectsPed(alivePtr));
        CHECK(!evNull.AffectsPed(deadPtr));
    }

    // ---- Clone resets base fields (quirk) ----
    {
        CEventPedToFlee ev(fleeingPtr);
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        const int newBefore = S.eventNewCalls;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == newBefore + 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventPedToFlee* c = static_cast<CEventPedToFlee*>(clone);
        CHECK(c->GetEventType() == 26);
        CHECK(c->GetEventPriority() == 2);
        CHECK(c->m_pPedToFlee == fleeingPtr);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        CHECK(c->AffectsPed(alivePtr));
        const int cleanBefore = S.cleanUpRef;
        const int delBefore = S.eventDeleteCalls;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == delBefore + 1);
    }
    // Clone of a null-ped event registers nothing.
    {
        CEventPedToFlee ev(nullptr);
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.registerRef == refsBefore);
        delete clone;
    }

    std::free(fleeing);
    std::free(alive);
    std::free(dead);
    if (failures == 0)
        std::printf("test_event_ped_to_flee: all checks passed\n");
    return failures ? 1 : 0;
}
