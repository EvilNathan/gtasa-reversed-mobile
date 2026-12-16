// Host test for CInformGroupEventQueue (reversed, not verified).
#include "../source/game/Events/InformGroupEventQueue.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

// Symbols already reversed elsewhere get weak stubs (attribute
// in front of the out-of-line definition) so the real
// definitions win when linked together. CInformGroupEvent is
// not yet reversed: its ctor/dtor/Process get strong inert
// stubs here. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs: the CEvent base vtable comes from
// defining the base members below.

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
    int isMemberCalls = 0;
    const void* isMemberThis = nullptr;
    const void* isMemberPed = nullptr;
    int isMemberResult = 0;
    int findPlayerCalls = 0;
    int32 findPlayerArg = 0;
    void* playerPed = nullptr;
    int computeCalls = 0;
    void* computeThis = nullptr;
    void* computeGroup = nullptr;
    int16 computeSetsTaskType = 200;
    int eventDeleteCalls = 0;
    int processCalls = 0;
    void* processOrder[8] = {};
};
static State S;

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
extern "C" __attribute__((weak)) void* stub_is_member(const void*,
                                                       const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_member(const void* self,
                                                       const void* ped) {
    ++S.isMemberCalls;
    S.isMemberThis = self;
    S.isMemberPed = ped;
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(S.isMemberResult));
}
extern "C" __attribute__((weak)) void* stub_find_player(int32)
    asm("_Z13FindPlayerPedi");
extern "C" __attribute__((weak)) void* stub_find_player(int32 player) {
    ++S.findPlayerCalls;
    S.findPlayerArg = player;
    return S.playerPed;
}
extern "C" __attribute__((weak)) void* stub_compute(void*, void*)
    asm("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup");
