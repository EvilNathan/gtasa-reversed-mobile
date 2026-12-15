// Host test for CEventSeenPanickedPed (reversed, not verified).
#include "../source/game/Events/EventSeenPanickedPed.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Every external used by EventSeenPanickedPed.cpp is already
// reversed elsewhere (CEntity reference bookkeeping,
// CPed::IsPlayer, CEventHandlerHistory::GetCurrentEvent,
// CEvent, CEventEditableResponse), so all stubs here are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. Note
// tests/collision_stubs.cpp also has weak inert stubs for this
// class's own ctor/dtor (integration conflict, see header).
// No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventSeenPanickedPed itself: base
// vtables come from defining the base member functions below.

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
    int isPlayerCalls = 0;
    int getCurrentCalls = 0;
    const void* lastHistory = nullptr;
    void* currentEvent = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

// Fake ped layout used by the stubs: matrix ptr at +0x18,
// fallback position at +0x08, intelligence block ptr at
// +0x538, raw IsPlayer result at +0x600.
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
extern "C" __attribute__((weak)) void* stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(const void* ped) {
    ++S.isPlayerCalls;
    return asBool(at<int>(const_cast<void*>(ped), 0x600));
}
extern "C" __attribute__((weak)) void* stub_get_current(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void* stub_get_current(
    const void* history) {
    ++S.getCurrentCalls;
    S.lastHistory = history;
    return S.currentEvent;
}

// CEvent is reversed in Events/Event.cpp: weak definitions here
// so this test links standalone, real ones win when linked
// together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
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
// Events/EventEditableResponse.cpp: weak definitions here so
// this test links standalone.
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::~CEventEditableResponse() =
    default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    return CloneEditable();
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}
__attribute__((weak)) CEvent*
CEventEditableResponse::CloneEditable() const {
    return nullptr;
}

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
// Ped with intelligence block; isPlayerRaw is the raw IsPlayer
// value; position defaults to the fallback slot (no matrix).
static char* fakePed(int isPlayerRaw, float x, float y, float z) {
    char* p = fakeObj();
    char* intelligence = fakeObj(0x100);
    at<void*>(p, 0x538) = intelligence;
    at<int>(p, 0x600) = isPlayerRaw;
    at<float>(p, 0x08) = x;
    at<float>(p, 0x0C) = y;
    at<float>(p, 0x10) = z;
    return p;
}
static void setMatrixPos(char* ped, float x, float y, float z) {
    char* matrix = fakeObj(0x80);
    at<float>(matrix, 0x30) = x;
    at<float>(matrix, 0x34) = y;
    at<float>(matrix, 0x38) = z;
    at<void*>(ped, 0x18) = matrix;
}
// Fake current event: vtable slot 11 (GetSourceEntity) returns
// the pointer stored at +0x10 and counts calls there+8.
static int g_sourceCalls = 0;
static void* fakeGetSourceEntity(void* ev) {
    ++g_sourceCalls;
    return at<void*>(ev, 0x10);
}
static char* fakeCurrentEvent(void* source) {
    static void* vtable[18] = {};
    vtable[11] = reinterpret_cast<void*>(&fakeGetSourceEntity);
    char* e = fakeObj(0x40);
    at<void*>(e, 0) = vtable;
    at<void*>(e, 0x10) = source;
    return e;
}

