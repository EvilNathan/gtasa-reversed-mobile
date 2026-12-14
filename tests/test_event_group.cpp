// Host test for CEventGroup (reversed, not verified).
#include "../source/game/Events/EventGroup.h"
#include "../source/game/Core/Pools.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// CPedIntelligence::RecordEventForScript is already reversed
// (Peds/PedIntelligence.cpp), so this stub is weak and
// out-of-line, before any use: the real definition wins when
// linked together. CPools::ms_pEventPool likewise (Event.cpp).
static int recordCalls = 0;
static int recordType = -1;
static int recordPriority = -1;
static void* recordIntelligence = nullptr;
__attribute__((weak)) void RecordEventForScriptStub(void* intelligence,
                                                    int32 type,
                                                    int32 priority)
    asm("_ZN16CPedIntelligence20RecordEventForScriptEii");
__attribute__((weak)) void RecordEventForScriptStub(void* intelligence,
                                                    int32 type,
                                                    int32 priority) {
    ++recordCalls;
    recordIntelligence = intelligence;
    recordType = type;
    recordPriority = priority;
}
__attribute__((weak)) CEventPool* CPools::ms_pEventPool = nullptr;

// CEventEditableResponse externals are not reversed yet: strong
// stubs with controllable returns.
static bool respOfType[3] = {false, false, false}; // 1200/1700/300
static int respOfTypeCalls[3] = {0, 0, 0};
static bool willRespond = true;
static int computeTypeCalls = 0;
static int informGroupCalls = 0;
static int informFriendsCalls = 0;
static int triggerLookAtCalls = 0;
static int informOccupantsCalls = 0;

bool Stub_ComputeResponseTaskOfType(const void*, void*, int32 taskType)
    asm("_ZNK22CEventEditableResponse25ComputeResponseTaskOfTypeEP4CPedi");
bool Stub_ComputeResponseTaskOfType(const void*, void*, int32 taskType) {
    const int idx = taskType == 1200 ? 0 : taskType == 1700 ? 1 : 2;
    ++respOfTypeCalls[idx];
    return respOfType[idx];
}
void Stub_ComputeResponseTaskType(void*, void*, bool)
    asm("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP4CPedb");
void Stub_ComputeResponseTaskType(void*, void*, bool) {
    ++computeTypeCalls;
}
bool Stub_WillRespond(const void*)
    asm("_ZNK22CEventEditableResponse11WillRespondEv");
bool Stub_WillRespond(const void*) { return willRespond; }
void Stub_InformGroup(const void*, void*)
    asm("_ZNK22CEventEditableResponse11InformGroupEP4CPed");
void Stub_InformGroup(const void*, void*) { ++informGroupCalls; }
void Stub_InformRespectedFriends(const void*, void*)
    asm("_ZNK22CEventEditableResponse22InformRespectedFriendsEP4CPed");
void Stub_InformRespectedFriends(const void*, void*) {
    ++informFriendsCalls;
}
void Stub_TriggerLookAt(const void*, void*)
    asm("_ZNK22CEventEditableResponse13TriggerLookAtEP4CPed");
void Stub_TriggerLookAt(const void*, void*) { ++triggerLookAtCalls; }
void Stub_InformVehicleOccupants(const void*, void*)
    asm("_ZNK22CEventEditableResponse22InformVehicleOccupantsEP4CPed");
void Stub_InformVehicleOccupants(const void*, void*) {
    ++informOccupantsCalls;
}

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// CTask-shaped fake: GetTaskType at vtable slot 5.
struct FakeTask {
    int32 taskType = 0;
    virtual ~FakeTask() = default;
    virtual void* Clone() const { return nullptr; }
    virtual void* GetSubTask() const { return nullptr; }
    virtual bool IsSimpleTask() const { return false; }
    virtual int32 GetTaskType() const { return taskType; }
};

class TestEvent : public CEvent {
public:
    char pad0[0x18 - sizeof(CEvent)] = {};
    void* task = nullptr; // 0x18, script-command task slot
    char pad[0x2D - 0x20] = {};
    uint8 flags2D = 0;    // 0x2D
    int32 type = 1;
    int32 priority = 10;
    bool editable = false;
    bool affects = true;
    bool valid = true;
    static int alive;
    static int reportCalls;

    TestEvent() { ++alive; }
    TestEvent(const TestEvent& o)
        : CEvent(o), task(o.task), flags2D(o.flags2D), type(o.type),
          priority(o.priority), editable(o.editable),
          affects(o.affects), valid(o.valid) {
        ++alive;
        std::memcpy(pad0, o.pad0, sizeof(pad0));
        std::memcpy(pad, o.pad, sizeof(pad));
    }
    ~TestEvent() override { --alive; }
    // Bypass the CEvent pool allocation (Event.cpp).
    static void* operator new(std::size_t size) {
        return ::operator new(size);
    }
    static void operator delete(void* ptr) { ::operator delete(ptr); }

    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 100; }
    CEvent* Clone() const override {
        TestEvent* copy = new TestEvent(*this);
        return copy;
    }
    bool AffectsPed(CPed*) const override { return affects; }
    bool HasEditableResponse() const override { return editable; }
    bool IsValid(CPed*) const override { return valid; }
    void ReportCriminalEvent(CPed*) const override { ++reportCalls; }
};
int TestEvent::alive = 0;
int TestEvent::reportCalls = 0;

