#pragma once

#include "Pad.h" // CKeyboardState (canonical layout)

// CKeyboardState — Core/Pad.cpp in the original (DWARF
// Pad.h:137, byte_size 0x270, no vtable; Clear decl Pad.h:192).
// The single ledger symbol is reimplemented in
// KeyboardState.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting): Clear 0x4DABD0 (88 bytes).
// Status: reversed, NOT yet verified on device (verified only
// after Farhan's real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): the canonical definition already
// lives in Pad.h and is reused here, not redefined —
// int16 kFunc[12] at 0x000, int16 kAscii[256] at 0x018, then
// 44 named int16 keys at 0x218..0x26E (kESC .. kNUMPAD_ENTER
// at 0x23C .. kWINDOW_RIGHT_CLICK_KEY at 0x26E); no padding,
// size 0x270. Pad.h declares no methods and C++ cannot reopen
// the class, so Clear is declared below as a free function
// with an explicit `self` and an asm label carrying the exact
// original mangled name (same pattern as
// MouseControllerState.h / KeyArray.h). Clear returns void
// (no DWARF type).
//
// CONFLICT/integration note for the coordinator (outside this
// worker's 3 files): when Pad.h is deduped, move this
// declaration into CKeyboardState as a member (dropping
// `self`/asm label) and adjust the definition/callers; the
// body does not change. CMakeLists.txt also needs
// KeyboardState.cpp + the test added.
//
// Quirk retained (TERAMATI, detail in the .cpp): Clear()
// zeroes every byte of the object EXCEPT kNUMPAD_ENTER at
// 0x23C..0x23D, which keeps its old value.

VALIDATE_SIZE(CKeyboardState, 0x270);
VALIDATE_OFFSET(CKeyboardState, kFunc, 0x000);
VALIDATE_OFFSET(CKeyboardState, kAscii, 0x018);
VALIDATE_OFFSET(CKeyboardState, kESC, 0x218);
VALIDATE_OFFSET(CKeyboardState, kNUMPAD_PLUS, 0x23A);
VALIDATE_OFFSET(CKeyboardState, kNUMPAD_ENTER, 0x23C);
VALIDATE_OFFSET(CKeyboardState, kNUMPAD_DOT, 0x23E);
VALIDATE_OFFSET(CKeyboardState, kWINDOW_RIGHT_CLICK_KEY, 0x26E);

// 0x4DABD0, void CKeyboardState::Clear()
void CKeyboardState_Clear(CKeyboardState* self)
    asm("_ZN14CKeyboardState5ClearEv");
