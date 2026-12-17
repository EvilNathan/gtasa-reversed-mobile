#pragma once

#include "TexCreate.h" // RwRaster / RwTexture / _rwGlRasterExt /
                       // RasterExtOffset / RwStream (fwd) /
                       // RwStreamRead / RwBool (canonical);
                       // RwRasterCreate/Destroy/LockPalette/
                       // UnlockPalette via RwRaster.h,
                       // RwTextureCreate/SetName/SetMaskName
                       // via RwTexture.h
#include "DXTTextureSwizzler.h" // wrapped_glCompressedTexImage2D
                                // (RQTexture*& overload, canonical)

// XboxTex — original RWMBR/SDK/driver/mbr/xboxtex.cpp.
// All 4 ledger symbols of that TU (0x246F44..0x247E98) are
// reimplemented in XboxTex.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly/PLT+GOT relocations
// of the target build) unless marked INFERENSI /
// BELUM TERBUKTI. Note: the local samptest copy examined
// hashes ab39a4ce...3355 (49,783,136 bytes vs locked
// 49,784,160); all 4 symbols sit at exactly the ledger
// addresses/sizes there, so the bodies read are the ledger
// bodies (TERAMATI), but the hash mismatch itself is
// BELUM TERBUKTI explained — coordinator to confirm (same
// note as BaNativeTexGl.h / TexCreate.h neighbours).
//
// Layouts reused, not redefined: RwRaster (width 0x18,
// height 0x1C, stride 0x24, cFlags byte 0x2D reached by
// offset, size 0x48), RwTexture (filterAddressing 0x60,
// size 0x68), _rwGlRasterExt (tex 0x00, dxtFormat 0x18,
// cube 0x19, alpha 0x1A, size 0x28). The two _rwXb* structs
// below are this TU's own (xboxtex.cpp:26-47, DWARF members
// TERAMATI). RwStreamSkip is declared in the .cpp with the
// same signature as RwStreamFree.h (that header cannot be
// included next to TexCreate.h — RwRGBA/RwLLLink
// redefinitions, TERAMATI by compile probe).
//
// Integration conflicts (do not edit those files from here):
// - BaNativeTexGl.cpp declares _rwOpenGLNativeTextureReadXBOX
//   locally (same signature); the definition here is that
//   symbol. tests/test_ba_native_tex_gl.cpp stubs it weak —
//   the strong definition here wins.
// - tests/collision_stubs.cpp may weak-stub functions here;
//   the strong definitions in XboxTex.cpp win.
//
// Quirks preserved (TERAMATI, details in XboxTex.cpp):
// - GetMipSize never reads its format argument; the
//   dxtFormat != 0 branch never touches the raster and
//   clamps each dimension up to 4 (not to a multiple of 4),
//   halving only for dxtFormat == 1. dxtFormat == 0 returns
//   raster->stride * height.
// - CreateUncompressedImage returns a 0xFF-filled image
//   when width or height is not a multiple of 4, and a
//   zeroed image for any dxtFormat other than 1/3/5. No
//   malloc-failure check. The DXT5 alpha table divides by
//   7 in BOTH branches, so the alpha0 <= alpha1 entries
//   (coefficients summing to 5) come out scaled by 5/7.
//   DXT3 alpha is nibble << 4 (no replication, max 0xF0).
//   hasAlpha only reaches the DXT1 path (doColorCompare).
// - DecodeDXTColorBlock (weak in the original) ORs the
//   colour table into the existing pixels, so the caller
//   presets alpha. Its 1-bit-alpha path triggers on the
//   EXPANDED colourTable[0] <= colourTable[1] (not the raw
//   565 compare) and only when doColorCompare; index-3
//   pixels then get alpha 0 but still the averaged colour
//   ORed in. The 4-colour interpolation's green/blue parts
//   are shifted one bit low (half strength) while red is
//   exact; the averaged entry is exact.
// - _rwOpenGLNativeTextureReadXBOX presets nativeTexture.id
//   to 5 and never checks or reads it (the caller already
//   consumed the id). dxtFormat is remapped: 0xC -> 1,
//   0xF -> 5 when format == 0x8500 else 3, any other value
//   >= 2 -> 5 (so a stored 3 becomes 5), 0/1 unchanged.
//   The cube flag adds 0x80 to the RwRasterCreate flags and
//   then clears raster cFlags bit 7 with NO null check
//   (the non-cube path does check). rasExt alpha/cube are
//   the low bytes of the streamed uint16s, while the
//   create-flags and GL-format decisions use the full
//   uint16s. Palette: format bit 0x4000 reads 128 bytes,
//   else bit 0x2000 reads 1024, into RwRasterLockPalette;
//   a short read returns 0 without unlocking or destroying
//   anything. A cube raster reads NO pixel data at all.
//   Otherwise only the top mip is uploaded
//   (wrapped_glCompressedTexImage2D, hasMips false); the
//   remaining levels are walked by halving (dim > 2 ?
//   dim >> 1 : 1) with no upload, then topMip is freed and
//   nativeRaster.size - mipSize bytes are skipped in the
//   stream (result ignored, numMipLevels never read). The
//   upload imageSize recomputes the block size WITHOUT
//   GetMipSize's dxtFormat == 0 stride branch. Short reads
//   leak topMip and the raster; textureOut is untouched on
//   every failure except RwTextureCreate failure, which
//   destroys the raster first.