class Group : public CEventGroup {
public:
    explicit Group(CPed* ped) : CEventGroup(ped) {}
    using CEventGroup::m_events;
    using CEventGroup::m_iNoOfEvents;
    using CEventGroup::m_pPed;
};

// Fake CPed: only m_pPedIntelligence (+0x538) is read.
alignas(16) static char pedStorage[0x540];
static int intelligenceMarker;
static CPed* FakePed() {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    *reinterpret_cast<void**>(pedStorage + 0x538) = &intelligenceMarker;
    return reinterpret_cast<CPed*>(pedStorage);
}

static TestEvent* MakeEvent(int32 type, int32 priority) {
    TestEvent* event = new TestEvent();
    event->type = type;
    event->priority = priority;
    return event;
}

int main() {
    // Ctor / dtor / basic Add with a ped, non-editable event.
    {
        Group group(FakePed());
        CHECK(group.m_iNoOfEvents == 0);
        CHECK(group.m_events[0] == nullptr);
        TestEvent proto;
        proto.type = 5;
        proto.priority = 42;
        const int aliveBefore = TestEvent::alive;
        CEvent* stored = group.Add(proto, true);
        CHECK(stored != nullptr && stored != &proto); // a clone
        CHECK(stored->m_bIsPersistent == true);
        CHECK(group.m_iNoOfEvents == 1);
        CHECK(group.m_events[0] == stored);
        CHECK(recordCalls == 1 && recordType == 5 &&
              recordPriority == 42);
        CHECK(recordIntelligence == &intelligenceMarker);
        CHECK(TestEvent::reportCalls == 1);
        CHECK(group.HasEvent(stored));
        CHECK(!group.HasEvent(&proto));
        CHECK(group.HasEventOfType(&proto));
        CHECK(group.HasEventOfType(nullptr)); // quirk: true
        CHECK(group.GetEventOfType(5) == stored);
        CHECK(group.GetEventOfType(6) == nullptr);
        group.TickEvents();
        CHECK(stored->m_iAccumulatedTime == 1);
        CHECK(TestEvent::alive == aliveBefore + 1);
    } // dtor deletes the clone
    CHECK(TestEvent::alive == 0);

    // Add without a ped skips all ped logic.
    {
        Group group(nullptr);
        TestEvent proto;
        proto.affects = false; // irrelevant without a ped
        CHECK(group.Add(proto, false) != nullptr);
        CHECK(recordCalls == 1); // unchanged
        group.Flush(false);
        CHECK(group.m_iNoOfEvents == 0);
        CHECK(TestEvent::alive == 1); // proto only
    }

    // Rejection: AffectsPed false; editable + !WillRespond.
    {
        Group group(FakePed());
        TestEvent proto;
        proto.affects = false;
        CHECK(group.Add(proto, false) == nullptr);
        CHECK(group.m_iNoOfEvents == 0);
        CHECK(recordCalls == 1); // not recorded

        proto.affects = true;
        proto.editable = true;
        proto.type = 7;
        willRespond = false;
        CHECK(group.Add(proto, false) == nullptr);
        // Damage type 9 witnessed first hand (byte 0x0D) accepts.
        proto.type = 9;
        reinterpret_cast<uint8*>(&proto)[0x0D] = 1;
        CHECK(group.Add(proto, false) != nullptr);
        willRespond = true;
        group.Flush(false);
    }

    // Editable informs gated by ComputeResponseTaskOfType results;
    // damage flag byte 0x2D bit 4 suppresses InformRespectedFriends.
    {
        Group group(FakePed());
        TestEvent proto;
        proto.editable = true;
        proto.type = 9;
        respOfType[0] = respOfType[1] = respOfType[2] = true;
        proto.flags2D = 0x10;
        CHECK(group.Add(proto, false) != nullptr);
        CHECK(respOfTypeCalls[0] == 3); // 2 rejected + this one
        CHECK(computeTypeCalls == 3);
        CHECK(informGroupCalls == 1);
        CHECK(informFriendsCalls == 0); // suppressed by flag
        CHECK(triggerLookAtCalls == 1);
        CHECK(informOccupantsCalls == 3); // incl. rejected editable Add
        proto.flags2D = 0;
        CHECK(group.Add(proto, false) != nullptr);
        CHECK(informFriendsCalls == 1);
        respOfType[0] = respOfType[1] = respOfType[2] = false;
        group.Flush(false);
    }

    // Full queue: 16 accepted, 17th rejected.
    {
        Group group(nullptr);
        TestEvent proto;
        for (int i = 0; i < 16; ++i)
            CHECK(group.Add(proto, false) != nullptr);
        CHECK(group.Add(proto, false) == nullptr);
        CHECK(group.m_iNoOfEvents == 16);
    }
    CHECK(TestEvent::alive == 0);

    // Remove: nulls slot, deletes, count unchanged; Reorganise
    // compacts.
    {
        Group group(nullptr);
        CEvent* a = MakeEvent(1, 1);
        CEvent* b = MakeEvent(2, 2);
        CEvent* c = MakeEvent(3, 3);
        group.m_events[0] = a;
        group.m_events[1] = b;
        group.m_events[2] = c;
        group.m_iNoOfEvents = 3;
        group.Remove(nullptr);
        group.Remove(reinterpret_cast<CEvent*>(0x1)); // not present
        CHECK(group.m_iNoOfEvents == 3);
        group.Remove(b);
        CHECK(group.m_events[1] == nullptr);
        CHECK(group.m_iNoOfEvents == 3); // quirk
        CHECK(TestEvent::alive == 2);
        group.Reorganise();
        CHECK(group.m_iNoOfEvents == 2);
        CHECK(group.m_events[0] == a && group.m_events[1] == c);
        CHECK(group.m_events[2] == nullptr);
    }
    CHECK(TestEvent::alive == 0);

    // Reorganise clamps a negative count to 0.
    {
        Group group(nullptr);
        group.m_iNoOfEvents = -3;
        group.Reorganise();
        CHECK(group.m_iNoOfEvents == 0);
    }

    // Flush(true) keeps first script command with task type 243.
    {
        Group group(nullptr);
        FakeTask keepTask;
        keepTask.taskType = 243;
        FakeTask otherTask;
        otherTask.taskType = 100;
        TestEvent* plain = MakeEvent(5, 1);
        TestEvent* scriptOther = MakeEvent(32, 1);
        scriptOther->task = &otherTask;
        TestEvent* scriptKeep = MakeEvent(32, 1);
        scriptKeep->task = &keepTask;
        TestEvent* scriptKeep2 = MakeEvent(32, 1);
        scriptKeep2->task = &keepTask;
        group.m_events[0] = plain;
        group.m_events[1] = scriptOther;
        group.m_events[2] = scriptKeep;
        group.m_events[3] = scriptKeep2;
        group.m_iNoOfEvents = 4;
        CHECK(group.HasScriptCommandOfTaskType(243));
        CHECK(group.HasScriptCommandOfTaskType(100));
        CHECK(!group.HasScriptCommandOfTaskType(7));
        group.Flush(true);
        CHECK(group.m_iNoOfEvents == 1);
        CHECK(group.m_events[0] == scriptKeep);
        CHECK(TestEvent::alive == 1);
        group.Flush(true); // keeps it again
        CHECK(group.m_iNoOfEvents == 1);
        group.Flush(false);
        CHECK(group.m_iNoOfEvents == 0);
    }
    CHECK(TestEvent::alive == 0);

    // RemoveInvalidEvents truth table.
    {
        Group group(FakePed());
        TestEvent* validPlain = MakeEvent(5, 1);
        TestEvent* invalidPlain = MakeEvent(6, 1);
        invalidPlain->valid = false;
        TestEvent* validScript = MakeEvent(32, 1);
        group.m_events[0] = validPlain;
        group.m_events[1] = nullptr; // skipped
        group.m_events[2] = invalidPlain;
        group.m_events[3] = validScript;
        group.m_iNoOfEvents = 4;
        group.RemoveInvalidEvents(false);
        CHECK(group.m_events[0] == validPlain);
        CHECK(group.m_events[2] == nullptr);
        CHECK(group.m_events[3] == validScript);
        CHECK(group.m_iNoOfEvents == 4); // quirk
        group.RemoveInvalidEvents(true); // valid non-script goes too
        CHECK(group.m_events[0] == nullptr);
        CHECK(group.m_events[3] == validScript);
        CHECK(TestEvent::alive == 1);
    }
    CHECK(TestEvent::alive == 0);

    // GetHighestPriorityEvent: ties, script asymmetry, AffectsPed.
    {
        Group group(FakePed());
        TestEvent* a = MakeEvent(5, 10);
        TestEvent* b = MakeEvent(6, 10);
        TestEvent* script = MakeEvent(32, 10);
        group.m_events[0] = a;
        group.m_events[1] = b;
        group.m_events[2] = script;
        group.m_iNoOfEvents = 3;
        // Later non-script wins tie over a; script does not win
        // tie over b.
        CHECK(group.GetHighestPriorityEvent() == b);
        script->priority = 11;
        CHECK(group.GetHighestPriorityEvent() == script);
        script->affects = false;
        CHECK(group.GetHighestPriorityEvent() == b);
        group.m_iNoOfEvents = 0;
        CHECK(group.GetHighestPriorityEvent() == nullptr);
        group.m_iNoOfEvents = 3; // dtor cleans up
    }
    CHECK(TestEvent::alive == 0);

    if (failures == 0)
        std::printf("test_event_group: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
