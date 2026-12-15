#include "TaskSimpleCarWaitForDoorNotToBeInUse.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x5EA/+0x5EB flag bytes (names INFERENSI
// m_nGettingInFlags/m_nGettingOutFlags), ped+0x585 flag byte
// bit 0 (INFERENSI bInVehicle), ped+0x708 vehicle pointer
// (INFERENSI m_pMyVehicle).

namespace {

extern "C" {
void ExtRegisterReference(void* vehicle, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* vehicle, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsCarDoorInUse(const void* vehicle, int32 door,
                       int32 doorOpposite)
    asm("_ZN13CCarEnterExit14IsCarDoorInUseERK8CVehicleii");
void ExtSetPedPositionInCar(void* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskSimpleCarWaitForDoorNotToBeInUse;

} // namespace

Self::CTaskSimpleCarWaitForDoorNotToBeInUse(CVehicle* vehicle,
                                            int32 door,
                                            int32 doorOpposite)
    : m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_iTargetDoorOpposite(doorOpposite) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarWaitForDoorNotToBeInUse() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_iTargetDoor,
                    m_iTargetDoorOpposite);
}

int32 Self::GetTaskType() const { return 810; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return true; // always, arguments unused (TERAMATI)
}

bool Self::ProcessPed(CPed*) {
    if (!m_pTargetVehicle)
        return true;
    return !ExtIsCarDoorInUse(m_pTargetVehicle, m_iTargetDoor,
                              m_iTargetDoorOpposite);
}

bool Self::SetPedPosition(CPed* ped) {
    // Ped dereferenced unchecked once the vehicle is set
    // (TERAMATI quirk); always returns true.
    if (m_pTargetVehicle &&
        At<const void*>(ped, 0x708) == m_pTargetVehicle &&
        (At<uint8>(ped, 0x585) & 1))
        ExtSetPedPositionInCar(ped);
    return true;
}

void Self::CheckDoorsFreeOfPeds(const CVehicle& vehicle,
                                int32 door, bool& bQuit,
                                bool& bWait) {
    // Door bits TERAMATI (jump table 0x75FBDC); doors outside
    // 8..11 (including 18) leave both outputs untouched, and
    // the outputs are only ever set, never cleared.
    uint8 bit;
    switch (door) {
    case 8: bit = 1 << 2; break;
    case 9: bit = 1 << 3; break;
    case 10: bit = 1 << 0; break;
    case 11: bit = 1 << 1; break;
    default: return;
    }
    if (At<uint8>(&vehicle, 0x5EA) & bit)
        bQuit = true;
    if (At<uint8>(&vehicle, 0x5EB) & bit)
        bWait = true;
}

bool Self::IsValidTargetDoor(int32 door) {
    // Mask 0x40F over door-8 (TERAMATI): doors 8, 9, 10, 11, 18.
    const uint32 index = static_cast<uint32>(door - 8);
    if (index > 10)
        return false;
    return ((0x40Fu >> index) & 1u) != 0;
}
