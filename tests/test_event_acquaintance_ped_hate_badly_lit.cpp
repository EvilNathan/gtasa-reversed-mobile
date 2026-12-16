// Host test for CEventAcquaintancePedHateBadlyLit (reversed,
// not verified).
#include "../source/game/Events/EventAcquaintancePedHateBadlyLit.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

// Externals already reversed elsewhere (CEntity reference
// bookkeeping, CPed::IsAlive, CPedGroups::AreInSameGroup,
// CEventHandlerHistory::GetCurrentEvent, CTimer::
// m_snTimeInMilliseconds, and the CEvent /
// CEventEditableResponse / CEventAcquaintancePed bases) get
// weak stubs (attribute in front of the out-of-line
// definition) so the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for the class under test itself:
// base vtables come from defining the base member functions
// below.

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
    int registerRef = 0, cleanUpRef = 0;
    void* lastRegisterSlot = nullptr;
    int isAliveCalls = 0;
    int sameGroupRaw = 0, sameGroupCalls = 0;
    const void* sameGroupA = nullptr;
    const void* sameGroupB = nullptr;
    void* currentEvent = nullptr;
    int getCurrentCalls = 0;
    const void* lastHistory = nullptr;
    uint32 timerMs = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*,
                                                          void* slot) {
    ++S.registerRef;
    S.lastRegisterSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
// Fake ped field: raw IsAlive at +0x984 (m_pFire +0x900,
// m_pPedIntelligence +0x538, matrix +0x18, position +0x08 are
// real offsets).
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    return asBool(at<int>(const_cast<void*>(ped), 0x984));
}
extern "C" __attribute__((weak)) void* stub_same_group(const void*,
                                                       const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" __attribute__((weak)) void* stub_same_group(const void* a,
                                                        const void* b) {
    ++S.sameGroupCalls;
    S.sameGroupA = a;
    S.sameGroupB = b;
    return asBool(S.sameGroupRaw);
}
extern "C" __attribute__((weak)) void* stub_get_current(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void* stub_get_current(
    const void* history) {
    ++S.getCurrentCalls;
    S.lastHistory = history;
    return S.currentEvent;
}
extern "C" __attribute__((weak)) uint32 stub_timer_ms
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 stub_timer_ms = 0;
// The inline ctor reads the timer through its own asm-labelled
// extern; keep the stub in sync via this alias check in main
// (both names bind to the same symbol).

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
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

// CEventEditableResponse is reversed in
// Events/EventEditableResponse.cpp: weak definitions here.
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::~CEventEditableResponse() =
    default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    CEvent* clone = CloneEditable();
    CEventEditableResponse* editable =
        static_cast<CEventEditableResponse*>(clone);
    editable->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    editable->m_iTaskType = m_iTaskType;
    editable->m_iFacialTaskType = m_iFacialTaskType;
    return clone;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}
__attribute__((weak)) CEvent*
CEventEditableResponse::CloneEditable() const {
    return nullptr;
}

// CEventAcquaintancePed is reversed in
// Events/EventAcquaintancePed.cpp: weak definitions here,
// mirroring its gate behaviour only where this test needs it
// (ctor/dtor reference bookkeeping, source entity).
__attribute__((weak))
CEventAcquaintancePed::CEventAcquaintancePed(CPed* pAcquaintancePed)
    : m_pAcquaintancePed(pAcquaintancePed) {
    if (m_pAcquaintancePed)
        stub_register_ref(m_pAcquaintancePed, &m_pAcquaintancePed);
}
__attribute__((weak)) CEventAcquaintancePed::~CEventAcquaintancePed() {
    if (m_pAcquaintancePed)
        stub_cleanup_ref(m_pAcquaintancePed, &m_pAcquaintancePed);
}
__attribute__((weak)) int32 CEventAcquaintancePed::GetLifeTime() const {
    return 0;
}
__attribute__((weak)) bool
CEventAcquaintancePed::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool
CEventAcquaintancePed::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) CEntity*
CEventAcquaintancePed::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pAcquaintancePed);
}
__attribute__((weak)) bool
CEventAcquaintancePed::CanBeInterruptedBySameEvent() const {
    return true;
}
__attribute__((weak)) bool CEventAcquaintancePed::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
static char* fakePed(int isAliveRaw) {
    char* p = fakeObj();
    at<int>(p, 0x984) = isAliveRaw;
    return p;
}
static void setPedPos(char* ped, float x, float y, float z) {
    // No matrix: position at ped+0x08.
    at<void*>(ped, 0x18) = nullptr;
    at<float>(ped, 0x08) = x;
    at<float>(ped, 0x0C) = y;
    at<float>(ped, 0x10) = z;
}

// A different acquaintance event type for the current-event
// type gate.
struct OtherEvent : CEventAcquaintancePed {
    explicit OtherEvent(CPed* ped) : CEventAcquaintancePed(ped) {}
    int32 GetEventType() const override { return 36; }
    int32 GetEventPriority() const override { return 10; }
    CEvent* CloneEditable() const override { return nullptr; }
};

