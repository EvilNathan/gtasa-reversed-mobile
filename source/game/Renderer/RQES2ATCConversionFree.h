#pragma once

#include "../../core/Types.h"

// RQES2ATCConversionFree — the 4 free functions of the
// original RWMBR/SDK/rq/es2/RQES2ATCConversion.cpp
// (0x25FD80..0x260400). Reimplemented in
// RQES2ATCConversionFree.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly/relocations
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Behaviour (TERAMATI): DXT1/DXT3/DXT5 convert in place,
// DXT1A allocates a new 16-byte-per-block buffer with
// malloc (PLT 0x224150 -> GOT 0x843158 -> malloc) and
// returns it; the source is only read. Per colour block
// only color0 is rewritten, RGB565 -> RGB555 as
// ((color0 >> 1) & 0x7FE0) | (color0 & 0x1F) (green loses
// its low bit, top bit cleared); color1 is left as raw
// RGB565 (quirk kept). The four 2-bit indices of each
// index byte are remapped through the .rodata table at
// 0x70C098, {0, 3, 1, 2}, in the same positions.
// DXT3/DXT5 touch only the colour block at +8; the alpha
// block at +0 is untouched. DXT1A synthesises an explicit
// alpha block: all 0xFF when color1 < color0 (unsigned),
// otherwise one nibble per texel, 0x0 for index 3 and
// 0xF for every other index (so colour equality takes
// the per-index path).
//
// Quirks preserved (TERAMATI): block counts are
// truncating width/4 and height/4 (7 -> 1 block, not 2),
// with a zero quotient replaced by 1 (0..3 and -3..-1
// still convert one block) but negative quotients kept
// (-4 -> -1); the product is a wrapping int32. When the
// product is < 1 the in-place functions do nothing, but
// DXT1A has already called malloc(product * 16) with the
// sign-extended product and returns that allocation
// untouched. Two negative dimensions give a positive
// product and convert normally.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RQES2Texture.cpp declares these four functions in its
//   rqes2ext namespace with asm labels to the same mangled
//   names; this header is the canonical global declaration
//   (identical signatures, parameter names width/height/
//   data INFERENSI from that caller — DWARF parameter
//   entries are optimised out).
// - Struct names below are INFERENSI; their layouts are
//   TERAMATI from the load/store offsets. No DWARF struct
//   type for this TU was found (BELUM TERBUKTI that the
//   original used structs at all).

// Colour block shared by DXT1 (stride 8) and the second
// half of DXT3/DXT5/ATC-explicit-alpha blocks (stride 16).
struct ATCColorBlock {
    uint16 color0;     // 0x00, rewritten 565 -> 555
    uint16 color1;     // 0x02, left raw 565 (quirk)
    uint8 indices[4];  // 0x04, 2-bit indices, remapped
};
VALIDATE_SIZE(ATCColorBlock, 0x08);
VALIDATE_OFFSET(ATCColorBlock, color0, 0x00);
VALIDATE_OFFSET(ATCColorBlock, color1, 0x02);
VALIDATE_OFFSET(ATCColorBlock, indices, 0x04);

// DXT1A output block (also the DXT3/DXT5 input layout).
struct ATCExplicitAlphaBlock {
    uint8 alpha[8];        // 0x00, 4-bit alpha per texel
    ATCColorBlock colour;  // 0x08
};
VALIDATE_SIZE(ATCExplicitAlphaBlock, 0x10);
VALIDATE_OFFSET(ATCExplicitAlphaBlock, alpha, 0x00);
VALIDATE_OFFSET(ATCExplicitAlphaBlock, colour, 0x08);

// 0x25FD80, RQES2ATCConversion.cpp:102 (DWARF), void.
void ATCConvertFromDXT1(int32 width, int32 height, void* data);
// 0x25FECC, RQES2ATCConversion.cpp:115 (DWARF), void*;
// caller owns the malloc'd result.
void* ATCConvertFromDXT1A(int32 width, int32 height, void* data);
// 0x260168, RQES2ATCConversion.cpp:170 (DWARF), void.
void ATCConvertFromDXT3(int32 width, int32 height, void* data);
// 0x2602B4, RQES2ATCConversion.cpp:182 (DWARF), void.
void ATCConvertFromDXT5(int32 width, int32 height, void* data);
