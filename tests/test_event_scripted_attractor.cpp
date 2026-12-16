// Host test for CEventScriptedAttractor (reversed, not
// verified).
#undef NDEBUG
#include "../source/game/Events/EventScriptedAttractor.h"

#include <cstdio>
#include <cstdlib>

// Stub strength: CEvent / CEventEditableResponse /
// CEventAttractor and CEntity::RegisterReference /
// CleanUpOldReference are already reversed elsewhere, so
// every stub below is weak (attribute in front of the
// out-of-line definition) and the real definitions win
// when linked together. The weak base bodies mimic the
// real ones only where this test depends on them (ctor
// field defaults, register/cleanup, Clone copying the
// editable fields). No libc/libm/std::/global new/delete
// stubs, and no vtable/typeinfo stubs for
// CEventScriptedAttractor itself: base vtables come from
// defining the base member functions below.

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
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) {
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}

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
__attribute__((weak)) CEventAttractor::CEventAttractor(
    C2dEffect* effect, CEntity* entity, uint8 forceUse)
    : m_pEffect(effect), m_pEntity(entity), m_forceUse(forceUse) {
    if (m_pEntity)
        stub_register_ref(m_pEntity, &m_pEntity);
}
__attribute__((weak)) CEventAttractor::~CEventAttractor() {
    if (m_pEntity)
        stub_cleanup_ref(m_pEntity, &m_pEntity);
}
__attribute__((weak)) int32 CEventAttractor::GetEventType() const {
    return 27;
}
__attribute__((weak)) int32 CEventAttractor::GetEventPriority() const {
    return 0;
}
__attribute__((weak)) int32 CEventAttractor::GetLifeTime() const {
    return 0;
}
__attribute__((weak)) CEvent* CEventAttractor::CloneEditable() const {
    return new CEventAttractor(m_pEffect, m_pEntity, m_forceUse);
}
__attribute__((weak)) bool CEventAttractor::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool CEventAttractor::IsEffectActive(
    const CEntity*, const C2dEffect*) {
    return true;
}

int main() {
    char* entity = static_cast<char*>(std::calloc(1, 0x100));
    char* effect = static_cast<char*>(std::calloc(1, 0x100));
    CEntity* entityPtr = reinterpret_cast<CEntity*>(entity);
    C2dEffect* effectPtr = reinterpret_cast<C2dEffect*>(effect);

    // ---- ctor: forceUse hard-wired 0, type 48 not 27 ----
    {
        CEventScriptedAttractor ev(effectPtr, entityPtr);
        CHECK(S.registerRef == 1);
        CHECK(ev.m_pEffect == effectPtr && ev.m_pEntity == entityPtr);
        CHECK(ev.m_forceUse == 0);
        CHECK(ev.GetEffect() == effectPtr);
        CHECK(ev.GetEntity() == entityPtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 48);
        const CEventAttractor& asBase = ev;
        CHECK(asBase.GetEventType() == 48); // virtual dispatch
        CHECK(ev.GetEventPriority() == 0);  // inherited
        CHECK(ev.GetLifeTime() == 0);       // inherited
        CHECK(ev.HasEditableResponse());    // inherited
        CHECK(ev.GetSourceEntity() == nullptr); // inherited
    }
    CHECK(S.cleanUpRef == 1); // implicit dtor -> base cleanup
    {
        CEventScriptedAttractor ev(effectPtr, nullptr);
        CHECK(S.registerRef == 1); // no register for null entity
        CHECK(ev.GetEventType() == 48);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null entity

    // ---- CloneEditable resets forceUse + editable fields ----
    {
        CEventScriptedAttractor ev(effectPtr, entityPtr);
        ev.m_forceUse = 1; // mutated after construction
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        const CEventEditableResponse& asEditable = ev;
        CEvent* clone = asEditable.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.eventNewSize == 0x30);
        CHECK(S.registerRef == refsBefore + 1);
        CEventScriptedAttractor* c =
            static_cast<CEventScriptedAttractor*>(clone);
        CHECK(c->GetEventType() == 48);
        CHECK(c->m_pEffect == effectPtr &&
              c->m_pEntity == entityPtr);
        CHECK(c->m_forceUse == 0); // quirk: not copied
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- Clone (inherited): editable fields copied over,
    //      forceUse still reset by CloneEditable ----
    {
        CEventScriptedAttractor ev(effectPtr, entityPtr);
        ev.m_forceUse = 1;
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CEventScriptedAttractor* c =
            static_cast<CEventScriptedAttractor*>(clone);
        CHECK(c->GetEventType() == 48);
        CHECK(c->m_forceUse == 0);
        CHECK(c->m_iTaskType == 7 && c->m_iFacialTaskType == 8);
        CHECK(!c->m_bWitnessedFirstHand);
        delete clone;
        CHECK(S.eventDeleteCalls == 2);
    }

    std::free(entity);
    std::free(effect);
    if (failures == 0)
        std::printf(
            "test_event_scripted_attractor: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
