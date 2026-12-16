// Host test for CEventPlayerCommandToGroupAttack (reversed,
// not verified).
#undef NDEBUG
#include "../source/game/Events/EventPlayerCommandToGroupAttack.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external used by EventPlayerCommandToGroupAttack.cpp
// is already reversed elsewhere (CEvent,
// CEventEditableResponse, CEventPlayerCommandToGroup,
// CPedGroupMembership::GetMember), so all stubs here are weak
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
// the Attack layer: short-circuit on base false, member scan
// order, early exit, and the +0x58C bit-5 test.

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
    const void* memberThis = nullptr;
    int memberIndex[16] = {};
    int getMemberCalls = 0;
    void* members[7] = {};
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_get_member(const void*, int)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
extern "C" __attribute__((weak)) void* stub_get_member(
    const void* self, int index) {
    S.memberThis = self;
    if (S.getMemberCalls < 16)
        S.memberIndex[S.getMemberCalls] = index;
    ++S.getMemberCalls;
    return (index >= 0 && index <= 6) ? S.members[index] : nullptr;
}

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

// Fake ped with the CPedFlags byte at +0x58C set as given.
static char* fakePed(uint8 flagsByte) {
    char* p = static_cast<char*>(std::calloc(1, 0x600));
    p[0x58C] = static_cast<char>(flagsByte);
    return p;
}

