// Host tests for the Event/Events.cpp free functions
// (EventsFree, reversed, not device-verified): the two
// compiler-generated array destructors for the inform-friends
// and inform-group queue arrays. Externals already reversed
// elsewhere get weak stubs so the real definitions win when
// linked together; no libc/libm/std::/global new/delete/vtable/
// typeinfo stubs (the CEvent base vtable comes from defining
// the base members below).
//
// Build: g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//   tests/test_events_free.cpp source/game/Events/EventsFree.cpp
//   -o /tmp/test_events_free

#undef NDEBUG
#include "../source/game/Events/EventsFree.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// Call-order log: cleanup of ped i -> 100+i, delete of event
// with type i -> 200+i.
static std::vector<int> g_log;
static void* g_pedIds[8];
static bool g_cleanupRewritesSlot = false;
static int g_eventDeleteCalls = 0;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_cleanup_ref(void* self,
                                                       void* slot) {
    for (int i = 0; i < 8; ++i)
        if (g_pedIds[i] == self)
            g_log.push_back(100 + i);
    if (g_cleanupRewritesSlot)
        *static_cast<void**>(slot) = self; // must be nulled after
}

// CEvent is reversed in Events/Event.cpp: weak definitions here
// so this test links standalone, real ones win together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++g_eventDeleteCalls;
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

// Element ctor/dtor are reversed in InformFriendsEvent.cpp /
// InformGroupEvent.cpp: weak inert stubs here (the destructors
// under test inline the Flush logic and never call them; the
// inert dtor also keeps array teardown at exit side-effect
// free). Ctor mirrors the original null/-1 stamp.
__attribute__((weak)) CInformFriendsEvent::CInformFriendsEvent()
    : m_pPedToInform(nullptr), m_pEvent(nullptr), m_informTime(-1) {}
__attribute__((weak)) CInformFriendsEvent::~CInformFriendsEvent() = default;
__attribute__((weak)) CInformGroupEvent::CInformGroupEvent()
    : m_pPedWhoInformed(nullptr), m_pPedWhoInformedGroup(nullptr),
      m_pEvent(nullptr), m_informTime(-1) {}
__attribute__((weak)) CInformGroupEvent::~CInformGroupEvent() = default;

// Array storage: defined in the queue .cpp files in the real
// build; weak definitions here so this test links standalone.
__attribute__((weak)) CInformFriendsEvent
    CInformFriendsEventQueue::ms_informFriendsEvents
        [CInformFriendsEventQueue::MAX_QUEUE_SIZE];
__attribute__((weak)) CInformGroupEvent
    CInformGroupEventQueue::ms_informGroupEvents
        [CInformGroupEventQueue::MAX_QUEUE_SIZE];

