#pragma once

#include "../../core/Types.h"

// CPCKeyboard — original Core/PS2Keyboard.h:367 (DWARF
// byte_size 0x01), definitions Core/ps2keyboard.cpp,
// reimplemented from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). All 4 ledger CPCKeyboard
// functions: GetKeyJustDown 0x4F27D0 (ps2keyboard.cpp:958),
// GetKeyDown 0x4F27D8 (:1017), GetCurrentKeyPressed
// 0x4F27E0 (:1058), KeyToAscii 0x4F27E8 (:1080). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly/nm of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, sole DWARF definition of the class):
// one public uint8 member at 0x00, no vtable (no virtuals
// declared), no padding. Every method is non-static (DWARF
// artificial this formal) and public. Formal parameters
// carry no names in DWARF, so none are invented here.
//
// Quirk kept (TERAMATI): the PS2/PC keyboard is compiled
// out in this build — each of the four bodies is exactly
// `mov w0, wzr; ret` (8 bytes): always returns 0/false,
// ignores this and every argument, and never writes
// through the char* out-parameter. CurrentKeyboardMode is
// never read or written by any of them.
//
// Declared in DWARF but with no symbol/storage in the
// locked build (TERAMATI, absent from nm; not in the
// ledger): GetKeyJustUp (PS2Keyboard.h:414), GetKeyUp
// (:415) and the static ms_bDebugOn (:421). They are
// declared only below, not defined in PCKeyboard.cpp, so
// referencing them fails to link exactly as in the
// original. Why they were dropped (unused/optimised out
// vs never defined) is BELUM TERBUKTI.

// bool8 (Core/dma.h:154) and u_char (Core/PS2Keyboard.h:225),
// both DWARF typedefs of unsigned char. No lightweight repo
// header defines them yet (bool8 copies live in heavier
// headers); alias redeclaration to the same type is legal
// if this header is ever included next to one of those.
using bool8 = uint8;
using u_char = uint8;

class CPCKeyboard {
public:
    // 0x4F27E8 (ps2keyboard.cpp:1080, decl PS2Keyboard.h:410):
    // always 0, arguments ignored.
    u_char KeyToAscii(u_char, int, int);
    // 0x4F27D0 (ps2keyboard.cpp:958, decl :412):
    // always false, char* never written.
    bool8 GetKeyJustDown(uint16, uint8, char*);
    // 0x4F27D8 (ps2keyboard.cpp:1017, decl :413):
    // always false, char* never written.
    bool8 GetKeyDown(uint16, uint8, char*);
    // Declared only (:414), no symbol in the locked build.
    bool8 GetKeyJustUp(uint16, uint8, char*);
    // Declared only (:415), no symbol in the locked build.
    bool8 GetKeyUp(uint16, uint8, char*);
    // 0x4F27E0 (ps2keyboard.cpp:1058, decl :418):
    // always 0, argument ignored.
    u_char GetCurrentKeyPressed(uint8);

    uint8 CurrentKeyboardMode; // 0x00 (PS2Keyboard.h:420)
    // Declared only (:421), no storage in the locked build.
    static bool8 ms_bDebugOn;
};

VALIDATE_SIZE(CPCKeyboard, 0x01);
VALIDATE_OFFSET(CPCKeyboard, CurrentKeyboardMode, 0x00);