int main() {
    char* ped = fakePed(0, 0.0f, 0.0f, 0.0f);
    char* panicked = fakePed(0, 3.0f, 4.0f, 0.0f); // dist^2 = 25
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    CPed* panickedPtr = reinterpret_cast<CPed*>(panicked);
    char* someSource = fakeObj(0x40);
    S.currentEvent = fakeCurrentEvent(someSource);

    // ---- ctor / dtor / accessors ----
    {
        CEventSeenPanickedPed ev(panickedPtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterSlot == &ev.m_pPanickedPed);
        CHECK(ev.m_pPanickedPed == panickedPtr);
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(panicked));
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 65);
        CHECK(ev.GetEventPriority() == 13);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited slot
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventSeenPanickedPed ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null
        CHECK(ev.GetSourceEntity() == nullptr);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventSeenPanickedPed ev(panickedPtr);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventSeenPanickedPed* c =
            static_cast<CEventSeenPanickedPed*>(clone);
        CHECK(c->GetEventType() == 65);
        CHECK(c->m_pPanickedPed == panickedPtr);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- AffectsPed: happy path + history receiver ----
    {
        CEventSeenPanickedPed ev(panickedPtr);
        CHECK(ev.AffectsPed(pedPtr));
        // History receiver is panicked intelligence + 0x70.
        CHECK(S.lastHistory == at<char*>(panicked, 0x538) + 0x70);
        CHECK(g_sourceCalls >= 1);
    }

    // ---- AffectsPed: player gate (bit 0 only) ----
    {
        CEventSeenPanickedPed ev(panickedPtr);
        const int currentBefore = S.getCurrentCalls;
        at<int>(ped, 0x600) = 1;
        CHECK(!ev.AffectsPed(pedPtr)); // player never affected
        CHECK(S.getCurrentCalls == currentBefore);
        at<int>(ped, 0x600) = 3; // bit 0 set: player (quirk)
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 2; // bit 0 clear: not player
        CHECK(ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 0;
    }

    // ---- AffectsPed: null / self panicked ped ----
    {
        CEventSeenPanickedPed evNull(nullptr);
        const int currentBefore = S.getCurrentCalls;
        CHECK(!evNull.AffectsPed(pedPtr));
        CHECK(S.getCurrentCalls == currentBefore);
        CEventSeenPanickedPed evSelf(pedPtr);
        CHECK(!evSelf.AffectsPed(pedPtr));
        CHECK(S.getCurrentCalls == currentBefore);
    }

    // ---- AffectsPed: current event / source gates ----
    {
        CEventSeenPanickedPed ev(panickedPtr);
        void* saved = S.currentEvent;
        S.currentEvent = nullptr;
        const int sourceBefore = g_sourceCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // no current event
        CHECK(g_sourceCalls == sourceBefore);
        // Source null: does not affect, however close.
        S.currentEvent = fakeCurrentEvent(nullptr);
        CHECK(!ev.AffectsPed(pedPtr));
        // Any non-null source passes: it is never compared
        // against the ped, the panicked ped, or anything else
        // (quirk), and the event type is never checked.
        S.currentEvent = fakeCurrentEvent(ped);
        CHECK(ev.AffectsPed(pedPtr));
        S.currentEvent = fakeCurrentEvent(someSource);
        CHECK(ev.AffectsPed(pedPtr));
        S.currentEvent = saved;
    }

    // ---- AffectsPed: distance gate (strict < 100) ----
    {
        CEventSeenPanickedPed ev(panickedPtr);
        // Fallback positions: 6-8-0 triangle, dist^2 == 100.
        at<float>(panicked, 0x08) = 6.0f;
        at<float>(panicked, 0x0C) = 8.0f;
        at<float>(panicked, 0x10) = 0.0f;
        CHECK(!ev.AffectsPed(pedPtr)); // exactly 100: false
        at<float>(panicked, 0x08) = 5.0f; // 25 + 64 = 89
        CHECK(ev.AffectsPed(pedPtr));
        // Z contributes: 89 + 16 = 105.
        at<float>(panicked, 0x10) = 4.0f;
        CHECK(!ev.AffectsPed(pedPtr));
        at<float>(panicked, 0x10) = 3.0f; // 89 + 9 = 98
        CHECK(ev.AffectsPed(pedPtr));
        // NaN coordinate: comparison is false.
        at<float>(panicked, 0x08) = NAN;
        CHECK(!ev.AffectsPed(pedPtr));
        at<float>(panicked, 0x08) = 3.0f;
        at<float>(panicked, 0x0C) = 4.0f;
        at<float>(panicked, 0x10) = 0.0f;
        CHECK(ev.AffectsPed(pedPtr));
    }

    // ---- AffectsPed: matrix position wins over fallback ----
    {
        CEventSeenPanickedPed ev(panickedPtr);
        // Panicked fallback is close (3,4,0); matrix far away.
        setMatrixPos(panicked, 100.0f, 0.0f, 0.0f);
        CHECK(!ev.AffectsPed(pedPtr));
        // Ped fallback at origin; matrix next to panicked.
        setMatrixPos(ped, 100.0f, 3.0f, 0.0f); // dist^2 = 9
        CHECK(ev.AffectsPed(pedPtr));
        // Exactly 10 away via matrices: dist^2 == 100, false.
        setMatrixPos(ped, 110.0f, 0.0f, 0.0f);
        CHECK(!ev.AffectsPed(pedPtr));
    }

    if (failures == 0)
        std::printf("test_event_seen_panicked_ped: OK\n");
    return failures ? 1 : 0;
}
