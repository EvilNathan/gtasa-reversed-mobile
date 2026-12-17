#pragma once

#include "RwImage.h" // RwImage / RwRGBA (canonical, DWARF layout)

// RwImage resampling — original in RWMBR/SDK/src/baresamp.cpp.
// All 3 ledger symbols of that TU (0x273110..0x273754) are
// reimplemented in RwResample.cpp from the arm64 disassembly of
// the locked target (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (DWARF /
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// RwImage comes from RwTexture.h via RwImage.h; do not redefine
// it here. Integration conflicts (do not edit those files):
// - RwTexture.cpp / RpMatFx.cpp / RwImRaster.cpp declare the two
//   functions below as externals with matching signatures; the
//   definitions here win.
// - PostEffects.h also defines RwRGBAReal (same DWARF layout);
//   including both headers is a redefinition until deduped.
// - tests/collision_stubs.cpp weak-stubs both functions; the
//   strong definitions here win.
//
// Coordinates are 16.16 fixed point (TERAMATI: arithmetic >>16
// for the integer part, weights scaled by 2^-16). The sampled
// span is [start, start+step-1] in both axes — the -1 quirk is
// preserved (TERAMATI), so a 1:1 resample still averages a span
// just under one pixel wide/tall. Channel values are normalised
// by 1/255 inside the span sampler and scaled back by 255 with
// +0.5 rounding on store, with NO clamping: the truncated int
// is stored as a byte, wrapping modulo 256 (TERAMATI).

// RwRGBAReal (plcore/bacolor.h:47, size 0x10, DWARF TERAMATI).
struct RwRGBAReal {
    float red;   // 0x00
    float green; // 0x04
    float blue;  // 0x08
    float alpha; // 0x0C
};
VALIDATE_SIZE(RwRGBAReal, 0x10);
VALIDATE_OFFSET(RwRGBAReal, green, 0x4);
VALIDATE_OFFSET(RwRGBAReal, blue, 0x8);
VALIDATE_OFFSET(RwRGBAReal, alpha, 0xC);

// ---- baresamp.cpp API (addresses TERAMATI) -----------------------
// dst->flags |= src->flags & 2 happens before the dst->height < 1
// early-out (quirk). dst->width < 1 skips every row's pixels but
// the row loop still runs dst->height times. Returns dst.
// File-local helper ImageResampleGetSpan 0x273528 (internal
// linkage, TERAMATI) is static in RwResample.cpp.
RwImage* RwImageResample(RwImage* dst, const RwImage* src); // 0x273110
// Creates a 32bpp image of width x height. A non-32bpp source is
// first copied into a temporary 32bpp image of the source size
// (RwImageCopy), resampled from there, and the temporary freed.
// Any allocation failure frees whatever was created and returns
// nullptr (TERAMATI).
RwImage* RwImageCreateResample(const RwImage* image, int32 width,
                               int32 height); // 0x27343C
