#pragma once

#include "RwImage.h"  // RwImage / RwRGBA / RwError / RwBool
                      // (canonical, DWARF layout)
#include "RwRaster.h" // RwRaster / RwRasterLock / RwRasterUnlock /
                      // RwRasterUnlockPalette (canonical)

// BaConvGl — original RWMBR/SDK/driver/mbr/baconvgl.cpp.
// All 5 ledger symbols of that TU (0x23D72C..0x23E9A0) are
// reimplemented in BaConvGl.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. Note: the local
// samptest copy examined hashes ab39a4ce...3355 (49,783,136
// bytes vs locked 49,784,160); all 5 symbols sit at exactly
// the ledger addresses/sizes there, so the bodies read are
// the ledger bodies (TERAMATI), but the hash mismatch itself
// is BELUM TERBUKTI explained — coordinator to confirm.
//
// These are the engine conversion callbacks (TERAMATI call
// sites in RwImRaster.cpp / RwImage.cpp): +0x90 rgbaToPixel,
// +0x98 rgbaSetFromPixel, +0xB0 imageSetFromRaster, +0xB8
// rasterSetFromImage, +0xC8 imageFindRasterFormat. Hence the
// void*/void*/int32 signatures (mangled PvS_i); the semantic
// types are in the per-function notes below. The trailing
// int32 of the two Set functions is ignored (TERAMATI: never
// read). All five return RwBool 1/0 (TERAMATI).
//
// Layouts reused, not redefined: RwImage (0x28: flags 0x00,
// width 0x04, height 0x08, depth 0x0C, stride 0x10,
// cpPixels 0x18, palette 0x20) and RwRGBA (r/g/b/a) from
// RwTexture.h via RwImage.h; RwRaster (0x48: parent 0x00,
// cpPixels 0x08, palette 0x10, width 0x18, height 0x1C,
// depth 0x20, stride 0x24) from Sprite2d.h via RwRaster.h.
// RwRaster fields past its pad are reached by byte offset in
// the .cpp: cType +0x2C, cFormat +0x2E, privateFlags +0x40
// (uint16; all TERAMATI DWARF members, see RwRaster.h).
// cFormat is the raster format >> 8: low nibble 5 = 8888,
// 6 = 888, bit 0x20 = PAL8, bit 0x40 = PAL4 (values
// TERAMATI; enumerator spellings INFERENSI).
VALIDATE_OFFSET(RwImage, height, 0x8);
VALIDATE_OFFSET(RwImage, stride, 0x10);
VALIDATE_OFFSET(RwRaster, cpPixels, 0x8);
VALIDATE_OFFSET(RwRaster, palette, 0x10);
VALIDATE_OFFSET(RwRaster, depth, 0x20);
VALIDATE_OFFSET(RwRaster, stride, 0x24);

// Quirks preserved (TERAMATI, details in BaConvGl.cpp):
// - ImageSetRaster copies raster -> image (it backs
//   RwImageSetFromRaster). It locks the raster (mode 2) only
//   when privateFlags bit 1 was clear, but calls
//   RwRasterUnlockPalette for every paletted format even
//   though it never locked the palette. Unsupported image
//   depth / raster format sets error 0x80000008 / 0x8000000D
//   yet still returns 1 (after the unlocks).
// - RasterSetImage copies image -> raster, locking with mode
//   5 only when privateFlags bit 2 was clear (different bit
//   and mode from ImageSetRaster). A paletted raster whose
//   image depth does not match (4/8) is quantized through
//   rwPalQuant; on an unsupported format there the error
//   path returns 0 without _rwPalQuantTerm. The direct
//   paletted path memcpy's width*height index bytes ignoring
//   both strides and the raster size.
// - Neither Set function null-checks image/raster/pixels/
//   palette; RasterSetImage never checks the image fits the
//   raster. Depth-4 index rows are copied/expanded as whole
//   bytes, never packed nibbles.
// - RGBToPixel/PixelToRGB accept format & 0xF00 in
//   {0, 0x500, 0x600} (pal/mip bits ignored); anything else
//   sets error 0x8000000D and returns 0 with *out untouched.
//   PixelToRGB dereferences the input pixel before that
//   check. The 888 forms force alpha 0xFF.
// - ImageFindRasterFormat mutates raster width/height/depth
//   before _rwOpenGLGetRasterFormat validates, clamps only
//   cType 0/4 to the max texture size, floor-powers-of-two
//   only cType 4 (a 0 dimension becomes 0x80000000, a
//   negative one never terminates, as in the original), and
//   picks 888 vs 8888 by scanning alpha; cType 1/2 return 1
//   untouched past GetRasterFormat, cType 3/5/6/7 error
//   0x8000000D / return 0.
//
// BELUM TERBUKTI: parameter names (DWARF carries none for
// these optimised bodies; names follow the engine call
// sites, INFERENSI) and the hash note above.

// ---- baconvgl.cpp API (addresses TERAMATI) ------------------
// image = RwImage*, raster = RwRaster*. 0 when the image has
// no pixels or is smaller than the raster, when a non-paletted
// raster meets image depth != 32, when PAL8 meets depth < 8,
// or when the raster lock fails; else 1 (even on the error
// paths above). :79
RwBool _rwOpenGLImageSetRaster(void* image, void* raster,
                               int32 numIn); // 0x23D72C
// raster = RwRaster*, image = RwImage*. 0 on lock failure or
// unsupported format (error 0x8000000D); else 1. :768
RwBool _rwOpenGLRasterSetImage(void* raster, void* image,
                               int32 numIn); // 0x23E0AC
// out = uint32* pixel, in = RwRGBA*. 8888/0: byte-swapped
// RGBA; 888: r<<24|g<<16|b<<8|0xFF. :903
RwBool _rwOpenGLRGBToPixel(void* out, void* in,
                           int32 format); // 0x23E684
// out = RwRGBA*, in = uint32* pixel. Inverse of the above;
// 888 forces a = 0xFF. :951
RwBool _rwOpenGLPixelToRGB(void* out, void* in,
                           int32 format); // 0x23E708
// raster = RwRaster* out, image = RwImage*, type = create
// flags. Fills width/height/depth/cType/cFormat as noted
// above; 1 on success, 0 on GetRasterFormat failure or
// unsupported cType. :1120
RwBool _rwOpenGLImageFindRasterFormat(void* raster, void* image,
                                      int32 type); // 0x23E7A0
