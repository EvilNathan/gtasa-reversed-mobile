// Host test for CEventPedEnteredMyVehicle (reversed, not
// verified).
#include "../source/game/Events/EventPedEnteredMyVehicle.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

// Every external used here is already reversed elsewhere
// (CEntity::RegisterReference/CleanUpOldReference, CPed::IsAlive,
// CEvent, CEventEditableResponse), so all stubs are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs: base
// vtables come from defining the base members below.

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
    void* registerOrder[8] = {};
    void** registerRefs[8] = {};
    void* cleanUpOrder[8] = {};
    int isAlive = 1;
    void* isAliveArg = nullptr;
    // When set, the first RegisterReference rewrites the
    // vehicle member through a saved pointer (re-read check).
    void** rewriteSlot = nullptr;
    void* rewriteValue = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void** ref) {
    if (S.registerRef < 8) {
        S.registerOrder[S.registerRef] = self;
        S.registerRefs[S.registerRef] = ref;
    }
    if (S.registerRef == 0 && S.rewriteSlot)
        *S.rewriteSlot = S.rewriteValue;
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void**) {
    if (S.cleanUpRef < 8)
        S.cleanUpOrder[S.cleanUpRef] = self;
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void* self) {
    S.isAliveArg = self;
    return asBool(S.isAlive);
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

int main() {
    char vehicleBuf[0x40] = {};
    char otherVehicleBuf[0x40] = {};
    char enteredBuf[0x40] = {};
    // Owner ped needs room for +0x585 flag and +0x708 m_pMyVehicle.
    static char ownerBuf[0x800];
    auto* vehicle = reinterpret_cast<CVehicle*>(vehicleBuf);
    auto* entered = reinterpret_cast<CPed*>(enteredBuf);
    auto* owner = reinterpret_cast<CPed*>(ownerBuf);
    auto setOwner = [&](void* myVehicle, bool inVehicle) {
        std::memset(ownerBuf, 0, sizeof(ownerBuf));
        std::memcpy(ownerBuf + 0x708, &myVehicle, sizeof(myVehicle));
        ownerBuf[0x585] = inVehicle ? 1 : 0;
    };

    // Ctor / getters / dtor: registration order ped, then vehicle.
    {
        S = State{};
        CEventPedEnteredMyVehicle e(entered, vehicle, 3);
        CHECK(e.m_pPedThatEnteredVehicle == entered);
        CHECK(e.m_pVehicle == vehicle);
        CHECK(e.m_iTargetDoor == 3);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
        CHECK(e.m_iFacialTaskType == -1);
        CHECK(S.registerRef == 2);
        CHECK(S.registerOrder[0] == enteredBuf);
        CHECK(S.registerOrder[1] == vehicleBuf);
        CHECK(S.registerRefs[0] ==
              reinterpret_cast<void**>(&e.m_pPedThatEnteredVehicle));
        CHECK(S.registerRefs[1] ==
              reinterpret_cast<void**>(&e.m_pVehicle));
        CHECK(e.GetEventType() == 17);
        CHECK(e.GetEventPriority() == 39);
        CHECK(e.GetLifeTime() == 0);
        CHECK(std::fabs(e.GetLocalSoundLevel() - 60.0f) < 1e-5f);
        // Source entity is the entered ped, not the vehicle.
        CHECK(e.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(enteredBuf));
        CHECK(e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent()); // inherited CEvent body
    }
    CHECK(S.cleanUpRef == 2);
    CHECK(S.cleanUpOrder[0] == enteredBuf);
    CHECK(S.cleanUpOrder[1] == vehicleBuf);

    // Quirk: ctor registers even null ped/vehicle (no null
    // check), but the dtor null-checks and cleans up neither.
    {
        S = State{};
        CEventPedEnteredMyVehicle e(nullptr, nullptr, -1);
        CHECK(!e.m_pPedThatEnteredVehicle && !e.m_pVehicle);
        CHECK(e.m_iTargetDoor == -1);
        CHECK(S.registerRef == 2);
        CHECK(S.registerOrder[0] == nullptr);
        CHECK(S.registerOrder[1] == nullptr);
        CHECK(e.GetSourceEntity() == nullptr);
    }
    CHECK(S.cleanUpRef == 0);

    // Vehicle member is re-read after the ped registration: a
    // callee rewriting it changes the second registration.
    {
        S = State{};
        alignas(CEventPedEnteredMyVehicle)
            char buf[sizeof(CEventPedEnteredMyVehicle)];
        auto* slot = reinterpret_cast<void**>(
            buf + 0x20); // m_pVehicle offset (TERAMATI)
        S.rewriteSlot = slot;
        S.rewriteValue = otherVehicleBuf;
        auto* e = ::new (buf)
            CEventPedEnteredMyVehicle(entered, vehicle, 0);
        CHECK(S.registerOrder[0] == enteredBuf);
        CHECK(S.registerOrder[1] == otherVehicleBuf);
        CHECK(e->m_pVehicle ==
              reinterpret_cast<CVehicle*>(otherVehicleBuf));
        e->~CEventPedEnteredMyVehicle();
    }

    // AffectsPed: alive + m_pMyVehicle == m_pVehicle + in-vehicle
    // flag + non-null entered ped. Entered ped never compared to
    // the argument (owner != entered here, still true).
    {
        S = State{};
        CEventPedEnteredMyVehicle e(entered, vehicle, 1);
        setOwner(vehicleBuf, true);
        S.isAlive = 1;
        CHECK(e.AffectsPed(owner));
        CHECK(S.isAliveArg == ownerBuf);

        S.isAlive = 0;
        CHECK(!e.AffectsPed(owner));
        S.isAlive = 1;

        setOwner(nullptr, true); // no my-vehicle
        CHECK(!e.AffectsPed(owner));
        setOwner(vehicleBuf, false); // not in vehicle
        CHECK(!e.AffectsPed(owner));
        setOwner(otherVehicleBuf, true); // someone else's vehicle
        CHECK(!e.AffectsPed(owner));

        // Null entered ped: false even when everything else fits.
        CEventPedEnteredMyVehicle noEntered(nullptr, vehicle, 1);
        setOwner(vehicleBuf, true);
        CHECK(!noEntered.AffectsPed(owner));
        // Null vehicle: owner's non-null my-vehicle never matches.
        CEventPedEnteredMyVehicle noVehicle(entered, nullptr, 1);
        CHECK(!noVehicle.AffectsPed(owner));
    }

    // CloneEditable resets editable fields; inherited Clone()
    // copies them over the clone afterwards.
    {
        S = State{};
        CEventPedEnteredMyVehicle e(entered, vehicle, 2);
        e.m_iAccumulatedTime = 99;
        e.m_iTaskType = 42;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;

        CEvent* raw = e.CloneEditable();
        CHECK(raw && S.eventNewCalls == 1);
        auto* rawClone =
            static_cast<CEventPedEnteredMyVehicle*>(raw);
        CHECK(rawClone->m_pPedThatEnteredVehicle == entered);
        CHECK(rawClone->m_pVehicle == vehicle);
        CHECK(rawClone->m_iTargetDoor == 2);
        CHECK(rawClone->m_iAccumulatedTime == 0);
        CHECK(rawClone->m_iTaskType == 200);
        CHECK(rawClone->m_iFacialTaskType == -1);
        CHECK(rawClone->m_bWitnessedFirstHand);
        delete raw;
        CHECK(S.eventDeleteCalls == 1);

        CEvent* cloned = e.Clone();
        auto* clone =
            static_cast<CEventPedEnteredMyVehicle*>(cloned);
        CHECK(clone->m_iTaskType == 42);
        CHECK(clone->m_iFacialTaskType == 7);
        CHECK(!clone->m_bWitnessedFirstHand);
        CHECK(clone->m_iAccumulatedTime == 0); // not copied
        delete cloned;
        CHECK(S.eventDeleteCalls == 2);
        // Each clone registered both references again.
        CHECK(S.registerRef == 2 + 2 + 2);
        // Original + both clones cleaned up both references.
        CHECK(S.cleanUpRef == 4);
    }

    if (failures == 0)
        std::printf(
            "test_event_ped_entered_my_vehicle: all checks passed\n");
    return failures ? 1 : 0;
}
