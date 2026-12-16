// Host test for CInformGroupEvent (reversed, not verified).
#undef NDEBUG
#include "../source/game/Events/InformGroupEvent.h"
#include "../source/game/Events/EventGroupEvent.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

// Everything this TU calls is already reversed elsewhere, so
// it gets weak stubs (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs: vtables come from defining the
// member functions below. No vptr is asserted.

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
    int getPedsGroupCalls = 0;
    const void* getPedsGroupPed = nullptr;
    void* groupToReturn = nullptr;
    int getGroupIdCalls = 0;
    void* getGroupIdGroup = nullptr;
    int32 groupId = 0;
    int addEventCalls = 0;
    void* addEventThis = nullptr;
    void* addEventEvent = nullptr;
    void* addEventDistressed = nullptr;
    void* addEventInner = nullptr;
    int32 addEventInnerType = -1;
    int32 addEventAccumulated = -1;
    bool addEventPersistent = true;
    int cloneCalls = 0;
    void* lastClone = nullptr;
    int eventDeleteCalls = 0;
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
extern "C" __attribute__((weak)) void* stub_get_peds_group(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" __attribute__((weak)) void* stub_get_peds_group(
    const void* ped) {
    ++S.getPedsGroupCalls;
    S.getPedsGroupPed = ped;
    return S.groupToReturn;
}
extern "C" __attribute__((weak)) int32 stub_get_group_id(void*)
    asm("_ZN10CPedGroups10GetGroupIdEP9CPedGroup");
extern "C" __attribute__((weak)) int32 stub_get_group_id(void* group) {
    ++S.getGroupIdCalls;
    S.getGroupIdGroup = group;
    return S.groupId;
}
extern "C" __attribute__((weak)) bool stub_add_event(void*, void*)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
extern "C" __attribute__((weak)) bool stub_add_event(void* self,
                                                     void* event) {
    ++S.addEventCalls;
    S.addEventThis = self;
    S.addEventEvent = event;
    auto* groupEvent = static_cast<CEventGroupEvent*>(event);
    S.addEventDistressed = groupEvent->m_pDistressedPed;
    S.addEventInner = groupEvent->m_pEvent;
    S.addEventAccumulated = groupEvent->m_iAccumulatedTime;
    S.addEventPersistent = groupEvent->m_bIsPersistent;
    return true; // result ignored by Process
}
extern "C" __attribute__((weak)) uint32 stub_timer_ms
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 stub_timer_ms = 1000;
extern "C" __attribute__((weak)) bool stub_active_groups[8]
    asm("_ZN10CPedGroups15ms_activeGroupsE");
__attribute__((weak)) bool stub_active_groups[8] = {};

// CEvent is reversed in Events/Event.cpp: weak definitions so
// this test links standalone, real ones win together.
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

