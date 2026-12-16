// Host test for CEventCreatePartnerTask (reversed, not
// verified).
#undef NDEBUG
#include "../source/game/Events/EventCreatePartnerTask.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external used by EventCreatePartnerTask.cpp/.h is
// already reversed elsewhere (CEntity reference bookkeeping,
// CEvent), so all stubs here are weak (attribute in front of
// the out-of-line definition) and the real definitions win
// when linked together; no not-yet-reversed externals, so no
// strong stubs. No libc/libm/std::/global new/delete stubs,
// and no vtable/typeinfo stubs for CEventCreatePartnerTask
// itself: the base vtable comes from defining the base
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
    void* lastRegisterThis = nullptr;
    void* lastRegisterSlot = nullptr;
    void* lastCleanUpThis = nullptr;
    void* lastCleanUpSlot = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t lastNewSize = 0;
};
static State S;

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

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together. GetSourceEntity/HasEditableResponse keep
// the base behaviour (nullptr/false), which is exactly what
// CEventCreatePartnerTask inherits in the target (quirk).
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    S.lastNewSize = size;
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
    char* partnerMem = static_cast<char*>(std::calloc(1, 0x100));
    CPed* partner = reinterpret_cast<CPed*>(partnerMem);

    // ---- ctor / dtor / accessors ----
    {
        CEventCreatePartnerTask ev(3, partner, 1, 0.5f);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterThis == partnerMem);
        CHECK(S.lastRegisterSlot == &ev.m_pPartner);
        CHECK(ev.m_type == 3);
        CHECK(ev.m_pPartner == partner);
        CHECK(ev.m_isLeader == 1);
        CHECK(ev.m_meetDist == 0.5f);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 70);
        CHECK(ev.GetEventPriority() == 6);
        CHECK(ev.GetLifeTime() == 0);
        // Inherited slots, not overridden (quirk).
        CHECK(!ev.HasEditableResponse());
        CHECK(ev.GetSourceEntity() == nullptr);
        // Virtual dispatch through the base.
        CEvent* base = &ev;
        CHECK(base->GetEventType() == 70);
        CHECK(base->GetEventPriority() == 6);
        CHECK(base->AffectsPed(partner));
        // AffectsPed always true, even null ped (quirk).
        CHECK(ev.AffectsPed(nullptr));
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.lastCleanUpThis == partnerMem);

    // ---- null partner + raw uint8 leader: no bookkeeping ----
    {
        CEventCreatePartnerTask ev(0, nullptr, 0xAB, 0.0f);
        CHECK(S.registerRef == 1); // unchanged
        CHECK(ev.m_pPartner == nullptr);
        CHECK(ev.m_isLeader == 0xAB); // verbatim, not masked
        CHECK(ev.AffectsPed(nullptr)); // still true (quirk)
        CHECK(ev.AffectsPed(partner));
    }
    CHECK(S.cleanUpRef == 1); // unchanged

    // ---- Clone: fields carry, base state resets (quirk) ----
    {
        CEventCreatePartnerTask ev(6, partner, 0xAB, 2.25f);
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.lastNewSize == sizeof(CEventCreatePartnerTask));
        CHECK(S.registerRef == refsBefore + 1); // fresh reference
        CEventCreatePartnerTask* c =
            static_cast<CEventCreatePartnerTask*>(clone);
        CHECK(c != &ev);
        CHECK(c->m_type == 6);
        CHECK(c->m_pPartner == partner);
        CHECK(c->m_isLeader == 0xAB);
        CHECK(c->m_meetDist == 2.25f);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        CHECK(c->GetEventType() == 70);
        CHECK(c->AffectsPed(nullptr));
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }
    {
        // Clone of a null-partner event.
        CEventCreatePartnerTask ev(1, nullptr, 0, 0.0f);
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.registerRef == refsBefore); // null: no register
        CEventCreatePartnerTask* c =
            static_cast<CEventCreatePartnerTask*>(clone);
        CHECK(c->m_type == 1 && c->m_pPartner == nullptr);
        const int cleanBefore = S.cleanUpRef;
        delete clone;
        CHECK(S.cleanUpRef == cleanBefore); // null: no cleanup
    }

    std::free(partnerMem);
    if (failures == 0)
        std::printf("test_event_create_partner_task: OK\n");
    return failures ? 1 : 0;
}
