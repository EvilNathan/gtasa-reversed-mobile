// Host test for CInformFriendsEventQueue (reversed, not
// verified).
#include "../source/game/Events/InformFriendsEventQueue.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// Symbols already reversed elsewhere get weak stubs (attribute
// in front of the out-of-line definition) so the real
// definitions win when linked together. CInformFriendsEvent is
// not yet reversed: its ctor/dtor get strong inert stubs here
// (the queue inlines its Flush/Set/Process, so those are not
// referenced). No libc/libm/std::/global new/delete stubs
// (rand is the real one), and no vtable/typeinfo stubs: the
// CEvent base vtable comes from defining the base members
// below. No vptr is asserted anywhere.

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
    int groupAddCalls = 0;
    void* groupAddGroup = nullptr;
    void* groupAddEvent = nullptr;
    bool groupAddPersistent = true;
    int eventDeleteCalls = 0;
    int deleteCallsAtGroupAdd = -1;
    int cleanUpsAtGroupAdd = -1;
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
extern "C" __attribute__((weak)) void* stub_group_add(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void* stub_group_add(void* group,
                                                       void* event,
                                                       bool persistent) {
    ++S.groupAddCalls;
    S.groupAddGroup = group;
    S.groupAddEvent = event;
    S.groupAddPersistent = persistent;
    S.deleteCallsAtGroupAdd = S.eventDeleteCalls;
    S.cleanUpsAtGroupAdd = S.cleanUpRef;
    return nullptr;
}
// CTimer::m_snTimeInMilliseconds.
extern "C" __attribute__((weak)) uint32 stub_timer_ms
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 stub_timer_ms = 1000;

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

// ---- strong inert stubs: CInformFriendsEvent not yet reversed ----
// Ctor mirrors 0x441608. Dtor is inert here (the original
// flushes; nothing in this test destroys an entry mid-run).
CInformFriendsEvent::CInformFriendsEvent()
    : m_pPedToInform(nullptr), m_pEvent(nullptr), m_informTime(-1) {}
CInformFriendsEvent::~CInformFriendsEvent() = default;

// ---- fakes --------------------------------------------------------
struct FakeEvent : CEvent {
    int32 type = 10;
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return 0; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

struct FakePed {
    char bytes[0x600] = {};
    char intelligence[0x200] = {};
    FakePed() {
        void* intel = intelligence;
        std::memcpy(bytes + 0x538, &intel, sizeof(intel));
    }
    CPed* ped() { return reinterpret_cast<CPed*>(bytes); }
    void* eventGroup() { return intelligence + 0xC8; }
};

using Queue = CInformFriendsEventQueue;
static auto& entries = Queue::ms_informFriendsEvents;

static void resetQueue() {
    // Direct field reset; events owned by entries are leaked
    // intentionally between scenarios (host test only).
    for (auto& e : entries) {
        e.m_pPedToInform = nullptr;
        e.m_pEvent = nullptr;
        e.m_informTime = -1;
    }
    S = State{};
    stub_timer_ms = 1000;
}

// Delay the next successful Add will stamp, for a given seed.
static int32 predictedDelay(unsigned seed) {
    std::srand(seed);
    const int32 delay =
        300 + static_cast<int32>(
                  static_cast<float>(std::rand() & 0xFFFF) *
                  (1.0f / 65536.0f) * 500.0f);
    std::srand(seed);
    return delay;
}

int main() {
    Queue queue; // ctor/dtor are empty in the target
    (void)queue;
    FakePed pedA, pedB;

    // Static construction: every entry null/null/-1.
    for (auto& e : entries) {
        CHECK(e.m_pPedToInform == nullptr);
        CHECK(e.m_pEvent == nullptr);
        CHECK(e.m_informTime == -1);
    }

    // ---- Add: basic, duplicate, free slot -----------------------
    resetQueue();
    auto* ev10 = new FakeEvent;
    ev10->type = 10;
    auto* ev10b = new FakeEvent;
    ev10b->type = 10;
    auto* ev11 = new FakeEvent;
    ev11->type = 11;
    auto* ev10c = new FakeEvent;
    ev10c->type = 10;
    const int32 delay = predictedDelay(12345);
    CHECK(delay >= 300 && delay <= 799);
    CHECK(Queue::Add(pedA.ped(), ev10));
    CHECK(entries[0].m_pPedToInform == pedA.ped());
    CHECK(entries[0].m_pEvent == ev10);
    CHECK(entries[0].m_informTime == 1000 + delay);
    CHECK(S.registerRef == 1 && S.registerThis == pedA.ped());
    CHECK(S.registerSlot == &entries[0].m_pPedToInform);
    // Same ped, same type: rejected, and rand() not consumed.
    const int32 delay2 = predictedDelay(999);
    CHECK(!Queue::Add(pedA.ped(), ev10b));
    CHECK(entries[1].m_pEvent == nullptr);
    CHECK(S.registerRef == 1);
    // Same ped, other type: queued next, with the unconsumed
    // rand() value.
    CHECK(Queue::Add(pedA.ped(), ev11));
    CHECK(entries[1].m_pEvent == ev11);
    CHECK(entries[1].m_informTime == 1000 + delay2);
    // Other ped, same type: queued.
    CHECK(Queue::Add(pedB.ped(), ev10c));
    CHECK(entries[2].m_pPedToInform == pedB.ped());

    // Duplicate found after a free slot was already recorded:
    // still rejected, free slot left empty.
    resetQueue();
    entries[1].m_pPedToInform = pedA.ped();
    entries[1].m_pEvent = ev10;
    CHECK(!Queue::Add(pedA.ped(), ev10b));
    CHECK(entries[0].m_pEvent == nullptr);
    CHECK(S.registerRef == 0);

    // ---- Add: full queue and stale-ped free slot ----------------
    resetQueue();
    FakeEvent* fillers[8];
    for (int i = 0; i < 8; ++i) {
        fillers[i] = new FakeEvent;
        fillers[i]->type = 20 + i;
        entries[i].m_pPedToInform = pedB.ped();
        entries[i].m_pEvent = fillers[i];
    }
    auto* evNew = new FakeEvent;
    evNew->type = 10;
    CHECK(!Queue::Add(pedA.ped(), evNew));
    // Freeing only the event makes the slot reusable; the stale
    // ped reference is overwritten with no CleanUpOldReference.
    entries[5].m_pEvent = nullptr;
    CHECK(Queue::Add(pedA.ped(), evNew));
    CHECK(entries[5].m_pPedToInform == pedA.ped());
    CHECK(S.cleanUpRef == 0);
    // Null ped: no RegisterReference. (Every entry carries a
    // non-null ped here, so no entry matches the null ped.)
    resetQueue();
    for (auto& e : entries)
        e.m_pPedToInform = pedB.ped();
    auto* evNull = new FakeEvent;
    evNull->type = 10;
    CHECK(Queue::Add(nullptr, evNull));
    CHECK(entries[0].m_pPedToInform == nullptr);
    CHECK(entries[0].m_pEvent == evNull);
    CHECK(S.registerRef == 0);

    // ---- Flush / Init -------------------------------------------
    for (int round = 0; round < 2; ++round) {
        resetQueue();
        auto* owned = new FakeEvent;
        owned->type = 10;
        entries[2].m_pPedToInform = pedA.ped();
        entries[2].m_pEvent = owned;
        entries[2].m_informTime = 4242;
        entries[3].m_informTime = 777; // empty entry still reset
        if (round == 0)
            Queue::Flush();
        else
            Queue::Init();
        CHECK(S.cleanUpRef == 1 && S.cleanUpThis == pedA.ped());
        CHECK(S.cleanUpSlot == &entries[2].m_pPedToInform);
        CHECK(entries[2].m_pPedToInform == nullptr);
        CHECK(entries[2].m_pEvent == nullptr);
        CHECK(S.eventDeleteCalls == 1);
        CHECK(entries[2].m_informTime == -1);
        CHECK(entries[3].m_informTime == -1);
    }

    // ---- Process: not yet due -----------------------------------
    resetQueue();
    auto* evWait = new FakeEvent;
    entries[0].m_pPedToInform = pedA.ped();
    entries[0].m_pEvent = evWait;
    entries[0].m_informTime = 1000; // == now: waits (strict <)
    entries[1].m_pPedToInform = pedA.ped();
    entries[1].m_pEvent = evWait;
    entries[1].m_informTime = 2000; // future
    entries[2].m_pPedToInform = pedA.ped();
    entries[2].m_pEvent = evWait;
    entries[2].m_informTime = -1; // unsigned-huge: never fires
    Queue::Process();
    CHECK(S.groupAddCalls == 0);
    CHECK(S.cleanUpRef == 0 && S.eventDeleteCalls == 0);
    CHECK(entries[0].m_pEvent == evWait);
    CHECK(entries[0].m_informTime == 1000);
    CHECK(entries[2].m_informTime == -1);

    // ---- Process: expired entry fires, then flushes -------------
    resetQueue();
    auto* evFire = new FakeEvent;
    evFire->type = 10;
    entries[3].m_pPedToInform = pedA.ped();
    entries[3].m_pEvent = evFire;
    entries[3].m_informTime = 999;
    Queue::Process();
    CHECK(S.groupAddCalls == 1);
    CHECK(S.groupAddGroup == pedA.eventGroup());
    CHECK(S.groupAddEvent == evFire);
    CHECK(S.groupAddPersistent == false);
    // Add ran before the event was deleted / reference cleaned.
    CHECK(S.deleteCallsAtGroupAdd == 0);
    CHECK(S.cleanUpsAtGroupAdd == 0);
    CHECK(S.cleanUpRef == 1 && S.cleanUpThis == pedA.ped());
    CHECK(S.cleanUpSlot == &entries[3].m_pPedToInform);
    CHECK(S.eventDeleteCalls == 1);
    CHECK(entries[3].m_pPedToInform == nullptr);
    CHECK(entries[3].m_pEvent == nullptr);
    CHECK(entries[3].m_informTime == -1);

    // ---- Process: orphan event and null-event quirks ------------
    resetQueue();
    auto* evOrphan = new FakeEvent;
    entries[0].m_pPedToInform = nullptr;
    entries[0].m_pEvent = evOrphan;
    entries[0].m_informTime = 999999; // future, still deleted
    entries[1].m_pPedToInform = pedB.ped();
    entries[1].m_pEvent = nullptr; // passed to Add unchecked
    entries[1].m_informTime = 1;
    Queue::Process();
    CHECK(S.eventDeleteCalls == 1);
    CHECK(entries[0].m_pEvent == nullptr);
    CHECK(entries[0].m_informTime == -1);
    CHECK(S.groupAddCalls == 1);
    CHECK(S.groupAddGroup == pedB.eventGroup());
    CHECK(S.groupAddEvent == nullptr);
    CHECK(entries[1].m_pPedToInform == nullptr);
    CHECK(entries[1].m_informTime == -1);

    if (failures == 0)
        std::printf("test_inform_friends_event_queue: OK\n");
    return failures ? 1 : 0;
}
