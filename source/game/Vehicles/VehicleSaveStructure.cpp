// CVehicleSaveStructure::Construct / Extract — originals in
// SaveLoad/savegame_overlay.cpp, reimplemented from the arm64
// disassembly of the locked target build (Construct 0x576AF8,
// Extract 0x576BA8). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI. Quirks
// kept as-is (see notes). PLT calls resolved via GOT relocations:
// CMatrixSerialize::operator= 0x537304, CMatrix(CMatrixSerialize)
// 0x53724C, CPlaceable::SetMatrix 0x4EBF5C, ~CMatrix 0x537438,
// CVehicle::SetVehicleCreatedBy 0x6B5DD4 (all already reversed).

#include "VehicleSaveStructure.h"

// 0x576AF8. Plain field snapshot, in disassembly order (note
// m_VehicleCreatedBy is copied after the vehicle flags, out of
// layout order). Quirk: vehicle->m_pMat is dereferenced with no
// null check — a matrix-less vehicle passes a null reference into
// CMatrixSerialize::operator= and crashes there. Padding bytes
// 0x4D/0x51..0x53 are never written.
void CVehicleSaveStructure::Construct(CVehicle* vehicle) {
    m_Matrix = *vehicle->m_pMat;
    m_Colour1 = vehicle->m_colour1;
    m_Colour2 = vehicle->m_colour2;
    m_Colour3 = vehicle->m_colour3;
    m_Colour4 = vehicle->m_colour4;
    m_CarAlarmState = vehicle->CarAlarmState;
    m_nMaxPassengers = vehicle->m_nMaxPassengers;
    m_fSteerAngle = vehicle->m_fSteerAngle;
    m_fGasPedal = vehicle->m_fGasPedal;
    m_fBrakePedal = vehicle->m_fBrakePedal;
    m_nVehicleFlags = vehicle->m_nVehicleFlags;
    m_VehicleCreatedBy = vehicle->VehicleCreatedBy;
    m_nHealth = vehicle->m_nHealth;
    m_eDoorLockState = vehicle->m_eDoorLockState;
    m_nPhysicalFlags = vehicle->m_nPhysicalFlags;
    m_fMass = vehicle->m_fMass;
    m_fTurnMass = vehicle->m_fTurnMass;
    m_fBuoyancyConstant = vehicle->m_fBuoyancyConstant;
}

// 0x576BA8. Mirror of Construct, in disassembly order: the matrix
// goes back through a stack CMatrix + SetMatrix first, then the
// fields; VehicleCreatedBy is restored via SetVehicleCreatedBy
// (with the bool argument hard-wired true) between the vehicle
// flags and m_nHealth, not by direct assignment, so the car-count
// bookkeeping in that function runs. Neighbouring vehicle fields
// (m_f2ndSteerAngle, ForcedRandomSeed, ...) are not touched.
void CVehicleSaveStructure::Extract(CVehicle* vehicle) {
    {
        CMatrix matrix(m_Matrix);
        vehicle->SetMatrix(matrix);
    } // ~matrix runs here, before the field copies (TERAMATI order).
    vehicle->m_colour1 = m_Colour1;
    vehicle->m_colour2 = m_Colour2;
    vehicle->m_colour3 = m_Colour3;
    vehicle->m_colour4 = m_Colour4;
    vehicle->CarAlarmState = m_CarAlarmState;
    vehicle->m_nMaxPassengers = m_nMaxPassengers;
    vehicle->m_fSteerAngle = m_fSteerAngle;
    vehicle->m_fGasPedal = m_fGasPedal;
    vehicle->m_fBrakePedal = m_fBrakePedal;
    vehicle->m_nVehicleFlags = m_nVehicleFlags;
    vehicle->SetVehicleCreatedBy(m_VehicleCreatedBy, true);
    vehicle->m_nHealth = m_nHealth;
    vehicle->m_eDoorLockState = m_eDoorLockState;
    vehicle->m_nPhysicalFlags = m_nPhysicalFlags;
    vehicle->m_fMass = m_fMass;
    vehicle->m_fTurnMass = m_fTurnMass;
    vehicle->m_fBuoyancyConstant = m_fBuoyancyConstant;
}
