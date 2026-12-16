// Host test for CEventPotentialWalkIntoBuilding::AffectsPed
// (reversed, not verified). This class has exactly one ledger
// symbol in the locked build; its ctor/dtor/GetEventType/
// GetEventPriority/Clone and vtable have no symbols there, so
// the test cannot construct it normally. It uses zeroed raw
// storage of the right size, sets the inherited fields
// AffectsPed reads, and calls it with a qualified name to
// suppress virtual dispatch (no vptr is ever asserted or
// relied on).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventPotentialWalkIntoBuilding.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external AffectsPed uses is already reversed elsewhere
// (CPed IsPlayer/IsAlive, CEventHandler GetCurrentEventType,
// CEventHandlerHistory GetCurrentEvent, CTaskManager
// GetActiveTask), so all stubs are weak (attribute in front of
// the out-of-line definition) and the real definitions win
// when linked together. No libc/libm/std::/global new/delete
// stubs, and no vtable/typeinfo stubs.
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
    uintptr_t isPlayerVal = 0;
    uintptr_t isAliveVal = 1;
    int isPlayerCalls = 0, isAliveCalls = 0;
    // Scripted GetCurrentEventType answers, consumed in order;
    // the last one repeats.
    int eventTypeSeq[4] = {-1, -1, -1, -1};
    int eventTypeCalls = 0;
    const void* handlerThis[4] = {};
    int getCurrentEventCalls = 0;
    const void* historyThis = nullptr;
    void* currentEvent = nullptr;
    int getActiveTaskCalls = 0;
    const void* taskManagerThis = nullptr;
    void* activeTask = nullptr;
    int taskTypeCalls = 0;
};
static State S;