int main() {
    char* pedBuf = fakePed(0);
    auto* ped = reinterpret_cast<CPed*>(pedBuf);
    char groupBuf[0x40] = {};
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);

    // Ctor forwards GROUP_COMMAND_ATTACK + ped; type/priority
    // constants; inherited base behaviour.
    {
        S = State{};
        {
            CEventPlayerCommandToGroupAttack e(ped);
            CHECK(S.baseCtorCalls == 1);
            CHECK(S.baseCtorType ==
                  CEventPlayerCommandToGroup::GROUP_COMMAND_ATTACK);
            CHECK(S.baseCtorType == 0);
            CHECK(S.baseCtorPed == pedBuf);
            CHECK(e.m_iType == 0 && e.m_pPed == ped);
            CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
            CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
            CHECK(e.m_iFacialTaskType == -1);
            CHECK(e.GetEventType() == 71);
            CHECK(e.GetEventPriority() == 44);
            CHECK(e.GetLifeTime() == 0);
            CHECK(!e.AffectsPed(ped)); // base: always false
            CHECK(e.GetSourceEntity() ==
                  reinterpret_cast<CEntity*>(pedBuf));
            CHECK(e.HasEditableResponse());
            CHECK(!e.IsCriminalEvent());
        }
        CHECK(S.baseDtorCalls == 1 && S.baseDtorPed == pedBuf);
    }

    // Null ped is forwarded as-is.
    {
        S = State{};
        CEventPlayerCommandToGroupAttack e(nullptr);
        CHECK(e.m_iType == 0 && !e.m_pPed && !e.GetSourceEntity());
        CHECK(S.baseCtorPed == nullptr);
    }

    // CloneEditable: fresh object, m_iType reset to 0 even if
    // mutated (quirk), ped carried over and re-registered via
    // the base ctor, editable/accumulated fields reset.
    {
        S = State{};
        CEventPlayerCommandToGroupAttack e(ped);
        e.m_iType = 99;
        e.m_iAccumulatedTime = 1234;
        e.m_bIsPersistent = true;
        e.m_iTaskType = 42;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;
        CEvent* clone = e.CloneEditable();
        auto* ac =
            static_cast<CEventPlayerCommandToGroupAttack*>(clone);
        CHECK(ac && ac != &e);
        CHECK(S.eventNewCalls == 1 && S.eventNewSize == 0x20);
        CHECK(ac->m_iType == 0 && ac->m_pPed == ped);
        CHECK(ac->m_iAccumulatedTime == 0 && !ac->m_bIsPersistent);
        CHECK(ac->m_bWitnessedFirstHand && ac->m_iTaskType == 200);
        CHECK(ac->m_iFacialTaskType == -1);
        CHECK(ac->GetEventType() == 71);
        CHECK(S.baseCtorCalls == 2 && S.baseCtorType == 0);
        delete clone; // D0: base dtor + operator delete
        CHECK(S.baseDtorCalls == 1 && S.eventDeleteCalls == 1);
    }

    // Clone through CEventEditableResponse::Clone: editable
    // fields copied over the reset clone.
    {
        S = State{};
        CEventPlayerCommandToGroupAttack e(ped);
        e.m_iTaskType = 42;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;
        CEvent* clone = e.Clone();
        auto* ac =
            static_cast<CEventPlayerCommandToGroupAttack*>(clone);
        CHECK(ac && ac->m_iType == 0 && ac->m_pPed == ped);
        CHECK(ac->m_iTaskType == 42 && ac->m_iFacialTaskType == 7);
        CHECK(!ac->m_bWitnessedFirstHand);
        delete clone;
        CHECK(S.eventDeleteCalls == 1);
    }

    // AffectsPedGroup: base false short-circuits, members are
    // never queried even if one would listen.
    {
        char* listener = fakePed(0x00);
        S = State{};
        S.baseResult = false;
        S.members[0] = listener;
        CEventPlayerCommandToGroupAttack e(ped);
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.baseAffectsCalls == 1);
        CHECK(S.baseAffectsThis == &e);
        CHECK(S.baseAffectsGroup == groupBuf);
        CHECK(S.getMemberCalls == 0);
        std::free(listener);
    }

    // Base true but no members at all -> false (quirk), all
    // seven slots queried in order on group+0x10.
    {
        S = State{};
        S.baseResult = true;
        CEventPlayerCommandToGroupAttack e(ped);
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);
        CHECK(S.memberThis == groupBuf + 0x10);
        for (int i = 0; i <= 6; ++i)
            CHECK(S.memberIndex[i] == i);
    }

    // Base true, every present member has bit 5 set
    // (bDoesntListenToPlayerGroupCommands) -> false.
    {
        char* deaf = fakePed(0x20);
        S = State{};
        S.baseResult = true;
        for (int i = 0; i <= 6; ++i)
            S.members[i] = deaf;
        CEventPlayerCommandToGroupAttack e(ped);
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);
        std::free(deaf);
    }

    // First listening member wins and stops the scan: nulls
    // and deaf members before it are passed over.
    {
        char* deaf = fakePed(0x20);
        char* listener = fakePed(0x00);
        S = State{};
        S.baseResult = true;
        S.members[0] = deaf;
        S.members[2] = listener;
        S.members[3] = deaf;
        CEventPlayerCommandToGroupAttack e(ped);
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 3); // stops at index 2
        CHECK(S.memberIndex[2] == 2);
        std::free(deaf);
        std::free(listener);
    }

    // Only the last member (index 6) listens -> true, full
    // scan; member 0 (leader slot) gets no exemption either
    // way.
    {
        char* deaf = fakePed(0x20);
        char* listener = fakePed(0x00);
        S = State{};
        S.baseResult = true;
        for (int i = 0; i <= 5; ++i)
            S.members[i] = deaf;
        S.members[6] = listener;
        CEventPlayerCommandToGroupAttack e(ped);
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);
        std::free(deaf);
        std::free(listener);
    }

    // Only bit 5 matters: 0xDF (all other bits set) listens,
    // 0xFF (bit 5 set among others) does not.
    {
        char* almostAll = fakePed(0xDF);
        char* all = fakePed(0xFF);
        S = State{};
        S.baseResult = true;
        S.members[0] = almostAll;
        CEventPlayerCommandToGroupAttack e(ped);
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 1);

        S.members[0] = all;
        S.getMemberCalls = 0;
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);
        std::free(almostAll);
        std::free(all);
    }

    std::free(pedBuf);
    if (failures == 0)
        std::printf("test_event_player_command_to_group_attack: OK\n");
    return failures ? 1 : 0;
}
