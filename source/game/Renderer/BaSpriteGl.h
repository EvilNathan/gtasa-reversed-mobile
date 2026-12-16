#pragma once

#include "BaIntoGl.h" // _rwGlRasterExt / RasterExtOffset /
                      // RQTexture / RenderQueue (canonical)
#include "RwRaster.h" // RwRaster / RwRect / RwBool (canonical)

// BaSpriteGl — original RWMBR/SDK/driver/mbr/basprigl.cpp.
// All 8 ledger symbols of that TU (0x241DF8..0x242CCC) are
// reimplemented in BaSpriteGl.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// nm/.rodata of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// RwRaster fields past Sprite2d.h's pad are reached by byte
// offset in the .cpp (same pattern as BaIntoGl.cpp):
// nOffsetX +0x28, nOffsetY +0x2A, cType +0x2C, cFormat +0x2E,
// privateFlags +0x40 (all TERAMATI DWARF members; width
// +0x18, height +0x1C, stride +0x24, cpPixels +0x08 and
// parent +0x00 are in the canonical struct).
//
// The two file-static helpers have internal linkage in the
// original (mangled _ZL..., TERAMATI) and stay static in the
// .cpp: OpenGLRasterRenderFunc (basprigl.cpp:477) and
// OpenGLLockAndCopyRasters (:84). Their last two int params
// are named scaled / opaque here (INFERENSI from the call
// sites and bodies: scaled picks rect.w/h over raster w/h as
// the quad size; opaque queues rqEnableBlend 0 and skips
// rqBlendFunc). The wrappers pass opaque =
// (cFormat & 0xF) == 6, RenderFast forces opaque = 1.
//
// Quirks preserved (TERAMATI, details in BaSpriteGl.cpp):
// - CurrRasterTarget is dereferenced unchecked everywhere;
//   the parent walks have no cycle/null guard.
// - RenderFunc compares the CurrRasterTarget root's
//   width/height/nOffsets (unsigned) against
//   CurrRasterTarget itself; on any mismatch it resets the
//   GL viewport to (0,0,0,0) and disables GL_SCISSOR_TEST
//   after rendering, whatever path was taken.
// - The CPU copy path (LockAndCopy) ignores the rect
//   entirely and copies raster->stride bytes per row for
//   raster->height rows (unsigned count) into the target
//   root at the raster's nOffset.
// - A paletted raster (cFormat bits 0x60) in LockAndCopy
//   locks both palettes, then still fails the copy-format
//   check (the key (cFormat<<8)&0x6F00 & 0x7FFF keeps the
//   palette bits, so it never equals 0x500/0x600), copies
//   nothing and returns 0.
// - ClearRect's CPU fill is not clipped to the raster;
//   colour bytes land in memory as R,G,B(,A) with R the
//   most significant byte of the int.
// - ClearRect type 1 (depth) queues rqEnableDepthWrite 1
//   and clears GL_DEPTH_BUFFER_BIT, ignoring the colour;
//   type 3 and types > 5 return 0; GL types 1/2 return 0
//   when cpPixels is set; CPU types return 0 when the
//   cFormat palette bits (0x60) are set.
//
// BELUM TERBUKTI: the enumerator spellings for the cType /
// cFormat values (values TERAMATI), and the original param
// names of the two static helpers.

// TU global CurrRasterTarget (basprigl.cpp:53, RwRaster*,
// static symbol TERAMATI via nm at 0x8901B8) has internal
// linkage and lives in the .cpp; it is set only through
// _rwOpenGLSetRasterContext.

// ---- basprigl.cpp API (addresses TERAMATI) ------------------
// out = RwRaster*, in = RwRect*, numIn ignored (engine
// rasterRenderScaled slot shape, TERAMATI).
// RenderFunc(raster, rect, scaled=1,
//            opaque=(cFormat&0xF)==6).
RwBool _rwOpenGLRasterRenderScaled(void* out, void* in,
                                   int32 numIn); // 0x241DF8
// RenderFunc(raster, rect, scaled=0,
//            opaque=(cFormat&0xF)==6).
RwBool _rwOpenGLRasterRender(void* out, void* in,
                             int32 numIn);       // 0x2423C4
// RenderFunc(raster, rect, scaled=0, opaque=1); cFormat is
// not even read.
RwBool _rwOpenGLRasterRenderFast(void* out, void* in,
                                 int32 numIn);   // 0x2423DC
// out ignored, in = RwRect*, numIn = colour 0xRRGGBBAA
// (TERAMATI byte extraction). Clears CurrRasterTarget.
RwBool _rwOpenGLRasterClearRect(void* out, void* in,
                                int32 numIn);    // 0x2423E8
// Full-target rect {0,0,width,height} of CurrRasterTarget,
// forwards out/colour to _rwOpenGLRasterClearRect.
RwBool _rwOpenGLRasterClear(void* out, void* in,
                            int32 numIn);        // 0x242A5C
// CurrRasterTarget = (RwRaster*)in; always returns 1.
RwBool _rwOpenGLSetRasterContext(void* out, void* in,
                                 int32 numIn);   // 0x242A90