// CEventGroupEvent is reversed in Events/EventGroupEvent.cpp:
// weak definitions mirroring its ctor/dtor reference handling.
__attribute__((weak)) CEventGroupEvent::CEventGroupEvent(CPed* ped,
                                                         CEvent* event)
    : m_pDistressedPed(ped), m_pEvent(event) {
    if (m_pDistressedPed)
        stub_register_ref(m_pDistressedPed, &m_pDistressedPed);
}
__attribute__((weak)) CEventGroupEvent::~CEventGroupEvent() {
    if (m_pDistressedPed)
        stub_cleanup_ref(m_pDistressedPed, &m_pDistressedPed);
    delete m_pEvent;
}
__attribute__((weak)) int32 CEventGroupEvent::GetEventType() const {
    return 47;
}
__attribute__((weak)) int32 CEventGroupEvent::GetEventPriority() const {
    return 41;
}
__attribute__((weak)) int32 CEventGroupEvent::GetLifeTime() const {
    return 0;
}
__attribute__((weak)) CEvent* CEventGroupEvent::Clone() const {
    return nullptr;
}
__attribute__((weak)) bool CEventGroupEvent::AffectsPed(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEventGroupEvent::AffectsPedGroup(
    CPedGroup*) const {
    return false;
}
__attribute__((weak)) float CEventGroupEvent::GetLocalSoundLevel() const {
    return 100.0f;
}
__attribute__((weak)) bool
CEventGroupEvent::BaseEventTakesPriorityOverBaseEvent(
    const CEventGroupEvent&) const {
    return false;
}

// ---- fakes --------------------------------------------------------
struct FakeEvent : CEvent {
    int32 type = 10;
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return 0; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override {
        ++S.cloneCalls;
        auto* copy = new FakeEvent;
        copy->type = type;
        S.lastClone = copy;
        return copy;
    }
};

static void reset() {
    S = State{};
    stub_timer_ms = 1000;
    std::memset(stub_active_groups, 0, sizeof(stub_active_groups));
}

int main() {
    static char pedBuf[0x10], groupBuf[0x100], storedGroupBuf[0x100];
    auto* ped = reinterpret_cast<CPed*>(pedBuf);
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);
    auto* storedGroup = reinterpret_cast<CPedGroup*>(storedGroupBuf);

    // ---- ctor: group pointer left untouched (quirk) -------------
    reset();
    alignas(CInformGroupEvent) char raw[sizeof(CInformGroupEvent)];
    std::memset(raw, 0xAB, sizeof(raw));
    auto* poisoned = ::new (raw) CInformGroupEvent;
    CHECK(poisoned->m_pPedWhoInformed == nullptr);
    CHECK(poisoned->m_pEvent == nullptr);
    CHECK(poisoned->m_informTime == -1);
    void* poisonGroup = nullptr;
    std::memcpy(&poisonGroup, raw + 0x8, sizeof(poisonGroup));
    CHECK(poisoned->m_pPedWhoInformedGroup ==
          static_cast<CPedGroup*>(poisonGroup));
    poisoned->~CInformGroupEvent();
    CHECK(S.cleanUpRef == 0 && S.eventDeleteCalls == 0);

    // ---- Set ------------------------------------------------------
    reset();
    {
        CInformGroupEvent entry;
        auto* ev = new FakeEvent;
        entry.Set(ped, storedGroup, ev, 500);
        CHECK(entry.m_pPedWhoInformed == ped);
        CHECK(entry.m_pPedWhoInformedGroup == storedGroup);
        CHECK(entry.m_pEvent == ev);
        CHECK(entry.m_informTime == 1500);
        CHECK(S.registerRef == 1 && S.registerThis == ped);
        CHECK(S.registerSlot == &entry.m_pPedWhoInformed);
        // Null ped: no RegisterReference; negative delay allowed.
        auto* ev2 = new FakeEvent;
        entry.Set(nullptr, group, ev2, -250);
        CHECK(entry.m_pPedWhoInformed == nullptr);
        CHECK(entry.m_pPedWhoInformedGroup == group);
        CHECK(entry.m_informTime == 750);
        CHECK(S.registerRef == 1);
        // ev was overwritten without cleanup/delete (quirk); the
        // dtor at scope end deletes only ev2.
    }
    CHECK(S.eventDeleteCalls == 1);
    CHECK(S.cleanUpRef == 0); // ped already null

    // ---- Flush / dtor ---------------------------------------------
    reset();
    {
        CInformGroupEvent entry;
        auto* ev = new FakeEvent;
        entry.Set(ped, storedGroup, ev, 0);
        entry.Flush();
        CHECK(S.cleanUpRef == 1 && S.cleanUpThis == ped);
        CHECK(S.cleanUpSlot == &entry.m_pPedWhoInformed);
        CHECK(entry.m_pPedWhoInformed == nullptr);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(S.eventDeleteCalls == 1);
        CHECK(entry.m_informTime == -1);
        CHECK(entry.m_pPedWhoInformedGroup == storedGroup); // quirk
        entry.Flush(); // idempotent
        CHECK(S.cleanUpRef == 1 && S.eventDeleteCalls == 1);
    }
    CHECK(S.cleanUpRef == 1 && S.eventDeleteCalls == 1);
    reset();
    {
        CInformGroupEvent entry;
        entry.Set(ped, storedGroup, new FakeEvent, 0);
    } // dtor == Flush
    CHECK(S.cleanUpRef == 1 && S.eventDeleteCalls == 1);

    // ---- Process: not due yet (unsigned compare) ------------------
    for (int32 informTime : {1000, 1001, -1, -5}) {
        reset();
        CInformGroupEvent entry;
        auto* ev = new FakeEvent;
        entry.Set(ped, storedGroup, ev, 0);
        entry.m_informTime = informTime;
        const int registers = S.registerRef;
        entry.Process();
        CHECK(entry.m_pPedWhoInformed == ped);
        CHECK(entry.m_pEvent == ev);
        CHECK(entry.m_informTime == informTime);
        CHECK(S.getPedsGroupCalls == 0);
        CHECK(S.addEventCalls == 0 && S.cloneCalls == 0);
        CHECK(S.cleanUpRef == 0 && S.eventDeleteCalls == 0);
        CHECK(S.registerRef == registers);
        entry.Flush();
    }

    // ---- Process: due but no delivery, still flushed --------------
    auto runDue = [&](void* groupToReturn, int32 groupId, bool active) {
        reset();
        S.groupToReturn = groupToReturn;
        S.groupId = groupId;
        if (groupId >= 0 && groupId < 8)
            stub_active_groups[groupId] = active;
        CInformGroupEvent entry;
        entry.Set(ped, storedGroup, new FakeEvent, -1); // due at 999
        entry.Process();
        CHECK(entry.m_pPedWhoInformed == nullptr);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
        CHECK(entry.m_pPedWhoInformedGroup == storedGroup);
        CHECK(S.getPedsGroupCalls == 1 && S.getPedsGroupPed == ped);
        CHECK(S.cleanUpRef == 1); // flush only
        CHECK(S.eventDeleteCalls == 1);
    };
    runDue(nullptr, 0, true);   // ped in no group
    CHECK(S.getGroupIdCalls == 0 && S.addEventCalls == 0);
    runDue(groupBuf, -1, true); // negative id
    CHECK(S.getGroupIdCalls == 1 && S.addEventCalls == 0);
    CHECK(S.cloneCalls == 0);
    runDue(groupBuf, 3, false); // inactive group
    CHECK(S.addEventCalls == 0 && S.cloneCalls == 0);

    // ---- Process: delivered to the ped's current group ------------
    reset();
    S.groupToReturn = groupBuf; // stored group is ignored (quirk)
    S.groupId = 3;
    stub_active_groups[3] = true;
    {
        CInformGroupEvent entry;
        auto* ev = new FakeEvent;
        ev->type = 36;
        entry.Set(ped, storedGroup, ev, -1);
        entry.Process();
        CHECK(S.getGroupIdGroup == groupBuf);
        CHECK(S.cloneCalls == 1);
        CHECK(S.addEventCalls == 1);
        CHECK(S.addEventThis == groupBuf + 0x60);
        CHECK(S.addEventDistressed == ped);
        CHECK(S.addEventInner == S.lastClone);
        CHECK(S.addEventInner != ev);
        CHECK(static_cast<FakeEvent*>(S.addEventInner)->type == 36);
        CHECK(S.addEventAccumulated == 0);
        CHECK(!S.addEventPersistent);
        // Register: Set + stack group-event ctor. CleanUp: stack
        // dtor + final Flush. Deletes: clone + original.
        CHECK(S.registerRef == 2);
        CHECK(S.cleanUpRef == 2);
        CHECK(S.eventDeleteCalls == 2);
        CHECK(entry.m_pPedWhoInformed == nullptr);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
        CHECK(entry.m_pPedWhoInformedGroup == storedGroup);
    }

    // ---- Process: no ped still deletes the event ------------------
    reset();
    {
        CInformGroupEvent entry;
        entry.Set(nullptr, storedGroup, new FakeEvent, 100000);
        entry.Process(); // inform time irrelevant without a ped
        CHECK(S.getPedsGroupCalls == 0);
        CHECK(S.eventDeleteCalls == 1);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
        CHECK(entry.m_pPedWhoInformedGroup == storedGroup);
    }

    // ---- Process: unsigned wrap -----------------------------------
    reset();
    stub_timer_ms = 0xFFFFFFF0u;
    S.groupToReturn = nullptr;
    {
        CInformGroupEvent entry;
        entry.Set(ped, storedGroup, new FakeEvent, 0);
        entry.m_informTime = -20; // 0xFFFFFFEC < timer: due
        entry.Process();
        CHECK(S.getPedsGroupCalls == 1);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
    }

    if (failures == 0)
        std::printf("test_inform_group_event: OK\n");
    return failures ? 1 : 0;
}
