// Host test for CEventHighAngerAtPlayer (reversed, not
// verified).
#include "../source/game/Events/EventHighAngerAtPlayer.h"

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

// CEvent, CEventEditableResponse and CPed::IsAlive are
// already reversed elsewhere (Events/Event.cpp,
// Events/EventEditableResponse.cpp, Peds/Ped.cpp): weak
// definitions here so this test links standalone, real ones
// win when linked together. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for
// CEventHighAngerAtPlayer itself, and no vptr asserts.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static int isAliveCalls = 0;
static const void* lastIsAlivePed = nullptr;
static void* isAliveResult = reinterpret_cast<void*>(1);

__attribute__((weak)) void* StubIsAlive(const CPed* ped)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) void* StubIsAlive(const CPed* ped) {
    ++isAliveCalls;
    lastIsAlivePed = ped;
    return isAliveResult;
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

__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::
    ~CEventEditableResponse() = default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    auto* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    return clone;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}

int main() {
    alignas(8) static unsigned char pedBuf[0x10];
    auto* ped = reinterpret_cast<CPed*>(pedBuf);

    {
        CEventHighAngerAtPlayer e;
        CHECK(sizeof(CEventHighAngerAtPlayer) == 0x18);
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
        CHECK(e.m_bWitnessedFirstHand);
        CHECK(e.m_iTaskType == 200);
        CHECK(e.m_iFacialTaskType == -1);

        // Inline virtuals.
        CHECK(e.GetEventType() == 51);
        CHECK(e.GetEventPriority() == 34);
        CHECK(e.GetLifeTime() == 0);
        // Inherited editable-response behaviour.
        CHECK(e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent());
        CHECK(e.GetSourceEntity() == nullptr);

        // AffectsPed is exactly IsAlive(ped): alive ped
        // affected, dead ped not, bit 0 only (quirk: the
        // original returns IsAlive's w0 unnormalised).
        isAliveResult = reinterpret_cast<void*>(1);
        CHECK(e.AffectsPed(ped));
        CHECK(lastIsAlivePed == pedBuf);
        isAliveResult = nullptr;
        CHECK(!e.AffectsPed(ped));
        isAliveResult = reinterpret_cast<void*>(2);
        CHECK(!e.AffectsPed(ped));
        isAliveResult = reinterpret_cast<void*>(3);
        CHECK(e.AffectsPed(ped));
        CHECK(isAliveCalls == 4);
    }

    // CloneEditable plain-constructs: accumulated time,
    // persistence and editable fields reset (quirk).
    CEventHighAngerAtPlayer e;
    e.m_iAccumulatedTime = 999;
    e.m_bIsPersistent = true;
    e.m_bWitnessedFirstHand = false;
    e.m_iTaskType = 1234;
    e.m_iFacialTaskType = 56;
    const int newsBefore = eventNewCalls;
    CEvent* cloneBase = e.CloneEditable();
    CHECK(cloneBase != nullptr);
    CHECK(eventNewCalls == newsBefore + 1);
    auto* clone =
        static_cast<CEventHighAngerAtPlayer*>(cloneBase);
    CHECK(clone->m_iAccumulatedTime == 0);
    CHECK(!clone->m_bIsPersistent);
    CHECK(clone->m_bWitnessedFirstHand);
    CHECK(clone->m_iTaskType == 200);
    CHECK(clone->m_iFacialTaskType == -1);
    CHECK(clone->GetEventType() == 51);
    CHECK(clone->GetEventPriority() == 34);
    CHECK(clone->GetLifeTime() == 0);

    const int deletesBefore = eventDeleteCalls;
    delete cloneBase; // D0 -> CEvent::operator delete
    CHECK(eventDeleteCalls == deletesBefore + 1);

    // Base Clone() copies the editable fields over the
    // reset clone, but not accumulated time/persistence.
    CEvent* clone2Base = e.Clone();
    auto* clone2 =
        static_cast<CEventHighAngerAtPlayer*>(clone2Base);
    CHECK(clone2->m_iAccumulatedTime == 0);
    CHECK(!clone2->m_bIsPersistent);
    CHECK(!clone2->m_bWitnessedFirstHand);
    CHECK(clone2->m_iTaskType == 1234);
    CHECK(clone2->m_iFacialTaskType == 56);
    delete clone2Base;

    std::printf("test_event_high_anger_at_player OK\n");
    return 0;
}