extern "C" __attribute__((weak)) uintptr_t stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) uintptr_t stub_is_player(const void*) {
    ++S.isPlayerCalls;
    return S.isPlayerVal;
}
extern "C" __attribute__((weak)) uintptr_t stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) uintptr_t stub_is_alive(const void*) {
    ++S.isAliveCalls;
    return S.isAliveVal;
}
extern "C" __attribute__((weak)) int32
stub_get_current_event_type(const void*)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
extern "C" __attribute__((weak)) int32
stub_get_current_event_type(const void* self) {
    int i = S.eventTypeCalls < 3 ? S.eventTypeCalls : 3;
    S.handlerThis[i] = self;
    ++S.eventTypeCalls;
    return S.eventTypeSeq[i];
}
extern "C" __attribute__((weak)) void* stub_get_current_event(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void*
stub_get_current_event(const void* self) {
    ++S.getCurrentEventCalls;
    S.historyThis = self;
    return S.currentEvent;
}
extern "C" __attribute__((weak)) void* stub_get_active_task(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void*
stub_get_active_task(const void* self) {
    ++S.getActiveTaskCalls;
    S.taskManagerThis = self;
    return S.activeTask;
}

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
static int32 fakeGetTaskType(const void* task) {
    ++S.taskTypeCalls;
    return at<int32>(const_cast<void*>(task), 0x10);
}
static char* fakeTask(int32 type) {
    static void* vtable[6] = {};
    vtable[5] = reinterpret_cast<void*>(&fakeGetTaskType);
    char* task = fakeObj(0x40);
    at<void*>(task, 0) = vtable;
    at<int32>(task, 0x10) = type;
    return task;
}

int main() {
    char* ped = fakeObj();
    char* intelligence = fakeObj(0x200);
    at<void*>(ped, 0x538) = intelligence;
    auto* pedPtr = reinterpret_cast<CPed*>(ped);
    char* building = fakeObj(0x100);
    char* otherBuilding = fakeObj(0x100);

    // Raw-storage event: no ctor exists to call (see top).
    alignas(8) static char eventStorage[sizeof(
        CEventPotentialWalkIntoBuilding)];
    auto* event = reinterpret_cast<CEventPotentialWalkIntoBuilding*>(
        eventStorage);
    event->m_pBuilding = reinterpret_cast<CBuilding*>(building);
    event->m_iMoveState = 0;
    auto affects = [&]() {
        // Qualified call: no virtual dispatch, no vptr needed.
        return event->CEventPotentialWalkIntoBuilding::AffectsPed(
            pedPtr);
    };

    // Baseline: alive non-player, unattached, no current event,
    // no active task. The duplicated current-event check calls
    // GetCurrentEventType exactly twice, on intelligence+0x68.
    {
        S = State();
        CHECK(affects());
        CHECK(S.isPlayerCalls == 1 && S.isAliveCalls == 1);
        CHECK(S.eventTypeCalls == 2);
        CHECK(S.handlerThis[0] == intelligence + 0x68);
        CHECK(S.handlerThis[1] == intelligence + 0x68);
        CHECK(S.getCurrentEventCalls == 0);
        CHECK(S.getActiveTaskCalls == 1);
        CHECK(S.taskManagerThis == intelligence + 0x08);
        CHECK(S.taskTypeCalls == 0);
    }

    // Player rejects first, IsAlive not consulted; bit 0 only.
    {
        S = State();
        S.isPlayerVal = 1;
        CHECK(!affects());
        CHECK(S.isAliveCalls == 0 && S.eventTypeCalls == 0);
        S.isPlayerVal = 2; // bit 0 clear: not a player
        CHECK(affects());
        S.isPlayerVal = 3;
        CHECK(!affects());
    }

    // Dead ped rejects; bit 0 only.
    {
        S = State();
        S.isAliveVal = 0;
        CHECK(!affects());
        CHECK(S.eventTypeCalls == 0);
        S.isAliveVal = 2;
        CHECK(!affects());
        S.isAliveVal = 3;
        CHECK(affects());
    }

    // Attached ped rejects before the move-state check (so even
    // moveState==1 + attached stops at the same place, and the
    // current-event check is never reached either way).
    {
        S = State();
        at<void*>(ped, 0x150) = otherBuilding;
        CHECK(!affects());
        CHECK(S.eventTypeCalls == 0);
        at<void*>(ped, 0x150) = nullptr;
    }

    // m_iMoveState == 1 (read as uint16) rejects; 0, 2 and
    // negative states pass.
    {
        S = State();
        event->m_iMoveState = 1;
        CHECK(!affects());
        CHECK(S.eventTypeCalls == 0);
        event->m_iMoveState = 2;
        CHECK(affects());
        event->m_iMoveState = -1;
        CHECK(affects());
        event->m_iMoveState = 0;
    }

    // Current event type 6 against the same building rejects on
    // the first copy; GetCurrentEvent is read from
    // intelligence+0x70 and its +0x18 compared to m_pBuilding.
    {
        S = State();
        char* current = fakeObj(0x40);
        at<void*>(current, 0x18) = building;
        S.currentEvent = current;
        S.eventTypeSeq[0] = 6;
        S.eventTypeSeq[1] = 6;
        CHECK(!affects());
        CHECK(S.eventTypeCalls == 1); // second copy not reached
        CHECK(S.getCurrentEventCalls == 1);
        CHECK(S.historyThis == intelligence + 0x70);
        CHECK(S.getActiveTaskCalls == 0);
        // Same type, different building: both copies run, pass.
        S = State();
        at<void*>(current, 0x18) = otherBuilding;
        S.currentEvent = current;
        S.eventTypeSeq[0] = 6;
        S.eventTypeSeq[1] = 6;
        CHECK(affects());
        CHECK(S.eventTypeCalls == 2 && S.getCurrentEventCalls == 2);
        // Other current types never fetch the current event.
        S = State();
        S.currentEvent = current;
        S.eventTypeSeq[0] = 60;
        S.eventTypeSeq[1] = 31;
        CHECK(affects());
        CHECK(S.getCurrentEventCalls == 0);
    }

    // Duplicated-check quirk: if the first answer is not 6 but
    // the second is (side effect), the second copy still
    // rejects; and vice versa the first copy alone suffices.
    {
        S = State();
        char* current = fakeObj(0x40);
        at<void*>(current, 0x18) = building;
        S.currentEvent = current;
        S.eventTypeSeq[0] = -1;
        S.eventTypeSeq[1] = 6;
        CHECK(!affects());
        CHECK(S.eventTypeCalls == 2 && S.getCurrentEventCalls == 1);
    }

    // Null m_pBuilding still compares equal to a current event
    // whose +0x18 is null (no null check anywhere, quirk).
    {
        S = State();
        char* current = fakeObj(0x40); // +0x18 == nullptr
        S.currentEvent = current;
        S.eventTypeSeq[0] = 6;
        event->m_pBuilding = nullptr;
        CHECK(!affects());
        event->m_pBuilding = reinterpret_cast<CBuilding*>(building);
        S = State();
        S.currentEvent = current;
        S.eventTypeSeq[0] = 6;
        S.eventTypeSeq[1] = 6;
        CHECK(affects()); // building != nullptr current
    }

    // Active task: type 601 rejects, anything else passes,
    // GetTaskType called exactly once.
    {
        S = State();
        S.activeTask = fakeTask(601);
        CHECK(!affects());
        CHECK(S.taskTypeCalls == 1);
        S.activeTask = fakeTask(600);
        CHECK(affects());
        S.activeTask = fakeTask(602);
        CHECK(affects());
        S.activeTask = nullptr;
        S.taskTypeCalls = 0;
        CHECK(affects());
        CHECK(S.taskTypeCalls == 0);
    }

    if (failures == 0)
        std::printf("test_event_potential_walk_into_building: OK\n");
    return failures ? 1 : 0;
}
