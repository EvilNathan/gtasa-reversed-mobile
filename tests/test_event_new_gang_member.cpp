// Host test for CEventNewGangMember (reversed, not
// verified).
#undef NDEBUG
#include "../source/game/Events/EventNewGangMember.h"

#include <cstdio>
#include <cstdlib>

// Every external used here is already reversed elsewhere
// (CEntity::RegisterReference/CleanUpOldReference, CEvent),
// so all stubs are weak (attribute in front of the
// out-of-line definition) and the real definitions win
// when linked together. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs: the base vtable comes
// from defining the base members below.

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
    void* registerOrder[8] = {};
    void** registerRefs[8] = {};
    void* cleanUpOrder[8] = {};
    void** cleanUpRefs[8] = {};
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void** ref) {
    if (S.registerRef < 8) {
        S.registerOrder[S.registerRef] = self;
        S.registerRefs[S.registerRef] = ref;
    }
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void** ref) {
    if (S.cleanUpRef < 8) {
        S.cleanUpOrder[S.cleanUpRef] = self;
        S.cleanUpRefs[S.cleanUpRef] = ref;
    }
    ++S.cleanUpRef;
    return nullptr;
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together. Field values mimic the originals
// (TERAMATI).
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

int main() {
    char pedBuf[0x40] = {};
    char otherBuf[0x40] = {};
    auto* ped = reinterpret_cast<CPed*>(pedBuf);
    auto* other = reinterpret_cast<CPed*>(otherBuf);

    // Ctor / getters / dtor.
    {
        S = State{};
        CEventNewGangMember e(ped);
        CHECK(e.m_pPed == ped);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(S.registerRef == 1);
        CHECK(S.registerOrder[0] == pedBuf);
        CHECK(S.registerRefs[0] ==
              reinterpret_cast<void**>(&e.m_pPed));
        CHECK(e.GetEventType() == 90);
        CHECK(e.GetEventPriority() == 42);
        CHECK(e.GetLifeTime() == 0);
        // Quirks: AffectsPed always true (even nullptr),
        // m_pPed is not the source entity, no editable
        // response, not criminal, lifetime 0 validity.
        CHECK(e.AffectsPed(ped));
        CHECK(e.AffectsPed(other));
        CHECK(e.AffectsPed(nullptr));
        CHECK(e.GetSourceEntity() == nullptr);
        CHECK(!e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent());
        CHECK(e.IsValid(nullptr));
        e.m_iAccumulatedTime = 1;
        CHECK(!e.IsValid(nullptr));
        e.m_bIsPersistent = true;
        CHECK(e.IsValid(nullptr));
        // Virtual dispatch through the base.
        const CEvent& base = e;
        CHECK(base.GetEventType() == 90);
        CHECK(base.GetEventPriority() == 42);
        CHECK(base.GetLifeTime() == 0);
        CHECK(base.AffectsPed(nullptr));
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.cleanUpOrder[0] == pedBuf);

    // Null ped: ctor registers nothing, dtor cleans up
    // nothing, AffectsPed still true.
    {
        S = State{};
        CEventNewGangMember e(nullptr);
        CHECK(e.m_pPed == nullptr);
        CHECK(S.registerRef == 0);
        CHECK(e.AffectsPed(nullptr));
        CHECK(e.AffectsPed(ped));
    }
    CHECK(S.cleanUpRef == 0);

    // Clone resets the base fields and re-registers the
    // ped; deleting through the base runs D0 +
    // operator delete.
    {
        S = State{};
        CEventNewGangMember e(ped);
        e.m_iAccumulatedTime = 123;
        e.m_bIsPersistent = true;
        auto* clone =
            static_cast<CEventNewGangMember*>(e.Clone());
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.eventNewSize == sizeof(CEventNewGangMember));
        CHECK(clone->m_pPed == ped);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 90);
        CHECK(clone->GetEventPriority() == 42);
        CHECK(S.registerRef == 2); // ctor + clone ctor
        CHECK(S.registerRefs[1] ==
              reinterpret_cast<void**>(&clone->m_pPed));
        CEvent* base = clone;
        delete base;
        CHECK(S.eventDeleteCalls == 1);
        CHECK(S.cleanUpRef == 1);
        CHECK(S.cleanUpOrder[0] == pedBuf);
        CHECK(S.cleanUpRefs[0] ==
              reinterpret_cast<void**>(&clone->m_pPed));
    }

    // Clone of a null-ped event registers nothing.
    {
        S = State{};
        CEventNewGangMember e(nullptr);
        auto* clone =
            static_cast<CEventNewGangMember*>(e.Clone());
        CHECK(clone != nullptr);
        CHECK(clone->m_pPed == nullptr);
        CHECK(S.registerRef == 0);
        delete static_cast<CEvent*>(clone);
        CHECK(S.cleanUpRef == 0);
        CHECK(S.eventDeleteCalls == 1);
    }

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures == 0 ? 0 : 1;
}
