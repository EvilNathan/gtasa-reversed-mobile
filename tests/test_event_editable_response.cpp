// Host test for CEventEditableResponse (reversed, not verified).
#include "../source/game/Events/EventEditableResponse.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; not-yet-reversed externals get strong
// test-only stubs. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventEditableResponse itself: the
// base vtable comes from defining the CEvent members below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct DecisionCall {
    void* self = nullptr;
    void* pedOrGroup = nullptr;
    int32 eventType = 0, sourceType = 0;
    bool inVehicle = false;
    int32 a = 0, b = 0, c = 0, d = 0;
    bool e = false;
};
struct State {
    int eventNewCalls = 0, eventDeleteCalls = 0;
    int decisionCtorCalls = 0;
    int sourceType = 3, sourceCalls = 0;
    DecisionCall lastPedDecision, lastGroupDecision;
    int pedDecisionCalls = 0, groupDecisionCalls = 0;
    int16 pedDecisionTask = 42, pedDecisionFacial = 7;
    int16 groupDecisionResults[4] = {55, 55, 55, 55};
    void* playerPed = nullptr;
    void* leader = nullptr;
    int leaderCalls = 0;
    void* members[8] = {};
    int memberCalls = 0;
    void* groupForPed = nullptr;
    bool informGroupResult = true, informFriendsResult = true;
    int informGroupCalls = 0, informFriendsCalls = 0;
    void* informGroupPed = nullptr;
    void* informGroupGroup = nullptr;
    void* informFriendsRecipients[20] = {};
    int16 queuedTaskType = -1;
    bool queuedWitnessed = true;
    int acquaintanceCalls = 0;
    int findPlayerCalls = 0;
    void* findPlayerResult = nullptr;
    int eventGroupAddCalls = 0;
    void* eventGroupAddThis[8] = {};
    bool eventGroupAddPersistent = true;
    int lookAtCalls = 0;
    void* lookAtSelf = nullptr;
    char lookAtName[32] = {};
    void* lookAtPed = nullptr;
    void* lookAtEntity = nullptr;
    int32 lookAtDuration = 0, lookAtBone = 0;
    void* lookAtOffset = nullptr;
    int lookAtKeep = -1, lookAtBlend = 0, lookAtPriority = 0;
    int lookAtForce = -1;
    float lookAtSpeed = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
// Ped with intelligence block; simple-transform position set.
static char* fakePed(float x = 0, float y = 0, float z = 0) {
    char* ped = fakeObj();
    at<void*>(ped, 0x538) = fakeObj(0x400);
    at<float>(ped, 0x08) = x;
    at<float>(ped, 0x0C) = y;
    at<float>(ped, 0x10) = z;
    return ped;
}
static void captureQueued(void* event) {
    S.queuedTaskType = at<int16>(event, 0x0E);
    S.queuedWitnessed = at<uint8>(event, 0x0D) != 0;
}

// ---- weak stubs: already reversed elsewhere ----------------------
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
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

extern "C" __attribute__((weak)) void* stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(const void* p) {
    return asBool(p == S.playerPed);
}
extern "C" __attribute__((weak)) void* stub_get_leader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
extern "C" __attribute__((weak)) void* stub_get_leader(const void*) {
    ++S.leaderCalls;
    return S.leader;
}
extern "C" __attribute__((weak)) void* stub_get_member(const void*,
                                                        int32)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
extern "C" __attribute__((weak)) void* stub_get_member(const void*,
                                                        int32 i) {
    ++S.memberCalls;
    return (i >= 0 && i < 8) ? S.members[i] : nullptr;
}
extern "C" __attribute__((weak)) void* stub_event_group_add(void*,
                                                             void*,
                                                             bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void* stub_event_group_add(
    void* self, void* event, bool persistent) {
    if (S.eventGroupAddCalls < 8)
        S.eventGroupAddThis[S.eventGroupAddCalls] = self;
    ++S.eventGroupAddCalls;
    S.eventGroupAddPersistent = persistent;
    captureQueued(event);
    return nullptr;
}
__attribute__((weak)) char g_ikChainMan[16];
extern "C" __attribute__((weak)) void stub_look_at(
    void*, char*, void*, void*, int32, int32, void*, uint8, float,
    int32, int32, uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
extern "C" __attribute__((weak)) void stub_look_at(
    void* self, char* name, void* ped, void* entity, int32 duration,
    int32 bone, void* offset, uint8 keep, float speed, int32 blend,
    int32 priority, uint8 force) {
    ++S.lookAtCalls;
    S.lookAtSelf = self;
    std::strncpy(S.lookAtName, name, sizeof(S.lookAtName) - 1);
    S.lookAtPed = ped;
    S.lookAtEntity = entity;
    S.lookAtDuration = duration;
    S.lookAtBone = bone;
    S.lookAtOffset = offset;
    S.lookAtKeep = keep;
    S.lookAtSpeed = speed;
    S.lookAtBlend = blend;
    S.lookAtPriority = priority;
    S.lookAtForce = force;
}

// ---- strong stubs: not yet reversed ------------------------------
extern "C" void stub_decision_ctor(void*)
    asm("_ZN19CDecisionMakerTypesC2Ev");
extern "C" void stub_decision_ctor(void*) { ++S.decisionCtorCalls; }
void* stub_m_pPedDecisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE") = nullptr;

extern "C" int16 stub_make_decision_ped(void*, const void*, int32,
                                        int32, bool, int32, int32,
                                        int32, int32, bool, int16&,
                                        int16&)
    asm("_ZNK19CDecisionMakerTypes12MakeDecisionERK4CPediibiiiibRsS3_");
extern "C" int16 stub_make_decision_ped(
    void* self, const void* ped, int32 eventType, int32 sourceType,
    bool inVehicle, int32 a, int32 b, int32 c, int32 d, bool e,
    int16& taskType, int16& facialTaskType) {
    ++S.pedDecisionCalls;
    S.lastPedDecision = {self, const_cast<void*>(ped), eventType,
                         sourceType, inVehicle, a, b, c, d, e};
    taskType = S.pedDecisionTask;
    facialTaskType = S.pedDecisionFacial;
    return taskType;
}
extern "C" int16 stub_make_decision_group(void*, const void*, int32,
                                          int32, bool, int32, int32,
                                          int32, int32)
    asm("_ZNK19CDecisionMakerTypes12MakeDecisionERK9CPedGroupiibiiii");
extern "C" int16 stub_make_decision_group(
    void* self, const void* group, int32 eventType, int32 sourceType,
    bool inVehicle, int32 a, int32 b, int32 c, int32 d) {
    S.lastGroupDecision = {self, const_cast<void*>(group), eventType,
                           sourceType, inVehicle, a, b, c, d, false};
    int16 result = S.groupDecisionResults[S.groupDecisionCalls < 4
                                              ? S.groupDecisionCalls
                                              : 3];
    ++S.groupDecisionCalls;
    return result;
}
extern "C" int32 stub_source_type(const void*, const void*)
    asm("_ZN12CEventSource22ComputeEventSourceTypeERK6CEventRK4CPed");
extern "C" int32 stub_source_type(const void*, const void*) {
    ++S.sourceCalls;
    return S.sourceType;
}
extern "C" void* stub_get_peds_group(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" void* stub_get_peds_group(const void*) {
    return S.groupForPed;
}
extern "C" bool stub_inform_group_add(void*, void*, void*)
    asm("_ZN22CInformGroupEventQueue3AddEP4CPedP9CPedGroupP6CEvent");
extern "C" bool stub_inform_group_add(void* ped, void* group,
                                      void* event) {
    ++S.informGroupCalls;
    S.informGroupPed = ped;
    S.informGroupGroup = group;
    captureQueued(event);
    return S.informGroupResult;
}
extern "C" bool stub_inform_friends_add(void*, void*)
    asm("_ZN24CInformFriendsEventQueue3AddEP4CPedP6CEvent");
extern "C" bool stub_inform_friends_add(void* ped, void* event) {
    if (S.informFriendsCalls < 20)
        S.informFriendsRecipients[S.informFriendsCalls] = ped;
    ++S.informFriendsCalls;
    captureQueued(event);
    return S.informFriendsResult;
}
extern "C" uint32 stub_get_acquaintances(const void*, int32)
    asm("_ZNK13CAcquaintance16GetAcquaintancesEi");
extern "C" uint32 stub_get_acquaintances(const void* self, int32) {
    ++S.acquaintanceCalls;
    return *static_cast<const uint32*>(self);
}
extern "C" uint32 stub_get_ped_flag(int32)
    asm("_ZN8CPedType10GetPedFlagEi");
extern "C" uint32 stub_get_ped_flag(int32 type) {
    return 1u << type;
}
extern "C" void* stub_find_player_ped(int32) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int32) {
    ++S.findPlayerCalls;
    return S.findPlayerResult;
}

// ---- fake event ----------------------------------------------------
struct FakeEvent : CEventEditableResponse {
    int32 type = 9;
    CEntity* source = nullptr;
    bool informOccupants = false;
    int* cloneCalls = nullptr;

    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return 10; }
    int32 GetLifeTime() const override { return 0; }
    CEntity* GetSourceEntity() const override { return source; }
    bool DoInformVehicleOccupants(CPed*) const override {
        return informOccupants;
    }
    CEvent* CloneEditable() const override {
        if (cloneCalls)
            ++*cloneCalls;
        FakeEvent* clone = new FakeEvent();
        clone->type = type;
        clone->source = source;
        clone->informOccupants = informOccupants;
        // Preset fields Clone() must overwrite with the source's.
        clone->m_bWitnessedFirstHand = false;
        clone->m_iTaskType = 999;
        clone->m_iFacialTaskType = 888;
        return clone;
    }
};

int main() {
    char* ped = fakePed();
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);

