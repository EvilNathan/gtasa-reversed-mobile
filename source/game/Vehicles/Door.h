#pragma once

#include "Automobile.h" // CDoor (canonical definition), CVehicle

// CDoor — original in Vehicles/door.cpp (DWARF decl
// Vehicles/door.h:77, size 0x18, no base class, no vtable
// TERAMATI: no _ZTV5CDoor/_ZTI5CDoor symbol). All 6 ledger
// CDoor rows are reimplemented in Door.cpp from the arm64
// disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI. Distinct from CTrainDoor (TrainDoor.h):
// same size 0x18 and same door.h, but CDoor is the rotating
// door (angles, m_nDirn/m_nAxis/m_nDoorState at 0x08..0x0B)
// while CTrainDoor is the sliding door (translations,
// bPositive/m_nDoorState/nAxes at 0x08..0x0A).
//
// Layout (DWARF door.h:83-95, TERAMATI; definition itself is
// the canonical one in Automobile.h, reused here so the two
// headers can be included together):
//   float  m_fOpenAngle   0x00
//   float  m_fClosedAngle 0x04
//   uint16 m_nDirn        0x08 (low nibble = direction 0..5,
//                               bits 4..8 flags, see Door.cpp)
//   uint8  m_nAxis        0x0A (0 and 2 take the cross-product
//                               path; anything else does not)
//   uint8  m_nDoorState   0x0B
//   float  m_fAngle       0x0C
//   float  m_fPrevAngle   0x10 (only Open writes it; Process
//                               never does, quirk TERAMATI)
//   float  m_fAngVel      0x14
//   static float DOOR_SPEED_MAX_CAPPED (door.h:98, .data
//          0x88CFA4, initial value 0.5f TERAMATI)
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h owns the CDoor definition and does not
//   declare DOOR_SPEED_MAX_CAPPED, so Door.cpp defines it
//   through an asm label with the original mangled name;
//   move the declaration into the class when Automobile.h is
//   next touched.
// - DWARF also declares a default ctor (door.h:102), Init
//   (door.h:109, _ZN5CDoor4InitEffhht: float, float, uint8,
//   uint8, uint16), RetDoorAngVel/RetDoorAngle/
//   RetAngleWhenClosed/RetAngleWhenOpen/RetAxes/RetDoorState,
//   but none has an out-of-line symbol in the target (nm
//   TERAMATI) and none is a ledger row, so their bodies are
//   BELUM TERBUKTI (presumably inline in door.h, INFERENSI;
//   Automobile.cpp notes Init inlined at every door). Only
//   the declarations in Automobile.h are kept.
// - Train.h/Boat.h type their door members as CDoor even
//   though CTrainDoor exists; whether any live member should
//   be retyped is BELUM TERBUKTI (see TrainDoor.h).

VALIDATE_SIZE(CDoor, 0x18);
VALIDATE_OFFSET(CDoor, m_fOpenAngle, 0x0);
VALIDATE_OFFSET(CDoor, m_fClosedAngle, 0x4);
VALIDATE_OFFSET(CDoor, m_nDirn, 0x8);
VALIDATE_OFFSET(CDoor, m_nAxis, 0xA);
VALIDATE_OFFSET(CDoor, m_nDoorState, 0xB);
VALIDATE_OFFSET(CDoor, m_fAngle, 0xC);
VALIDATE_OFFSET(CDoor, m_fPrevAngle, 0x10);
VALIDATE_OFFSET(CDoor, m_fAngVel, 0x14);
