// Host test for CEventAcquaintancePedDislike (reversed, not
// verified).
#undef NDEBUG
#include "../source/game/Events/EventAcquaintancePedDislike.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Externals already reversed elsewhere (CEntity reference
// bookkeeping and the CEvent / CEventEditableResponse /
// CEventAcquaintancePed bases) get weak stubs (attribute in
// front of the out-of-line definition) so the real
// definitions win when linked together. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for the class under test itself:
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
    void* lastRegisterSlot = nullptr;
    void* lastCleanUpSlot = nullptr;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*,
                                                          void* slot) {
    ++S.registerRef;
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

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    return std::calloc(1, size);
}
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
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// CEventEditableResponse is reversed in
// Events/EventEditableResponse.cpp: weak definitions here.
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::~CEventEditableResponse() =
    default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    CEvent* clone = CloneEditable();
    CEventEditableResponse* editable =
        static_cast<CEventEditableResponse*>(clone);
    editable->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    editable->m_iTaskType = m_iTaskType;
    editable->m_iFacialTaskType = m_iFacialTaskType;
    return clone;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}
__attribute__((weak)) CEvent*
CEventEditableResponse::CloneEditable() const {
    return nullptr;
}

// CEventAcquaintancePed is reversed in
// Events/EventAcquaintancePed.cpp: weak definitions here,
// mirroring its behaviour only where this test needs it
// (ctor/dtor reference bookkeeping, source entity, lifetime,
// interruptibility).
__attribute__((weak))
CEventAcquaintancePed::CEventAcquaintancePed(CPed* pAcquaintancePed)
    : m_pAcquaintancePed(pAcquaintancePed) {
    if (m_pAcquaintancePed)
        stub_register_ref(m_pAcquaintancePed, &m_pAcquaintancePed);
}
__attribute__((weak)) CEventAcquaintancePed::~CEventAcquaintancePed() {
    if (m_pAcquaintancePed)
        stub_cleanup_ref(m_pAcquaintancePed, &m_pAcquaintancePed);
}
__attribute__((weak)) int32 CEventAcquaintancePed::GetLifeTime() const {
    return 0;
}
__attribute__((weak)) bool
CEventAcquaintancePed::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool
CEventAcquaintancePed::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) CEntity*
CEventAcquaintancePed::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pAcquaintancePed);
}
__attribute__((weak)) bool
CEventAcquaintancePed::CanBeInterruptedBySameEvent() const {
    return true;
}
__attribute__((weak)) bool CEventAcquaintancePed::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}

using Event = CEventAcquaintancePedDislike;

int main() {
    char* acq = static_cast<char*>(std::calloc(1, 0x100));
    CPed* acqPtr = reinterpret_cast<CPed*>(acq);

    // ---- ctor / own virtuals / inherited slots ----
    {
        Event ev(acqPtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterSlot == &ev.m_pAcquaintancePed);
        CHECK(ev.m_pAcquaintancePed == acqPtr);
        CHECK(ev.GetAcquaintancePed() == acqPtr);
        CHECK(ev.GetEventType() == 37);
        CHECK(ev.GetEventPriority() == 24);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.CanBeInterruptedBySameEvent());
        CHECK(ev.HasEditableResponse());
        CHECK(!ev.IsCriminalEvent());
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(acq));
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        // Through the base interface too (vtable dispatch).
        const CEvent& base = ev;
        CHECK(base.GetEventType() == 37);
        CHECK(base.GetEventPriority() == 24);
    }
    CHECK(S.cleanUpRef == 1);
    {
        // Null acquaintance: no reference bookkeeping.
        const int regBefore = S.registerRef;
        const int cleanBefore = S.cleanUpRef;
        Event ev(nullptr);
        CHECK(S.registerRef == regBefore);
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(ev.GetEventType() == 37);
        CHECK(S.cleanUpRef == cleanBefore);
    }

    // ---- CloneEditable / Clone ----
    {
        Event ev(acqPtr);
        ev.m_iTaskType = 300;
        ev.m_iFacialTaskType = 7;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 1234;
        const int regBefore = S.registerRef;
        Event* clone = static_cast<Event*>(ev.CloneEditable());
        CHECK(clone != nullptr && clone != &ev);
        CHECK(clone->m_pAcquaintancePed == acqPtr);
        CHECK(clone->GetEventType() == 37);
        CHECK(clone->GetEventPriority() == 24);
        CHECK(S.registerRef == regBefore + 1);
        CHECK(S.lastRegisterSlot == &clone->m_pAcquaintancePed);
        // Editable fields + accumulated time reset by the
        // plain ctor (quirk).
        CHECK(clone->m_iTaskType == 200 &&
              clone->m_iFacialTaskType == -1 &&
              clone->m_bWitnessedFirstHand);
        CHECK(clone->m_iAccumulatedTime == 0 &&
              !clone->m_bIsPersistent);
        const int cleanBefore = S.cleanUpRef;
        void* cloneSlot = &clone->m_pAcquaintancePed;
        delete clone; // ~D0: base cleanup + operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.lastCleanUpSlot == cloneSlot);

        // Inherited Clone() copies the editable fields over,
        // but not the accumulated time.
        Event* clone2 = static_cast<Event*>(ev.Clone());
        CHECK(clone2 != nullptr && clone2 != &ev);
        CHECK(clone2->m_iTaskType == 300 &&
              clone2->m_iFacialTaskType == 7 &&
              !clone2->m_bWitnessedFirstHand);
        CHECK(clone2->m_iAccumulatedTime == 0);
        // Delete through the base pointer (virtual ~D0).
        CEvent* asBase = clone2;
        delete asBase;
    }
    {
        // Clone of a null-acquaintance event stays null.
        Event ev(nullptr);
        Event* clone = static_cast<Event*>(ev.CloneEditable());
        CHECK(clone != nullptr && clone != &ev);
        CHECK(clone->m_pAcquaintancePed == nullptr);
        CHECK(clone->GetSourceEntity() == nullptr);
        delete clone;
    }

    assert(failures == 0);
    if (failures == 0)
        std::printf("test_event_acquaintance_ped_dislike: OK\n");
    return failures ? 1 : 0;
}
