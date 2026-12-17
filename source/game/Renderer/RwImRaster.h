#pragma once

#include "RwImage.h"  // RwImage / RwRGBA / RwBool / RwEngineInstance
                      // (canonical, DWARF layout)
#include "RwRaster.h" // RwRaster / RwRect + RwRasterCreate /
                      // RwRasterSubRaster / RwRasterDestroy

// Image<->raster free functions — original in
// RWMBR/SDK/src/baimras.cpp. All 6 ledger symbols of that TU
// (0x272568..0x2728CC) are reimplemented in RwImRaster.cpp from
// the arm64 disassembly of the locked target (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (ledger/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// RwImage/RwRGBA/RwRaster/RwRect are reused from the canonical
// headers above; do not redefine them here. RwRaster fields past
// Sprite2d.h's pad are reached by byte offset in the .cpp:
// cType +0x2C, cFormat +0x2E (TERAMATI DWARF members, see
// RwRaster.h). Integration conflicts (do not edit those files
// from here): several TUs declare the functions below as
// externals, some with int32/RwBool return instead of the
// pointer return (same mangling, return used as a boolean
// there); tests/collision_stubs.cpp weak-stubs
// RwRasterSetFromImage / RwImageFindRasterFormat /
// RwImageSetFromRaster — the strong definitions here win.
//
// Engine function pointers used by this TU, reached through
// RwEngineInstance (TERAMATI offsets, INFERENSI names):
// +0xB0 imageSetFromRaster, +0xB8 rasterSetFromImage,
// +0xC8 imageFindRasterFormat. All take a trailing 0 argument
// and return RwBool success (TERAMATI).

// Engine +0xB0(image, raster, 0); image on success, nullptr on
// failure.
RwImage* RwImageSetFromRaster(RwImage* image,
                              RwRaster* raster); // 0x272568
// Engine +0xB8(raster, image, 0); raster on success, nullptr
// on failure.
RwRaster* RwRasterSetFromImage(RwRaster* raster,
                               RwImage* image);  // 0x2725A4
// Engine +0xC8(&stackRaster, image, type). On success writes
// *flags = cType | (cFormat << 8) (cFlags +0x2D skipped,
// TERAMATI), then *width/*height/*depth from the stack raster,
// and returns image. On failure returns nullptr with all four
// out-params untouched.
RwImage* RwImageFindRasterFormat(RwImage* image, int32 type,
                                 int32* width, int32* height,
                                 int32* depth,
                                 int32* flags);  // 0x2725E0
// Sub-raster {x, y, 1, 1} of raster into a 1x1x32 image whose
// cpPixels is pointed straight at rgba, via engine +0xB0.
// Returns rgba on success; nullptr when the sub-raster or the
// image cannot be created (sub-raster destroyed either way).
// The engine result is ignored: rgba is returned even when
// +0xB0 fails (quirk, TERAMATI).
RwRGBA* RwRGBAGetRasterPixel(RwRGBA* rgba, RwRaster* raster,
                             int32 x, int32 y);  // 0x272680
// RwImageRead, then engine +0xC8(&stackRaster, image, 0) for
// the raster format; resamples the image when its size differs
// from the format size, creates the raster, engine +0xB8,
// destroys the image, returns the raster (nullptr when the
// image cannot be read or the raster cannot be created).
// Quirks (TERAMATI): when +0xC8 fails the create still runs
// with width/height/depth/flags never written by this
// function (incoming callee-saved register values; zeroes
// stand in for that uninitialised read here); a null
// resample result is not checked and is passed on to +0xB8
// and RwImageDestroy; the +0xB8 result is ignored.
RwRaster* RwRasterRead(const char* name);        // 0x27275C
// RwImageReadMaskedImage, raster created at the image size
// with depth/flags 0, engine +0xB8 (result ignored, quirk),
// image destroyed. nullptr when the image cannot be read or
// the raster cannot be created.
RwRaster* RwRasterReadMaskedRaster(
    const char* name, const char* maskName);     // 0x27285C
