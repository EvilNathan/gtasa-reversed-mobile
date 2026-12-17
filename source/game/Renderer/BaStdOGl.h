#pragma once

#include "../../core/Types.h" // int32 / VALIDATE_* (canonical)
#include "RwTexture.h"        // RwBool (canonical, = int32)

// BaStdOGl — original RWMBR/SDK/driver/mbr/bastdogl.cpp.
// Both ledger symbols of that TU (0x242CCC..0x242D7C) are
// reimplemented in BaStdOGl.cpp from the arm64 disassembly /
// DWARF / relocations of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI. Note: the local
// samptest copy examined hashes ab39a4ce...3355 (49,783,136
// bytes vs locked 49,784,160); both symbols and the
// StandardFuncs table sit at exactly the ledger addresses /
// sizes there, so the bodies read are the ledger bodies
// (TERAMATI), but the hash mismatch itself is BELUM TERBUKTI
// explained — coordinator to confirm.
//
// Layouts (DWARF TERAMATI): RwStandardFunc is
// RwBool (*)(void*, void*, RwInt32) (plcore/badevice.h:147);
// RwStandard is { RwInt32 nStandard @0x00, RwStandardFunc
// fpStandard @0x08 }, size 0x10 (driver/common/barwtyp.h:
// 70-73). The file-static table StandardFuncs
// (_ZL13StandardFuncs, 0x821F20, bastdogl.cpp:23) is
// RwStandard[27] (0x1B0 bytes); its (nStandard, fpStandard)
// pairs in table order, from .data.rel.ro + R_AARCH64_ABS64
// relocations, are:
//   1 CameraBeginUpdate    10 CameraEndUpdate
//   21 CameraClear         20 RasterShowRaster
//   2 RGBToPixel           3 PixelToRGB
//   7 RasterSetImage       6 ImageSetRaster
//   5 RasterDestroy        4 RasterCreate
//   9 ImageFindRasterFormat 8 TextureSetRaster
//   15 RasterLock          16 RasterUnlock
//   23 RasterLockPalette   24 RasterUnlockPalette
//   14 RasterClear         13 RasterClearRect
//   17 RasterRender        18 RasterRenderScaled
//   19 RasterRenderFast    11 SetRasterContext
//   12 RasterSubRaster     25 NativeTextureGetSize
//   27 NativeTextureWrite  26 NativeTextureRead
//   28 RasterGetMipLevels
// (all _rwOpenGL-prefixed; full names/addresses in the .cpp).
// No entry has nStandard 0 or 22, and none repeats, so with
// the usual numStandards = 29 (RwGlobals::stdFunc[29],
// RwDevice.h; caller RwDevice.cpp fpSystem request 11)
// slots 0 and 22 keep OpenGLNullStandard. The symbolic
// rwSTANDARD* names for the indices are BELUM TERBUKTI and
// deliberately not invented here.
//
// Quirks preserved (TERAMATI, details in BaStdOGl.cpp):
// - Every slot in [0, numStandards) is first filled with
//   OpenGLNullStandard, then table entries with
//   0 <= nStandard < numStandards overwrite their slot, in
//   table order (a repeated index would be last-wins; the
//   real table has none).
// - numStandards <= 0 writes nothing at all — not even via
//   the table loop — so a null standards pointer is safe
//   then. There is no upper clamp: numStandards > 29 fills
//   past stdFunc[29] with OpenGLNullStandard.
// - OpenGLNullStandard ignores all arguments, returns 0.
// - Return types are DWARF (void / RwBool); parameter names
//   are INFERENSI (DWARF carries none for these bodies),
//   following the BaWinEs2.cpp call site.
//
// Integration note: OpenGLNullStandard is file-static in
// the target (_ZL18OpenGLNullStandardPvS_i, 0x242D74); it
// is declared here with that asm label and external binding
// so the host test can reach it. The symbol name is exact;
// only the binding differs (T vs t). BaWinEs2.cpp already
// declares _rwOpenGLSetStandards locally with the identical
// mangled type; that declaration should become an include
// of this header at integration.

using RwStandardFunc = RwBool (*)(void* out, void* in,
                                  int32 numIn);

// RwStandard (barwtyp.h:70, size 0x10, DWARF members).
struct RwStandard {
    int32 nStandard;          // 0x00 RwInt32
    RwStandardFunc fpStandard; // 0x08
};
VALIDATE_SIZE(RwStandard, 0x10);
VALIDATE_OFFSET(RwStandard, nStandard, 0x00);
VALIDATE_OFFSET(RwStandard, fpStandard, 0x08);

// ---- bastdogl.cpp API (addresses TERAMATI) ----------------
// Fill standards[0..numStandards) with OpenGLNullStandard,
// then install the 27 StandardFuncs entries whose index is
// in range. decl :109, body :118-136.
void _rwOpenGLSetStandards(RwStandardFunc* standards,
                           int32 numStandards); // 0x242CCC
// Ignores everything, returns 0. decl :86, body :95.
RwBool OpenGLNullStandard(void* out, void* in, int32 numIn)
    asm("_ZL18OpenGLNullStandardPvS_i"); // 0x242D74
