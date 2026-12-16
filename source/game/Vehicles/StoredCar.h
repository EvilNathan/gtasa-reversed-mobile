#pragma once

#include "../Objects/Garage.h" // CStoredCar (canonical definition)

// CStoredCar — original in Control/garages.cpp (DWARF decl
// garages.h:50, size 0x40, no base class, no vtable TERAMATI:
// no _ZTV10CStoredCar/_ZTI10CStoredCar symbol). Both ledger
// CStoredCar rows are reimplemented in StoredCar.cpp from the
// arm64 disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...): StoreCar 0x3D9914,
// RestoreCar 0x3D9B60. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (canonical definition in Objects/Garage.h, reused
// here so the two headers can be included together; every
// offset below is also touched at that offset by the two
// functions, TERAMATI):
//   float  CoorX/CoorY/CoorZ  0x00/0x04/0x08
//   uint32 FlagsLocal         0x0C (CVehicle::hFlagsLocal copy)
//   uint16 Bits               0x10 (only low 8 bits used)
//   uint16 ModelIndex         0x12
//   int16  CarMods[15]        0x14 (-1 = empty slot)
//   uint8  Colour1..4         0x32..0x35
//   uint8  RadioStation       0x36
//   int8   Comp1/Comp2        0x37/0x38
//   int8   BombOnBoard        0x39 (low 3 bits)
//   int8   PaintJob           0x3A (remap index)
//   int8   m_nNitroBoosts     0x3B
//   int8   iFrontX/Y/Z        0x3C/0x3D/0x3E (front * 100)
//   (0x3F tail padding, never touched)
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Objects/Garage.h owns the CStoredCar definition and
//   declares StoreCar/RestoreCar as "not here"; the bodies
//   now live in StoredCar.cpp. tests/test_garage.cpp and
//   tests/test_garages.cpp stub both symbols and
//   tests/collision_stubs.cpp weak-stubs them; the strong
//   definitions here win when this TU is linked in.
// - The vehicle subclass headers (Automobile/Bike/...) cannot
//   be included together with Garage.h/AudioEngine.h or
//   Streaming.h (placeholder CAudioEngine/CLink redefinitions,
//   TERAMATI), so StoredCar.cpp reaches their (reversed)
//   ctors through asm labels with the operator-new sizes from
//   the disassembly. Dedupe when those headers can co-include.
// - CVehicle::m_nRadioStation (Vehicle.h, 0x6A0) is NOT the
//   byte these functions use: the radio station is read/
//   written at vehicle+0x246, inside m_VehicleAudioEntity
//   (TERAMATI, same offset CPed::SetRadioStation writes).
//   StoredCar.cpp reaches it by raw offset; name that field
//   in the audio entity when it is next touched.

VALIDATE_SIZE(CStoredCar, 0x40);
VALIDATE_OFFSET(CStoredCar, CoorX, 0x00);
VALIDATE_OFFSET(CStoredCar, CoorY, 0x04);
VALIDATE_OFFSET(CStoredCar, CoorZ, 0x08);
VALIDATE_OFFSET(CStoredCar, FlagsLocal, 0x0C);
VALIDATE_OFFSET(CStoredCar, Bits, 0x10);
VALIDATE_OFFSET(CStoredCar, ModelIndex, 0x12);
VALIDATE_OFFSET(CStoredCar, CarMods, 0x14);
VALIDATE_OFFSET(CStoredCar, Colour1, 0x32);
VALIDATE_OFFSET(CStoredCar, Colour2, 0x33);
VALIDATE_OFFSET(CStoredCar, Colour3, 0x34);
VALIDATE_OFFSET(CStoredCar, Colour4, 0x35);
VALIDATE_OFFSET(CStoredCar, RadioStation, 0x36);
VALIDATE_OFFSET(CStoredCar, Comp1, 0x37);
VALIDATE_OFFSET(CStoredCar, Comp2, 0x38);
VALIDATE_OFFSET(CStoredCar, BombOnBoard, 0x39);
VALIDATE_OFFSET(CStoredCar, PaintJob, 0x3A);
VALIDATE_OFFSET(CStoredCar, m_nNitroBoosts, 0x3B);
VALIDATE_OFFSET(CStoredCar, iFrontX, 0x3C);
VALIDATE_OFFSET(CStoredCar, iFrontY, 0x3D);
VALIDATE_OFFSET(CStoredCar, iFrontZ, 0x3E);
