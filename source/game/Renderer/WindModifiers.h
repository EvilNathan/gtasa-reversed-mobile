#pragma once

#include "../Core/Vector.h"

// CWindModifier + CWindModifiers — original in
// Renderer/windmodifiers.cpp (DWARF decl windmodifiers.h:19 /
// :31; CWindModifier size 0x14, CWindModifiers size 0x01,
// all-static). Both ledger CWindModifiers functions
// reimplemented in WindModifiers.cpp from the arm64
// disassembly of the locked target at 0x6F2FB8..0x6F31C0.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Entity.cpp and Vehicles/Heli.h each declare a local
//   stub CWindModifiers (Entity.cpp's FindWindModifier even
//   as void; the real return type is bool, DWARF + w0 in the
//   disassembly). This header is canonical; Game.cpp reaches
//   Number through an asm-label external.
// - DWARF also declares Update() (windmodifiers.h:37), but
//   the locked binary has no _ZN14CWindModifiers6UpdateEv
//   symbol and the ledger has no row for it (TERAMATI), so
//   it is declared here without a body; what it did (likely
//   inlined, INFERENSI) is BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
// - RegisterOne rejects only Number > 15 (so 16 entries max)
//   and camera distance >= 200.0f; Type/Multiplier are
//   stored unchecked, Number is incremented before the
//   entry stores, and there is no lower-bound check on
//   Number. A NaN distance is not >= 200.0f, so it
//   registers.
// - FindWindModifier considers only Type == HELI entries,
//   gates on |(coors.z + 15.0f) - Coors.z| < 40.0f and 3D
//   distance < 50.0f, and the LAST matching entry wins
//   (the x/y results are overwritten, never summed).
//   Coincident coors give distance 0 and NaN results that
//   are still added to the outputs. rand() is called
//   exactly once, only when something matched; the outputs
//   are added to, and left untouched on a miss.

class CWindModifier {
public:
    // windmodifiers.h:22, unnamed enum in DWARF (TERAMATI).
    enum {
        EMPTY = 0,
        HELI = 1,
    };

    CVector Coors;    // 0x00
    int32 Type;       // 0x0C
    float Multiplier; // 0x10
};

VALIDATE_SIZE(CWindModifier, 0x14);
VALIDATE_OFFSET(CWindModifier, Coors, 0x0);
VALIDATE_OFFSET(CWindModifier, Type, 0xC);
VALIDATE_OFFSET(CWindModifier, Multiplier, 0x10);

class CWindModifiers {
public:
    // Statics (addresses TERAMATI via nm; Array spans
    // 0xD217FC..0xD2193C, exactly 16 * 0x14).
    static int32 Number;            // 0xD217F8
    static CWindModifier Array[16]; // 0xD217FC

    static void Update(); // windmodifiers.h:37, no symbol (above)
    // Param names INFERENSI (DWARF decl has none).
    static void RegisterOne(CVector coors, int32 type,
                            float multiplier); // 0x6F2FB8
    static bool FindWindModifier(CVector coors, float* pX,
                                 float* pY); // 0x6F304C
};

VALIDATE_SIZE(CWindModifiers, 0x1);
