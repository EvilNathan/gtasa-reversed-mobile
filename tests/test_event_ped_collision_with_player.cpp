// Host test for CEventPedCollisionWithPlayer (reversed, not
// verified).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventPedCollisionWithPlayer.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Externals already reversed elsewhere (CEntity reference
// bookkeeping and the CEvent / CEventPedCollisionWithPed
// bases) get weak stubs (attribute in front of the
// out-of-line definition) so the real definitions win when
// linked together. No libc/libm/std::/global new/delete
// stubs, and no vtable/typeinfo stubs for the class under
// test itself: base vtables come from defining the base
// member functions below.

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
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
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

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together. Field values mimic the reversed original.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    S.eventNewSize = size;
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

// CEventPedCollisionWithPed is reversed in
// Events/EventPedCollisionWithPed.cpp: weak definitions here,
// mirroring its behaviour only where this test needs it
// (ctor/dtor field assignment + reference bookkeeping,
// priority/lifetime values).
__attribute__((weak)) CEventPedCollisionWithPed::CEventPedCollisionWithPed(
    uint16 pieceType, float impulseMagnitude, const CPed* otherPed,
    const CVector& normal, const CVector& pos, int32 pedMoveState,
    int32 otherPedMoveState)
    : m_iPieceType(pieceType),
      m_fImpulseMagnitude(impulseMagnitude),
      m_pOtherPed(const_cast<CPed*>(otherPed)), m_vNormal(normal),
      m_vPos(pos),
      m_iPedMoveState(static_cast<int16>(pedMoveState)),
      m_iOtherPedMoveState(static_cast<int16>(otherPedMoveState)) {
    if (m_pOtherPed)
        stub_register_ref(m_pOtherPed, &m_pOtherPed);
}
__attribute__((weak)) CEventPedCollisionWithPed::~CEventPedCollisionWithPed() {
    if (m_pOtherPed)
        stub_cleanup_ref(m_pOtherPed, &m_pOtherPed);
}
__attribute__((weak)) int32
CEventPedCollisionWithPed::GetEventType() const {
    return 2;
}
__attribute__((weak)) int32
CEventPedCollisionWithPed::GetEventPriority() const {
    return 60;
}
__attribute__((weak)) int32
CEventPedCollisionWithPed::GetLifeTime() const {
    return 0;
}
__attribute__((weak)) CEvent*
CEventPedCollisionWithPed::Clone() const {
    return new CEventPedCollisionWithPed(
        m_iPieceType, m_fImpulseMagnitude, m_pOtherPed, m_vNormal,
        m_vPos, m_iPedMoveState, m_iOtherPedMoveState);
}
__attribute__((weak)) bool
CEventPedCollisionWithPed::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool
CEventPedCollisionWithPed::TakesPriorityOver(const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}

using Event = CEventPedCollisionWithPlayer;

int main() {
    char* other = static_cast<char*>(std::calloc(1, 0x100));
    CPed* otherPtr = reinterpret_cast<CPed*>(other);

    CHECK(sizeof(Event) == 0x40);

    // ---- ctor / own virtual / inherited slots ----
    {
        S = State();
        Event ev(7, 2.5f, otherPtr, CVector(1, 0, 0),
                 CVector(4, 5, 6), 0x10003, -1);
        CHECK(S.registerRef == 1);
        CHECK(S.registerArg == other);
        CHECK(S.registerSlot == reinterpret_cast<void**>(&ev.m_pOtherPed));
        CHECK(ev.m_iPieceType == 7);
        CHECK(ev.m_fImpulseMagnitude == 2.5f);
        CHECK(ev.m_pOtherPed == otherPtr);
        CHECK(ev.m_vNormal.x == 1 && ev.m_vNormal.y == 0 &&
              ev.m_vNormal.z == 0);
        CHECK(ev.m_vPos.x == 4 && ev.m_vPos.y == 5 &&
              ev.m_vPos.z == 6);
        // Move states truncate to int16 (base ctor quirk).
        CHECK(ev.m_iPedMoveState == 3);
        CHECK(ev.m_iOtherPedMoveState == -1);
        CHECK(ev.GetEventType() == 3);
        // Inherited from CEventPedCollisionWithPed.
        CHECK(ev.GetEventPriority() == 60);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        // Through the base interfaces too (vtable dispatch):
        // type is this class's 3, not the base's 2.
        const CEvent& base = ev;
        CHECK(base.GetEventType() == 3);
        CHECK(base.GetEventPriority() == 60);
        const CEventPedCollisionWithPed& mid = ev;
        CHECK(mid.GetEventType() == 3);
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.cleanUpArg == other);
    {
        // Null other ped: no reference bookkeeping.
        const int regBefore = S.registerRef;
        const int cleanBefore = S.cleanUpRef;
        Event ev(1, 0.5f, nullptr, CVector(0, 1, 0),
                 CVector(0, 0, 0), 2, 3);
        CHECK(S.registerRef == regBefore);
        CHECK(ev.m_pOtherPed == nullptr);
        CHECK(ev.GetEventType() == 3);
        CHECK(S.cleanUpRef == cleanBefore);
    }

    // ---- Clone ----
    {
        S = State();
        Event ev(9, -1.25f, otherPtr, CVector(0.5f, -0.5f, 2),
                 CVector(-3, 7, 11), -2, 5);
        ev.m_iAccumulatedTime = 1234;
        ev.m_bIsPersistent = true;
        const int regBefore = S.registerRef;
        CEvent* raw = ev.Clone();
        CHECK(raw != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.eventNewSize == 0x40);
        Event* clone = static_cast<Event*>(raw);
        CHECK(clone != &ev);
        CHECK(clone->m_iPieceType == 9);
        CHECK(clone->m_fImpulseMagnitude == -1.25f);
        CHECK(clone->m_pOtherPed == otherPtr);
        CHECK(clone->m_vNormal.x == 0.5f &&
              clone->m_vNormal.y == -0.5f &&
              clone->m_vNormal.z == 2);
        CHECK(clone->m_vPos.x == -3 && clone->m_vPos.y == 7 &&
              clone->m_vPos.z == 11);
        CHECK(clone->m_iPedMoveState == -2);
        CHECK(clone->m_iOtherPedMoveState == 5);
        // Clone is this class, not the base (vtable dispatch).
        CHECK(clone->GetEventType() == 3);
        CHECK(raw->GetEventType() == 3);
        CHECK(clone->GetEventPriority() == 60);
        // Base ctor ran again: reference re-registered on the
        // clone's own slot, CEvent fields reset (quirk).
        CHECK(S.registerRef == regBefore + 1);
        CHECK(S.registerSlot ==
              reinterpret_cast<void**>(&clone->m_pOtherPed));
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        // Deleting through CEvent* runs ~D0: cleanup + pool
        // operator delete.
        const int cleanBefore = S.cleanUpRef;
        delete raw;
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.cleanUpArg == other);
        CHECK(S.eventDeleteCalls == 1);
    }
    {
        // Clone with null other ped registers nothing.
        Event ev(2, 1.0f, nullptr, CVector(1, 0, 0),
                 CVector(0, 0, 0), 0, 0);
        const int regBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(clone->GetEventType() == 3);
        CHECK(S.registerRef == regBefore);
        delete clone;
    }

    std::free(other);
    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
