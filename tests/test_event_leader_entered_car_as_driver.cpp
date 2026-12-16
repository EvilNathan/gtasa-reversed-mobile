// Host test for CEventLeaderEnteredCarAsDriver (reversed,
// not verified).
#include "../source/game/Events/EventLeaderEnteredCarAsDriver.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// Every external used here is already reversed elsewhere
// (CEntity::RegisterReference/CleanUpOldReference,
// CPedGroupMembership::GetMember,
// CTaskManager::FindActiveTaskByType, CEvent,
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
    int registerRef = 0, cleanUpRef = 0;
    void* registerOrder[8] = {};
    void** registerRefs[8] = {};
    void* cleanUpOrder[8] = {};
    int getMemberCalls = 0;
    int getMemberIndex[16] = {};
    const void* getMemberThis = nullptr;
    int findTaskCalls = 0;
    const void* findTaskThis = nullptr;
    int findTaskType = -1;
    // FindActiveTaskByType returns non-null only for this
    // task-manager pointer (the member still leaving a car).
    const void* leaveCarManager = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void** ref) {
    if (S.registerRef < 8) {
        S.registerOrder[S.registerRef] = self;
        S.registerRefs[S.registerRef] = ref;
    }
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void**) {
    if (S.cleanUpRef < 8)
        S.cleanUpOrder[S.cleanUpRef] = self;
    ++S.cleanUpRef;
    return nullptr;
}
// Mimics the reversed CPedGroupMembership::GetMember:
// m_pMembers[index], members at membership +0x08.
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
extern "C" __attribute__((weak)) void* stub_find_active_task(
    const void*, int) asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_active_task(
    const void* self, int type) {
    ++S.findTaskCalls;
    S.findTaskThis = self;
    S.findTaskType = type;
    if (self == S.leaveCarManager)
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
    auto* vehicle = reinterpret_cast<CVehicle*>(vehicleBuf);

    // Fake group: m_followLeader byte +0x08, m_membership
    // +0x10 with m_pMembers[8] at membership +0x08.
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

    // Fake follower peds: intelligence +0x538, in-vehicle
    // flag byte +0x585, m_pMyVehicle +0x708.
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

    // Ctor / getters / dtor.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        CHECK(e.m_pVehicle == vehicle);
        CHECK(e.GetVehicle() == vehicle);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
        CHECK(e.m_iFacialTaskType == -1);
        CHECK(S.registerRef == 1);
        CHECK(S.registerOrder[0] == vehicleBuf);
        CHECK(S.registerRefs[0] ==
              reinterpret_cast<void**>(&e.m_pVehicle));
        CHECK(e.GetEventType() == 54);
        CHECK(e.GetEventPriority() == 46);
        CHECK(e.GetLifeTime() == 0);
        // Quirks: AffectsPed always false, priority and
        // interruption always true, vehicle is not the
        // source entity, not criminal.
        CHECK(!e.AffectsPed(nullptr));
        CHECK(!e.AffectsPed(
            reinterpret_cast<CPed*>(pedBufs[0])));
        CHECK(e.TakesPriorityOver(e));
        CHECK(e.CanBeInterruptedBySameEvent());
        CHECK(e.GetSourceEntity() == nullptr);
        CHECK(e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent());
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.cleanUpOrder[0] == vehicleBuf);

    // Null vehicle: ctor registers nothing, dtor cleans up
    // nothing, AffectsPedGroup returns false without even
    // touching the group (null group tolerated here only).
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(nullptr);
        CHECK(e.m_pVehicle == nullptr);
        CHECK(S.registerRef == 0);
        CHECK(!e.AffectsPedGroup(nullptr));
        setGroup(true);
        setMember(0, setPed(0, nullptr, 0));
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 0);
    }
    CHECK(S.cleanUpRef == 0);

    // CloneEditable resets the editable fields and
    // re-registers the vehicle; inherited Clone() copies
    // the editable fields over the reset clone.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        e.m_iAccumulatedTime = 123;
        e.m_iTaskType = 5;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;
        auto* clone = static_cast<CEventLeaderEnteredCarAsDriver*>(
            e.CloneEditable());
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(clone->m_pVehicle == vehicle);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(clone->m_iTaskType == 200);
        CHECK(clone->m_iFacialTaskType == -1);
        CHECK(clone->m_bWitnessedFirstHand);
        CHECK(S.registerRef == 2); // ctor + clone ctor
        delete clone;
        CHECK(S.eventDeleteCalls == 1);
        CHECK(S.cleanUpRef == 1);

        auto* clone2 =
            static_cast<CEventLeaderEnteredCarAsDriver*>(e.Clone());
        CHECK(clone2->m_iTaskType == 5);
        CHECK(clone2->m_iFacialTaskType == 7);
        CHECK(!clone2->m_bWitnessedFirstHand);
        // Deleting through the base runs D0 + operator delete.
        CEvent* base = clone2;
        delete base;
        CHECK(S.eventDeleteCalls == 2);
    }

    // AffectsPedGroup: m_followLeader clear -> false, no
    // member is even queried.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        setGroup(false);
        setMember(0, setPed(0, nullptr, 0));
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 0);
    }

    // No followers -> false; followers [0..6] queried in
    // order through &group->m_membership, leader [7] never.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        setGroup(true);
        // Leader not in a vehicle: must not matter.
        setMember(7, setPed(7, nullptr, 0));
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);
        for (int i = 0; i < 7; ++i)
            CHECK(S.getMemberIndex[i] == i);
        CHECK(S.getMemberThis ==
              static_cast<const void*>(groupBuf + 0x10));
        CHECK(S.findTaskCalls == 0);
    }

    // First follower not in a vehicle -> true immediately
    // (short-circuit), even with the vehicle pointer set.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        setGroup(true);
        setMember(0, setPed(0, vehicleBuf, 0xFE)); // bit 0 clear
        setMember(1, setPed(1, nullptr, 0));
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 1);
        CHECK(S.findTaskCalls == 0);
    }

    // Follower in a different vehicle -> true; the 704 task
    // is not consulted.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        setGroup(true);
        setMember(0, setPed(0, otherVehicleBuf, 1));
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 1);
        CHECK(S.findTaskCalls == 0);
    }

    // Follower in the leader's vehicle but still has an
    // active 704 (leave car) task -> true. Task manager is
    // intelligence +0x08.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        setGroup(true);
        setMember(0, setPed(0, vehicleBuf, 0x03)); // bit 0 set
        S.leaveCarManager = intelBufs[0] + 0x08;
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.findTaskCalls == 1);
        CHECK(S.findTaskThis ==
              static_cast<const void*>(intelBufs[0] + 0x08));
        CHECK(S.findTaskType == 704);
    }

    // Settled follower, absent follower, then a follower on
    // foot -> true after querying 0, 1, 2.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        setGroup(true);
        setMember(0, setPed(0, vehicleBuf, 1));
        setMember(2, setPed(2, nullptr, 0));
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 3);
        CHECK(S.getMemberIndex[0] == 0);
        CHECK(S.getMemberIndex[1] == 1);
        CHECK(S.getMemberIndex[2] == 2);
        CHECK(S.findTaskCalls == 1); // only follower 0
    }

    // Every present follower settled in the leader's vehicle
    // with no 704 task -> false.
    {
        S = State{};
        CEventLeaderEnteredCarAsDriver e(vehicle);
        setGroup(true);
        setMember(0, setPed(0, vehicleBuf, 1));
        setMember(3, setPed(3, vehicleBuf, 1));
        setMember(6, setPed(6, vehicleBuf, 1));
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getMemberCalls == 7);
        CHECK(S.findTaskCalls == 3);
    }

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures == 0 ? 0 : 1;
}
