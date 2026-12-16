#pragma once

#include "../../core/Types.h"

// CLines — original in Renderer/Lines.cpp (DWARF decl
// Renderer/Lines.h:21, size 0x01, all-static). All 3 ledger
// CLines symbols are reimplemented in Lines.cpp from the
// arm64 disassembly of the locked target (libGTASA.so
// SHA-256 12527bfd...): RenderLineNoClipping 0x6D2A10
// (Lines.h:24, Lines.cpp:27), RenderLineWithClipping
// 0x6D2A84 (Lines.h:25, Lines.cpp:55), ImmediateLine2D
// 0x6D2C48 (Lines.h:26, Lines.cpp:202). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (DWARF/
// disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. Parameter names are
// INFERENSI (DWARF carries no parameter names here); the
// types/order are TERAMATI from the mangled names.
//
// Quirks preserved (TERAMATI, details in Lines.cpp):
// - Both 3D paths byte-swap the colour words (rev /
//   reversed byte packing), so the stored vertex colour is
//   bswap(colour), with per-byte interpolation in the
//   clipping path.
// - RenderLineWithClipping splits into
//   trunc(min(dist / 2.5 + 1, 7)) segments; a NaN distance
//   yields 7 segments (fminnm drops the NaN operand), and
//   the transform/draw tail runs even when the segment
//   count is < 1 (unreachable for finite inputs, kept
//   structurally).
// - ImmediateLine2D restores only states 12 and 6 (to 0
//   and 1); state 8 is set to 1 again after the draw and
//   states 10/11/9/1 are left as set.
// - Vertex normal/uv (3D) and z/rhw/s/t (2D) fields are
//   never written; stale buffer contents show through.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - No other TU declares CLines yet (grep, TERAMATI);
//   tests/collision_stubs.cpp has no CLines stub. The
//   globals v / LinesVertexBuffer defined in Lines.cpp may
//   collide with future definitions of the same original
//   globals elsewhere; this TU is their original home
//   (Lines.cpp:200 for LinesVertexBuffer, DWARF).

class CLines {
public:
    static void RenderLineNoClipping(float x1, float y1, float z1,
                                     float x2, float y2, float z2,
                                     uint32 colour1,
                                     uint32 colour2); // 0x6D2A10
    static void RenderLineWithClipping(float x1, float y1, float z1,
                                       float x2, float y2, float z2,
                                       uint32 colour1,
                                       uint32 colour2); // 0x6D2A84
    static void ImmediateLine2D(int32 x1, int32 y1, int32 x2, int32 y2,
                                uint8 r1, uint8 g1, uint8 b1, uint8 a1,
                                uint8 r2, uint8 g2, uint8 b2,
                                uint8 a2); // 0x6D2C48
};

VALIDATE_SIZE(CLines, 0x1);
