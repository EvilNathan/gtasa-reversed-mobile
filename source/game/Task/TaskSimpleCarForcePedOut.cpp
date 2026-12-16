#include "TaskSimpleCarForcePedOut.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw vehicle fields
// reached: +0x5A0 driver pointer, +0x5A8 passenger pointer
// array, +0x5EB getting-out flags byte (names INFERENSI,
// cf. Vehicles/Vehicle.h pDriver/pPassengers/
// m_nGettingOutFlags at the same offsets).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
int32 ExtComputeOppositeDoorFlag(const void* vehicle, int32 door,
                                 bool checkAlternate)
    asm("_ZN13CCarEnterExit23ComputeOppositeDoorFlagERK8CVehicleib");
int32 ExtComputePassengerIndexFromCarDoor(const void* vehicle,
                                          int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
bool ExtPositionPedOutOfCollision(void* ped, int32 door,
                                  void* vehicle, bool unk)
    asm("_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb");
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskSimpleCarForcePedOut;

} // namespace

Self::CTaskSimpleCarForcePedOut(CVehicle* vehicle, int32 door)
    : m_pTargetVehicle(vehicle), m_iTargetDoor(door) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarForcePedOut() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Fields are read before the inline ctor runs
    // (TERAMATI load order).
    CVehicle* vehicle = m_pTargetVehicle;
    const int32 door = m_iTargetDoor;
    return new Self(vehicle, door);
}

int32 Self::GetTaskType() const { return 815; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pTargetVehicle)
        return true;
    if (!ExtIsDriver(m_pTargetVehicle, ped)) {
        const int32 oppositeFlag = ExtComputeOppositeDoorFlag(
            m_pTargetVehicle, m_iTargetDoor, false);
        if ((oppositeFlag &
             At<uint8>(m_pTargetVehicle, 0x5EB)) != 0) {
            if (At<void*>(m_pTargetVehicle, 0x5A0))
                return false;
            const int32 passengerIndex =
                ExtComputePassengerIndexFromCarDoor(
                    m_pTargetVehicle, m_iTargetDoor);
            // No clamp on passengerIndex (quirk, TERAMATI):
            // slots past the passenger array are read as-is.
            for (int32 i = 0; i < passengerIndex; ++i)
                if (At<void*>(m_pTargetVehicle,
                              0x5A8 + static_cast<std::size_t>(i) * 8))
                    return false;
        }
    }
    ExtPositionPedOutOfCollision(ped, m_iTargetDoor,
                                 m_pTargetVehicle, true);
    return true;
}
