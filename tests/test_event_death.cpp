// Host test for CEventDeath (reversed, not verified).
#include "../source/game/Events/EventDeath.h"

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

// CEvent and CTimer::m_snTimeInMilliseconds are already reversed
// elsewhere (Events/Event.cpp, Core/Timer.cpp): weak definitions
// here so this test links standalone, real ones win when linked
// together. No libc/libm/std::/global new/delete/vtable/typeinfo
// stubs for CEventDeath itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;

__attribute__((weak)) uint32 stub_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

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
    // One-arg ctor stamps time of death from the timer, including
    // values past INT32_MAX (uint32 -> int32 bit pattern).
    stub_timeMs = 0x80000005u;
    {
        CEventDeath e(true);
        CHECK(e.m_bHasDrowned);
        CHECK(e.m_iTimeOfDeath == static_cast<int32>(0x80000005u));
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
    }
    stub_timeMs = 123456;
    {
        CEventDeath e(false);
        CHECK(!e.m_bHasDrowned);
        CHECK(e.m_iTimeOfDeath == 123456);
    }

    // Two-arg ctor stores both fields verbatim.
    CEventDeath e(true, -42);
    CHECK(e.m_bHasDrowned);
    CHECK(e.m_iTimeOfDeath == -42);

    // Inline virtuals.
    CHECK(e.GetEventType() == 10);
    CHECK(e.GetEventPriority() == 73);
    CHECK(e.GetLifeTime() == 0);
    // AffectsPed ignores its argument entirely, nullptr included.
    CHECK(e.AffectsPed(nullptr));
    CHECK(e.AffectsPed(reinterpret_cast<CPed*>(0x1)));
    // Inherited CEvent behaviour stays.
    CHECK(!e.HasEditableResponse());
    CHECK(!e.IsCriminalEvent());

    // Clone carries drowned flag + time of death but resets
    // accumulated time and persistence (quirk).
    e.m_iAccumulatedTime = 999;
    e.m_bIsPersistent = true;
    const int newsBefore = eventNewCalls;
    CEvent* cloneBase = e.Clone();
    CHECK(cloneBase != nullptr);
    CHECK(eventNewCalls == newsBefore + 1);
    auto* clone = static_cast<CEventDeath*>(cloneBase);
    CHECK(clone->m_bHasDrowned);
    CHECK(clone->m_iTimeOfDeath == -42);
    CHECK(clone->m_iAccumulatedTime == 0);
    CHECK(!clone->m_bIsPersistent);
    CHECK(clone->GetEventType() == 10);
    const int deletesBefore = eventDeleteCalls;
    delete cloneBase; // D0 -> CEvent::operator delete
    CHECK(eventDeleteCalls == deletesBefore + 1);

    std::printf("test_event_death OK\n");
    return 0;
}
