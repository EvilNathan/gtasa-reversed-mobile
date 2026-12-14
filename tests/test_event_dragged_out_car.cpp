// Host test for CEventDraggedOutCar (reversed, not verified).
#include "../source/game/Events/EventDraggedOutCar.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; the one not-yet-reversed external
// (FindPlayerPed, ledger unmapped) gets a strong test-only stub.
// No libc/libm/std::/global new/delete/vtable/typeinfo stubs:
// base vtables come from defining the base members below.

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
    void* registerOrder[4] = {};
    void* cleanUpOrder[4] = {};
    int isAlive = 1;
    void* leader = nullptr;
    const void* leaderThis = nullptr;
    void* playerPed = nullptr;
    int findPlayerArg = 999;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void*) {
    if (S.registerRef < 4)
        S.registerOrder[S.registerRef] = self;
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void*) {
    if (S.cleanUpRef < 4)
        S.cleanUpOrder[S.cleanUpRef] = self;
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_get_leader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
extern "C" __attribute__((weak)) void* stub_get_leader(
    const void* self) {
    S.leaderThis = self;
    return S.leader;
}

// CEvent / CEventEditableResponse are reversed in Events/Event.cpp
// and Events/EventEditableResponse.cpp: weak definitions here so
// this test links standalone, real ones win when linked together.
// Field values and Clone behaviour mimic the originals (TERAMATI).
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const {
    return 0;
}
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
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
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::
    ~CEventEditableResponse() = default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    auto* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    return clone;
}
__attribute__((weak)) bool CEventEditableResponse::
    HasEditableResponse() const {
    return true;
}

// ---- strong stub: not yet reversed -------------------------------
extern "C" void* stub_find_player_ped(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int arg) {
    S.findPlayerArg = arg;
    return S.playerPed;
}

int main() {
    char vehicleBuf[0x40] = {};
    char draggingBuf[0x40] = {};
    char otherPedBuf[0x40] = {};
    char groupBuf[0x40] = {};
    auto* vehicle = reinterpret_cast<CVehicle*>(vehicleBuf);
    auto* dragging = reinterpret_cast<CPed*>(draggingBuf);
    auto* otherPed = reinterpret_cast<CPed*>(otherPedBuf);
    auto* group = reinterpret_cast<CPedGroup*>(groupBuf);

    // Ctor / getters / dtor: registration order vehicle, then ped.
    {
        S = State{};
        CEventDraggedOutCar e(vehicle, dragging, true);
        CHECK(e.m_pVehicle == vehicle);
        CHECK(e.m_pDraggingPed == dragging);
        CHECK(e.m_bWasDriver);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
        CHECK(e.m_iFacialTaskType == -1);
        CHECK(S.registerRef == 2);
        CHECK(S.registerOrder[0] == vehicleBuf);
        CHECK(S.registerOrder[1] == draggingBuf);
        CHECK(e.GetEventType() == 7);
        CHECK(e.GetEventPriority() == 40);
        CHECK(e.GetLifeTime() == 0);
        CHECK(std::fabs(e.GetLocalSoundLevel() - 100.0f) < 1e-5f);
        // Source entity is the dragging ped, not the vehicle.
        CHECK(e.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(draggingBuf));
        CHECK(e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent()); // inherited CEvent body
    }
    CHECK(S.cleanUpRef == 2);
    CHECK(S.cleanUpOrder[0] == vehicleBuf);
    CHECK(S.cleanUpOrder[1] == draggingBuf);

    // Null vehicle / null dragging ped: no registration, no cleanup.
    {
        S = State{};
        CEventDraggedOutCar e(nullptr, nullptr, false);
        CHECK(!e.m_pVehicle && !e.m_pDraggingPed && !e.m_bWasDriver);
        CHECK(S.registerRef == 0);
        CHECK(e.GetSourceEntity() == nullptr);
    }
    CHECK(S.cleanUpRef == 0);

    // AffectsPed quirk: argument only needs to be alive; it is
    // never compared to the dragging ped.
    {
        S = State{};
        CEventDraggedOutCar e(vehicle, dragging, false);
        S.isAlive = 1;
        CHECK(e.AffectsPed(otherPed));
        CHECK(e.AffectsPed(dragging));
        S.isAlive = 0;
        CHECK(!e.AffectsPed(otherPed));
        CEventDraggedOutCar noDragger(vehicle, nullptr, false);
        S.isAlive = 1;
        CHECK(!noDragger.AffectsPed(otherPed));
    }

    // AffectsPedGroup quirk: `this` ignored; true iff the group
    // membership (group+0x10) leader is FindPlayerPed(-1).
    {
        S = State{};
        CEventDraggedOutCar e(nullptr, nullptr, false);
        S.leader = otherPedBuf;
        S.playerPed = otherPedBuf;
        CHECK(e.AffectsPedGroup(group));
        CHECK(S.leaderThis == groupBuf + 0x10);
        CHECK(S.findPlayerArg == -1);
        S.playerPed = draggingBuf;
        CHECK(!e.AffectsPedGroup(group));
        S.leader = nullptr;
        S.playerPed = nullptr;
        CHECK(e.AffectsPedGroup(group)); // null == null
    }

    // CloneEditable resets editable fields; inherited Clone()
    // copies them over the clone afterwards.
    {
        S = State{};
        CEventDraggedOutCar e(vehicle, dragging, true);
        e.m_iAccumulatedTime = 99;
        e.m_iTaskType = 42;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;

        CEvent* raw = e.CloneEditable();
        CHECK(raw && S.eventNewCalls == 1);
        auto* rawClone = static_cast<CEventDraggedOutCar*>(raw);
        CHECK(rawClone->m_pVehicle == vehicle);
        CHECK(rawClone->m_pDraggingPed == dragging);
        CHECK(rawClone->m_bWasDriver);
        CHECK(rawClone->m_iAccumulatedTime == 0);
        CHECK(rawClone->m_iTaskType == 200);
        CHECK(rawClone->m_iFacialTaskType == -1);
        CHECK(rawClone->m_bWitnessedFirstHand);
        delete raw;
        CHECK(S.eventDeleteCalls == 1);

        CEvent* cloned = e.Clone();
        auto* clone = static_cast<CEventDraggedOutCar*>(cloned);
        CHECK(clone->m_iTaskType == 42);
        CHECK(clone->m_iFacialTaskType == 7);
        CHECK(!clone->m_bWitnessedFirstHand);
        CHECK(clone->m_iAccumulatedTime == 0); // not copied
        delete cloned;
        CHECK(S.eventDeleteCalls == 2);
        // Each clone registered both references again.
        CHECK(S.registerRef == 2 + 2 + 2);
    }

    if (failures == 0)
        std::printf("test_event_dragged_out_car: all checks passed\n");
    return failures ? 1 : 0;
}
