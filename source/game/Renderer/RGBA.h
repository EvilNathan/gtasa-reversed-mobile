#pragma once

// CRGBA — original in Renderer/color.h:13 (DWARF), ctor
// defined in Renderer/color.cpp:8. The canonical class
// definition already lives in Sprite2d.h (size 0x4, members
// r/g/b/a at 0x0..0x3, ctor declared there); this header
// only re-exports it so color.cpp's TU has its own header
// without a second, drifting definition.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// arm64 target, sha256 12527bfd...) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Ledger (2 rows, same address — C1/C2 alias):
//   0x6C5998 _ZN5CRGBAC1Ehhhh
//   0x6C5998 _ZN5CRGBAC2Ehhhh
// No other CRGBA symbol exists in the locked binary
// (TERAMATI via nm): the default ctor (color.h:19, DWARF)
// and the dtor declared in Sprite2d.h have no out-of-line
// body here, so they are not defined in RGBA.cpp; their
// exact original bodies are BELUM TERBUKTI (presumably
// inlined in the original header, INFERENSI).

#include "Sprite2d.h"

// r (0x0) and a (0x3) offsets are already validated in
// Sprite2d.h; pin the two middle members here.
VALIDATE_OFFSET(CRGBA, g, 0x1);
VALIDATE_OFFSET(CRGBA, b, 0x2);
