#include "RGBA.h"

// CRGBA — see RGBA.h. Body from the arm64 disassembly of
// the locked target. Status: reversed, NOT verified on
// device.
//
// 0x6C5998 (C1 and C2 share the address, 20 bytes,
// TERAMATI):
//   strb w1, [x0]       ; r = arg1
//   strb w2, [x0, #0x1] ; g = arg2
//   strb w3, [x0, #0x2] ; b = arg3
//   strb w4, [x0, #0x3] ; a = arg4
//   ret
// Four byte stores in member order, nothing else: no
// clamping, no alpha defaulting, no other field touched
// (the class is exactly these 4 bytes, DWARF byte_size 4).
// Arguments are uint8 ('h' in the mangling), not bool.
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
