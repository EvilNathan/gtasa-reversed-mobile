// Host test for CEventPlayerCommandToGroupGather (reversed,
// not verified).
#undef NDEBUG
#include "../source/game/Events/EventPlayerCommandToGroupGather.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external used by
// EventPlayerCommandToGroupGather.cpp is already reversed
// elsewhere (CEvent, CEventEditableResponse,
// CEventPlayerCommandToGroup), so all stubs here are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for the class under test: the base
// vtables come from defining the base member functions
// below. The vptr is never asserted.
//
// The base AffectsPedGroup stub is controllable (its real
// leader/area-code logic is covered by
// test_event_player_command_to_group.cpp) so this test pins
// that Gather, unlike Attack, inherits it unchanged.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int baseCtorCalls = 0, baseDtorCalls = 0;
    int32 baseCtorType = -99;
    void* baseCtorPed = nullptr;
    void* baseDtorPed = nullptr;
    int baseAffectsCalls = 0;
    const void* baseAffectsThis = nullptr;
    void* baseAffectsGroup = nullptr;
    bool baseResult = true;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone, real ones
// win when linked together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    S.eventNewSize = size;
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

// CEventPlayerCommandToGroup is reversed in
// Events/EventPlayerCommandToGroup.cpp: weak definitions
// with its real observable defaults, except AffectsPedGroup
// which is controllable (see header note).
__attribute__((weak)) CEventPlayerCommandToGroup::
    CEventPlayerCommandToGroup(int32 type, CPed* ped)
    : m_iType(type), m_pPed(ped) {
    ++S.baseCtorCalls;
    S.baseCtorType = type;
    S.baseCtorPed = ped;
}
__attribute__((weak)) CEventPlayerCommandToGroup::
    ~CEventPlayerCommandToGroup() {
    ++S.baseDtorCalls;
    S.baseDtorPed = m_pPed;
}
__attribute__((weak)) int32 CEventPlayerCommandToGroup::GetLifeTime()
    const {
    return 0;
}
__attribute__((weak)) bool CEventPlayerCommandToGroup::AffectsPed(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEventPlayerCommandToGroup::AffectsPedGroup(
    CPedGroup* group) const {
    ++S.baseAffectsCalls;
    S.baseAffectsThis = this;
    S.baseAffectsGroup = group;
    return S.baseResult;
}
__attribute__((weak)) CEntity* CEventPlayerCommandToGroup::
    GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pPed);
}
__attribute__((weak)) bool CEventPlayerCommandToGroup::TakesPriorityOver(
    const CEvent&) const {
    return true;
}

int main() {
    char pedBuf[0x40] = {};
    auto* ped = reinterpret_cast<CPed*>(pedBuf);
    char groupBuf[0x40] = {};
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);

    // Ctor forwards GROUP_COMMAND_GATHER + ped; type/priority
    // constants; inherited base behaviour.
    {
        S = State{};
        {
            CEventPlayerCommandToGroupGather e(ped);
            CHECK(S.baseCtorCalls == 1);
            CHECK(S.baseCtorType ==
                  CEventPlayerCommandToGroup::GROUP_COMMAND_GATHER);
            CHECK(S.baseCtorType == 2);
            CHECK(S.baseCtorPed == pedBuf);
            CHECK(e.m_iType == 2 && e.m_pPed == ped);
            CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
            CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
            CHECK(e.m_iFacialTaskType == -1);
            CHECK(e.GetEventType() == 76);
            CHECK(e.GetEventPriority() == 45);
            CHECK(e.GetLifeTime() == 0);
            CHECK(!e.AffectsPed(ped)); // base: always false
            CHECK(e.GetSourceEntity() ==
                  reinterpret_cast<CEntity*>(pedBuf));
            CHECK(e.HasEditableResponse());
            CHECK(!e.IsCriminalEvent());
            CHECK(e.TakesPriorityOver(e)); // base: always true

            // AffectsPedGroup is the base one, unchanged
            // (unlike Attack): result passes through either
            // way, exactly one base call each.
            S.baseResult = true;
            CHECK(e.AffectsPedGroup(group));
            CHECK(S.baseAffectsCalls == 1);
            CHECK(S.baseAffectsThis == &e);
            CHECK(S.baseAffectsGroup == groupBuf);
            S.baseResult = false;
            CHECK(!e.AffectsPedGroup(group));
            CHECK(S.baseAffectsCalls == 2);
            // Also through the CEvent interface (slot 7).
            S.baseResult = true;
            const CEvent& asEvent = e;
            CHECK(asEvent.AffectsPedGroup(group));
            CHECK(S.baseAffectsCalls == 3);
        }
        CHECK(S.baseDtorCalls == 1 && S.baseDtorPed == pedBuf);
    }

    // Null ped is forwarded as-is.
    {
        S = State{};
        CEventPlayerCommandToGroupGather e(nullptr);
        CHECK(e.m_iType == 2 && !e.m_pPed && !e.GetSourceEntity());
        CHECK(S.baseCtorPed == nullptr);
    }

    // CloneEditable: fresh object, m_iType reset to 2 even if
    // mutated (quirk), ped carried over and re-registered via
    // the base ctor, editable/accumulated fields reset.
    {
        S = State{};
        CEventPlayerCommandToGroupGather e(ped);
        e.m_iType = 99;
        e.m_iAccumulatedTime = 1234;
        e.m_bIsPersistent = true;
        e.m_iTaskType = 42;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;
        CEvent* clone = e.CloneEditable();
        auto* gc =
            static_cast<CEventPlayerCommandToGroupGather*>(clone);
        CHECK(gc && gc != &e);
        CHECK(S.eventNewCalls == 1 && S.eventNewSize == 0x20);
        CHECK(gc->m_iType == 2 && gc->m_pPed == ped);
        CHECK(gc->m_iAccumulatedTime == 0 && !gc->m_bIsPersistent);
        CHECK(gc->m_bWitnessedFirstHand && gc->m_iTaskType == 200);
        CHECK(gc->m_iFacialTaskType == -1);
        CHECK(gc->GetEventType() == 76);
        CHECK(gc->GetEventPriority() == 45);
        CHECK(S.baseCtorCalls == 2 && S.baseCtorType == 2);
        delete clone; // D0: base dtor + operator delete
        CHECK(S.baseDtorCalls == 1 && S.eventDeleteCalls == 1);
    }

    // Clone through CEventEditableResponse::Clone: editable
    // fields copied over the reset clone.
    {
        S = State{};
        CEventPlayerCommandToGroupGather e(ped);
        e.m_iTaskType = 42;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;
        CEvent* clone = e.Clone();
        auto* gc =
            static_cast<CEventPlayerCommandToGroupGather*>(clone);
        CHECK(gc && gc->m_iType == 2 && gc->m_pPed == ped);
        CHECK(gc->m_iTaskType == 42 && gc->m_iFacialTaskType == 7);
        CHECK(!gc->m_bWitnessedFirstHand);
        delete clone;
        CHECK(S.eventDeleteCalls == 1);
    }

    if (failures == 0)
        std::printf("test_event_player_command_to_group_gather: OK\n");
    return failures ? 1 : 0;
}
