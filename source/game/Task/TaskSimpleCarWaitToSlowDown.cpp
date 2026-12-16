#include "TaskSimpleCarWaitToSlowDown.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x4EA/+0x500 AutoPilot bytes (names INFERENSI
// Mission/CruiseSpeed), vehicle+0x5A0 driver pointer (name
// INFERENSI pDriver), event+0xD/+0x48 bytes (names INFERENSI
// m_bWitnessedFirstHand / m_pedDamageResponse.m_bKilled).
// Virtual slots called raw: event GetEventType 2 (+0x10),
// vehicle CanPedStepOutCar 58 (+0x1D0) and CanPedJumpOutCar
// 59 (+0x1D8), names INFERENSI from Vehicles/Vehicle.h.

namespace {

extern "C" {
void ExtRegisterReference(void* vehicle, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* vehicle, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
uint8 ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtSetPedPositionInCar(void* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskSimpleCarWaitToSlowDown;

// Vehicle slot 58; the caller tests only bit 0 in one path
// and returns the byte as bool in the other (TERAMATI).
uint8 CanPedStepOutCar(void* vehicle) {
    using Fn = uint8 (*)(void*, bool);
    Fn fn = reinterpret_cast<Fn>(At<void*>(At<void*>(vehicle, 0),
                                           0x1D0));
    return fn(vehicle, false);
}

// Vehicle slot 59, tail-called in the original.
uint8 CanPedJumpOutCar(void* vehicle, void* ped) {
    using Fn = uint8 (*)(void*, void*);
    Fn fn = reinterpret_cast<Fn>(At<void*>(At<void*>(vehicle, 0),
                                           0x1D8));
    return fn(vehicle, ped);
}

int32 EventType(const void* event) {
    using Fn = int32 (*)(const void*);
    Fn fn = reinterpret_cast<Fn>(At<void*>(At<void*>(event, 0),
                                           0x10));
    return fn(event);
}

} // namespace

Self::CTaskSimpleCarWaitToSlowDown(CVehicle* vehicle,
                                   int32 slowType)
    : m_pTargetVehicle(vehicle), m_iSlowType(slowType) {
    // m_iTargetDoor deliberately not initialised (quirk,
    // TERAMATI: the ctor stores only +0x10 and +0x1C).
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarWaitToSlowDown() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Door not copied; the clone's m_iTargetDoor is whatever
    // the allocation contained (quirk, TERAMATI).
    return new Self(m_pTargetVehicle, m_iSlowType);
}

int32 Self::GetTaskType() const { return 809; }

bool Self::MakeAbortable(CPed*, int32 priority,
                         const CEvent* event) {
    if (priority == 2)
        return true;
    if (priority == 1 && event && EventType(event) == 9 &&
        At<uint8>(event, 0x48) && At<uint8>(event, 0xD))
        return true;
    // Refusal still forces DONT_WAIT (quirk, TERAMATI).
    m_iSlowType = DONT_WAIT;
    return false;
}

bool Self::SetPedPosition(CPed* ped) {
    // No in-vehicle check on the ped (TERAMATI quirk);
    // always returns true.
    if (m_pTargetVehicle)
        ExtSetPedPositionInCar(ped);
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pTargetVehicle || m_iSlowType == DONT_WAIT)
        return true;

    void* driver = At<void*>(m_pTargetVehicle, 0x5A0);
    if (driver && !(ExtIsPlayer(driver) & 1) &&
        driver == static_cast<void*>(ped)) {
        At<uint8>(m_pTargetVehicle, 0x500) = 0;
        At<uint8>(m_pTargetVehicle, 0x4EA) = 0;
    }

    if (m_iSlowType == SLOW_ENOUGH_TO_STEP)
        return CanPedStepOutCar(m_pTargetVehicle) != 0;
    if (m_iSlowType == SLOW_ENOUGH_TO_STEP_OR_JUMP) {
        if (CanPedStepOutCar(m_pTargetVehicle) & 1)
            return true;
        return CanPedJumpOutCar(m_pTargetVehicle, ped) != 0;
    }
    return false; // unknown slow type never finishes (quirk)
}
