// Host test for CEventCopCarBeingStolen (reversed, not
// verified).
#include "../source/game/Events/EventCopCarBeingStolen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

// Every external used here is already reversed elsewhere
// (CEntity::RegisterReference/CleanUpOldReference, CPed::IsAlive,
// CEvent), so all stubs are weak (attribute in front of the
// out-of-line definition) and the real definitions win when
// linked together. No libc/libm/std::/global new/delete/
// vtable/typeinfo stubs: the base vtable comes from defining
// the base members below.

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
    int isAliveCalls = 0;
    void* isAliveOrder[8] = {};
    void* deadPtr = nullptr; // IsAlive false only for this ped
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
    if (S.isAliveCalls < 8)
        S.isAliveOrder[S.isAliveCalls] = self;
    ++S.isAliveCalls;
    return asBool(self != S.deadPtr);
}

// CEvent is reversed in Events/Event.cpp: weak definitions here
// so this test links standalone, real ones win when linked
// together. Field values mimic the originals (TERAMATI).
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

int main() {
    char vehicleBuf[0x40] = {};
    char otherVehicleBuf[0x40] = {};
    char criminalBuf[0x40] = {};
    // Cop ped needs room for +0x585 flag, +0x708 m_pMyVehicle
    // and +0x720 m_nPedType.
    static char copBuf[0x800];
    auto* vehicle = reinterpret_cast<CVehicle*>(vehicleBuf);
    auto* criminal = reinterpret_cast<CPed*>(criminalBuf);
    auto* cop = reinterpret_cast<CPed*>(copBuf);
    auto setCop = [&](void* myVehicle, int32 pedType, bool inVehicle) {
        std::memset(copBuf, 0, sizeof(copBuf));
        std::memcpy(copBuf + 0x708, &myVehicle, sizeof(myVehicle));
        std::memcpy(copBuf + 0x720, &pedType, sizeof(pedType));
        copBuf[0x585] = inVehicle ? 1 : 0;
    };

    // Ctor / getters / dtor: registration order criminal, then
    // vehicle.
    {
        S = State{};
        CEventCopCarBeingStolen e(criminal, vehicle);
        CHECK(e.m_pCriminal == criminal);
        CHECK(e.m_pTargetVehicle == vehicle);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(S.registerRef == 2);
        CHECK(S.registerOrder[0] == criminalBuf);
        CHECK(S.registerOrder[1] == vehicleBuf);
        CHECK(S.registerRefs[0] ==
              reinterpret_cast<void**>(&e.m_pCriminal));
        CHECK(S.registerRefs[1] ==
              reinterpret_cast<void**>(&e.m_pTargetVehicle));
        CHECK(e.GetEventType() == 16);
        CHECK(e.GetEventPriority() == 38);
        CHECK(e.GetLifeTime() == 0);
        CHECK(std::fabs(e.GetLocalSoundLevel()) < 1e-5f);
        // Inherited CEvent bodies (quirk TERAMATI).
        CHECK(!e.IsCriminalEvent());
        CHECK(e.GetSourceEntity() == nullptr);
        CHECK(!e.HasEditableResponse());
    }
    CHECK(S.cleanUpRef == 2);
    CHECK(S.cleanUpOrder[0] == criminalBuf);
    CHECK(S.cleanUpOrder[1] == vehicleBuf);

    // Null criminal and/or vehicle: that reference is neither
    // registered nor cleaned up.
    {
        S = State{};
        CEventCopCarBeingStolen e(nullptr, nullptr);
        CHECK(!e.m_pCriminal && !e.m_pTargetVehicle);
        CHECK(S.registerRef == 0);
        setCop(vehicleBuf, 6, true);
        CHECK(!e.AffectsPed(cop));
        CHECK(S.isAliveCalls == 0); // short-circuits first
    }
    CHECK(S.cleanUpRef == 0);
    {
        S = State{};
        CEventCopCarBeingStolen e(criminal, nullptr);
        CHECK(S.registerRef == 1);
        CHECK(S.registerOrder[0] == criminalBuf);
        setCop(vehicleBuf, 6, true);
        CHECK(!e.AffectsPed(cop));
        CHECK(S.isAliveCalls == 0); // vehicle gate before IsAlive
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.cleanUpOrder[0] == criminalBuf);

    // Vehicle member is re-read after the criminal
    // registration: a callee rewriting it changes the second
    // registration.
    {
        S = State{};
        alignas(CEventCopCarBeingStolen)
            char buf[sizeof(CEventCopCarBeingStolen)];
        auto* slot = reinterpret_cast<void**>(
            buf + 0x18); // m_pTargetVehicle offset (TERAMATI)
        S.rewriteSlot = slot;
        S.rewriteValue = otherVehicleBuf;
        auto* e = ::new (buf)
            CEventCopCarBeingStolen(criminal, vehicle);
        CHECK(S.registerOrder[0] == criminalBuf);
        CHECK(S.registerOrder[1] == otherVehicleBuf);
        CHECK(e->m_pTargetVehicle ==
              reinterpret_cast<CVehicle*>(otherVehicleBuf));
        e->~CEventCopCarBeingStolen();
        CHECK(S.cleanUpOrder[1] == otherVehicleBuf);
    }

    // AffectsPed: living criminal + living cop in the target
    // vehicle. The criminal is never compared to the argument
    // (criminal != cop here, still true).
    {
        S = State{};
        CEventCopCarBeingStolen e(criminal, vehicle);
        setCop(vehicleBuf, 6, true); // PEDTYPE_COP
        CHECK(e.AffectsPed(cop));
        CHECK(S.isAliveCalls == 2);
        CHECK(S.isAliveOrder[0] == criminalBuf);
        CHECK(S.isAliveOrder[1] == copBuf);

        S.deadPtr = criminalBuf; // dead criminal
        CHECK(!e.AffectsPed(cop));
        S.deadPtr = copBuf; // dead cop
        CHECK(!e.AffectsPed(cop));
        S.deadPtr = nullptr;

        setCop(vehicleBuf, 4, true); // civilian, not a cop
        CHECK(!e.AffectsPed(cop));
        setCop(otherVehicleBuf, 6, true); // cop in another car
        CHECK(!e.AffectsPed(cop));
        setCop(nullptr, 6, true); // cop with no vehicle
        CHECK(!e.AffectsPed(cop));
        setCop(vehicleBuf, 6, false); // in-vehicle flag clear
        CHECK(!e.AffectsPed(cop));
        // Other flag bits do not count.
        setCop(vehicleBuf, 6, false);
        copBuf[0x585] = 0xFE;
        CHECK(!e.AffectsPed(cop));
        copBuf[0x585] = 0xFF;
        CHECK(e.AffectsPed(cop));
    }

    // Clone resets accumulated time / persistence (plain ctor)
    // and registers both references again.
    {
        S = State{};
        CEventCopCarBeingStolen e(criminal, vehicle);
        e.m_iAccumulatedTime = 99;
        e.m_bIsPersistent = true;

        CEvent* cloned = e.Clone();
        CHECK(cloned && S.eventNewCalls == 1);
        auto* clone =
            static_cast<CEventCopCarBeingStolen*>(cloned);
        CHECK(clone->m_pCriminal == criminal);
        CHECK(clone->m_pTargetVehicle == vehicle);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 16);
        CHECK(S.registerRef == 4); // original + clone
        delete cloned;
        CHECK(S.eventDeleteCalls == 1);
        CHECK(S.cleanUpRef == 2); // clone only, original alive
    }
    CHECK(S.cleanUpRef == 4); // original cleaned up too

    if (failures == 0)
        std::printf(
            "test_event_cop_car_being_stolen: all checks passed\n");
    return failures ? 1 : 0;
}
