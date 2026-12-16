// Host test for CEventInteriorUseInfo (reversed, not
// verified).
#include "../source/game/Events/EventInteriorUseInfo.h"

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

// CEvent and CPed::IsAlive are already reversed elsewhere
// (Events/Event.cpp, Peds/Ped.cpp): weak definitions here
// so this test links standalone, real ones win when linked
// together. No libc/libm/std::/global new/delete/vtable/
// typeinfo stubs for CEventInteriorUseInfo itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static int isAliveCalls = 0;
static const void* lastIsAliveThis = nullptr;
static bool stubIsAlive = true;

__attribute__((weak)) bool stub_IsAlive(const void* self)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool stub_IsAlive(const void* self) {
    ++isAliveCalls;
    lastIsAliveThis = self;
    return stubIsAlive;
}

__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++eventNewCalls;
    CHECK(size == 0x28);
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

namespace {

struct FakeEvent : CEvent {
    int32 priority;
    explicit FakeEvent(int32 p) : priority(p) {}
    int32 GetEventType() const override { return 0; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

alignas(8) char infoStorage[0x40];
alignas(8) char interiorStorage[0x40];
alignas(8) char pedStorage[0x40];

InteriorInfo_t* fakeInfo() {
    return reinterpret_cast<InteriorInfo_t*>(infoStorage);
}
Interior_c* fakeInterior() {
    return reinterpret_cast<Interior_c*>(interiorStorage);
}
CPed* fakePed() {
    return reinterpret_cast<CPed*>(pedStorage);
}

} // namespace

int main() {
    // Ctor stores all four fields verbatim (m_doInstantly
    // is a raw uint8, 0xAB survives) and clears the base.
    {
        CEventInteriorUseInfo e(fakeInfo(), fakeInterior(), 1234,
                                0xAB);
        CHECK(e.m_pInteriorInfo == fakeInfo());
        CHECK(e.m_pInterior == fakeInterior());
        CHECK(e.m_duration == 1234);
        CHECK(e.m_doInstantly == 0xAB);
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
        CHECK(e.GetEventType() == 81);
        CHECK(e.GetEventPriority() == 9);
        CHECK(e.GetLifeTime() == 0);
        // Inherited CEvent behaviour.
        CHECK(!e.HasEditableResponse());
        CHECK(!e.CanBeInterruptedBySameEvent());
        CHECK(!e.IsCriminalEvent());
        CHECK(e.GetSourceEntity() == nullptr);
        FakeEvent same(9), higher(10);
        CHECK(e.TakesPriorityOver(same));
        CHECK(!e.TakesPriorityOver(higher));
        // AffectsPed always true, ped never consulted.
        const int aliveBefore = isAliveCalls;
        CHECK(e.AffectsPed(nullptr));
        CHECK(e.AffectsPed(fakePed()));
        CHECK(isAliveCalls == aliveBefore);
    }

    // Null pointers / zero duration are stored as-is.
    {
        CEventInteriorUseInfo e(nullptr, nullptr, 0, 0);
        CHECK(e.m_pInteriorInfo == nullptr);
        CHECK(e.m_pInterior == nullptr);
        CHECK(e.m_duration == 0);
        CHECK(e.m_doInstantly == 0);
    }

    // IsValid(ped) is exactly ped->IsAlive(): persistence
    // and accumulated time are ignored on that path.
    {
        CEventInteriorUseInfo e(fakeInfo(), fakeInterior(), 5, 1);
        e.m_bIsPersistent = true;
        e.m_iAccumulatedTime = 9999;
        stubIsAlive = false;
        CHECK(!e.IsValid(fakePed()));
        CHECK(lastIsAliveThis == pedStorage);
        stubIsAlive = true;
        CHECK(e.IsValid(fakePed()));
        CHECK(lastIsAliveThis == pedStorage);
    }

    // IsValid(nullptr): persistent wins; otherwise
    // accumulated <= GetLifeTime() (0), boundary inclusive.
    {
        CEventInteriorUseInfo e(nullptr, nullptr, 0, 0);
        const int aliveBefore = isAliveCalls;
        CHECK(e.IsValid(nullptr)); // accumulated 0 <= 0
        e.m_iAccumulatedTime = 1;
        CHECK(!e.IsValid(nullptr));
        e.m_iAccumulatedTime = -5;
        CHECK(e.IsValid(nullptr));
        e.m_iAccumulatedTime = 9999;
        e.m_bIsPersistent = true;
        CHECK(e.IsValid(nullptr));
        CHECK(isAliveCalls == aliveBefore);
    }

    // Clone copies the four fields (raw uint8 included),
    // resets accumulated time / persistence (quirk).
    // Delete runs D0.
    {
        CEventInteriorUseInfo e(fakeInfo(), fakeInterior(), -77,
                                0xAB);
        e.m_iAccumulatedTime = 999;
        e.m_bIsPersistent = true;
        const int newsBefore = eventNewCalls;
        CEvent* cloneBase = e.Clone();
        CHECK(cloneBase != nullptr);
        CHECK(eventNewCalls == newsBefore + 1);
        auto* clone =
            static_cast<CEventInteriorUseInfo*>(cloneBase);
        CHECK(clone->m_pInteriorInfo == fakeInfo());
        CHECK(clone->m_pInterior == fakeInterior());
        CHECK(clone->m_duration == -77);
        CHECK(clone->m_doInstantly == 0xAB);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 81);
        CHECK(clone->GetEventPriority() == 9);
        const int deletesBefore = eventDeleteCalls;
        delete cloneBase;
        CHECK(eventDeleteCalls == deletesBefore + 1);
    }

    std::printf("test_event_interior_use_info OK\n");
    return 0;
}
