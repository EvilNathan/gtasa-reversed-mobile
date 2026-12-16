#pragma once

// CSpecialPlateHandler — original Vehicles/cargen.cpp (DWARF
// decl Vehicles/cargen.h:39, byte_size 0xF4). All 4 ledger
// symbols reimplemented in SpecialPlateHandler.cpp from the
// arm64 disassembly of the locked target build (SHA-256
// 12527bfd...c6af11): Init 0x68F268, Find 0x68F2EC,
// Add 0x68F490, Remove 0x68F4E0.
// Status: reversed, NOT verified on device.
// Claims are TERAMATI unless marked otherwise.
//
// The class + TSpecialPlate layout are already defined
// canonically in TheCarGenerators.h (m_aSpecialPlates[15]
// TSpecialPlate{int32 generatorIndex; char plateText[12]}
// at 0x00, int32 m_nSpecialPlates at 0xF0; DWARF member
// names/offsets TERAMATI, TSpecialPlate field names
// INFERENSI) and reused here, not redefined. Integrator may
// dedupe by moving that definition into this header and
// including it from TheCarGenerators.h; until then including
// both headers is safe (this one includes the other).
//
// Semantics/quirk summary (TERAMATI, see .cpp): Find scans
// all 15 slots whenever m_nSpecialPlates != 0 (even negative
// or smaller than the match position); Add is a no-op only
// at exactly 15; Remove takes a slot index (Find's return),
// not a generator index, with no upper-bound check.
#include "TheCarGenerators.h"

VALIDATE_SIZE(CSpecialPlateHandler, 0xF4);
VALIDATE_OFFSET(CSpecialPlateHandler, m_aSpecialPlates, 0x00);
VALIDATE_OFFSET(CSpecialPlateHandler, m_nSpecialPlates, 0xF0);
VALIDATE_SIZE(TSpecialPlate, 0x10);
VALIDATE_OFFSET(TSpecialPlate, generatorIndex, 0x00);
VALIDATE_OFFSET(TSpecialPlate, plateText, 0x04);
