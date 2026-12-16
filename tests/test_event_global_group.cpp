// Host test for CEventGlobalGroup (reversed, not verified).
#include "../source/game/Events/EventGlobalGroup.h"
#include "../source/game/Peds/PedGroupIntelligence.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>

// Already-reversed dependencies (CEvent, CEventGroup,
// CPedGroupIntelligence::AddEvent): weak, out-of-line stubs
// up front, so the real definitions win when linked
// together. Their behaviour here is only what this class
// observably relies on.
static int addCalls = 0;
static void* addThis = nullptr;
static CEvent* addEvent = nullptr;
static bool addPersistent = true;
static CEventGroup* shrinkGroup = nullptr; // count re-read probe
__attribute__((weak)) CEventGroup::CEventGroup(CPed* pPed)
    : m_pPed(pPed), m_iNoOfEvents(0) {
    std::memset(m_events, 0, sizeof(m_events));
}
__attribute__((weak)) CEventGroup::~CEventGroup() {
    for (int32 i = 0; i < m_iNoOfEvents; ++i) {
        if (m_events[i]) {
            delete m_events[i];
            m_events[i] = nullptr;
        }
    }
    m_iNoOfEvents = 0;
}
__attribute__((weak)) CEvent* CEventGroup::Add(CEvent& event,
                                               const bool bPersistent) {
    ++addCalls;
    addThis = this;
    addEvent = &event;
    addPersistent = bPersistent;
    if (shrinkGroup)
        shrinkGroup->m_iNoOfEvents = 1;
    return nullptr; // return value must be ignored by caller
}

static float calcAccum = -1.0f;
static float calcLevel = -1.0f;
static int calcCalls = 0;
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() {}
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    return ::operator new(size, std::nothrow);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ::operator delete(ptr);
}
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
    const CEvent&) const {
    return false;
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return true;
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}
// TestEvent::level lives at +0x18 (see below).
__attribute__((weak)) float CEvent::GetSoundLevel(
    const CEntity*, const CVector&) const {
    return *reinterpret_cast<const float*>(
        reinterpret_cast<const char*>(this) + 0x18);
}
__attribute__((weak)) float CEvent::CalcSoundLevelIncrement(
    float soundLevel, float increment) {
    ++calcCalls;
    calcAccum = soundLevel;
    calcLevel = increment;
    return increment * 0.5f; // stub delta, exact in binary
}

static int groupAddCalls = 0;
static void* groupAddThis = nullptr;
static CEvent* groupAddEvent = nullptr;
__attribute__((weak)) bool CPedGroupIntelligence::AddEvent(
    CEvent& event) {
    ++groupAddCalls;
    groupAddThis = this;
    groupAddEvent = &event;
    return false; // caller must ignore this and carry on
}

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

class TestEvent : public CEvent {
public:
    CEntity* source = nullptr; // 0x10
    float level = 0.0f;        // 0x18, read by the stub above
    static int alive;
    static int clones;

    TestEvent() { ++alive; }
    TestEvent(const TestEvent& o)
        : CEvent(o), source(o.source), level(o.level) {
        ++alive;
    }
    ~TestEvent() override { --alive; }

    int32 GetEventType() const override { return 1; }
    int32 GetEventPriority() const override { return 10; }
    int32 GetLifeTime() const override { return 100; }
    CEvent* Clone() const override {
        ++clones;
        return new TestEvent(*this);
    }
    CEntity* GetSourceEntity() const override { return source; }
};
int TestEvent::alive = 0;
int TestEvent::clones = 0;

static TestEvent* MakeEvent(float level, CEntity* source = nullptr) {
    TestEvent* event = new TestEvent();
    event->level = level;
    event->source = source;
    return event;
}
static void Queue(CEventGlobalGroup& group, CEvent* event) {
    group.m_events[group.m_iNoOfEvents++] = event;
}

// Fake CPed/CPedGroup: only the intelligence offsets are read.
alignas(16) static char pedStorage[0x540];
alignas(16) static char intelligenceStorage[0x160]; // group at +0xC8
alignas(16) static char groupStorage[0x60 + 0x438];
static CPed* FakePed() {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(intelligenceStorage, 0, sizeof(intelligenceStorage));
    *reinterpret_cast<void**>(pedStorage + 0x538) =
        intelligenceStorage;
    return reinterpret_cast<CPed*>(pedStorage);
}

