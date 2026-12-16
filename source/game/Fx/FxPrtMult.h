#pragma once

#include "../../core/Types.h"

// FxPrtMult_c — canonical owner (original decl
// Effects/fxUtils.h:119, bodies Effects/fxUtils.cpp).
// All 5 ledger FxPrtMult_c rows (default ctor C1/C2 alias,
// 7-float ctor C1/C2 alias, SetUp) are reimplemented in
// FxPrtMult.cpp from the arm64 disassembly at
// 0x440748..0x44078C of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF fxUtils.h:119-136): size 0x1C, no
// vtable, no base; seven public floats m_red 0x00, m_green
// 0x04, m_blue 0x08, m_alpha 0x0C, m_size 0x10, m_rot 0x14,
// m_life 0x18. Methods: FxPrtMult_c() (:123),
// FxPrtMult_c(float x7) (:124), SetUp(float x7) (:136).
// DWARF formal parameters carry no names; the parameter
// names below follow the member order the disassembly
// stores them in (INFERENSI for the names only).
//
// QUIRKS preserved (TERAMATI):
// - The default ctor sets ALL seven multipliers to 1.0f
//   (0x3F800000), including m_rot and m_life — identity
//   multipliers, not zeroes.
// - The 7-float ctor and SetUp are byte-identical bodies
//   (0x440764 / 0x440778): plain stores of the arguments in
//   member order, no clamping, scaling or validation.
//   Negative, zero, NaN and infinite values pass through.
// - No destructor symbol exists in the original; the
//   implicit trivial dtor here matches that. The class is
//   trivially copyable, so copies/assignments are plain
//   0x1C-byte copies as in the original (INFERENSI: no
//   copy ctor/assignment symbol in the ledger).
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/Fx.h, Fx/FxEmitter.h and Fx/FxEmitter_c.h
// each define their own FxPrtMult_c stand-in with the same
// layout but WITHOUT the SetUp declaration, so none of them
// can serve as the canonical header for this class without
// editing those files; Vehicles/Automobile.h defines a
// stand-in with SetUp but a wrong size (uint8 m_pad[0x20],
// real size 0x1C) and Objects/ProcObjects.cpp defines a
// local copy. This header is the canonical owner; replace
// those stand-ins with an include of this file at
// integration.

class FxPrtMult_c {
public:
    float m_red;   // 0x00
    float m_green; // 0x04
    float m_blue;  // 0x08
    float m_alpha; // 0x0C
    float m_size;  // 0x10
    float m_rot;   // 0x14
    float m_life;  // 0x18

    FxPrtMult_c(); // 0x440748 (C1/C2): all seven = 1.0f
    FxPrtMult_c(float red, float green, float blue, float alpha,
                float size, float rot, float life); // 0x440764 (C1/C2)

    // 0x440778: same plain stores as the 7-float ctor.
    void SetUp(float red, float green, float blue, float alpha,
               float size, float rot, float life);
};
VALIDATE_SIZE(FxPrtMult_c, 0x1C);
VALIDATE_OFFSET(FxPrtMult_c, m_red, 0x0);
VALIDATE_OFFSET(FxPrtMult_c, m_green, 0x4);
VALIDATE_OFFSET(FxPrtMult_c, m_blue, 0x8);
VALIDATE_OFFSET(FxPrtMult_c, m_alpha, 0xC);
VALIDATE_OFFSET(FxPrtMult_c, m_size, 0x10);
VALIDATE_OFFSET(FxPrtMult_c, m_rot, 0x14);
VALIDATE_OFFSET(FxPrtMult_c, m_life, 0x18);
