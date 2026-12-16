// Host test for CEventLeaderEntryExit (reversed, not
// verified).
#undef NDEBUG
#include "../source/game/Events/EventLeaderEntryExit.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// Every external used here is already reversed elsewhere
// (CEntity::RegisterReference/CleanUpOldReference,
// CPedGroupMembership::GetLeader, CEvent, CEventAreaCodes),
// so all stubs are weak (attribute in front of the
// out-of-line definition) and the real definitions win
// when linked together. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs: base vtables come
// from defining the base members below.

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
    int getLeaderCalls = 0;
    const void* getLeaderThis = nullptr;
    // When set, the GetLeader stub rewrites this event's
    // m_pTargetPed to the leader it returns, to prove the
    // original reloads the member after the call.
    CEventLeaderEntryExit* mutateEvent = nullptr;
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
// Mimics the reversed CPedGroupMembership::GetLeader:
// m_pMembers[7], members at membership +0x08.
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
    if (S.mutateEvent)
        S.mutateEvent->m_pTargetPed =
            static_cast<CPed*>(leader);
    return leader;
}

// CEvent / CEventAreaCodes are reversed in Events/Event.cpp
// and Events/EventAreaCodes.cpp: weak definitions here so
// this test links standalone, real ones win when linked
// together. Field values mimic the originals (TERAMATI);
// CEventAreaCodes::AffectsPed is simplified to false here
// (its real gate order is covered by its own test).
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
__attribute__((weak)) CEventAreaCodes::CEventAreaCodes(CPed* pTargetPed)
    : m_pTargetPed(pTargetPed) {
    if (m_pTargetPed)
        stub_register_ref(m_pTargetPed,
                          reinterpret_cast<void**>(&m_pTargetPed));
}
__attribute__((weak)) CEventAreaCodes::~CEventAreaCodes() {
    if (m_pTargetPed)
        stub_cleanup_ref(m_pTargetPed,
                         reinterpret_cast<void**>(&m_pTargetPed));
}
__attribute__((weak)) int32 CEventAreaCodes::GetEventType() const {
    return 67;
}
__attribute__((weak)) int32 CEventAreaCodes::GetEventPriority() const {
    return 55;
}
__attribute__((weak)) int32 CEventAreaCodes::GetLifeTime() const {
    return 0;
}
__attribute__((weak)) CEvent* CEventAreaCodes::Clone() const {
    return new CEventAreaCodes(m_pTargetPed);
}
__attribute__((weak)) bool CEventAreaCodes::AffectsPed(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEventAreaCodes::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}

int main() {
    char leaderBuf[0x40] = {};
    char otherBuf[0x40] = {};
    auto* leader = reinterpret_cast<CPed*>(leaderBuf);
    auto* other = reinterpret_cast<CPed*>(otherBuf);

    // Fake group: m_membership +0x10 with m_pMembers[8] at
    // membership +0x08; the leader lives in slot [7].
    static char groupBuf[0x60];
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);
    auto setLeader = [&](void* ped) {
        std::memset(groupBuf, 0, sizeof(groupBuf));
        std::memcpy(groupBuf + 0x10 + 0x08 + 7 * sizeof(void*),
                    &ped, sizeof(ped));
    };

    // Ctor / getters / dtor.
    {
        S = State{};
        CEventLeaderEntryExit e(leader);
        CHECK(e.m_pTargetPed == leader);
        CHECK(e.GetTargetPed() == leader);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(S.registerRef == 1);
        CHECK(S.registerOrder[0] == leaderBuf);
        CHECK(S.registerRefs[0] ==
              reinterpret_cast<void**>(&e.m_pTargetPed));
        CHECK(e.GetEventType() == 77);
        CHECK(e.GetEventPriority() == 55); // inherited
        CHECK(e.GetLifeTime() == 0);
        // Quirks: priority and interruption always true,
        // leader is not the source entity, no editable
        // response, not criminal.
        CHECK(e.TakesPriorityOver(e));
        CHECK(e.CanBeInterruptedBySameEvent());
        CHECK(e.GetSourceEntity() == nullptr);
        CHECK(!e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent());
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.cleanUpOrder[0] == leaderBuf);

    // Null leader: ctor registers nothing, dtor cleans up
    // nothing, AffectsPedGroup returns false without even
    // touching the group (null group tolerated here only).
    {
        S = State{};
        CEventLeaderEntryExit e(nullptr);
        CHECK(e.m_pTargetPed == nullptr);
        CHECK(S.registerRef == 0);
        CHECK(!e.AffectsPedGroup(nullptr));
        setLeader(leaderBuf);
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getLeaderCalls == 0);
    }
    CHECK(S.cleanUpRef == 0);

    // Clone resets the base fields and re-registers the
    // leader; deleting through the base runs D0 +
    // operator delete.
    {
        S = State{};
        CEventLeaderEntryExit e(leader);
        e.m_iAccumulatedTime = 123;
        e.m_bIsPersistent = true;
        auto* clone =
            static_cast<CEventLeaderEntryExit*>(e.Clone());
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(clone->m_pTargetPed == leader);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 77);
        CHECK(S.registerRef == 2); // ctor + clone ctor
        CEvent* base = clone;
        delete base;
        CHECK(S.eventDeleteCalls == 1);
        CHECK(S.cleanUpRef == 1);
        CHECK(S.cleanUpOrder[0] == leaderBuf);
    }

    // AffectsPedGroup: true iff the group leader is
    // m_pTargetPed; GetLeader runs on &group->m_membership.
    {
        S = State{};
        CEventLeaderEntryExit e(leader);
        setLeader(leaderBuf);
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.getLeaderCalls == 1);
        CHECK(S.getLeaderThis ==
              static_cast<const void*>(groupBuf + 0x10));
        setLeader(otherBuf);
        CHECK(!e.AffectsPedGroup(group));
        setLeader(nullptr);
        CHECK(!e.AffectsPedGroup(group));
        CHECK(S.getLeaderCalls == 3);
    }

    // Quirk: m_pTargetPed is reloaded after GetLeader, so
    // a leader that becomes the target during the call
    // still counts as a match.
    {
        S = State{};
        CEventLeaderEntryExit e(other);
        setLeader(leaderBuf);
        S.mutateEvent = &e;
        CHECK(e.AffectsPedGroup(group));
        CHECK(e.m_pTargetPed == leader);
        S.mutateEvent = nullptr;
    }

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures == 0 ? 0 : 1;
}
