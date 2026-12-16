#pragma once

#include "BaIntoGl.h" // _rwGlRasterExt / RasterExtOffset /
                      // RQTexture / RQTextureFormat / RwRaster /
                      // RwTexture / RwBool (canonical)

// TexCreate free functions — original in
// RWMBR/SDK/driver/mbr/texcreate.cpp. All 10 ledger symbols of
// that TU (0x24628C..0x246F44) are reimplemented in
// TexCreate.cpp from the arm64 disassembly / DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// PLT relocations of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// RwRaster/RwTexture/_rwGlRasterExt/RQTexture are reused from
// BaIntoGl.h (which pulls RwRaster.h/RwTexture.h/Sprite2d.h);
// no struct is redefined here. RwRaster fields past
// Sprite2d.h's pad are reached by byte offset in the .cpp:
// cFormat +0x2E, privateFlags +0x40 (TERAMATI DWARF members,
// same pattern as RwRaster.cpp/BaIntoGl.cpp). RwStream stays
// incomplete; RwStreamRead is declared below with the same
// signature as NativePipe.h (including that header here would
// pull conflicting RwBool/RwLLLink definitions).
//
// Integration conflicts (do not edit those files from here):
// - RwPlatformID below duplicates MultiTexEffect.h (same
//   DWARF enumerators); including that header next to this
//   one is a redefinition until deduped. It cannot be reused
//   directly: MultiTexEffect.h pulls ClothesBuilder.h, whose
//   RwLLLink collides with RwTexture.h's.
// - tests/collision_stubs.cpp may weak-stub functions here;
//   the strong definitions in TexCreate.cpp win.
//
// Quirks preserved (TERAMATI, details in TexCreate.cpp):
// - CreateTextureData ignores both arguments and returns a
//   zeroed NativeTextureInfo.
// - GetDataAsMips with a 1-wide or 1-high source level samples
//   pixel 0 of that level for every output pixel.
// - ReadTextureDataRaster leaks the pixel buffer on a short
//   data read, never checks RwRasterCreate for null, uploads
//   nothing at all when makeCubeMap is set (then frees the
//   buffer instead of calling SetMipMode), and loops until
//   1x1 whenever numLevels != 1 (even numLevels == 0, reading
//   mipSizes past the table in the compressed path).
// - _rwOpenGLNativeTextureReadD3D9 presets nativeTexture.id
//   to 9 and then checks it, inverts the alpha raster-format
//   choice relative to ReadTextureDataRaster, unlocks the
//   raster on stream failure in the uncompressed path even
//   though it was never locked, and leaks curData there.
// - Alpha/format choices in ReadTextureDataRaster key off
//   only the low byte of NativeTextureInfo.format.

// batype.h:259 (DWARF enumerator values TERAMATI; note the
// original FORCEENUMSIZEINT spelling).
enum RwPlatformID : int32 {
    rwID_PCD3D7 = 1,
    rwID_PCOGL = 2,
    rwID_MAC = 3,
    rwID_PS2 = 4,
    rwID_XBOX = 5,
    rwID_GAMECUBE = 6,
    rwID_SOFTRAS = 7,
    rwID_PCD3D8 = 8,
    rwID_PCD3D9 = 9,
    rwID_ES2_DXT = 10,
    rwID_ES2_PVR = 11,
    rwID_ES2_ATC = 12,
    rwID_ES2_UNC = 13,
    rwPLATFROMIDFORCEENUMSIZEINT = 2147483647,
};

struct RwStream; // incomplete here (bastream.h)

// External (address TERAMATI via PLT relocation).
uint32 RwStreamRead(RwStream* stream, void* data,
                    uint32 length); // 0x28091C

// NativeTextureInfo (bastdogl.h:17, size 0x18, DWARF
// members). Serialised form read by ReadTextureDataRaster is
// the first 0x14 bytes; allPixelData is filled in locally.
struct NativeTextureInfo {
    uint8 numLevels; // 0x00
    uint8 cube;      // 0x01
    uint8 alpha;     // 0x02
    uint8 pad03;
    uint16 width;        // 0x04
    uint16 height;       // 0x06
    uint32 format;       // 0x08
    uint32 allPixelSize; // 0x0C
    uint8* allPixelData; // 0x10
};
VALIDATE_SIZE(NativeTextureInfo, 0x18);
VALIDATE_OFFSET(NativeTextureInfo, alpha, 0x02);
VALIDATE_OFFSET(NativeTextureInfo, width, 0x04);
VALIDATE_OFFSET(NativeTextureInfo, format, 0x08);
VALIDATE_OFFSET(NativeTextureInfo, allPixelSize, 0x0C);
VALIDATE_OFFSET(NativeTextureInfo, allPixelData, 0x10);

