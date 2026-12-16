// Host test for CEventDontJoinPlayerGroup (reversed, not
// verified).
#include "../source/game/Events/EventDontJoinPlayerGroup.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                               \
        }                                                               \
    } while (0)

// CEvent and the CEntity reference helpers are already
// reversed elsewhere (Events/Event.cpp, Core/Entity.cpp):
// weak definitions here so this test links standalone, real
// ones win when linked together. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for
// CEventDontJoinPlayerGroup itself, and no vptr asserts.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static int registerCalls = 0, cleanUpCalls = 0;
static void* lastRegisterEntity = nullptr;
static void* lastRegisterSlot = nullptr;
static void* lastCleanUpEntity = nullptr;
static void* lastCleanUpSlot = nullptr;

__attribute__((weak)) void* StubRegisterReference(void* entity,
                                                  void* slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void* StubRegisterReference(void* entity,
                                                  void* slot) {
    ++registerCalls;
    lastRegisterEntity = entity;
    lastRegisterSlot = slot;
    return entity;
}

__attribute__((weak)) void* StubCleanUpOldReference(void* entity,
                                                    void* slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void* StubCleanUpOldReference(void* entity,
                                                    void* slot) {
    ++cleanUpCalls;
    lastCleanUpEntity = entity;
    lastCleanUpSlot = slot;
    return entity;
}

__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++eventDeleteCalls;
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
    alignas(8) static unsigned char pedBuf[0x10];
    auto* ped = reinterpret_cast<CPed*>(pedBuf);

    // Ctor stores m_pPed, zeroes the inherited fields and
    // registers a reference on the ped, slot = &m_pPed.
    {
        CEventDontJoinPlayerGroup e(ped);
        CHECK(sizeof(CEventDontJoinPlayerGroup) == 0x18);
        CHECK(e.m_pPed == ped);
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
        CHECK(registerCalls == 1);
        CHECK(lastRegisterEntity == pedBuf);
        CHECK(lastRegisterSlot == &e.m_pPed);

        // Inline virtuals.
        CHECK(e.GetEventType() == 94);
        CHECK(e.GetEventPriority() == 43);
        CHECK(e.GetLifeTime() == 0);
        // Inherited CEvent behaviour stays (not
        // editable-response; GetSourceEntity not overridden
        // despite m_pPed, quirk).
        CHECK(!e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent());
        CHECK(e.GetSourceEntity() == nullptr);

        // AffectsPed is unconditionally true, ped never
        // examined (quirk), nullptr included.
        CHECK(e.AffectsPed(ped));
        CHECK(e.AffectsPed(nullptr));
    }
    // Dtor cleaned up the reference, slot = &m_pPed of the
    // destroyed event.
    CHECK(cleanUpCalls == 1);
    CHECK(lastCleanUpEntity == pedBuf);
    CHECK(lastCleanUpSlot != nullptr);

    // Null ped: no register, no clean-up, still affects.
    {
        CEventDontJoinPlayerGroup e(nullptr);
        CHECK(e.m_pPed == nullptr);
        CHECK(registerCalls == 1);
        CHECK(e.AffectsPed(ped));
        CHECK(e.AffectsPed(nullptr));
    }
    CHECK(cleanUpCalls == 1);

    // Clone resets accumulated time and persistence (quirk),
    // carries m_pPed and registers a fresh reference whose
    // slot points into the clone.
    CEventDontJoinPlayerGroup e(ped);
    CHECK(registerCalls == 2);
    e.m_iAccumulatedTime = 999;
    e.m_bIsPersistent = true;
    const int newsBefore = eventNewCalls;
    CEvent* cloneBase = e.Clone();
    CHECK(cloneBase != nullptr);
    CHECK(eventNewCalls == newsBefore + 1);
    auto* clone =
        static_cast<CEventDontJoinPlayerGroup*>(cloneBase);
    CHECK(clone->m_pPed == ped);
    CHECK(clone->m_iAccumulatedTime == 0);
    CHECK(!clone->m_bIsPersistent);
    CHECK(clone->GetEventType() == 94);
    CHECK(clone->GetEventPriority() == 43);
    CHECK(clone->GetLifeTime() == 0);
    CHECK(registerCalls == 3);
    CHECK(lastRegisterEntity == pedBuf);
    CHECK(lastRegisterSlot == &clone->m_pPed);

    const int deletesBefore = eventDeleteCalls;
    const int cleanUpsBefore = cleanUpCalls;
    delete cloneBase; // D0 -> clean-up + CEvent::operator delete
    CHECK(cleanUpCalls == cleanUpsBefore + 1);
    CHECK(lastCleanUpEntity == pedBuf);
    CHECK(eventDeleteCalls == deletesBefore + 1);

    std::printf("test_event_dont_join_player_group OK\n");
    return 0;
}
