// Host test for CInformFriendsEvent (reversed, not verified).
#undef NDEBUG
#include "../source/game/Events/InformFriendsEvent.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

// Symbols already reversed elsewhere (CEntity reference
// bookkeeping, CEventGroup::Add, CTimer, the CEvent base) get
// weak stubs, attribute in front of the out-of-line definition,
// so the real definitions win when linked together. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs: the CEvent vtable comes from defining
// the base members below. No vptr is asserted anywhere.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int seq = 0;
    int registerRef = 0, cleanUpRef = 0;
    int registerSeq = 0, cleanUpSeq = 0, addSeq = 0, deleteSeq = 0;
    void* registerThis = nullptr;
    void* registerSlot = nullptr;
    void* cleanUpThis = nullptr;
    void* cleanUpSlot = nullptr;
    int groupAddCalls = 0;
    void* groupAddGroup = nullptr;
    void* groupAddEvent = nullptr;
    bool groupAddPersistent = true;
    int eventDeleteCalls = 0;
    // Field snapshot of the watched entry at call time.
    CEvent* eventAtRegister = nullptr;
    int32 timeAtRegister = 0;
    CEvent* eventAtCleanUp = nullptr;
    int32 timeAtCleanUp = 0;
    CPed* pedAtDelete = nullptr;
    int32 timeAtDelete = 0;
    // Optional mutation performed inside the Add stub.
    CPed* mutatePedTo = nullptr;
    CEvent* mutateEventTo = nullptr;
    bool mutateInAdd = false;
};
static State S;
static CInformFriendsEvent* watched = nullptr;

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* slot) {
    ++S.registerRef;
    S.registerSeq = ++S.seq;
    S.registerThis = self;
    S.registerSlot = slot;
    if (watched) {
        S.eventAtRegister = watched->m_pEvent;
        S.timeAtRegister = watched->m_informTime;
    }
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void* slot) {
    ++S.cleanUpRef;
    S.cleanUpSeq = ++S.seq;
    S.cleanUpThis = self;
    S.cleanUpSlot = slot;
    if (watched) {
        S.eventAtCleanUp = watched->m_pEvent;
        S.timeAtCleanUp = watched->m_informTime;
    }
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_group_add(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void* stub_group_add(void* group,
                                                       void* event,
                                                       bool persistent) {
    ++S.groupAddCalls;
    S.addSeq = ++S.seq;
    S.groupAddGroup = group;
    S.groupAddEvent = event;
    S.groupAddPersistent = persistent;
    if (S.mutateInAdd && watched) {
        watched->m_pPedToInform = S.mutatePedTo;
        watched->m_pEvent = S.mutateEventTo;
    }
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
    S.deleteSeq = ++S.seq;
    if (watched) {
        S.pedAtDelete = watched->m_pPedToInform;
        S.timeAtDelete = watched->m_informTime;
    }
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

// ---- fakes --------------------------------------------------------
struct FakeEvent : CEvent {
    int32 GetEventType() const override { return 10; }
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

static void resetState() {
    S = State{};
    watched = nullptr;
    stub_timer_ms = 1000;
}

int main() {
    FakePed pedA, pedB;

    // ---- ctor ---------------------------------------------------
    resetState();
    {
        CInformFriendsEvent entry;
        CHECK(entry.m_pPedToInform == nullptr);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
    }
    // Dtor of an empty entry touches nothing.
    CHECK(S.cleanUpRef == 0 && S.eventDeleteCalls == 0);

    // ---- Flush: full entry, order, idempotence ------------------
    resetState();
    {
        CInformFriendsEvent entry;
        auto* ev = new FakeEvent;
        entry.m_pPedToInform = pedA.ped();
        entry.m_pEvent = ev;
        entry.m_informTime = 4242;
        watched = &entry;
        entry.Flush();
        CHECK(S.cleanUpRef == 1 && S.cleanUpThis == pedA.ped());
        CHECK(S.cleanUpSlot == &entry.m_pPedToInform);
        // Cleanup ran while event/time were still in place.
        CHECK(S.eventAtCleanUp == ev && S.timeAtCleanUp == 4242);
        CHECK(S.eventDeleteCalls == 1);
        // Delete ran after the ped slot was nulled, before the
        // time stamp.
        CHECK(S.pedAtDelete == nullptr && S.timeAtDelete == 4242);
        CHECK(S.cleanUpSeq < S.deleteSeq);
        CHECK(entry.m_pPedToInform == nullptr);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
        entry.Flush(); // second Flush is a no-op besides -1
        CHECK(S.cleanUpRef == 1 && S.eventDeleteCalls == 1);
        CHECK(entry.m_informTime == -1);
        watched = nullptr;
    }

    // ---- dtor flushes a queued entry ----------------------------
    resetState();
    {
        CInformFriendsEvent entry;
        entry.m_pPedToInform = pedB.ped();
        entry.m_pEvent = new FakeEvent;
        entry.m_informTime = 777;
        watched = &entry;
    } // ~CInformFriendsEvent
    CHECK(S.cleanUpRef == 1 && S.cleanUpThis == pedB.ped());
    CHECK(S.eventDeleteCalls == 1);
    watched = nullptr;

    // ---- Set: register, stamp, stale overwrite ------------------
    resetState();
    {
        CInformFriendsEvent entry;
        auto* evOld = new FakeEvent;
        auto* ev = new FakeEvent;
        entry.m_pPedToInform = pedB.ped(); // stale reference
        entry.m_pEvent = evOld;            // stale event (leaked)
        entry.m_informTime = 555;
        watched = &entry;
        entry.Set(pedA.ped(), ev, 300);
        CHECK(entry.m_pPedToInform == pedA.ped());
        CHECK(entry.m_pEvent == ev);
        CHECK(entry.m_informTime == 1300);
        CHECK(S.registerRef == 1 && S.registerThis == pedA.ped());
        CHECK(S.registerSlot == &entry.m_pPedToInform);
        // Registration happened before event/time were stamped,
        // and the stale ped/event were dropped silently.
        CHECK(S.eventAtRegister == evOld && S.timeAtRegister == 555);
        CHECK(S.cleanUpRef == 0 && S.eventDeleteCalls == 0);
        watched = nullptr;
        entry.m_pPedToInform = nullptr; // avoid dtor cleanup noise
        entry.Flush();
    }
    CHECK(S.eventDeleteCalls == 1); // only the new event

    // Set with a null ped: no registration, still stamped.
    resetState();
    {
        CInformFriendsEvent entry;
        auto* ev = new FakeEvent;
        entry.Set(nullptr, ev, 500);
        CHECK(entry.m_pPedToInform == nullptr);
        CHECK(entry.m_pEvent == ev);
        CHECK(entry.m_informTime == 1500);
        CHECK(S.registerRef == 0);
        entry.Flush();
    }

    // Set arithmetic wraps in 32 bits, negative delays included.
    resetState();
    {
        CInformFriendsEvent entry;
        stub_timer_ms = 0xFFFFFFF0u;
        entry.Set(nullptr, nullptr, 0x20);
        CHECK(entry.m_informTime == 0x10);
        stub_timer_ms = 1000;
        entry.Set(nullptr, nullptr, -1500);
        CHECK(entry.m_informTime == -500);
    }

    // ---- Process: orphan entries --------------------------------
    resetState();
    {
        CInformFriendsEvent entry;
        entry.m_pEvent = new FakeEvent;
        entry.m_informTime = 999999; // future, still deleted
        entry.Process();
        CHECK(S.eventDeleteCalls == 1);
        CHECK(S.groupAddCalls == 0 && S.cleanUpRef == 0);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
        entry.m_informTime = 12345; // empty orphan: just restamped
        entry.Process();
        CHECK(S.eventDeleteCalls == 1);
        CHECK(entry.m_informTime == -1);
    }

    // ---- Process: not yet due -----------------------------------
    for (int32 when : {1000, 2000, -1}) { // ==now, future, never
        resetState();
        CInformFriendsEvent entry;
        auto* ev = new FakeEvent;
        entry.m_pPedToInform = pedA.ped();
        entry.m_pEvent = ev;
        entry.m_informTime = when;
        entry.Process();
        CHECK(S.groupAddCalls == 0);
        CHECK(S.cleanUpRef == 0 && S.eventDeleteCalls == 0);
        CHECK(entry.m_pPedToInform == pedA.ped());
        CHECK(entry.m_pEvent == ev);
        CHECK(entry.m_informTime == when);
        entry.m_pPedToInform = nullptr;
        entry.Flush();
    }

    // ---- Process: expired entry fires, then flushes -------------
    resetState();
    {
        CInformFriendsEvent entry;
        auto* ev = new FakeEvent;
        entry.m_pPedToInform = pedA.ped();
        entry.m_pEvent = ev;
        entry.m_informTime = 999;
        watched = &entry;
        entry.Process();
        CHECK(S.groupAddCalls == 1);
        CHECK(S.groupAddGroup == pedA.eventGroup());
        CHECK(S.groupAddEvent == ev);
        CHECK(S.groupAddPersistent == false);
        // Add ran before cleanup and before the event delete.
        CHECK(S.addSeq < S.cleanUpSeq && S.addSeq < S.deleteSeq);
        CHECK(S.cleanUpRef == 1 && S.cleanUpThis == pedA.ped());
        CHECK(S.cleanUpSlot == &entry.m_pPedToInform);
        CHECK(S.eventDeleteCalls == 1);
        CHECK(entry.m_pPedToInform == nullptr);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
        watched = nullptr;
    }

    // Expired with a null event: passed to Add unchecked.
    resetState();
    {
        CInformFriendsEvent entry;
        entry.m_pPedToInform = pedB.ped();
        entry.m_pEvent = nullptr;
        entry.m_informTime = 1;
        entry.Process();
        CHECK(S.groupAddCalls == 1);
        CHECK(S.groupAddGroup == pedB.eventGroup());
        CHECK(S.groupAddEvent == nullptr);
        CHECK(S.cleanUpRef == 1 && S.eventDeleteCalls == 0);
        CHECK(entry.m_pPedToInform == nullptr);
        CHECK(entry.m_informTime == -1);
    }

    // Flush after Add re-reads the fields: a ped/event swapped
    // in during Add is the one cleaned up / deleted.
    resetState();
    {
        CInformFriendsEvent entry;
        auto* evOriginal = new FakeEvent; // leaked by the swap
        auto* evSwapped = new FakeEvent;
        entry.m_pPedToInform = pedA.ped();
        entry.m_pEvent = evOriginal;
        entry.m_informTime = 1;
        watched = &entry;
        S.mutateInAdd = true;
        S.mutatePedTo = pedB.ped();
        S.mutateEventTo = evSwapped;
        entry.Process();
        CHECK(S.groupAddEvent == evOriginal);
        CHECK(S.cleanUpRef == 1 && S.cleanUpThis == pedB.ped());
        CHECK(S.eventDeleteCalls == 1);
        CHECK(entry.m_pPedToInform == nullptr);
        CHECK(entry.m_pEvent == nullptr);
        CHECK(entry.m_informTime == -1);
        watched = nullptr;
        delete evOriginal;
    }

    if (failures == 0)
        std::printf("test_inform_friends_event: OK\n");
    return failures ? 1 : 0;
}
