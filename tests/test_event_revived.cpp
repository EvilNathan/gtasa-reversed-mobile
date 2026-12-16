// Host test for CEventRevived (reversed, not verified).
#include "../source/game/Events/EventRevived.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                               \
        }                                                               \
    } while (0)

// CEvent and CPed::IsAlive are already reversed elsewhere
// (Events/Event.cpp, Peds/Ped.cpp): weak definitions here so
// this test links standalone, real ones win when linked
// together. No libc/libm/std::/global new/delete/vtable/
// typeinfo stubs for CEventRevived itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static bool stubAlive = false;
static int isAliveCalls = 0;

__attribute__((weak)) bool StubCPedIsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool StubCPedIsAlive(const void*) {
    ++isAliveCalls;
    return stubAlive;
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
    // Ctor zeroes the inherited fields; no own members.
    CEventRevived e;
    CHECK(e.m_iAccumulatedTime == 0);
    CHECK(!e.m_bIsPersistent);
    CHECK(sizeof(CEventRevived) == 0x10);

    // Inline virtuals.
    CHECK(e.GetEventType() == 18);
    CHECK(e.GetEventPriority() == 74);
    CHECK(e.GetLifeTime() == 0);
    // Inherited CEvent behaviour stays (not editable-response).
    CHECK(!e.HasEditableResponse());
    CHECK(!e.IsCriminalEvent());

    // AffectsPed: fake ped buffer, CharCreatedBy at +0x548.
    alignas(8) static unsigned char pedBuf[0x550];
    std::memset(pedBuf, 0, sizeof(pedBuf));
    auto* ped = reinterpret_cast<CPed*>(pedBuf);

    // Mission-created (2): false, IsAlive not even asked,
    // alive or not.
    pedBuf[0x548] = 2;
    stubAlive = false;
    isAliveCalls = 0;
    CHECK(!e.AffectsPed(ped));
    stubAlive = true;
    CHECK(!e.AffectsPed(ped));
    CHECK(isAliveCalls == 0);

    // Everyone else: affected iff not alive.
    const unsigned char createdBys[] = {0, 1, 3, 255};
    for (unsigned char createdBy : createdBys) {
        pedBuf[0x548] = createdBy;
        stubAlive = false;
        CHECK(e.AffectsPed(ped));
        stubAlive = true;
        CHECK(!e.AffectsPed(ped));
    }
    CHECK(isAliveCalls == 8);

    // Clone resets accumulated time and persistence (quirk).
    e.m_iAccumulatedTime = 999;
    e.m_bIsPersistent = true;
    const int newsBefore = eventNewCalls;
    CEvent* cloneBase = e.Clone();
    CHECK(cloneBase != nullptr);
    CHECK(eventNewCalls == newsBefore + 1);
    auto* clone = static_cast<CEventRevived*>(cloneBase);
    CHECK(clone->m_iAccumulatedTime == 0);
    CHECK(!clone->m_bIsPersistent);
    CHECK(clone->GetEventType() == 18);
    CHECK(clone->GetEventPriority() == 74);
    const int deletesBefore = eventDeleteCalls;
    delete cloneBase; // D0 -> CEvent::operator delete
    CHECK(eventDeleteCalls == deletesBefore + 1);

    std::printf("test_event_revived OK\n");
    return 0;
}
