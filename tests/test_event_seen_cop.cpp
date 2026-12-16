// Host test for CEventSeenCop (reversed, not verified).
#include "../source/game/Events/EventSeenCop.h"

#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere
// (CEntity reference bookkeeping, CPed::IsAlive,
// CPedGroups::AreInSameGroup, and the CEvent /
// CEventEditableResponse / CEventAcquaintancePed bases), so
// all stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventSeenCop itself: base
// vtables come from defining the base member functions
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
    const void* lastRegisterPed = nullptr;
    int isAliveCalls = 0;
    const void* isAliveOrder[8] = {};
    int sameGroupRaw = 0, sameGroupCalls = 0;
    const void* sameGroupA = nullptr;
    const void* sameGroupB = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* ped,
                                                          void* slot) {
    ++S.registerRef;
    S.lastRegisterPed = ped;
    S.lastRegisterSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
// Fake ped field: raw IsAlive at +0x984 (m_pFire +0x900 is a
// real offset).
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    if (S.isAliveCalls < 8)
        S.isAliveOrder[S.isAliveCalls] = ped;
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

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    S.eventNewSize = size;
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
// mirroring its behaviour only where this test needs it
// (ctor/dtor reference bookkeeping, source entity,
// interruptibility). Its AffectsPed deliberately returns
// the opposite of the real gates so the test proves
// CEventSeenCop::AffectsPed does not just call the base.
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
    return false; // see note above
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
static char* fakePed(int isAliveRaw) {
    char* p = static_cast<char*>(std::calloc(1, 0x1000));
    at<int>(p, 0x984) = isAliveRaw;
    return p;
}

int main() {
    char* ped = fakePed(1);
    char* cop = fakePed(1);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    CPed* copPtr = reinterpret_cast<CPed*>(cop);

    // ---- ctor / accessors / layout ----
    {
        CEventSeenCop ev(copPtr);
        CHECK(sizeof(CEventSeenCop) == 0x20);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterPed == cop);
        CHECK(S.lastRegisterSlot == &ev.m_pAcquaintancePed);
        CHECK(ev.m_pAcquaintancePed == copPtr);
        CHECK(ev.GetAcquaintancePed() == copPtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 72);
        CHECK(ev.GetEventPriority() == 21);
        CHECK(ev.GetLifeTime() == 0); // inherited acquaintance
        CHECK(ev.HasEditableResponse()); // inherited editable
        CHECK(!ev.IsCriminalEvent());    // inherited CEvent
        CHECK(ev.CanBeInterruptedBySameEvent()); // inherited
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(cop));
        // Virtual dispatch through the bases.
        const CEvent& base = ev;
        CHECK(base.GetEventType() == 72);
        CHECK(base.GetEventPriority() == 21);
        CHECK(base.GetLifeTime() == 0);
    }
    CHECK(S.cleanUpRef == 1);
    {
        // Null cop ped: no reference bookkeeping.
        const int regBefore = S.registerRef;
        const int cleanBefore = S.cleanUpRef;
        {
            CEventSeenCop ev(nullptr);
            CHECK(S.registerRef == regBefore);
            CHECK(ev.GetSourceEntity() == nullptr);
        }
        CHECK(S.cleanUpRef == cleanBefore);
    }

    // ---- AffectsPed gates (duplicated base gates) ----
    {
        CEventSeenCop ev(copPtr);
        S.sameGroupRaw = 0;
        S.isAliveCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        // ped asked before the cop, same-group last.
        CHECK(S.isAliveCalls == 2);
        CHECK(S.isAliveOrder[0] == ped && S.isAliveOrder[1] == cop);
        CHECK(S.sameGroupA == ped && S.sameGroupB == cop);

        S.sameGroupRaw = 1;
        CHECK(!ev.AffectsPed(pedPtr)); // same group
        S.sameGroupRaw = 2; // bit 0 clear: not same group
        CHECK(ev.AffectsPed(pedPtr));
        S.sameGroupRaw = 3; // bit 0 set: same group
        CHECK(!ev.AffectsPed(pedPtr));
        S.sameGroupRaw = 0;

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
        at<int>(cop, 0x984) = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // cop dead
        at<int>(ped, 0x984) = 1;
        at<int>(cop, 0x984) = 1;
        CHECK(ev.AffectsPed(pedPtr));
    }
    {
        CEventSeenCop ev(nullptr);
        const int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // null cop ped
        CHECK(S.isAliveCalls == aliveBefore); // ped untouched
    }

    // ---- CloneEditable resets every field (quirk) ----
    {
        CEventSeenCop ev(copPtr);
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        const int regBefore = S.registerRef;
        S.eventNewCalls = 0;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.eventNewSize == 0x20);
        CHECK(S.registerRef == regBefore + 1); // cop re-registered
        CEventSeenCop* c = static_cast<CEventSeenCop*>(clone);
        CHECK(c->m_pAcquaintancePed == copPtr);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        CHECK(c->m_bWitnessedFirstHand && c->m_iTaskType == 200 &&
              c->m_iFacialTaskType == -1);
        CHECK(c->GetEventType() == 72);
        CHECK(c->GetEventPriority() == 21);
        const int cleanBefore = S.cleanUpRef;
        S.eventDeleteCalls = 0;
        delete clone; // D0 -> cleanup + CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- Inherited Clone copies the editable fields back ----
    {
        CEventSeenCop ev(copPtr);
        ev.m_iAccumulatedTime = 99;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CEventSeenCop* c = static_cast<CEventSeenCop*>(clone);
        CHECK(c->m_iAccumulatedTime == 0); // still reset
        CHECK(!c->m_bWitnessedFirstHand && c->m_iTaskType == 7 &&
              c->m_iFacialTaskType == 8);
        S.eventDeleteCalls = 0;
        delete clone;
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(ped);
    std::free(cop);
    if (failures == 0)
        std::printf("test_event_seen_cop: all checks passed\n");
    return failures ? 1 : 0;
}
