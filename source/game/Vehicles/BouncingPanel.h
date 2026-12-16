#pragma once

#include "Automobile.h" // CBouncingPanel (canonical definition), CVehicle

// CBouncingPanel — original in Vehicles/door.cpp (DWARF decl
// Vehicles/door.h:150, size 0x20, no base class, no vtable
// TERAMATI: no _ZTV14CBouncingPanel/_ZTI14CBouncingPanel
// symbol). All 3 ledger CBouncingPanel rows are
// reimplemented in BouncingPanel.cpp from the arm64
// disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI. Same door.h/door.cpp as CDoor (Door.h) and
// CTrainDoor (TrainDoor.h); this is the spring/hanging panel
// (bonnet/boot bounce), embedded 3x in CAutomobile and
// CPlane.
//
// Layout (DWARF door.h:153-165, TERAMATI; definition itself
// is the canonical one in Automobile.h, reused here so the
// two headers can be included together):
//   int16   m_nComponentIndex  0x00 (-1 = unused)
//   int16   m_nBounceAxis      0x02 (0/1/2; read unsigned in
//                               ProcessPanel, so negative
//                               behaves like >2, quirk)
//   float   m_fBounceApplyMult 0x04
//   CVector m_vecBounceAngle     0x08
//   CVector m_vecBounceTurnSpeed 0x14
//   static float BOUNCE_SPRING_DAMP_MULT    (door.h:160,
//          .data 0x88CFA8, initial 0.95f TERAMATI)
//   static float BOUNCE_SPRING_RETURN_MULT  (door.h:161,
//          .data 0x88CFAC, initial 0.1f TERAMATI)
//   static float BOUNCE_VEL_CHANGE_LIMIT    (door.h:162,
//          .data 0x88CFB0, initial 0.1f TERAMATI)
//   static float BOUNCE_HANGING_DAMP_MULT   (door.h:164,
//          .data 0x88CFB4, initial 0.98f TERAMATI)
//   static float BOUNCE_HANGING_RETURN_MULT (door.h:165,
//          .data 0x88CFB8, initial 0.02f TERAMATI)
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h owns the CBouncingPanel definition and does
//   not declare the five BOUNCE_* statics, so
//   BouncingPanel.cpp defines them through asm labels with
//   the original mangled names; move the declarations into
//   the class when Automobile.h is next touched.
// - DWARF also declares a default ctor (door.h:168) and
//   int16 GetCompIndex() (door.h:174), but neither has an
//   out-of-line symbol in the target (nm TERAMATI; the ctor
//   only appears inlined, DWARF) and neither is a ledger
//   row, so their bodies are BELUM TERBUKTI (presumably
//   inline in door.h, INFERENSI). Only the declarations in
//   Automobile.h are kept; GetCompIndex is declared there
//   but deliberately not defined here.

VALIDATE_SIZE(CBouncingPanel, 0x20);
VALIDATE_OFFSET(CBouncingPanel, m_nComponentIndex, 0x0);
VALIDATE_OFFSET(CBouncingPanel, m_nBounceAxis, 0x2);
VALIDATE_OFFSET(CBouncingPanel, m_fBounceApplyMult, 0x4);
VALIDATE_OFFSET(CBouncingPanel, m_vecBounceAngle, 0x8);
VALIDATE_OFFSET(CBouncingPanel, m_vecBounceTurnSpeed, 0x14);
