// Host test for CEventLeaderExitedCarAsDriver (reversed,
// not verified).
#include "../source/game/Events/EventLeaderExitedCarAsDriver.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// Every external used here is already reversed elsewhere
// (CPedGroupMembership::GetMember/GetLeader,
// CPedIntelligence::FindTaskByType, CEvent,
// CEventEditableResponse), so all stubs are weak (attribute
// in front of the out-of-line definition) and the real
// definitions win when linked together. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs:
// base vtables come from defining the base members below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int getMemberCalls = 0;
    int getMemberIndex[16] = {};
    const void* getMemberThis = nullptr;
    int getLeaderCalls = 0;
    const void* getLeaderThis = nullptr;
    int findTaskCalls = 0;
    const void* findTaskThis[16] = {};
    int findTaskType[16] = {};
    // FindTaskByType returns non-null only for these
    // (intelligence, type) pairs.
    const void* taskIntel[4] = {};
    int taskType[4] = {};
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
// Mimics the reversed CPedGroupMembership::GetMember /
// GetLeader: m_pMembers[index] / m_pMembers[7], members at
// membership +0x08.
extern "C" __attribute__((weak)) void* stub_get_member(const void*, int)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
extern "C" __attribute__((weak)) void* stub_get_member(const void* self,
                                                        int index) {
    if (S.getMemberCalls < 16)
        S.getMemberIndex[S.getMemberCalls] = index;
    ++S.getMemberCalls;
    S.getMemberThis = self;
    void* member = nullptr;
    std::memcpy(&member,
                static_cast<const char*>(self) + 0x08 +
                    index * sizeof(void*),
                sizeof(member));
    return member;
}
extern "C" __attribute__((weak)) void* stub_get_leader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
extern "C" __attribute__((weak)) void* stub_get_leader(const void* self) {
    ++S.getLeaderCalls;
    S.getLeaderThis = self;
    void* leader = nullptr;
    std::memcpy(&leader,
                static_cast<const char*>(self) + 0x08 +
                    7 * sizeof(void*),
                sizeof(leader));
    return leader;
}
extern "C" __attribute__((weak)) void* stub_find_task(const void*, int)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_task(const void* self,
                                                       int type) {
    if (S.findTaskCalls < 16) {
        S.findTaskThis[S.findTaskCalls] = self;
        S.findTaskType[S.findTaskCalls] = type;
    }
    ++S.findTaskCalls;
    for (int i = 0; i < 4; ++i)
        if (S.taskIntel[i] == self && S.taskType[i] == type)
            return const_cast<void*>(self); // any non-null task
    return nullptr;
}

// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone, real ones
// win when linked together. Field values and Clone behaviour
// mimic the originals (TERAMATI).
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
    char vehicleBuf[0x40] = {};
    char otherVehicleBuf[0x40] = {};

    // Fake group: m_followLeader byte +0x08 (never consulted
    // by this event), m_membership +0x10 with m_pMembers[8]
    // at membership +0x08; leader in slot [7].
    static char groupBuf[0x60];
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);
    auto setGroup = [&](bool followLeader) {
        std::memset(groupBuf, 0, sizeof(groupBuf));
        groupBuf[0x08] = followLeader ? 1 : 0;
    };
    auto setMember = [&](int index, void* ped) {
        std::memcpy(groupBuf + 0x10 + 0x08 +
                        index * sizeof(void*),
                    &ped, sizeof(ped));
    };

    // Fake peds: intelligence +0x538, in-vehicle flag byte
    // +0x585, m_pMyVehicle +0x708.
    static char pedBufs[8][0x800];
    static char intelBufs[8][0x40];
    auto setPed = [&](int i, void* myVehicle, uint8 flagByte) {
        std::memset(pedBufs[i], 0, sizeof(pedBufs[i]));
        void* intel = intelBufs[i];
        std::memcpy(pedBufs[i] + 0x538, &intel, sizeof(intel));
        pedBufs[i][0x585] = static_cast<char>(flagByte);
        std::memcpy(pedBufs[i] + 0x708, &myVehicle,
                    sizeof(myVehicle));
        return static_cast<void*>(pedBufs[i]);
    };

    // Ctor / getters. No own members, no vehicle.
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
        CHECK(e.m_iFacialTaskType == -1);
        CHECK(e.GetEventType() == 55);
        CHECK(e.GetEventPriority() == 47);
        CHECK(e.GetLifeTime() == 0);
        // Quirks: AffectsPed always false, TakesPriorityOver
        // always true, no source entity, not criminal, and
        // CanBeInterruptedBySameEvent is the inherited body
        // (false here), not forced true like the sibling.
        CHECK(!e.AffectsPed(nullptr));
        CHECK(!e.AffectsPed(
            reinterpret_cast<CPed*>(pedBufs[0])));
        CHECK(e.TakesPriorityOver(e));
        CHECK(!e.CanBeInterruptedBySameEvent());
        CHECK(e.GetSourceEntity() == nullptr);
        CHECK(e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent());
    }

    // CloneEditable resets the editable fields; inherited
    // Clone() copies them over the reset clone. Deleting
    // through the base runs D0 + operator delete.
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        e.m_iAccumulatedTime = 123;
        e.m_iTaskType = 5;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;
        auto* clone = static_cast<CEventLeaderExitedCarAsDriver*>(
            e.CloneEditable());
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(clone->m_iTaskType == 200);
        CHECK(clone->m_iFacialTaskType == -1);
        CHECK(clone->m_bWitnessedFirstHand);
        CHECK(clone->GetEventType() == 55);
        delete clone;
        CHECK(S.eventDeleteCalls == 1);

        auto* clone2 =
            static_cast<CEventLeaderExitedCarAsDriver*>(e.Clone());
        CHECK(clone2->m_iTaskType == 5);
        CHECK(clone2->m_iFacialTaskType == 7);
        CHECK(!clone2->m_bWitnessedFirstHand);
        CEvent* base = clone2;
        delete base;
        CHECK(S.eventDeleteCalls == 2);
    }

    // No followers -> false; followers [0..6] queried in
    // order through &group->m_membership, leader [7] never
    // examined as a follower, GetLeader/FindTaskByType not
    // called. m_followLeader clear changes nothing.
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        setGroup(false);
        setMember(7, setPed(7, vehicleBuf, 1));
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);
        for (int i = 0; i < 7; ++i)
            CHECK(S.getMemberIndex[i] == i);
        CHECK(S.getMemberThis ==
              static_cast<const void*>(groupBuf + 0x10));
        CHECK(S.getLeaderCalls == 0);
        CHECK(S.findTaskCalls == 0);
    }

    // Follower still in the leader's vehicle -> true
    // immediately (short-circuit); tasks not consulted.
    // Holds even with m_followLeader clear (quirk).
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        setGroup(false);
        setMember(0, setPed(0, vehicleBuf, 0x03)); // bit 0 set
        setMember(1, setPed(1, vehicleBuf, 1));
        setMember(7, setPed(7, vehicleBuf, 1));
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 1);
        CHECK(S.getLeaderCalls == 1);
        CHECK(S.getLeaderThis ==
              static_cast<const void*>(groupBuf + 0x10));
        CHECK(S.findTaskCalls == 0);
    }

    // Follower in a different vehicle, no enter-car tasks
    // -> false, after asking 700 then 718 on the bare
    // intelligence pointer (no +0x08 adjustment).
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        setGroup(true);
        setMember(0, setPed(0, otherVehicleBuf, 1));
        setMember(7, setPed(7, vehicleBuf, 1));
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getLeaderCalls == 1);
        CHECK(S.findTaskCalls == 2);
        CHECK(S.findTaskThis[0] ==
              static_cast<const void*>(intelBufs[0]));
        CHECK(S.findTaskThis[1] ==
              static_cast<const void*>(intelBufs[0]));
        CHECK(S.findTaskType[0] == 700);
        CHECK(S.findTaskType[1] == 718);
    }

    // Leader already out (m_pMyVehicle null): a follower in
    // some vehicle does not match, falls through to tasks.
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        setGroup(true);
        setMember(0, setPed(0, vehicleBuf, 1));
        setMember(7, setPed(7, nullptr, 0));
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getLeaderCalls == 1);
        CHECK(S.findTaskCalls == 2);
    }

    // Follower on foot (flag bit 0 clear) even though its
    // vehicle pointer still equals the leader's: vehicle
    // path skipped, GetLeader not called; a 700 task makes
    // it true and 718 is not queried.
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        setGroup(true);
        setMember(0, setPed(0, vehicleBuf, 0xFE));
        setMember(7, setPed(7, vehicleBuf, 1));
        S.taskIntel[0] = intelBufs[0];
        S.taskType[0] = 700;
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getLeaderCalls == 0);
        CHECK(S.findTaskCalls == 1);
        CHECK(S.findTaskType[0] == 700);
    }

    // No vehicle at all, only a 718 (wait) task -> true
    // after both queries.
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        setGroup(true);
        setMember(0, setPed(0, nullptr, 0));
        setMember(7, setPed(7, vehicleBuf, 1));
        S.taskIntel[0] = intelBufs[0];
        S.taskType[0] = 718;
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getLeaderCalls == 0);
        CHECK(S.findTaskCalls == 2);
        CHECK(S.findTaskType[0] == 700);
        CHECK(S.findTaskType[1] == 718);
    }

    // Settled follower, absent follower, then a follower
    // still in the leader's vehicle -> true after querying
    // 0, 1, 2; only follower 0 reached the task checks.
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        setGroup(true);
        setMember(0, setPed(0, nullptr, 0));
        setMember(2, setPed(2, vehicleBuf, 1));
        setMember(7, setPed(7, vehicleBuf, 1));
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 3);
        CHECK(S.getMemberIndex[0] == 0);
        CHECK(S.getMemberIndex[1] == 1);
        CHECK(S.getMemberIndex[2] == 2);
        CHECK(S.findTaskCalls == 2); // only follower 0
        CHECK(S.getLeaderCalls == 1);
    }

    // Every present follower out of the leader's vehicle
    // with neither task -> false.
    {
        S = State{};
        CEventLeaderExitedCarAsDriver e;
        setGroup(true);
        setMember(0, setPed(0, nullptr, 0));
        setMember(3, setPed(3, otherVehicleBuf, 1));
        setMember(6, setPed(6, vehicleBuf, 0)); // on foot
        setMember(7, setPed(7, vehicleBuf, 1));
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);
        CHECK(S.getLeaderCalls == 1); // only follower 3
        CHECK(S.findTaskCalls == 6);  // 700+718 per follower
    }

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures == 0 ? 0 : 1;
}