// _rwD3D9NativeTexture (texcreate.cpp:578, size 0x48, DWARF
// members). Only the bytes from filterAndAddress on are read
// from the stream (0x44 bytes); id is preset to rwID_PCD3D9.
struct _rwD3D9NativeTexture {
    int32 id;              // 0x00
    int32 filterAndAddress; // 0x04
    char name[32];         // 0x08
    char mask[32];         // 0x28
};
VALIDATE_SIZE(_rwD3D9NativeTexture, 0x48);
VALIDATE_OFFSET(_rwD3D9NativeTexture, filterAndAddress, 0x04);
VALIDATE_OFFSET(_rwD3D9NativeTexture, name, 0x08);
VALIDATE_OFFSET(_rwD3D9NativeTexture, mask, 0x28);

// _rwD3D9NativeRaster (texcreate.cpp:587, size 0x10, DWARF
// members).
struct _rwD3D9NativeRaster {
    uint32 format;    // 0x00
    uint32 d3dFormat; // 0x04
    uint16 width;     // 0x08
    uint16 height;    // 0x0A
    uint8 depth;      // 0x0C
    uint8 numMipLevels; // 0x0D
    uint8 type;       // 0x0E
    uint8 flags;      // 0x0F
};
VALIDATE_SIZE(_rwD3D9NativeRaster, 0x10);
VALIDATE_OFFSET(_rwD3D9NativeRaster, d3dFormat, 0x04);
VALIDATE_OFFSET(_rwD3D9NativeRaster, width, 0x08);
VALIDATE_OFFSET(_rwD3D9NativeRaster, numMipLevels, 0x0D);
VALIDATE_OFFSET(_rwD3D9NativeRaster, flags, 0x0F);

// ---- texcreate.cpp API (addresses TERAMATI) ------------------
// Mip levels down to 1x1, halving clamped at 1; 1x1 -> 1,
// 0x0 -> 2 (quirk: the do-while still runs once).
uint32 GetNumLevels(uint32 width, uint32 height); // 0x24628C
// Total pixels over all mip levels (same halving); 0x0 -> 1.
uint32 GetNumPixels(uint32 width, uint32 height); // 0x2462E0
// 1 when any pixel's alpha byte (offset 3) is not 0xFF.
uint8 GetDataHasAlpha(uint8* imageData, uint32 width,
                      uint32 height); // 0x246324
// malloc'd copy of the RGBA image with generated mip levels
// appended (2x2 box filter, (sum + 2) >> 2 per channel).
// With hasAlpha, zero-alpha samples are first replaced by
// the first sample (TL, TR, BL, BR order) whose alpha is
// nonzero. No malloc-failure check (quirk).
uint8* GetDataAsMips(uint8* imageData, uint32 width,
                     uint32 height, bool hasAlpha); // 0x246374
// Always a zeroed NativeTextureInfo; arguments ignored.
NativeTextureInfo CreateTextureData(RwPlatformID withType,
                                    RwRaster* forRaster); // 0x2466D8
// Reads a 0x14-byte NativeTextureInfo header + allPixelSize
// bytes, creates the raster (depth 0x20, format 8888 when
// alpha else 888, plus MIPMAP|TEXTURE) and uploads each mip
// to rasExt->tex (created + SetWrap(Repeat, Repeat) when
// absent). Compressed data (format low byte nonzero) is
// prefixed by a numLevels-entry uint32 size table. id is
// ignored. Returns nullptr on a short header/data read.
RwRaster* ReadTextureDataRaster(uint32 id, RwStream* stream,
                                RwBool makeCubeMap); // 0x2466E4
// True for D3DFMT 21..23 and 'DXT3'/'DXT5'; otherwise
// flags & 1 (the DXT1 1-bit-alpha flag).
bool d3dhasAlpha(uint32 d3dformat, uint8 flags); // 0x2468E8
// 'DXT3' -> TF_DXT3, 'DXT5' -> TF_DXT5, 'DXT1' -> TF_DXT1
// (+1 when flags & 1); everything else TF_RGBA_8888.
RQTextureFormat d3dToRQ(uint32 d3dformat,
                        uint8 flags); // 0x246928
// True only for D3DFMT 21/22 (R/B channel swap needed).
RwBool d3dShouldSwap(uint32 d3dformat); // 0x246998
// Native D3D9 texture read: _rwD3D9NativeTexture +
// _rwD3D9NativeRaster headers, then per-mip size-prefixed
// data. flags & 2 takes the locked-raster path (validates
// format == cFormat << 8 and the dimensions, clears cFormat
// bit 4 while reading cube faces x mips into RwRasterLock
// buffers, restores it after); otherwise uploads to
// rasExt->tex with R/B swap for D3DFMT 21/22 and a CPU copy
// kept in raster->cpPixels when privateFlags has
// rwRASTERMAINTAINCPU (0x100) on mip 0. On success stores
// the RwTexture in *textureIn and returns 1.
RwBool _rwOpenGLNativeTextureReadD3D9(void* streamIn,
                                      void* textureIn); // 0x2469A8
