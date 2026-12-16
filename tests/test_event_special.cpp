// Host test for CEventSpecial (reversed, not verified).
#undef NDEBUG
#include "../source/game/Events/EventSpecial.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>

// CEvent / CEventEditableResponse are already reversed
// elsewhere (Events/Event.cpp, Events/EventEditableResponse.cpp):
// weak definitions here so this test links standalone, real
// ones win when linked together. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for CEventSpecial itself.

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                               \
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
__attribute__((weak)) bool CEventEditableResponse::
    HasEditableResponse() const {
    return true;
}

int main() {
    // Ctor: inherited defaults, no own members.
    CEventSpecial e;
    CHECK(sizeof(CEventSpecial) == 0x18);
    CHECK(e.m_iAccumulatedTime == 0);
    CHECK(!e.m_bIsPersistent);
    CHECK(e.m_bWitnessedFirstHand);
    CHECK(e.m_iTaskType == 200);
    CHECK(e.m_iFacialTaskType == -1);

    // Inline virtuals.
    CHECK(e.GetEventType() == 42);
    CHECK(e.GetEventPriority() == 52);
    CHECK(e.GetLifeTime() == 0);
    // Inherited editable-response behaviour stays.
    CHECK(e.HasEditableResponse());
    CHECK(!e.IsCriminalEvent());
    CHECK(e.GetSourceEntity() == nullptr);

    // AffectsPed: unconditionally true, ped never read —
    // nullptr included (quirk).
    CHECK(e.AffectsPed(nullptr));
    alignas(8) static unsigned char pedBuf[16];
    CHECK(e.AffectsPed(reinterpret_cast<CPed*>(pedBuf)));

    // CloneEditable resets every inherited field (quirk).
    e.m_iAccumulatedTime = 999;
    e.m_bIsPersistent = true;
    e.m_bWitnessedFirstHand = false;
    e.m_iTaskType = 7;
    e.m_iFacialTaskType = 9;
    const int newsBefore = eventNewCalls;
    CEvent* cloneBase = e.CloneEditable();
    CHECK(cloneBase != nullptr);
    CHECK(eventNewCalls == newsBefore + 1);
    auto* clone = static_cast<CEventSpecial*>(cloneBase);
    CHECK(clone->m_iAccumulatedTime == 0);
    CHECK(!clone->m_bIsPersistent);
    CHECK(clone->m_bWitnessedFirstHand);
    CHECK(clone->m_iTaskType == 200);
    CHECK(clone->m_iFacialTaskType == -1);
    CHECK(clone->GetEventType() == 42);
    CHECK(clone->GetEventPriority() == 52);
    CHECK(clone->AffectsPed(nullptr));
    const int deletesBefore = eventDeleteCalls;
    delete cloneBase; // D0 -> CEvent::operator delete
    CHECK(eventDeleteCalls == deletesBefore + 1);

    // Inherited Clone(): editable fields copied over the reset
    // clone, accumulated time / persistence still reset.
    CEvent* clone2Base = e.Clone();
    CHECK(clone2Base != nullptr);
    auto* clone2 = static_cast<CEventSpecial*>(clone2Base);
    CHECK(clone2->m_iAccumulatedTime == 0);
    CHECK(!clone2->m_bIsPersistent);
    CHECK(!clone2->m_bWitnessedFirstHand);
    CHECK(clone2->m_iTaskType == 7);
    CHECK(clone2->m_iFacialTaskType == 9);
    delete clone2Base;

    std::printf("test_event_special OK\n");
    return 0;
}