extern "C" __attribute__((weak)) void* stub_compute(void* self,
                                                     void* group) {
    ++S.computeCalls;
    S.computeThis = self;
    S.computeGroup = group;
    // m_iTaskType at +0x0E (EventEditableResponse.h).
    std::memcpy(static_cast<char*>(self) + 0xE,
                &S.computeSetsTaskType, sizeof(S.computeSetsTaskType));
    return nullptr;
}
// CTimer::m_snTimeInMilliseconds / CPedGroups::ms_groups.
extern "C" __attribute__((weak)) uint32 stub_timer_ms
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 stub_timer_ms = 1000;
extern "C" __attribute__((weak)) char stub_ms_groups[8 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");
__attribute__((weak)) char stub_ms_groups[8 * 0x4A0] = {};

// CEvent is reversed in Events/Event.cpp: weak definitions here
// so this test links standalone, real ones win together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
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

// ---- strong inert stubs: CInformGroupEvent not yet reversed -----
// Ctor mirrors 0x441AD8 (group pointer left untouched).
CInformGroupEvent::CInformGroupEvent()
    : m_pPedWhoInformed(nullptr), m_pEvent(nullptr), m_informTime(-1) {}
CInformGroupEvent::~CInformGroupEvent() = default;
void CInformGroupEvent::Process() {
    if (S.processCalls < 8)
        S.processOrder[S.processCalls] = this;
    ++S.processCalls;
}

// ---- fakes --------------------------------------------------------
struct FakeEvent : CEvent {
    int32 type = 10;
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return 0; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};
// Room past the base for the editable fields at +0x0E/+0x18.
struct FakeEventBuf {
    alignas(FakeEvent) char bytes[0x28];
    FakeEvent* ev;
    FakeEventBuf(int32 type) {
        std::memset(bytes, 0, sizeof(bytes));
        ev = ::new (bytes) FakeEvent;
        ev->type = type;
    }
    void setSource(void* src) {
        std::memcpy(bytes + 0x18, &src, sizeof(src));
    }
};

struct FakePed {
    char bytes[0x600] = {};
    CPed* ped() { return reinterpret_cast<CPed*>(bytes); }
    void setCreatedBy(uint8 v) { bytes[0x548] = static_cast<char>(v); }
    void setPlayerGroup(int32 group, char* playerData) {
        std::memcpy(playerData + 0x4C, &group, sizeof(group));
        void* p = playerData;
        std::memcpy(bytes + 0x540, &p, sizeof(p));
    }
};

using Queue = CInformGroupEventQueue;
static auto& entries = Queue::ms_informGroupEvents;

static void resetQueue() {
    // Direct field reset; events owned by entries are leaked
    // intentionally between scenarios (host test only).
    for (auto& e : entries) {
        e.m_pPedWhoInformed = nullptr;
        e.m_pPedWhoInformedGroup = nullptr;
        e.m_pEvent = nullptr;
        e.m_informTime = -1;
    }
    S = State{};
    stub_timer_ms = 1000;
}

int main() {
    Queue queue; // ctor/dtor are empty in the target
    (void)queue;
    FakePed pedA, pedB, player;
    char playerData[0x80] = {};
    player.setPlayerGroup(3, playerData);
    static char groupBuf[0x10];
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);

    // ---- Add: basic, duplicate, free slot -----------------------
    resetQueue();
    S.playerPed = player.ped();
    FakeEventBuf ev10(10), ev10b(10), ev11(11), ev10c(10);
    CHECK(Queue::Add(pedA.ped(), group, ev10.ev));
    CHECK(entries[0].m_pPedWhoInformed == pedA.ped());
    CHECK(entries[0].m_pPedWhoInformedGroup == group);
    CHECK(entries[0].m_pEvent == ev10.ev);
    CHECK(entries[0].m_informTime == 1000);
    CHECK(S.registerRef == 1 && S.registerThis == pedA.ped());
    CHECK(S.registerSlot == &entries[0].m_pPedWhoInformed);
    CHECK(S.computeCalls == 0 && S.findPlayerCalls == 0);
    // Same ped, same type: rejected.
    CHECK(!Queue::Add(pedA.ped(), group, ev10b.ev));
    CHECK(entries[1].m_pEvent == nullptr);
    // Same ped, other type: queued next.
    CHECK(Queue::Add(pedA.ped(), group, ev11.ev));
    CHECK(entries[1].m_pEvent == ev11.ev);
    // Other ped, same type: queued.
    CHECK(Queue::Add(pedB.ped(), group, ev10c.ev));
    CHECK(entries[2].m_pPedWhoInformed == pedB.ped());

    // ---- Add: full queue and stale-ped free slot ----------------
    resetQueue();
    FakeEventBuf fillers[8] = {20, 21, 22, 23, 24, 25, 26, 27};
    for (int i = 0; i < 8; ++i) {
        entries[i].m_pPedWhoInformed = pedB.ped();
        entries[i].m_pEvent = fillers[i].ev;
    }
    FakeEventBuf evNew(10);
    CHECK(!Queue::Add(pedA.ped(), group, evNew.ev));
    // Freeing only the event makes the slot reusable; the stale
    // ped reference is overwritten with no CleanUpOldReference.
    entries[5].m_pEvent = nullptr;
    const int cleanUpsBefore = S.cleanUpRef;
    CHECK(Queue::Add(pedA.ped(), group, evNew.ev));
    CHECK(entries[5].m_pPedWhoInformed == pedA.ped());
    CHECK(S.cleanUpRef == cleanUpsBefore);
    // Null ped: no RegisterReference. Every entry needs a
    // non-null ped here: a null ped matches an empty entry and
    // the original dereferences its null event (quirk).
    resetQueue();
    for (int i = 0; i < 8; ++i) {
        entries[i].m_pPedWhoInformed = pedB.ped();
        entries[i].m_pEvent = fillers[i].ev;
    }
    entries[1].m_pEvent = nullptr;
    FakeEventBuf evNull(10);
    CHECK(Queue::Add(nullptr, group, evNull.ev));
    CHECK(entries[1].m_pPedWhoInformed == nullptr);
    CHECK(S.registerRef == 0);

    // ---- Add: types 36/37 delay logic ---------------------------
    auto runTyped = [&](int32 type, int isMember, uint8 createdBy,
                        uint8 sourceFlag, int16 taskType) {
        resetQueue();
        S.playerPed = player.ped();
        S.isMemberResult = isMember;
        S.computeSetsTaskType = taskType;
        pedA.setCreatedBy(createdBy);
        FakePed source;
        source.bytes[0x585] = static_cast<char>(sourceFlag);
        FakeEventBuf ev(type);
        ev.setSource(source.bytes);
        const bool ok = Queue::Add(pedA.ped(), group, ev.ev);
        CHECK(ok);
        return entries[0].m_informTime;
    };
    // Member of the player's group: no delay.
    CHECK(runTyped(36, 1, 0, 1, 100) == 1000);
    CHECK(S.computeCalls == 1 && S.computeGroup == group);
    CHECK(S.findPlayerCalls == 1 && S.findPlayerArg == -1);
    CHECK(S.isMemberThis == stub_ms_groups + 3 * 0x4A0 + 0x10);
    CHECK(S.isMemberPed == pedA.ped());
    // Not a member, CharCreatedBy == 2: no delay.
    CHECK(runTyped(36, 0, 2, 1, 100) == 1000);
    // Source flag clear: no delay.
    CHECK(runTyped(37, 0, 0, 0, 100) == 1000);
    CHECK(S.computeCalls == 1);
    // Task type still 200 (no response): no delay.
    CHECK(runTyped(36, 0, 0, 1, 200) == 1000);
    // All conditions: +5000.
    CHECK(runTyped(36, 0, 0, 1, 100) == 6000);
    CHECK(runTyped(37, 0, 1, 3, 100) == 6000);
    // Other types never compute.
    resetQueue();
    S.playerPed = player.ped();
    FakeEventBuf ev38(38);
    CHECK(Queue::Add(pedA.ped(), group, ev38.ev));
    CHECK(S.computeCalls == 0 && entries[0].m_informTime == 1000);

    // ---- Flush / Init -------------------------------------------
    for (int round = 0; round < 2; ++round) {
        resetQueue();
        auto* owned = new FakeEvent;
        owned->type = 10;
        entries[2].m_pPedWhoInformed = pedA.ped();
        entries[2].m_pPedWhoInformedGroup = group;
        entries[2].m_pEvent = owned;
        entries[2].m_informTime = 4242;
        entries[3].m_informTime = 777; // empty entry still reset
        if (round == 0)
            Queue::Flush();
        else
            Queue::Init();
        CHECK(S.cleanUpRef == 1 && S.cleanUpThis == pedA.ped());
        CHECK(S.cleanUpSlot == &entries[2].m_pPedWhoInformed);
        CHECK(entries[2].m_pPedWhoInformed == nullptr);
        CHECK(entries[2].m_pEvent == nullptr);
        CHECK(S.eventDeleteCalls == 1);
        CHECK(entries[2].m_informTime == -1);
        CHECK(entries[3].m_informTime == -1);
        // Group pointer survives Flush/Init (quirk).
        CHECK(entries[2].m_pPedWhoInformedGroup == group);
    }

    // ---- Process: all 8 in order --------------------------------
    resetQueue();
    Queue::Process();
    CHECK(S.processCalls == 8);
    for (int i = 0; i < 8; ++i)
        CHECK(S.processOrder[i] == &entries[i]);

    if (failures == 0)
        std::printf("test_inform_group_event_queue: OK\n");
    return failures ? 1 : 0;
}