    // ---- ctor / Clone / WillRespond ----
    {
        FakeEvent ev;
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand);
        CHECK(ev.m_iTaskType == 200 && ev.m_iFacialTaskType == -1);
        CHECK(ev.HasEditableResponse());
        CHECK(!ev.WillRespond());
        ev.m_iTaskType = 201;
        ev.m_iFacialTaskType = 5;
        CHECK(ev.WillRespond());
        int clones = 0;
        ev.cloneCalls = &clones;
        CEvent* raw = ev.Clone();
        CHECK(clones == 1 && raw != nullptr);
        auto* clone = static_cast<FakeEvent*>(raw);
        CHECK(clone->m_iTaskType == 201);
        CHECK(clone->m_iFacialTaskType == 5);
        CHECK(clone->m_bWitnessedFirstHand);
        delete raw;
    }

    // ---- ComputeResponseTaskType(CPed*, bool) ----
    {
        FakeEvent ev;
        ev.m_iTaskType = 201;
        ev.ComputeResponseTaskType(pedPtr, true);
        CHECK(S.pedDecisionCalls == 0); // already decided
        ev.m_iTaskType = 200;
        at<uint32>(ped, 0x584) = 1u << 8; // bInVehicle
        ev.ComputeResponseTaskType(pedPtr, true);
        CHECK(S.decisionCtorCalls == 1); // lazy singleton built
        CHECK(stub_m_pPedDecisionTypes != nullptr);
        CHECK(S.pedDecisionCalls == 1);
        CHECK(ev.m_iTaskType == 42 && ev.m_iFacialTaskType == 7);
        CHECK(S.lastPedDecision.self == stub_m_pPedDecisionTypes);
        CHECK(S.lastPedDecision.pedOrGroup == ped);
        CHECK(S.lastPedDecision.eventType == 9);
        CHECK(S.lastPedDecision.sourceType == 3);
        CHECK(S.lastPedDecision.inVehicle);
        CHECK(S.lastPedDecision.a == 1700 && S.lastPedDecision.b == 1200);
        CHECK(S.lastPedDecision.c == 300 && S.lastPedDecision.d == -1);
        CHECK(S.lastPedDecision.e);
        at<uint32>(ped, 0x584) = 0;
    }

    // ---- ComputeResponseTaskOfType ----
    {
        FakeEvent ev;
        ev.m_iTaskType = 77; // not consulted, not written
        S.pedDecisionTask = 1200;
        CHECK(ev.ComputeResponseTaskOfType(pedPtr, 1200));
        CHECK(!ev.ComputeResponseTaskOfType(pedPtr, 1700));
        CHECK(ev.m_iTaskType == 77);
        CHECK(S.decisionCtorCalls == 1); // singleton reused
        CHECK(S.lastPedDecision.a == -1 && S.lastPedDecision.b == -1);
        CHECK(S.lastPedDecision.c == -1 && S.lastPedDecision.d == -1);
        CHECK(!S.lastPedDecision.e && !S.lastPedDecision.inVehicle);
    }

    // ---- ComputeResponseTaskType(CPedGroup*) ----
    {
        char* group = fakeObj(0x100);
        CPedGroup* groupPtr = reinterpret_cast<CPedGroup*>(group);
        char* leader = fakePed();
        char* member = fakePed();
        at<uint32>(leader, 0x584) = 1u << 8;

        // Non-player leader decides.
        S.leader = leader;
        S.playerPed = nullptr;
        S.groupDecisionCalls = 0;
        S.groupDecisionResults[0] = 55;
        S.leaderCalls = 0;
        S.memberCalls = 0;
        FakeEvent ev;
        ev.ComputeResponseTaskType(groupPtr);
        CHECK(ev.m_iTaskType == 55);
        CHECK(S.groupDecisionCalls == 1 && S.memberCalls == 0);
        CHECK(S.leaderCalls == 1);
        CHECK(S.lastGroupDecision.pedOrGroup == group);
        CHECK(S.lastGroupDecision.a == 1200 &&
              S.lastGroupDecision.b == 1700); // swapped vs ped
        CHECK(S.lastGroupDecision.c == 300 &&
              S.lastGroupDecision.d == -1);
        CHECK(S.lastGroupDecision.inVehicle);

        // Player leader: first member decides 200, then the
        // player leader is asked again.
        S.playerPed = leader;
        S.members[0] = nullptr;
        S.members[1] = member;
        S.groupDecisionCalls = 0;
        S.groupDecisionResults[0] = 200;
        S.groupDecisionResults[1] = 66;
        S.leaderCalls = 0;
        S.memberCalls = 0;
        FakeEvent ev2;
        ev2.ComputeResponseTaskType(groupPtr);
        CHECK(ev2.m_iTaskType == 66);
        CHECK(S.groupDecisionCalls == 2 && S.memberCalls == 2);
        CHECK(S.leaderCalls == 4); // 1 + 3 in the second phase

        // Nobody at all: no decision, task stays 200.
        S.leader = nullptr;
        S.playerPed = nullptr;
        for (auto& m : S.members)
            m = nullptr;
        S.groupDecisionCalls = 0;
        S.memberCalls = 0;
        FakeEvent ev3;
        ev3.ComputeResponseTaskType(groupPtr);
        CHECK(ev3.m_iTaskType == 200);
        CHECK(S.groupDecisionCalls == 0 && S.memberCalls == 7);

        // Non-player leader decides 200: second phase bails on
        // the IsPlayer test.
        S.leader = leader;
        S.groupDecisionCalls = 0;
        S.groupDecisionResults[0] = 200;
        FakeEvent ev4;
        ev4.ComputeResponseTaskType(groupPtr);
        CHECK(ev4.m_iTaskType == 200);
        CHECK(S.groupDecisionCalls == 1);
    }

    // ---- InformGroup ----
    {
        FakeEvent ev;
        int clones = 0;
        ev.cloneCalls = &clones;
        S.groupForPed = nullptr;
        CHECK(ev.InformGroup(pedPtr)); // true even with no group
        CHECK(clones == 0 && S.informGroupCalls == 0);

        char* group = fakeObj(0x100);
        S.groupForPed = group;
        S.informGroupResult = true;
        const int deletes = S.eventDeleteCalls;
        CHECK(ev.InformGroup(pedPtr));
        CHECK(clones == 1 && S.informGroupCalls == 1);
        CHECK(S.informGroupPed == ped && S.informGroupGroup == group);
        CHECK(S.queuedTaskType == 200 && !S.queuedWitnessed);
        CHECK(S.eventDeleteCalls == deletes); // queue owns clone

        S.informGroupResult = false;
        CHECK(ev.InformGroup(pedPtr));
        CHECK(S.eventDeleteCalls == deletes + 1); // clone deleted
    }

    // ---- InformRespectedFriends ----
    {
        FakeEvent ev;
        ev.m_bWitnessedFirstHand = false;
        CHECK(!ev.InformRespectedFriends(pedPtr));
        ev.m_bWitnessedFirstHand = true;
        void* intel = at<void*>(ped, 0x538);
        at<int32>(intel, 0x170) = 0;
        CHECK(!ev.InformRespectedFriends(pedPtr));
        at<int32>(intel, 0x170) = -2;
        const int acq = S.acquaintanceCalls;
        CHECK(!ev.InformRespectedFriends(pedPtr));
        CHECK(S.acquaintanceCalls == acq + 1); // asked before bail

        // Respected = friend type flag in ped's acquaintances.
        at<int32>(ped, 0x720) = 1;
        at<uint32>(ped, 0x63C) = 1u << 2;
        at<int32>(intel, 0x170) = 2;   // max friends
        at<float>(intel, 0x174) = 10;  // max distance
        char* farFriend = fakePed(100, 0, 0);
        char* stranger = fakePed(1, 0, 0);
        char* friend1 = fakePed(3, 4, 0);
        char* friend2 = fakePed(0, 0, 9);
        char* friend3 = fakePed(1, 1, 1);
        at<int32>(farFriend, 0x720) = 2;
        at<int32>(stranger, 0x720) = 3;
        at<int32>(friend1, 0x720) = 2;
        at<int32>(friend2, 0x720) = 2;
        at<int32>(friend3, 0x720) = 2;
        at<void*>(intel, 0x228 + 0 * 8) = farFriend;
        at<void*>(intel, 0x228 + 1 * 8) = stranger;
        at<void*>(intel, 0x228 + 2 * 8) = friend1;
        at<void*>(intel, 0x228 + 3 * 8) = friend2;
        at<void*>(intel, 0x228 + 4 * 8) = friend3;
        S.informFriendsCalls = 0;
        S.informFriendsResult = true;
        CHECK(ev.InformRespectedFriends(pedPtr));
        CHECK(S.informFriendsCalls == 2); // capped at maxFriends
        CHECK(S.informFriendsRecipients[0] == friend1);
        CHECK(S.informFriendsRecipients[1] == friend2);
        CHECK(S.queuedTaskType == 200 && !S.queuedWitnessed);

        // Exactly at max distance: strict <, not informed.
        at<void*>(intel, 0x228 + 0 * 8) = nullptr;
        at<void*>(intel, 0x228 + 1 * 8) = nullptr;
        at<void*>(intel, 0x228 + 2 * 8) = nullptr;
        at<void*>(intel, 0x228 + 3 * 8) = nullptr;
        char* edge = fakePed(10, 0, 0);
        at<int32>(edge, 0x720) = 2;
        at<void*>(intel, 0x228 + 4 * 8) = edge;
        S.informFriendsCalls = 0;
        CHECK(!ev.InformRespectedFriends(pedPtr));
        CHECK(S.informFriendsCalls == 0);

        // Queue rejects: clone deleted, returns false.
        at<float>(edge, 0x08) = 1;
        S.informFriendsResult = false;
        const int deletes = S.eventDeleteCalls;
        CHECK(!ev.InformRespectedFriends(pedPtr));
        CHECK(S.informFriendsCalls == 1);
        CHECK(S.eventDeleteCalls == deletes + 1);
        S.informFriendsResult = true;
        at<void*>(intel, 0x228 + 4 * 8) = nullptr;

        // Matrix position wins over simple-transform position.
        char* matrix = fakeObj(0x40);
        at<float>(matrix, 0x30) = 500; // ped matrix pos far away
        at<void*>(ped, 0x18) = matrix;
        char* nearSimple = fakePed(1, 0, 0);
        at<int32>(nearSimple, 0x720) = 2;
        at<void*>(intel, 0x228) = nearSimple;
        S.informFriendsCalls = 0;
        CHECK(!ev.InformRespectedFriends(pedPtr));
        at<void*>(ped, 0x18) = nullptr;
        CHECK(ev.InformRespectedFriends(pedPtr));
        at<void*>(intel, 0x228) = nullptr;

        // Player ped: friend's acquaintances must respect the
        // player's type; ped's own mask is irrelevant.
        S.playerPed = ped;
        at<uint32>(ped, 0x63C) = 0;
        at<uint32>(nearSimple, 0x63C) = 1u << 1; // respects type 1
        at<void*>(intel, 0x228) = nearSimple;
        S.informFriendsCalls = 0;
        CHECK(ev.InformRespectedFriends(pedPtr));
        at<uint32>(nearSimple, 0x63C) = 0;
        CHECK(!ev.InformRespectedFriends(pedPtr));
        S.playerPed = nullptr;
        at<void*>(intel, 0x228) = nullptr;

        // Cop ped: only cop friends, only with no wanted level.
        at<int32>(ped, 0x720) = 6;
        char* copFriend = fakePed(1, 0, 0);
        at<int32>(copFriend, 0x720) = 6;
        at<void*>(intel, 0x228) = copFriend;
        char* player = fakePed();
        char* playerData = fakeObj(0x40);
        char* wanted = fakeObj(0x40);
        at<void*>(player, 0x540) = playerData;
        at<void*>(playerData, 0x00) = wanted;
        at<int32>(wanted, 0x2C) = 2;
        S.findPlayerResult = player;
        S.informFriendsCalls = 0;
        CHECK(!ev.InformRespectedFriends(pedPtr));
        at<int32>(wanted, 0x2C) = 0;
        CHECK(ev.InformRespectedFriends(pedPtr));
        CHECK(S.informFriendsRecipients[0] == copFriend);
        at<int32>(copFriend, 0x720) = 2; // not a cop any more
        CHECK(!ev.InformRespectedFriends(pedPtr));
        at<void*>(intel, 0x228) = nullptr;
        at<int32>(ped, 0x720) = 1;
    }

    // ---- InformVehicleOccupants ----
    {
        FakeEvent ev;
        int clones = 0;
        ev.cloneCalls = &clones;
        CHECK(ev.InformVehicleOccupants(pedPtr)); // not in vehicle
        at<uint32>(ped, 0x584) = 1u << 8;
        CHECK(ev.InformVehicleOccupants(pedPtr)); // DoInform false
        ev.informOccupants = true;
        ev.m_bWitnessedFirstHand = false;
        CHECK(ev.InformVehicleOccupants(pedPtr)); // not witnessed
        CHECK(clones == 0);
        ev.m_bWitnessedFirstHand = true;

        char* vehicle = fakeObj(0x700);
        char* driver = fakePed();
        char* passenger1 = fakePed();
        char* passenger2 = fakePed();
        at<void*>(ped, 0x708) = vehicle;
        at<void*>(vehicle, 0x5A0) = driver;
        at<void*>(vehicle, 0x5A8 + 0 * 8) = ped; // self, skipped
        at<void*>(vehicle, 0x5A8 + 1 * 8) = passenger1;
        at<void*>(vehicle, 0x5A8 + 2 * 8) = passenger2;
        at<uint8>(vehicle, 0x5EC) = 3; // m_nMaxPassengers bound
        S.eventGroupAddCalls = 0;
        const int deletes = S.eventDeleteCalls;
        CHECK(ev.InformVehicleOccupants(pedPtr));
        CHECK(clones == 3 && S.eventGroupAddCalls == 3);
        CHECK(S.eventDeleteCalls == deletes + 3); // clones deleted
        CHECK(!S.eventGroupAddPersistent);
        CHECK(S.queuedTaskType == 200 && !S.queuedWitnessed);
        CHECK(S.eventGroupAddThis[0] ==
              static_cast<char*>(at<void*>(driver, 0x538)) + 0xC8);
        CHECK(S.eventGroupAddThis[1] ==
              static_cast<char*>(at<void*>(passenger1, 0x538)) + 0xC8);
        CHECK(S.eventGroupAddThis[2] ==
              static_cast<char*>(at<void*>(passenger2, 0x538)) + 0xC8);
        at<uint32>(ped, 0x584) = 0;
    }

    // ---- TriggerLookAt ----
    {
        FakeEvent ev;
        CHECK(ev.TriggerLookAt(pedPtr)); // no source, still true
        CHECK(S.lookAtCalls == 0);
        char* source = fakeObj(0x100);
        at<uint8>(source, 0x5A) = 0x43; // type bits 3 = ped
        ev.source = reinterpret_cast<CEntity*>(source);
        CHECK(ev.TriggerLookAt(pedPtr));
        CHECK(S.lookAtCalls == 1);
        CHECK(S.lookAtSelf == g_ikChainMan);
        CHECK(std::strcmp(S.lookAtName, "CEventEditableResponse") == 0);
        CHECK(S.lookAtPed == ped && S.lookAtEntity == source);
        CHECK(S.lookAtDuration == 2000 && S.lookAtBone == 5);
        CHECK(S.lookAtOffset == nullptr && S.lookAtKeep == 1);
        CHECK(S.lookAtSpeed == 0.25f && S.lookAtBlend == 500);
        CHECK(S.lookAtPriority == 3 && S.lookAtForce == 0);
        at<uint8>(source, 0x5A) = 2; // not a ped
        CHECK(ev.TriggerLookAt(pedPtr));
        CHECK(S.lookAtCalls == 2 && S.lookAtBone == -1);
        CHECK(S.lookAtPriority == 3);
    }

    if (failures == 0)
        std::printf("test_event_editable_response: all checks passed\n");
    return failures ? 1 : 0;
}