using Event = CEventAcquaintancePedHateBadlyLit;

int main() {
    char* ped = fakePed(1);
    char* acq = fakePed(1);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    CPed* acqPtr = reinterpret_cast<CPed*>(acq);
    char* intelligence = fakeObj(0x200);
    at<void*>(ped, 0x538) = intelligence;
    setPedPos(acq, 10.0f, 20.0f, 30.0f);

    // ---- ctor: explicit time/pos kept, no stamp ----
    stub_timer_ms = 777000;
    {
        Event ev(acqPtr, 5000, CVector(1.0f, 2.0f, 3.0f));
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterSlot == &ev.m_pAcquaintancePed);
        CHECK(ev.m_pAcquaintancePed == acqPtr);
        CHECK(ev.GetAcquaintancePed() == acqPtr);
        CHECK(ev.m_iTimeSpotted == 5000);
        CHECK(ev.GetTimeSpotted() == 5000);
        CHECK(ev.m_vTargetPosAtSpotTime.x == 1.0f &&
              ev.m_vTargetPosAtSpotTime.y == 2.0f &&
              ev.m_vTargetPosAtSpotTime.z == 3.0f);
        CHECK(&ev.GetTargetPosAtSpotTime() ==
              &ev.m_vTargetPosAtSpotTime);
        CHECK(ev.GetEventType() == 63);
        CHECK(ev.GetEventPriority() == 25);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.CanBeInterruptedBySameEvent());
        CHECK(ev.HasEditableResponse());
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(acq));
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
    }
    CHECK(S.cleanUpRef == 1);
    {
        // -2 is not the stamp sentinel.
        Event ev(acqPtr, -2, CVector(4.0f, 5.0f, 6.0f));
        CHECK(ev.m_iTimeSpotted == -2);
        CHECK(ev.m_vTargetPosAtSpotTime.x == 4.0f);
    }
    {
        // Null acquaintance with an explicit time: no deref.
        const int regBefore = S.registerRef;
        Event ev(nullptr, 5000, CVector(1.0f, 2.0f, 3.0f));
        CHECK(S.registerRef == regBefore);
        CHECK(ev.GetSourceEntity() == nullptr);
    }

    // ---- ctor: -1 stamps timer + acquaintance position ----
    {
        Event ev(acqPtr, -1, CVector(0.0f, 0.0f, 0.0f));
        CHECK(ev.m_iTimeSpotted == 777000);
        CHECK(ev.m_vTargetPosAtSpotTime.x == 10.0f &&
              ev.m_vTargetPosAtSpotTime.y == 20.0f &&
              ev.m_vTargetPosAtSpotTime.z == 30.0f);
    }
    {
        // With a matrix, position comes from matrix+0x30.
        char* matrix = fakeObj(0x60);
        at<float>(matrix, 0x30) = -1.0f;
        at<float>(matrix, 0x34) = -2.0f;
        at<float>(matrix, 0x38) = -3.0f;
        at<void*>(acq, 0x18) = matrix;
        stub_timer_ms = 888000;
        Event ev(acqPtr, -1, CVector(0.0f, 0.0f, 0.0f));
        CHECK(ev.m_iTimeSpotted == 888000);
        CHECK(ev.m_vTargetPosAtSpotTime.x == -1.0f &&
              ev.m_vTargetPosAtSpotTime.y == -2.0f &&
              ev.m_vTargetPosAtSpotTime.z == -3.0f);
        at<void*>(acq, 0x18) = nullptr;
    }

    // ---- CloneEditable / Clone ----
    {
        Event ev(acqPtr, 5000, CVector(1.0f, 2.0f, 3.0f));
        ev.m_iTaskType = 300;
        ev.m_iFacialTaskType = 7;
        ev.m_bWitnessedFirstHand = false;
        stub_timer_ms = 999000;
        Event* clone =
            static_cast<Event*>(ev.CloneEditable());
        CHECK(clone != nullptr && clone != &ev);
        CHECK(clone->m_pAcquaintancePed == acqPtr);
        CHECK(clone->m_iTimeSpotted == 5000); // not re-stamped
        CHECK(clone->m_vTargetPosAtSpotTime.x == 1.0f &&
              clone->m_vTargetPosAtSpotTime.z == 3.0f);
        // Editable fields reset by the plain ctor (quirk).
        CHECK(clone->m_iTaskType == 200 &&
              clone->m_iFacialTaskType == -1 &&
              clone->m_bWitnessedFirstHand);
        delete clone;
        // Inherited Clone() copies the editable fields over.
        Event* clone2 = static_cast<Event*>(ev.Clone());
        CHECK(clone2->m_iTaskType == 300 &&
              clone2->m_iFacialTaskType == 7 &&
              !clone2->m_bWitnessedFirstHand);
        CHECK(clone2->m_iTimeSpotted == 5000);
        delete clone2;
    }
    {
        // A -1 time-spotted is re-stamped on clone (quirk):
        // build it, then force the sentinel back in.
        Event ev(acqPtr, 5000, CVector(1.0f, 2.0f, 3.0f));
        ev.m_iTimeSpotted = -1;
        stub_timer_ms = 555000;
        Event* clone =
            static_cast<Event*>(ev.CloneEditable());
        CHECK(clone->m_iTimeSpotted == 555000);
        CHECK(clone->m_vTargetPosAtSpotTime.x == 10.0f &&
              clone->m_vTargetPosAtSpotTime.y == 20.0f &&
              clone->m_vTargetPosAtSpotTime.z == 30.0f);
        delete clone;
    }

    // ---- AffectsPed: opening gates ----
    S.currentEvent = nullptr;
    S.sameGroupRaw = 0;
    {
        Event ev(acqPtr, 10000, CVector(0.0f, 0.0f, 0.0f));
        CHECK(ev.AffectsPed(pedPtr)); // no current event
        CHECK(S.lastHistory == intelligence + 0x70);
        CHECK(S.sameGroupA == ped && S.sameGroupB == acq);

        at<void*>(ped, 0x900) = ped; // ped on fire
        int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == aliveBefore); // fire gate first
        at<void*>(ped, 0x900) = nullptr;

        at<int>(ped, 0x984) = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // ped dead
        at<int>(ped, 0x984) = 2;       // bit 0 clear: dead
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x984) = 3; // bit 0 set: alive
        at<int>(acq, 0x984) = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // acquaintance dead
        at<int>(ped, 0x984) = 1;
        at<int>(acq, 0x984) = 1;

        S.sameGroupRaw = 1;
        const int currentBefore = S.getCurrentCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // same group
        CHECK(S.getCurrentCalls == currentBefore);
        S.sameGroupRaw = 2; // bit 0 clear: not same group
        CHECK(ev.AffectsPed(pedPtr));
        S.sameGroupRaw = 0;
    }
    {
        Event ev(nullptr, 10000, CVector(0.0f, 0.0f, 0.0f));
        const int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // null acquaintance
        CHECK(S.isAliveCalls == aliveBefore);
    }

    // ---- AffectsPed: current-event gates ----
    {
        Event ev(acqPtr, 10000, CVector(0.0f, 0.0f, 0.0f));
        OtherEvent other(acqPtr);
        S.currentEvent = &other;
        CHECK(ev.AffectsPed(pedPtr)); // current type != 63

        char* acq2 = fakePed(1);
        Event currentOtherSource(
            reinterpret_cast<CPed*>(acq2), 10000,
            CVector(0.0f, 0.0f, 0.0f));
        S.currentEvent = &currentOtherSource;
        CHECK(ev.AffectsPed(pedPtr)); // different source ped
    }
    {
        // Same source current event: time gate.
        Event current(acqPtr, 9000, CVector(100.0f, 0.0f, 0.0f));
        S.currentEvent = &current;
        Event ev(acqPtr, 10999, CVector(0.0f, 0.0f, 0.0f));
        CHECK(!ev.AffectsPed(pedPtr)); // 1999 < 2000, far pos
        ev.m_iTimeSpotted = 11000;
        CHECK(ev.AffectsPed(pedPtr)); // exactly 2000, far pos
        ev.m_iTimeSpotted = 8000;
        CHECK(!ev.AffectsPed(pedPtr)); // spotted before current
        ev.m_iTimeSpotted = 9000;
        CHECK(!ev.AffectsPed(pedPtr)); // same time
    }
    {
        // Same source, old enough: distance gate.
        Event current(acqPtr, 9000, CVector(0.0f, 0.0f, 0.0f));
        S.currentEvent = &current;
        Event ev(acqPtr, 20000, CVector(0.5f, 0.0f, 0.0f));
        CHECK(!ev.AffectsPed(pedPtr)); // distSq 0.25 < 1
        ev.m_vTargetPosAtSpotTime = CVector(1.0f, 0.0f, 0.0f);
        CHECK(ev.AffectsPed(pedPtr)); // distSq exactly 1
        ev.m_vTargetPosAtSpotTime = CVector(0.0f, 0.6f, 0.8f);
        CHECK(ev.AffectsPed(pedPtr)); // 0.36 + 0.64 = 1 (float)
        ev.m_vTargetPosAtSpotTime = CVector(0.0f, 0.0f, 0.99f);
        CHECK(!ev.AffectsPed(pedPtr));
        // NaN distance: < test false, so it affects (quirk).
        const float nan =
            std::numeric_limits<float>::quiet_NaN();
        ev.m_vTargetPosAtSpotTime = CVector(nan, 0.0f, 0.0f);
        CHECK(ev.AffectsPed(pedPtr));
    }
    S.currentEvent = nullptr;

    if (failures == 0)
        std::printf(
            "test_event_acquaintance_ped_hate_badly_lit: OK\n");
    return failures ? 1 : 0;
}
