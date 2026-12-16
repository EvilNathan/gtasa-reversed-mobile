// Host test for CEventPlayerCommandToGroup (reversed, not
// verified).
#include "../source/game/Events/EventPlayerCommandToGroup.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

// Every external used by EventPlayerCommandToGroup.cpp is
// already reversed elsewhere (CEntity reference bookkeeping,
// CPedGroupMembership::GetLeader/GetMember, CPed::IsPlayer,
// CEvent, CEventEditableResponse), so all stubs here are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventPlayerCommandToGroup
// itself: the base vtables come from defining the base member
// functions below.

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
    void* registerThis = nullptr;
    void* registerSlot = nullptr;
    void* cleanUpThis = nullptr;
    void* cleanUpSlot = nullptr;
    const void* leaderThis = nullptr;
    void* leader = nullptr;
    int getLeaderCalls = 0;
    const void* memberThis = nullptr;
    int memberIndex[16] = {};
    int getMemberCalls = 0;
    void* members[7] = {};
    const void* isPlayerThis = nullptr;
    int isPlayerRaw = 1;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* slot) {
    ++S.registerRef;
    S.registerThis = self;
    S.registerSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void* slot) {
    ++S.cleanUpRef;
    S.cleanUpThis = self;
    S.cleanUpSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_get_leader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
extern "C" __attribute__((weak)) void* stub_get_leader(
    const void* self) {
    ++S.getLeaderCalls;
    S.leaderThis = self;
    return S.leader;
}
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
extern "C" __attribute__((weak)) void* stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(
    const void* self) {
    S.isPlayerThis = self;
    return asBool(S.isPlayerRaw);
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

// ---- concrete subclass (the class under test is abstract) -------
struct FakeCommand : CEventPlayerCommandToGroup {
    FakeCommand(int32 type, CPed* ped)
        : CEventPlayerCommandToGroup(type, ped) {}
    int32 GetEventType() const override { return 999; }
    int32 GetEventPriority() const override { return 1; }
    CEvent* CloneEditable() const override {
        return new FakeCommand(m_iType, m_pPed);
    }
};

static char* fakePed(uint8 areaCode) {
    char* p = static_cast<char*>(std::calloc(1, 0x100));
    p[0x4B] = static_cast<char>(areaCode);
    return p;
}

int main() {
    char* pedBuf = fakePed(3);
    auto* ped = reinterpret_cast<CPed*>(pedBuf);
    char groupBuf[0x40] = {};
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);

    // Ctor / getters / dtor, enum and out-of-range types alike.
    for (int32 type : {0, 1, 2, 99, -1}) {
        S = State{};
        {
            FakeCommand e(type, ped);
            CHECK(e.m_iType == type); // stored unchecked (quirk)
            CHECK(e.m_pPed == ped);
            CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
            CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
            CHECK(e.m_iFacialTaskType == -1);
            CHECK(S.registerRef == 1 && S.registerThis == pedBuf);
            CHECK(S.registerSlot == &e.m_pPed);
            CHECK(e.GetLifeTime() == 0);
            CHECK(!e.AffectsPed(ped)); // always false (quirk)
            CHECK(!e.AffectsPed(nullptr));
            CHECK(e.GetSourceEntity() ==
                  reinterpret_cast<CEntity*>(pedBuf));
            CHECK(e.HasEditableResponse());
            CHECK(!e.IsCriminalEvent()); // inherited CEvent body
        }
        CHECK(S.cleanUpRef == 1 && S.cleanUpThis == pedBuf);
    }
    CHECK(CEventPlayerCommandToGroup::GROUP_COMMAND_ATTACK == 0);
    CHECK(CEventPlayerCommandToGroup::GROUP_COMMAND_RETREAT == 1);
    CHECK(CEventPlayerCommandToGroup::GROUP_COMMAND_GATHER == 2);

    // Null ped: no registration, no cleanup, null source.
    {
        S = State{};
        {
            FakeCommand e(2, nullptr);
            CHECK(!e.m_pPed && !e.GetSourceEntity());
            CHECK(S.registerRef == 0);
        }
        CHECK(S.cleanUpRef == 0);
    }

    // TakesPriorityOver always true, even against itself.
    {
        FakeCommand e(0, ped), other(2, nullptr);
        CHECK(e.TakesPriorityOver(other));
        CHECK(e.TakesPriorityOver(e));
        CHECK(other.TakesPriorityOver(e));
    }

    // Clone through the editable-response Clone: fresh base
    // fields overwritten by the source's editable fields,
    // type/ped carried over and re-registered.
    {
        S = State{};
        FakeCommand e(1, ped);
        e.m_iTaskType = 42;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;
        CEvent* clone = e.Clone();
        auto* fc = static_cast<FakeCommand*>(clone);
        CHECK(fc && fc->m_iType == 1 && fc->m_pPed == ped);
        CHECK(fc->m_iTaskType == 42 && fc->m_iFacialTaskType == 7);
        CHECK(!fc->m_bWitnessedFirstHand);
        CHECK(S.registerRef == 2);
        delete clone;
        CHECK(S.cleanUpRef == 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // AffectsPedGroup: null leader -> false, members untouched;
    // membership this is group+0x10.
    {
        S = State{};
        S.leader = nullptr;
        FakeCommand e(0, ped);
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getLeaderCalls == 1);
        CHECK(S.leaderThis == groupBuf + 0x10);
        CHECK(S.getMemberCalls == 0);
    }

    // Non-player leader (IsPlayer bit 0 clear, raw 2) -> false;
    // raw 3 has bit 0 set and passes the gate (quirk).
    {
        char* leaderBuf = fakePed(5);
        S = State{};
        S.leader = leaderBuf;
        S.isPlayerRaw = 2;
        FakeCommand e(0, ped);
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.isPlayerThis == leaderBuf);
        CHECK(S.getMemberCalls == 0);
        S.isPlayerRaw = 3;
        CHECK(e.AffectsPedGroup(group)); // all members null
        CHECK(S.getMemberCalls == 7);
        CHECK(S.memberThis == groupBuf + 0x10);
        for (int i = 0; i <= 6; ++i)
            CHECK(S.memberIndex[i] == i);
        std::free(leaderBuf);
    }

    // Matching area codes (nulls skipped) -> true; first
    // mismatch -> false at once, later members not queried.
    {
        char* leaderBuf = fakePed(5);
        char* sameBuf = fakePed(5);
        char* diffBuf = fakePed(6);
        S = State{};
        S.leader = leaderBuf;
        S.members[0] = sameBuf;
        S.members[3] = sameBuf;
        S.members[6] = sameBuf;
        FakeCommand e(2, nullptr);
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);

        S.members[3] = diffBuf;
        S.getMemberCalls = 0;
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 4); // stops at index 3

        // Leader's own slot mismatching also fails: every
        // present member 0..6 is compared, no exemption.
        S.members[0] = diffBuf;
        S.members[3] = sameBuf;
        S.getMemberCalls = 0;
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 1);
        std::free(leaderBuf);
        std::free(sameBuf);
        std::free(diffBuf);
    }

    std::free(pedBuf);
    if (failures == 0)
        std::printf("test_event_player_command_to_group: OK\n");
    return failures ? 1 : 0;
}