int main() {
    // Ctor: null ped, empty queue.
    {
        CEventGlobalGroup group;
        CHECK(group.m_pPed == nullptr);
        CHECK(group.m_iNoOfEvents == 0);
        for (int i = 0; i < CEventGroup::MAX_NUM_EVENTS; ++i)
            CHECK(group.m_events[i] == nullptr);
    }

    // Empty queue: ped/group never dereferenced (quirk).
    {
        CEventGlobalGroup group;
        group.AddEventsToPed(nullptr);
        group.AddEventsToGroup(nullptr);
        CHECK(addCalls == 0);
        CHECK(groupAddCalls == 0);
        CVector* pos = reinterpret_cast<CVector*>(groupStorage);
        CHECK(group.GetSoundLevel(nullptr, *pos) == 0.0f);
        CHECK(calcCalls == 0);
    }

    // AddEventsToPed: clones into ped intelligence +0xC8,
    // persistent=false, clones deleted, originals kept.
    {
        CEventGlobalGroup group;
        TestEvent* a = MakeEvent(1.0f);
        TestEvent* b = MakeEvent(2.0f);
        Queue(group, a);
        Queue(group, b);
        const int aliveBefore = TestEvent::alive;
        group.AddEventsToPed(FakePed());
        CHECK(addCalls == 2);
        CHECK(addThis == intelligenceStorage + 0xC8);
        CHECK(addEvent != a && addEvent != b); // a clone
        CHECK(addPersistent == false);
        CHECK(TestEvent::clones == 2);
        CHECK(TestEvent::alive == aliveBefore); // clones deleted
        CHECK(group.m_iNoOfEvents == 2);
        CHECK(group.m_events[0] == a && group.m_events[1] == b);
    } // dtor deletes a and b
    CHECK(TestEvent::alive == 0);

    // Count is re-read each iteration: shrinking it inside
    // Add stops the loop after the first event (quirk).
    {
        CEventGlobalGroup group;
        Queue(group, MakeEvent(1.0f));
        Queue(group, MakeEvent(1.0f));
        shrinkGroup = &group;
        const int callsBefore = addCalls;
        group.AddEventsToPed(FakePed());
        shrinkGroup = nullptr;
        CHECK(addCalls == callsBefore + 1);
        group.m_iNoOfEvents = 2; // restore for the dtor
    }
    CHECK(TestEvent::alive == 0);

    // AddEventsToGroup: clones into group +0x60 intelligence,
    // AddEvent's false result ignored, clones deleted.
    {
        CEventGlobalGroup group;
        TestEvent* a = MakeEvent(1.0f);
        TestEvent* b = MakeEvent(2.0f);
        Queue(group, a);
        Queue(group, b);
        std::memset(groupStorage, 0, sizeof(groupStorage));
        group.AddEventsToGroup(
            reinterpret_cast<CPedGroup*>(groupStorage));
        CHECK(groupAddCalls == 2);
        CHECK(groupAddThis == groupStorage + 0x60);
        CHECK(groupAddEvent != a && groupAddEvent != b);
        CHECK(TestEvent::alive == 2);
        CHECK(group.m_iNoOfEvents == 2);
    }
    CHECK(TestEvent::alive == 0);

    // GetSoundLevel: source filter, > 0 gate (incl. NaN),
    // delta accumulation.
    {
        CEventGlobalGroup group;
        alignas(16) static char entityA[16];
        alignas(16) static char entityB[16];
        CEntity* entA = reinterpret_cast<CEntity*>(entityA);
        CEntity* entB = reinterpret_cast<CEntity*>(entityB);
        Queue(group, MakeEvent(2.0f, entA));
        Queue(group, MakeEvent(8.0f, entB));  // filtered out
        Queue(group, MakeEvent(-1.0f, entA)); // level <= 0
        Queue(group, MakeEvent(0.0f, entA));  // level == 0
        Queue(group, MakeEvent(
                         std::numeric_limits<float>::quiet_NaN(),
                         entA));
        Queue(group, MakeEvent(3.0f, entA));
        Queue(group, MakeEvent(4.0f)); // null source
        CVector* pos = reinterpret_cast<CVector*>(groupStorage);

        calcCalls = 0;
        // 2 -> +1 = 1; 3 -> +1.5 = 2.5; null source skipped
        // because entity is non-null.
        CHECK(group.GetSoundLevel(entA, *pos) == 2.5f);
        CHECK(calcCalls == 2);
        CHECK(calcAccum == 1.0f && calcLevel == 3.0f);

        calcCalls = 0;
        // Null entity matches every source: 2,8,3,4 pass the
        // gate -> deltas 1+4+1.5+2 = 8.5.
        CHECK(group.GetSoundLevel(nullptr, *pos) == 8.5f);
        CHECK(calcCalls == 4);
    }
    CHECK(TestEvent::alive == 0);

    // Dtor via delete: non-null events deleted, null slot
    // skipped (shared base body).
    {
        CEventGlobalGroup* group = new CEventGlobalGroup();
        Queue(*group, MakeEvent(1.0f));
        group->m_events[group->m_iNoOfEvents++] = nullptr;
        Queue(*group, MakeEvent(1.0f));
        CHECK(TestEvent::alive == 2);
        delete group;
        CHECK(TestEvent::alive == 0);
    }

    // Singleton: same object every call, starts empty,
    // usable, and (like the original) never freed here.
    {
        CEventGlobalGroup* global = GetEventGlobalGroup();
        CHECK(global != nullptr);
        CHECK(GetEventGlobalGroup() == global);
        CHECK(global->m_pPed == nullptr);
        CHECK(global->m_iNoOfEvents == 0);
        Queue(*global, MakeEvent(1.0f));
        const int callsBefore = addCalls;
        global->AddEventsToPed(FakePed());
        CHECK(addCalls == callsBefore + 1);
        delete global->m_events[0];
        global->m_events[0] = nullptr;
        global->m_iNoOfEvents = 0;
        CHECK(TestEvent::alive == 0);
    }

    if (failures == 0)
        std::printf("test_event_global_group: all checks passed\n");
    return failures ? 1 : 0;
}