// ---- fakes --------------------------------------------------------
struct FakeEvent : CEvent {
    int32 type = 0;
    CEvent** slotToRewrite = nullptr; // dtor writes self here
    ~FakeEvent() override {
        g_log.push_back(200 + type);
        if (slotToRewrite)
            *slotToRewrite = this; // must be nulled after delete
    }
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return 0; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

static char g_fakePeds[8][16];
static char g_fakeGroups[8][16];

static CPed* FakePed(int i) {
    return reinterpret_cast<CPed*>(g_fakePeds[i]);
}
static FakeEvent* MakeEvent(int i) {
    FakeEvent* e = new FakeEvent();
    e->type = i;
    return e;
}

int main() {
    for (int i = 0; i < 8; ++i)
        g_pedIds[i] = g_fakePeds[i];
    auto& friends = CInformFriendsEventQueue::ms_informFriendsEvents;
    auto& group = CInformGroupEventQueue::ms_informGroupEvents;

    // Friends: full array, destroyed 7..0, ped cleanup before
    // event delete per entry, everything nulled, time -1.
    for (int i = 0; i < 8; ++i) {
        friends[i].m_pPedToInform = FakePed(i);
        friends[i].m_pEvent = MakeEvent(i);
        friends[i].m_informTime = 1000 + i;
    }
    EventsFreeGlobalArrayDtor();
    CHECK(g_log.size() == 16);
    for (int i = 0; i < 8 && g_log.size() == 16; ++i) {
        CHECK(g_log[2 * i] == 100 + (7 - i));
        CHECK(g_log[2 * i + 1] == 200 + (7 - i));
    }
    for (int i = 0; i < 8; ++i) {
        CHECK(friends[i].m_pPedToInform == nullptr);
        CHECK(friends[i].m_pEvent == nullptr);
        CHECK(friends[i].m_informTime == -1);
    }
    CHECK(g_eventDeleteCalls == 8);

    // Second run on the flushed array: no calls, still -1.
    g_log.clear();
    EventsFreeGlobalArrayDtor();
    CHECK(g_log.empty());
    CHECK(g_eventDeleteCalls == 8);
    for (int i = 0; i < 8; ++i)
        CHECK(friends[i].m_informTime == -1);

    // Friends: null ped / null event entries are skipped for
    // that half only; time is stamped regardless. Cleanup and
    // delete rewriting their slot still end up null
    // (unconditional store after the call).
    friends[3].m_pPedToInform = FakePed(3);
    friends[3].m_pEvent = nullptr;
    friends[3].m_informTime = 42;
    friends[5].m_pPedToInform = nullptr;
    FakeEvent* ev5 = MakeEvent(5);
    friends[5].m_pEvent = ev5;
    ev5->slotToRewrite = &friends[5].m_pEvent;
    friends[5].m_informTime = 43;
    g_cleanupRewritesSlot = true;
    g_log.clear();
    EventsFreeGlobalArrayDtor();
    g_cleanupRewritesSlot = false;
    CHECK(g_log.size() == 2);
    if (g_log.size() == 2) {
        CHECK(g_log[0] == 205); // entry 5 before entry 3
        CHECK(g_log[1] == 103);
    }
    CHECK(friends[3].m_pPedToInform == nullptr);
    CHECK(friends[3].m_informTime == -1);
    CHECK(friends[5].m_pEvent == nullptr);
    CHECK(friends[5].m_informTime == -1);

    // Group: full array, reverse order, group pointer quirk —
    // m_pPedWhoInformedGroup is neither cleaned nor cleared.
    for (int i = 0; i < 8; ++i) {
        group[i].m_pPedWhoInformed = FakePed(i);
        group[i].m_pPedWhoInformedGroup =
            reinterpret_cast<CPedGroup*>(g_fakeGroups[i]);
        group[i].m_pEvent = MakeEvent(i);
        group[i].m_informTime = 2000 + i;
    }
    g_log.clear();
    EventsFreeGlobalArrayDtor2();
    CHECK(g_log.size() == 16);
    for (int i = 0; i < 8 && g_log.size() == 16; ++i) {
        CHECK(g_log[2 * i] == 100 + (7 - i));
        CHECK(g_log[2 * i + 1] == 200 + (7 - i));
    }
    for (int i = 0; i < 8; ++i) {
        CHECK(group[i].m_pPedWhoInformed == nullptr);
        CHECK(group[i].m_pPedWhoInformedGroup ==
              reinterpret_cast<CPedGroup*>(g_fakeGroups[i]));
        CHECK(group[i].m_pEvent == nullptr);
        CHECK(group[i].m_informTime == -1);
    }
    CHECK(g_eventDeleteCalls == 8 + 1 + 8);

    // Group: empty array is a no-op besides the -1 stamps,
    // group pointers still untouched.
    g_log.clear();
    EventsFreeGlobalArrayDtor2();
    CHECK(g_log.empty());
    for (int i = 0; i < 8; ++i) {
        CHECK(group[i].m_pPedWhoInformedGroup ==
              reinterpret_cast<CPedGroup*>(g_fakeGroups[i]));
        CHECK(group[i].m_informTime == -1);
    }

    if (failures == 0)
        std::printf("test_events_free: all checks passed\n");
    return failures ? 1 : 0;
}