// _rwXbNativeTexture (xboxtex.cpp:26, size 0x48). Only the
// bytes from filterAndAddress on are read from the stream
// (0x44 bytes); id is preset to 5 and never used.
struct _rwXbNativeTexture {
    int32 id;               // 0x00 preset 5, unused
    int32 filterAndAddress; // 0x04
    char name[32];          // 0x08
    char mask[32];          // 0x28
};
VALIDATE_SIZE(_rwXbNativeTexture, 0x48);
VALIDATE_OFFSET(_rwXbNativeTexture, filterAndAddress, 0x04);
VALIDATE_OFFSET(_rwXbNativeTexture, name, 0x08);
VALIDATE_OFFSET(_rwXbNativeTexture, mask, 0x28);

// _rwXbNativeRaster (xboxtex.cpp:35, size 0x14). Streamed
// whole (0x14 bytes).
struct _rwXbNativeRaster {
    int32 format;       // 0x00
    uint16 alpha;       // 0x04
    uint16 cube;        // 0x06
    uint16 width;       // 0x08
    uint16 height;      // 0x0A
    uint8 depth;        // 0x0C
    uint8 numMipLevels; // 0x0D never read
    uint8 type;         // 0x0E
    uint8 dxtFormat;    // 0x0F remapped in place
    uint32 size;        // 0x10
};
VALIDATE_SIZE(_rwXbNativeRaster, 0x14);
VALIDATE_OFFSET(_rwXbNativeRaster, alpha, 0x04);
VALIDATE_OFFSET(_rwXbNativeRaster, cube, 0x06);
VALIDATE_OFFSET(_rwXbNativeRaster, width, 0x08);
VALIDATE_OFFSET(_rwXbNativeRaster, height, 0x0A);
VALIDATE_OFFSET(_rwXbNativeRaster, depth, 0x0C);
VALIDATE_OFFSET(_rwXbNativeRaster, type, 0x0E);
VALIDATE_OFFSET(_rwXbNativeRaster, dxtFormat, 0x0F);
VALIDATE_OFFSET(_rwXbNativeRaster, size, 0x10);

// ---- xboxtex.cpp API (addresses TERAMATI) -------------------
// dxtFormat != 0: max(width,4) * max(height,4), halved
// (>> 1) only when dxtFormat == 1; raster/format untouched.
// dxtFormat == 0: raster->stride * height. :68
uint32 GetMipSize(const RwRaster* raster, int32 format,
                  uint8 dxtFormat, uint32 width,
                  uint32 height); // 0x246F44
// malloc'd width*height RGBA8888-ish image (alpha in the
// top byte, colour ORed in by DecodeDXTColorBlock).
// Non-multiple-of-4 dimensions: 0xFF-filled. dxtFormat
// 1/3/5 decode DXT1/DXT3/DXT5 blocks; anything else zeroed.
// Caller frees. :165
uint32* CreateUncompressedImage(uint8* data, uint8 dxtFormat,
                                uint32 width, uint32 height,
                                uint8 hasAlpha); // 0x246F80
// Xbox native texture read: _rwXbNativeTexture (minus id) +
// _rwXbNativeRaster headers, optional palette, top-mip
// upload (or nothing for cube), texture created with
// filterAddressing low half from the stream, names set,
// stored in *textureIn, returns 1. Failures return 0. :325
RwBool _rwOpenGLNativeTextureReadXBOX(void* streamIn,
                                      void* textureIn); // 0x2476A0
// Decode one DXT colour block, ORing colourTable[index]
// into pixels[row * pitch + col]; alpha is the caller's
// preset except in the 1-bit-alpha path (see header note).
// Weak in the original. :82
void DecodeDXTColorBlock(const uint8* dxtBlock,
                         uint32* pixels, uint32 pitch,
                         bool doColorCompare); // 0x247A20
