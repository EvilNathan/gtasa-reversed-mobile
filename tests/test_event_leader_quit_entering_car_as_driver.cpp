// Host test for CEventLeaderQuitEnteringCarAsDriver
// (reversed, not verified).
#include "../source/game/Events/EventLeaderQuitEnteringCarAsDriver.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// CEvent is already reversed elsewhere (Events/Event.cpp):
// weak definitions here (attribute in front of each
// out-of-line definition) so this test links standalone, the
// real ones win when linked together. Field values and
// inherited behaviour mimic the originals (TERAMATI). No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs:
// the base vtable comes from defining the base members
// below. AffectsPedGroup reaches the group by raw offset, so
// no other external is needed.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int eventNewCalls = 0, eventDeleteCalls = 0;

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

// Inner event with a settable type, to drive AffectsPedGroup
// through its virtual GetEventType (slot 2) exactly as the
// original does.
struct FakeEvent : CEvent {
    int32 type;
    mutable int typeCalls = 0;
    explicit FakeEvent(int32 t) : type(t) {}
    int32 GetEventType() const override {
        ++typeCalls;
        return type;
    }
    int32 GetEventPriority() const override { return 0; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

int main() {
    // Ctor zeroes the inherited fields; no own members.
    CEventLeaderQuitEnteringCarAsDriver e;
    CHECK(sizeof(CEventLeaderQuitEnteringCarAsDriver) == 0x10);
    CHECK(e.m_iAccumulatedTime == 0);
    CHECK(!e.m_bIsPersistent);

    // Inline virtuals.
    CHECK(e.GetEventType() == 57);
    CHECK(e.GetEventPriority() == 48);
    CHECK(e.GetLifeTime() == 0);
    // Inherited CEvent behaviour stays (not editable-response,
    // no source entity, not criminal, not interruptible).
    CHECK(!e.HasEditableResponse());
    CHECK(e.GetSourceEntity() == nullptr);
    CHECK(!e.IsCriminalEvent());
    CHECK(!e.CanBeInterruptedBySameEvent());

    // Quirks: AffectsPed always false (nullptr tolerated),
    // TakesPriorityOver always true, even against a
    // higher-priority / same event.
    CHECK(!e.AffectsPed(nullptr));
    alignas(8) static char pedBuf[0x40];
    CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(pedBuf)));
    FakeEvent other(54);
    CHECK(e.TakesPriorityOver(other));
    CHECK(e.TakesPriorityOver(e));

    // Fake group: m_pCurrentEvent at group +0x68
    // (m_intelligence +0x60, its m_pCurrentEvent +0x08);
    // fake current event: m_pEvent at +0x18.
    alignas(8) static char groupBuf[0x80];
    alignas(8) static char currentBuf[0x20];
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);
    auto setCurrent = [&](void* current) {
        std::memset(groupBuf, 0, sizeof(groupBuf));
        std::memcpy(groupBuf + 0x68, &current, sizeof(current));
    };
    auto setWrapped = [&](void* wrapped) {
        std::memset(currentBuf, 0, sizeof(currentBuf));
        std::memcpy(currentBuf + 0x18, &wrapped, sizeof(wrapped));
    };

    // No current event -> false, nothing else consulted.
    setCurrent(nullptr);
    CHECK(!e.AffectsPedGroup(group));

    // Current event wraps type 54 (leader entered car as
    // driver) -> true; GetEventType asked exactly once.
    FakeEvent entered(54);
    setCurrent(currentBuf);
    setWrapped(&entered);
    CHECK(e.AffectsPedGroup(group));
    CHECK(entered.typeCalls == 1);

    // Every other wrapped type -> false, including this
    // event's own type 57 and neighbours of 54.
    const int32 otherTypes[] = {0, 53, 55, 57, -1};
    for (int32 t : otherTypes) {
        FakeEvent wrapped(t);
        setWrapped(&wrapped);
        CHECK(!e.AffectsPedGroup(group));
        CHECK(wrapped.typeCalls == 1);
    }

    // Clone resets accumulated time and persistence (quirk);
    // deleting through the base runs D0 + operator delete.
    e.m_iAccumulatedTime = 999;
    e.m_bIsPersistent = true;
    const int newsBefore = eventNewCalls;
    CEvent* cloneBase = e.Clone();
    CHECK(cloneBase != nullptr);
    CHECK(eventNewCalls == newsBefore + 1);
    auto* clone =
        static_cast<CEventLeaderQuitEnteringCarAsDriver*>(
            cloneBase);
    CHECK(clone->m_iAccumulatedTime == 0);
    CHECK(!clone->m_bIsPersistent);
    CHECK(clone->GetEventType() == 57);
    CHECK(clone->GetEventPriority() == 48);
    const int deletesBefore = eventDeleteCalls;
    delete cloneBase;
    CHECK(eventDeleteCalls == deletesBefore + 1);

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures == 0 ? 0 : 1;
}
