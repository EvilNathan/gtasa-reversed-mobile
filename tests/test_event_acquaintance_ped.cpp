// Host test for CEventAcquaintancePed (reversed, not verified).
#include "../source/game/Events/EventAcquaintancePed.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Externals already reversed elsewhere (CEntity reference
// bookkeeping, CPed::IsPlayer/IsAlive, CPedGroupMembership::
// IsMember/GetLeader, CPedGroups::AreInSameGroup/ms_groups,
// CEvent, CEventEditableResponse) get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions
// win when linked together. FindPlayerPed is not reversed yet
// and is weak-inert in tests/collision_stubs.cpp, so its stub
// here is strong. No libc/libm/std::/global new/delete stubs,
// and no vtable/typeinfo stubs for CEventAcquaintancePed
// itself: base vtables come from defining the base member
// functions below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* lastRegisterSlot = nullptr;
    int isPlayerCalls = 0, isAliveCalls = 0;
    int sameGroupRaw = 0, sameGroupCalls = 0;
    const void* sameGroupA = nullptr;
    const void* sameGroupB = nullptr;
    // IsMember keyed by membership pointer.
    const void* memberKey[8];
    int memberRaw[8];
    int memberKeyCount = 0;
    int isMemberCalls = 0;
    const void* lastMemberMembership = nullptr;
    const void* lastMemberPed = nullptr;
    // GetLeader keyed by membership pointer.
    const void* leaderKey[8];
    void* leaderValue[8];
    int leaderKeyCount = 0;
    int getLeaderCalls = 0;
    void* playerPed = nullptr;
    int findPlayerCalls = 0, findPlayerArg = 0;
    // GetEventType/GetEventPriority call order log (event ids,
    // priority calls logged as id + 100).
    int callLog[32];
    int callLogCount = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}
