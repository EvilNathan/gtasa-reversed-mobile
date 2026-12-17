#pragma once

#include "TexCreate.h" // RwPlatformID / NativeTextureInfo /
                       // CreateTextureData / ReadTextureDataRaster /
                       // _rwOpenGLNativeTextureReadD3D9 / RwRaster /
                       // RwTexture / RwBool / RwStream (fwd) /
                       // RwStreamRead (canonical)
#include "RwBinary.h"  // RwStreamFindChunk /
                       // _rwStreamWriteVersionedChunkHeader
                       // (canonical)

// BaNativeTexGl — original RWMBR/SDK/driver/mbr/bantexgl.cpp.
// All 5 ledger symbols of that TU (0x240000..0x2403B4) are
// reimplemented in BaNativeTexGl.cpp from the arm64
// disassembly / DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// PLT+GOT relocations of the target build) unless marked
// INFERENSI / BELUM TERBUKTI. Note: the local samptest copy
// examined hashes ab39a4ce...3355 (49,783,136 bytes vs locked
// 49,784,160); all 5 symbols sit at exactly the ledger
// addresses/sizes there, so the bodies read are the ledger
// bodies (TERAMATI), but the hash mismatch itself is BELUM
// TERBUKTI explained — coordinator to confirm (same note as
// BaUtilGl.h).
//
// Layouts reused, not redefined: RwTexture (Sprite2d.h via
// TexCreate.h: raster 0x00, name[32] 0x20, mask[32] 0x40,
// filterAddressing 0x60, size 0x68), RwRaster (height 0x1C,
// stride 0x24, size 0x48), NativeTextureInfo (TexCreate.h,
// bastdogl.h:17, size 0x18). _rwOpenGLNativeTexture below is
// bantexgl.cpp:45 (DWARF members TERAMATI).
//
// TU globals (bantexgl.cpp:192-194, unmangled, .data init
// TERAMATI): es2TextureType 0x852110 = 13 (rwID_ES2_UNC),
// UncompressedRead 0x852114 = 1, ClearAfterSwap 0x852118 = 1.
// Defined in BaNativeTexGl.cpp.
//
// Quirks preserved (TERAMATI, details in BaNativeTexGl.cpp):
// - _rwSetES2TextureType ignores its argument entirely: it
//   zeroes UncompressedRead always, and ClearAfterSwap too
//   unless the *current* es2TextureType is 11 (rwID_ES2_PVR).
//   It never stores the argument anywhere.
// - GetSize re-calls RwRasterGetNumLevels after every mip
//   level (1 + levels calls), halves stride/height with
//   arithmetic shifts, and uses stride (not width) x height
//   per level. Null raster -> 0x6C, levels < 1 -> 0x78.
// - Write serialises the whole 0x18 NativeTextureInfo
//   including the allPixelData pointer value, and the
//   _rwOpenGLNativeTexture.unused[4] words are never written
//   before the struct is streamed (uninitialised stack).
//   Any failed write returns 0 without freeing allPixelData.
// - Read accepts chunk versions 0x34000..0x36003 only,
//   delegates ids 5/8/9 to the XBOX/D3D8/D3D9 readers
//   (returning their result verbatim), ignores the streamed
//   filterMode (filter bits forced to 6, only addressModeU/V
//   are applied, low 4 bits each) and ignores unused[4].
// - The third int argument of GetSize/Write/Read is never
//   read (TERAMATI); parameter names are INFERENSI (DWARF
//   carries none for these optimised bodies).
//
// Integration conflicts (do not edit those files from here):
// - RwStreamWrite is declared in the .cpp (same signature as
//   RwStreamFree.h; that header cannot be included next to
//   TexCreate.h — RwRGBA/RwLLLink/RwRaster redefinitions).
// - _rwOpenGLNativeTextureReadD3D8 / ...ReadXBOX have no
//   canonical header yet; declared in the .cpp.

// _rwOpenGLNativeTexture (bantexgl.cpp:45, size 0x20, DWARF
// members TERAMATI). Serialised as-is by Write/Read.
struct _rwOpenGLNativeTexture {
    int32 id;            // 0x00 RwInt32 (RwPlatformID value)
    uint32 filterMode;   // 0x04
    uint32 addressModeU; // 0x08
    uint32 addressModeV; // 0x0C
    uint32 unused[4];    // 0x10 never written by Write
};
VALIDATE_SIZE(_rwOpenGLNativeTexture, 0x20);
VALIDATE_OFFSET(_rwOpenGLNativeTexture, filterMode, 0x4);
VALIDATE_OFFSET(_rwOpenGLNativeTexture, addressModeU, 0x8);
VALIDATE_OFFSET(_rwOpenGLNativeTexture, addressModeV, 0xC);
VALIDATE_OFFSET(_rwOpenGLNativeTexture, unused, 0x10);

// TU globals (unmangled in the target, TERAMATI via nm).
extern "C" {
extern RwPlatformID es2TextureType; // 0x852110, init 13
extern int32 UncompressedRead;      // 0x852114, init 1
extern int32 ClearAfterSwap;        // 0x852118, init 1
}

// ---- bantexgl.cpp API (addresses TERAMATI) ------------------
// *(int32*)sizeOut = 0x6C if texture->raster is null, 0x78
// if RwRasterGetNumLevels(raster) < 1, else 0x78 + 4*levels
// + sum over levels of (stride>>i) * (height>>i). Always
// returns 1. :152
RwBool _rwOpenGLNativeTextureGetSize(void* sizeOut,
                                     void* textureIn,
                                     int32 unused); // 0x240000
// Argument ignored (quirk): UncompressedRead = 0; if
// es2TextureType != rwID_ES2_PVR (11) ClearAfterSwap = 0.
// :195
void _rwSetES2TextureType(RwPlatformID type); // 0x240094
// Returns es2TextureType. :203
RwPlatformID _rwGetES2TextureType(); // 0x2400C4
// Chunk type 1, size allPixelSize + 0x78, version 0x36003,
// build 0xFFFF; then _rwOpenGLNativeTexture (0x20), name+mask
// (0x40, via engine strcpy), NativeTextureInfo (0x18) and
// allPixelData. 1 on success, 0 on the first failed write
// (allPixelData leaked then). :218
RwBool _rwOpenGLNativeTextureWrite(void* streamIn,
                                   void* textureIn,
                                   int32 unused); // 0x2400D4
// FindChunk(1) + version gate 0x34000..0x36003, read id;
// 5/8/9 delegate to XBOX/D3D8/D3D9 readers, else read the
// rest of _rwOpenGLNativeTexture + name/mask, build the
// raster via ReadTextureDataRaster(id, stream, 0), create
// the texture, force filter 6 + streamed address modes, set
// names, store in *(RwTexture**)textureOut, return 1.
// Failures return 0, textureOut untouched. :326
RwBool _rwOpenGLNativeTextureRead(void* streamIn,
                                  void* textureOut,
                                  int32 unused); // 0x24022C
