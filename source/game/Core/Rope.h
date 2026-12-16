#pragma once

#include "Ropes.h" // CRope layout + method declarations (pinned)

// CRope — original in Core/Ropes.cpp (DWARF decl Core/Ropes.h:27,
// size 0x340). The layout and the 8 method declarations live in
// Ropes.h (written with the CRopes batch) and are reused/pinned
// here, not redefined. All 8 ledger CRope symbols are
// reimplemented in Rope.cpp from the arm64 disassembly + DWARF
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11): Update 0x4F7D1C, Render 0x4F93B8,
// Remove 0x4F9644, CreateHookObjectForRope 0x4F9BA8,
// UpdateWeightInRope 0x4F9C9C, DoControlsApply 0x4FA35C,
// ReleasePickedUpObject 0x4FA3CC, PickUpObject 0x4FA508.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI in Rope.cpp.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - tests/test_ropes.cpp strong-stubs CRope::Update/Render/
//   CreateHookObjectForRope; those stubs must become weak now
//   that Rope.cpp defines them (its header note says so).
// - Vehicles/Heli.h and Vehicles/Vehicle.cpp carry minimal
//   CRope/CRopes declarations (see Ropes.h note).

VALIDATE_SIZE(CRope, 0x340);
VALIDATE_OFFSET(CRope, aCoors, 0x000);
VALIDATE_OFFSET(CRope, aSpeeds, 0x180);
VALIDATE_OFFSET(CRope, ID, 0x300);
VALIDATE_OFFSET(CRope, GroundHeight, 0x308);
VALIDATE_OFFSET(CRope, m_RopeLength, 0x30C);
VALIDATE_OFFSET(CRope, m_SegmentLength, 0x310);
VALIDATE_OFFSET(CRope, pConnectedTo, 0x318);
VALIDATE_OFFSET(CRope, m_pWinchHookObject, 0x320);
VALIDATE_OFFSET(CRope, m_pWinchCarriedObject, 0x328);
VALIDATE_OFFSET(CRope, m_fWinchHeight, 0x330);
VALIDATE_OFFSET(CRope, TimeToBeKeptAliveTill, 0x334);
VALIDATE_OFFSET(CRope, FixedAtNode, 0x338);
VALIDATE_OFFSET(CRope, RopeType, 0x339);
VALIDATE_OFFSET(CRope, m_WinchDisabled, 0x33A);
// Flag byte 0x33B bitfields cannot VALIDATE_OFFSET; bit order
// (bUpdatedThisFrame/bWeightInRope/bSitOnGround = bits 0/1/2)
// is TERAMATI in Ropes.h and re-confirmed by every test in
// Update (tbnz/tbz #0/#2 on [this+0x33B]).
