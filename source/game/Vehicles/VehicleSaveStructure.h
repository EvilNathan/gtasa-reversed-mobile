#pragma once

#include "Vehicle.h" // CVehicle (+ flags), CMatrixSerialize, eCarLockState

// CVehicleSaveStructure — original declared in Vehicles/Vehicle.h:841
// (DWARF), bodies in SaveLoad/savegame_overlay.cpp (ledger). Both
// ledger rows reimplemented in VehicleSaveStructure.cpp from the
// arm64 disassembly + DWARF of the locked target build (libGTASA.so
// SHA-256 12527bfd...): Construct 0x576AF8, Extract 0x576BA8.
// Status: reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (DWARF, size 0x80, no base class, no vtable/ctor symbol
// TERAMATI — only the two function symbols exist):
//   CMatrixSerialize m_Matrix           0x00 (size 0x48)
//   uint8  m_VehicleCreatedBy           0x48
//   uint8  m_Colour1..4                 0x49..0x4C
//   (0x4D padding, never touched)
//   uint16 m_CarAlarmState              0x4E
//   uint8  m_nMaxPassengers             0x50
//   (0x51..0x53 padding, never touched)
//   float  m_fSteerAngle                0x54
//   float  m_fGasPedal                  0x58
//   float  m_fBrakePedal                0x5C
//   CVehicle::CVehicleFlags
//          m_nVehicleFlags              0x60 (8 bytes, copied whole)
//   float  m_nHealth                    0x68
//   eCarLockState m_eDoorLockState      0x6C
//   CPhysical::CPhysicalFlags
//          m_nPhysicalFlags             0x70 (4 bytes, copied whole)
//   float  m_fMass                      0x74
//   float  m_fTurnMass                  0x78
//   float  m_fBuoyancyConstant          0x7C
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating): the original declaration lives in Vehicle.h, so
// this header includes Vehicle.h for the canonical CVehicle/flag
// types instead of redefining them; move this class into Vehicle.h
// at dedupe. No other TU defines or stubs these two symbols yet
// (TERAMATI by grep), so there is nothing to collide with today.

class CVehicleSaveStructure {
public:
    CMatrixSerialize m_Matrix;                       // 0x00
    uint8 m_VehicleCreatedBy = 0;                    // 0x48
    uint8 m_Colour1 = 0;                             // 0x49
    uint8 m_Colour2 = 0;                             // 0x4A
    uint8 m_Colour3 = 0;                             // 0x4B
    uint8 m_Colour4 = 0;                             // 0x4C
    // 0x4D padding
    uint16 m_CarAlarmState = 0;                      // 0x4E
    uint8 m_nMaxPassengers = 0;                      // 0x50
    // 0x51..0x53 padding
    float m_fSteerAngle = 0.0f;                      // 0x54
    float m_fGasPedal = 0.0f;                        // 0x58
    float m_fBrakePedal = 0.0f;                      // 0x5C
    CVehicle::CVehicleFlags m_nVehicleFlags{};       // 0x60
    float m_nHealth = 0.0f;                          // 0x68
    eCarLockState m_eDoorLockState = CARLOCK_NONE;   // 0x6C
    CPhysical::CPhysicalFlags m_nPhysicalFlags{};    // 0x70
    float m_fMass = 0.0f;                            // 0x74
    float m_fTurnMass = 0.0f;                        // 0x78
    float m_fBuoyancyConstant = 0.0f;                // 0x7C

    void Construct(CVehicle* vehicle); // 0x576AF8
    void Extract(CVehicle* vehicle);   // 0x576BA8
};

VALIDATE_SIZE(CVehicleSaveStructure, 0x80);
VALIDATE_OFFSET(CVehicleSaveStructure, m_Matrix, 0x00);
VALIDATE_OFFSET(CVehicleSaveStructure, m_VehicleCreatedBy, 0x48);
VALIDATE_OFFSET(CVehicleSaveStructure, m_Colour1, 0x49);
VALIDATE_OFFSET(CVehicleSaveStructure, m_Colour2, 0x4A);
VALIDATE_OFFSET(CVehicleSaveStructure, m_Colour3, 0x4B);
VALIDATE_OFFSET(CVehicleSaveStructure, m_Colour4, 0x4C);
VALIDATE_OFFSET(CVehicleSaveStructure, m_CarAlarmState, 0x4E);
VALIDATE_OFFSET(CVehicleSaveStructure, m_nMaxPassengers, 0x50);
VALIDATE_OFFSET(CVehicleSaveStructure, m_fSteerAngle, 0x54);
VALIDATE_OFFSET(CVehicleSaveStructure, m_fGasPedal, 0x58);
VALIDATE_OFFSET(CVehicleSaveStructure, m_fBrakePedal, 0x5C);
VALIDATE_OFFSET(CVehicleSaveStructure, m_nVehicleFlags, 0x60);
VALIDATE_OFFSET(CVehicleSaveStructure, m_nHealth, 0x68);
VALIDATE_OFFSET(CVehicleSaveStructure, m_eDoorLockState, 0x6C);
VALIDATE_OFFSET(CVehicleSaveStructure, m_nPhysicalFlags, 0x70);
VALIDATE_OFFSET(CVehicleSaveStructure, m_fMass, 0x74);
VALIDATE_OFFSET(CVehicleSaveStructure, m_fTurnMass, 0x78);
VALIDATE_OFFSET(CVehicleSaveStructure, m_fBuoyancyConstant, 0x7C);
