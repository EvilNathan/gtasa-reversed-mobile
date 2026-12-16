#pragma once

#include "RwImage.h"  // RwImage / RwRGBA / RwError / RwBool /
                      // RwEngineInstance / RwIm2DVertex (canonical)
#include "RwRaster.h" // RwRaster / RwRasterCreate / RwRasterDestroy

// RtCharse -- original RWMBR/SDK/tool/charse/rtcharse.cpp, all
// 7 ledger symbols (0x28A9F8..0x28ADFC), reimplemented in
// RtCharse.cpp from the arm64 disassembly/DWARF of the locked
// target (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - RwImVertexIndex below duplicates Renderer/BaIm2dGl.h (same
//   uint16 alias); including both is a redefinition until deduped.
// - _rtgBuffer and RtCharsetBufferFlush belong to chrprint.cpp
//   (not yet reversed): the buffer is declared here, its
//   definition and the flush stay with that TU. RtCharse.cpp
//   only reads/writes the buffer fields below.

// RtCharset (rtcharse.h:68) is a plain RwRaster typedef.
using RtCharset = RwRaster;

// RtCharsetDesc (rtcharse.h:43, size 0x1C, DWARF members).
struct RtCharsetDesc {
    int32 width;           // 0x00
    int32 height;          // 0x04
    int32 width_internal;  // 0x08
    int32 height_internal; // 0x0C
    int32 count;           // 0x10
    int32 tilewidth;       // 0x14
    int32 tileheight;      // 0x18
};
VALIDATE_SIZE(RtCharsetDesc, 0x1C);
VALIDATE_OFFSET(RtCharsetDesc, width_internal, 0x8);
VALIDATE_OFFSET(RtCharsetDesc, count, 0x10);
VALIDATE_OFFSET(RtCharsetDesc, tileheight, 0x18);

// One glyph row byte; a glyph is RtGlyphRow[15] (RtAtariGlyph,
// chrprint.h:80), bits LSB-first (TERAMATI in SetColors).
using RtGlyphRow = uint8;
using RwImVertexIndex = uint16;

// RtCharsetBuffer (chrprint.h:13, size 0x28, DWARF members).
// The padding after initialised is never touched by this TU.
struct RtCharsetBuffer {
    RwBool initialised;        // 0x00
    uint8 pad04[4];            // 0x04
    RtCharset* charSet;        // 0x08
    uint32 numChars;           // 0x10
    uint8 pad14[4];            // 0x14
    RwIm2DVertex* vertices;    // 0x18
    RwImVertexIndex* indices;  // 0x20
};
VALIDATE_SIZE(RtCharsetBuffer, 0x28);
VALIDATE_OFFSET(RtCharsetBuffer, charSet, 0x8);
VALIDATE_OFFSET(RtCharsetBuffer, numChars, 0x10);
VALIDATE_OFFSET(RtCharsetBuffer, vertices, 0x18);
VALIDATE_OFFSET(RtCharsetBuffer, indices, 0x20);

// Plain (unmangled) symbol, chrprint.cpp:30, BSS 0x89B058.
extern RtCharsetBuffer _rtgBuffer;
// chrprint.cpp, not yet reversed (0x28A1B4).
void RtCharsetBufferFlush();

// 0x28A9F8. Fills *desc with {8, 14, 9, 15, 91, 14, 7},
// *rasSize = 128, returns the 91x15 Atari glyph table.
// No null checks (quirk: either pointer dereferences).
const RtGlyphRow* _rtCharsetAtariFontGet(RtCharsetDesc* desc,
                                         int32* rasSize);
// 0x28AA30. Either argument null: RwError{0, _rwerror(
// 0x80000016)} via RwErrorSet, returns nullptr. Otherwise
// fills *desc as above and returns charSet (desc contents do
// not depend on the raster at all).
RtCharset* RtCharsetGetDesc(RtCharset* charSet,
                            RtCharsetDesc* desc);
// 0x28AA94. Any argument null: same error, nullptr. Flushes
// the print buffer first when it is initialised for this
// charset, then renders the glyph table into a fresh 128x128
// depth-8 image (palette[0] = *backGround, palette[1] =
// *foreGround, 9x15 tiles, 14 per row) and uploads it with
// RwRasterSetFromImage (result ignored). Image create/alloc
// failure returns nullptr with no extra error; the image is
// destroyed on every path past creation.
RtCharset* RtCharsetSetColors(RtCharset* charSet,
                              const RwRGBA* foreGround,
                              const RwRGBA* backGround);
// 0x28AC08, void (DWARF). Null: same error, nothing else
// (w0 = 0, ignored by void callers). Otherwise flushes the
// buffer when it targets this charset, RwRasterDestroy
// (result ignored, w0 = 1 either way).
void RtCharsetDestroy(RtCharset* charSet);
// 0x28AC78. Either colour null: same error, nullptr.
// RwRasterCreate(128, 128, 0, 4); on SetColors failure the
// raster is flushed-if-targeted and destroyed, nullptr.
RtCharset* RtCharsetCreate(const RwRGBA* foreGround,
                           const RwRGBA* backGround);
// 0x28AD28, void (DWARF). Engine-free of vertices then
// indices unconditionally (nulls included), nulls both,
// initialised = 0. charSet/numChars are left stale (quirk).
void RtCharsetClose();
// 0x28AD7C. Engine-malloc vertices 0x1C000 then indices
// 0x3000. First failure: returns 0, buffer untouched.
// Second: frees vertices, nulls it, returns 0 (initialised
// untouched). Success: numChars = 0, charSet = nullptr,
// initialised = 1, returns 1. No already-open check: a
// second Open leaks the first pair (quirk).
RwBool RtCharsetOpen();