static void setMember(const void* membership, int raw) {
    for (int i = 0; i < S.memberKeyCount; ++i)
        if (S.memberKey[i] == membership) {
            S.memberRaw[i] = raw;
            return;
        }
    S.memberKey[S.memberKeyCount] = membership;
    S.memberRaw[S.memberKeyCount++] = raw;
}
static void setLeader(const void* membership, void* leader) {
    for (int i = 0; i < S.leaderKeyCount; ++i)
        if (S.leaderKey[i] == membership) {
            S.leaderValue[i] = leader;
            return;
        }
    S.leaderKey[S.leaderKeyCount] = membership;
    S.leaderValue[S.leaderKeyCount++] = leader;
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*,
                                                          void* slot) {
    ++S.registerRef;
    S.lastRegisterSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
// Fake ped fields: raw IsPlayer at +0x980, raw IsAlive at
// +0x984 (m_pFire +0x900 and m_pPlayerData +0x540 are real).
extern "C" __attribute__((weak)) void* stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(const void* ped) {
    ++S.isPlayerCalls;
    return asBool(at<int>(const_cast<void*>(ped), 0x980));
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    return asBool(at<int>(const_cast<void*>(ped), 0x984));
}
extern "C" __attribute__((weak)) void* stub_is_member(const void*,
                                                       const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_member(
    const void* membership, const void* ped) {
    ++S.isMemberCalls;
    S.lastMemberMembership = membership;
    S.lastMemberPed = ped;
    for (int i = 0; i < S.memberKeyCount; ++i)
        if (S.memberKey[i] == membership)
            return asBool(S.memberRaw[i]);
    return asBool(0);
}
extern "C" __attribute__((weak)) void* stub_get_leader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
extern "C" __attribute__((weak)) void* stub_get_leader(
    const void* membership) {
    ++S.getLeaderCalls;
    for (int i = 0; i < S.leaderKeyCount; ++i)
        if (S.leaderKey[i] == membership)
            return S.leaderValue[i];
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_same_group(const void*,
                                                        const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" __attribute__((weak)) void* stub_same_group(const void* a,
                                                        const void* b) {
    ++S.sameGroupCalls;
    S.sameGroupA = a;
    S.sameGroupB = b;
    return asBool(S.sameGroupRaw);
}
extern "C" __attribute__((weak)) char stub_ms_groups[8 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");
__attribute__((weak)) char stub_ms_groups[8 * 0x4A0] = {};

// ---- strong stub: not yet reversed -------------------------------
extern "C" void* stub_find_player_ped(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int arg) {
    ++S.findPlayerCalls;
    S.findPlayerArg = arg;
    return S.playerPed;
}

// CEvent is reversed in Events/Event.cpp: weak definitions here
// so this test links standalone, real ones win when linked
// together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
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

// CEventEditableResponse is reversed in
// Events/EventEditableResponse.cpp: weak definitions here so
// this test links standalone.
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::~CEventEditableResponse() =
    default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    return CloneEditable();
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}
__attribute__((weak)) CEvent*
CEventEditableResponse::CloneEditable() const {
    return nullptr;
}

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
static char* fakePed(int isPlayerRaw, int isAliveRaw) {
    char* p = fakeObj();
    at<int>(p, 0x980) = isPlayerRaw;
    at<int>(p, 0x984) = isAliveRaw;
    return p;
}

// Concrete acquaintance event for the abstract base.
struct TestEvent : CEventAcquaintancePed {
    int id;
    int type;
    int priority;
    TestEvent(CPed* ped, int id_, int type_, int priority_)
        : CEventAcquaintancePed(ped), id(id_), type(type_),
          priority(priority_) {}
    int32 GetEventType() const override {
        if (S.callLogCount < 32)
            S.callLog[S.callLogCount++] = id;
        return type;
    }
    int32 GetEventPriority() const override {
        if (S.callLogCount < 32)
            S.callLog[S.callLogCount++] = id + 100;
        return priority;
    }
    CEvent* CloneEditable() const override { return nullptr; }
};

int main() {
    char* ped = fakePed(0, 1);
    char* acq = fakePed(0, 1);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    CPed* acqPtr = reinterpret_cast<CPed*>(acq);

    // ---- ctor / dtor / accessors ----
    {
        TestEvent ev(acqPtr, 1, 36, 10);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterSlot == &ev.m_pAcquaintancePed);
        CHECK(ev.m_pAcquaintancePed == acqPtr);
        CHECK(ev.GetAcquaintancePed() == acqPtr);
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(acq));
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.CanBeInterruptedBySameEvent());
        CHECK(ev.HasEditableResponse()); // inherited slot
    }
    CHECK(S.cleanUpRef == 1);
    {
        TestEvent ev(nullptr, 1, 36, 10);
        CHECK(S.registerRef == 1); // no register for null
        CHECK(ev.GetSourceEntity() == nullptr);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null

    // ---- AffectsPed ----
    {
        TestEvent ev(acqPtr, 1, 36, 10);
        S.sameGroupRaw = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.sameGroupA == ped && S.sameGroupB == acq);
        S.sameGroupRaw = 1;
        CHECK(!ev.AffectsPed(pedPtr)); // same group
        S.sameGroupRaw = 2;            // bit 0 clear: not same
        CHECK(ev.AffectsPed(pedPtr));
        S.sameGroupRaw = 0;

        at<void*>(ped, 0x900) = ped; // m_pFire: ped on fire
        int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == aliveBefore); // fire gate first
        at<void*>(ped, 0x900) = nullptr;

        at<int>(ped, 0x984) = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // ped dead
        at<int>(ped, 0x984) = 2;       // bit 0 clear: dead
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x984) = 3; // bit 0 set: alive
        at<int>(acq, 0x984) = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // acquaintance dead
        at<int>(ped, 0x984) = 1;
        at<int>(acq, 0x984) = 1;
    }
    {
        TestEvent ev(nullptr, 1, 36, 10);
        const int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // null acquaintance
        CHECK(S.isAliveCalls == aliveBefore);
    }

    // ---- AffectsPedGroup ----
    char* group = fakeObj(0x4A0);
    CPedGroup* groupPtr = reinterpret_cast<CPedGroup*>(group);
    const void* membership = group + 0x10;
    // Player ped whose group id is 2.
    char* player = fakePed(1, 1);
    char* playerData = fakeObj(0x100);
    at<void*>(player, 0x540) = playerData;
    at<int>(playerData, 0x4C) = 2;
    S.playerPed = player;
    const void* playerMembership = stub_ms_groups + 2 * 0x4A0 + 0x10;
    setMember(membership, 0);
    setMember(playerMembership, 0);
    setLeader(membership, nullptr);
    {
        // Hate (36): no Like/Respect gates, affects.
        TestEvent ev(acqPtr, 1, 36, 10);
        S.callLogCount = 0;
        const int leaderBefore = S.getLeaderCalls;
        CHECK(ev.AffectsPedGroup(groupPtr));
        // GetEventType re-asked per comparison: 39?/38? twice.
        CHECK(S.callLogCount == 4);
        CHECK(S.getLeaderCalls == leaderBefore);
        CHECK(S.lastMemberMembership == membership);
        CHECK(S.lastMemberPed == acq);

        setMember(membership, 1);
        CHECK(!ev.AffectsPedGroup(groupPtr)); // already member
        setMember(membership, 2); // bit 0 clear: not member
        CHECK(ev.AffectsPedGroup(groupPtr));
        setMember(membership, 0);
    }
    {
        TestEvent ev(nullptr, 1, 39, 10);
        const int memberBefore = S.isMemberCalls;
        CHECK(!ev.AffectsPedGroup(nullptr)); // group untouched
        CHECK(S.isMemberCalls == memberBefore);
    }
    {
        // Respect (39): last-responded gate.
        TestEvent ev(acqPtr, 1, 39, 10);
        at<void*>(group, 0x00) = acq;
        S.callLogCount = 0;
        CHECK(!ev.AffectsPedGroup(groupPtr));
        CHECK(S.callLogCount == 1); // 39 matched at once
        at<void*>(group, 0x00) = ped;
        // Leader null -> player-group membership decides.
        S.callLogCount = 0;
        const int findBefore = S.findPlayerCalls;
        CHECK(ev.AffectsPedGroup(groupPtr));
        CHECK(S.callLogCount == 2); // one per block
        CHECK(S.findPlayerCalls == findBefore + 1);
        CHECK(S.findPlayerArg == -1);
        CHECK(S.lastMemberMembership == playerMembership);
        setMember(playerMembership, 1);
        CHECK(!ev.AffectsPedGroup(groupPtr)); // in player's group
        setMember(playerMembership, 0);
        at<void*>(group, 0x00) = nullptr;
    }
    {
        // Like (38): player leader gate, GetLeader asked twice.
        TestEvent ev(acqPtr, 1, 38, 10);
        char* leader = fakePed(1, 1);
        setLeader(membership, leader);
        S.callLogCount = 0;
        const int leaderBefore = S.getLeaderCalls;
        const int findBefore = S.findPlayerCalls;
        CHECK(!ev.AffectsPedGroup(groupPtr));
        CHECK(S.callLogCount == 4); // 39?/38? in both blocks
        CHECK(S.getLeaderCalls == leaderBefore + 2);
        CHECK(S.findPlayerCalls == findBefore); // player not asked

        at<int>(leader, 0x980) = 0; // non-player leader: proceeds
        CHECK(ev.AffectsPedGroup(groupPtr));
        at<int>(leader, 0x980) = 2; // bit 0 clear: not player
        CHECK(ev.AffectsPedGroup(groupPtr));
        at<int>(leader, 0x980) = 3; // bit 0 set: player
        CHECK(!ev.AffectsPedGroup(groupPtr));
        setLeader(membership, nullptr);
    }

    // ---- TakesPriorityOver: different types ----
    {
        char* otherPed = fakePed(0, 1);
        TestEvent mine(acqPtr, 1, 36, 10);
        TestEvent other(reinterpret_cast<CPed*>(otherPed), 2, 39, 5);
        S.callLogCount = 0;
        CHECK(mine.TakesPriorityOver(other)); // 10 >= 5
        // other type, my type, my priority, other priority.
        CHECK(S.callLogCount == 4);
        CHECK(S.callLog[0] == 2 && S.callLog[1] == 1);
        CHECK(S.callLog[2] == 101 && S.callLog[3] == 102);
        other.priority = 10;
        CHECK(mine.TakesPriorityOver(other)); // equal: >= wins
        other.priority = 11;
        CHECK(!mine.TakesPriorityOver(other));
    }
    // ---- TakesPriorityOver: same type, player beats non-player ----
    {
        char* otherPed = fakePed(0, 1);
        TestEvent mine(acqPtr, 1, 36, 10);
        TestEvent other(reinterpret_cast<CPed*>(otherPed), 2, 36, 99);
        at<int>(acq, 0x980) = 1;
        S.callLogCount = 0;
        CHECK(mine.TakesPriorityOver(other)); // priority ignored
        CHECK(S.callLogCount == 2);           // types only
        at<int>(otherPed, 0x980) = 1;
        CHECK(!mine.TakesPriorityOver(other)); // both player
        at<int>(acq, 0x980) = 0;
        at<int>(otherPed, 0x980) = 0;
        CHECK(!mine.TakesPriorityOver(other)); // neither player
        at<int>(acq, 0x980) = 2;               // bit 0 clear
        CHECK(!mine.TakesPriorityOver(other));
        at<int>(acq, 0x980) = 3; // bit 0 set
        CHECK(mine.TakesPriorityOver(other));
        at<int>(acq, 0x980) = 0;
    }
    {
        // Null acquaintances count as not-player on both sides.
        char* otherPed = fakePed(0, 1);
        TestEvent mineNull(nullptr, 1, 36, 10);
        TestEvent other(reinterpret_cast<CPed*>(otherPed), 2, 36, 10);
        CHECK(!mineNull.TakesPriorityOver(other));
        TestEvent mine(acqPtr, 1, 36, 10);
        TestEvent otherNull(nullptr, 2, 36, 10);
        at<int>(acq, 0x980) = 1;
        CHECK(mine.TakesPriorityOver(otherNull));
        at<int>(acq, 0x980) = 0;
    }

    if (failures == 0)
        std::printf("test_event_acquaintance_ped: OK\n");
    return failures ? 1 : 0;
}
