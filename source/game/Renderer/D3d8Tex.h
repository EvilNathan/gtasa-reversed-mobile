#pragma once

#include "TexCreate.h"  // RwRaster / RwTexture / RwImage / RwRGBA /
                        // RwError / RwEngineInstance / RwStream (fwd) /
                        // RwStreamRead / RwBool (canonical);
                        // RwRasterCreate/Destroy/Lock/Unlock/
                        // GetNumLevels + RwImageCreate/Destroy/
                        // AllocatePixels via RwRaster.h,
                        // RwTextureCreate/SetName/SetMaskName
                        // via RwTexture.h
#include "RwImRaster.h" // RwRasterSetFromImage (canonical)

// D3d8Tex — original RWMBR/SDK/driver/mbr/d3d8tex.cpp.
// All 3 ledger symbols of that TU (0x2431E0..0x243AF0) are
// reimplemented in D3d8Tex.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly/PLT+GOT relocations) unless
// marked INFERENSI / BELUM TERBUKTI. Note: the local
// samptest copy examined hashes ab39a4ce...3355
// (49,783,136 bytes vs locked 49,784,160); all 3 symbols
// sit at exactly the ledger addresses/sizes there, so the
// bodies read are the ledger bodies (TERAMATI), but the
// hash mismatch itself is BELUM TERBUKTI explained —
// coordinator to confirm (same note as XboxTex.h /
// TexCreate.h neighbours).
//
// Layouts reused, not redefined: RwRaster (width 0x18,
// height 0x1C, depth 0x20, size 0x48; cFormat byte 0x2E
// reached by offset), RwTexture (filterAddressing 0x60,
// size 0x68), RwImage (stride 0x10, cpPixels 0x18, size
// 0x28), RwRGBA (r/g/b/a). The two _rwD3D8* structs below
// are this TU's own (d3d8tex.cpp:23-41, DWARF members
// TERAMATI). RwStreamSkip / RwErrorSet / _rwerror are
// declared in the .cpp (RwStreamFree.h / RwErrorFree.h
// cannot be included next to TexCreate.h — RwRGBA/RwError
// redefinitions, TERAMATI by compile probe).
//
// Integration conflicts (do not edit those files from here):
// - BaNativeTexGl.cpp declares _rwOpenGLNativeTextureReadD3D8
//   locally (same signature); the definition here is that
//   symbol. tests/test_ba_native_tex_gl.cpp stubs it weak —
//   the strong definition here wins.
// - tests/collision_stubs.cpp may weak-stub functions here;
//   the strong definitions in D3d8Tex.cpp win.
//
// Quirks preserved (TERAMATI, details in D3d8Tex.cpp):
// - _rwD3D8FindCorrectRasterFormat reports error
//   0x8000000D for type > 5 or type 3 but still returns
//   flags & 0xFF00; types 1/2/5 return flags & 0xFF00
//   untouched. Only types 0/4 get the format fixups.
// - _rwD3D8PixelToRGB copies 4 bytes verbatim when format
//   has PAL8 (0x2000), whatever the pixel format. The
//   16-bit conversions read a full uint32 from pixel (only
//   LUM8 reads one byte). 4444 alpha 0xF becomes 0xFF,
//   other nibbles << 4. Pixel formats 0x700/0x800/0x900
//   and above 0xA00 set error 0x8000000D and return 0
//   with *rgbOut untouched. No low-bit replication.
// - _rwOpenGLNativeTextureReadD3D8 presets
//   nativeTexture.id to 8 and never checks or reads it
//   (the caller already consumed the id), rejects any
//   nonzero dxtFormat outright (so the dxtFormat branches
//   further down are dead), and never reads
//   nativeRaster.alpha. nativeRaster.format gains
//   0x9000 (AUTOMIPMAP|MIPMAP) before the raster is
//   created with rasFormat | type | 0x9000.
// - Fast path (cFormat << 8 == nativeRaster.format and
//   dimensions match): cFormat AUTOMIPMAP bit is cleared
//   while mips are read straight into RwRasterLock
//   buffers and restored after; a size larger than
//   width*height*depth/8 is read into a malloc'd garbage
//   buffer and, only when size*3/4 equals that byte count
//   exactly, converted 4-byte BGRA-ish to 3-byte RGB in
//   place (otherwise the locked pixels keep whatever they
//   held). Short reads return 0 leaking the raster still
//   locked (garbage buffer freed only on its own short
//   read). numMipLevels == 0 reads no data at all.
// - Slow path: levels at/past RwRasterGetNumLevels are
//   skipped in the stream. Palette formats (PAL8|PAL4)
//   create the image but read NO pixel data for the level
//   (stream not advanced past the size word) and still
//   call RwRasterSetFromImage. Engine-malloc failure
//   passes the size integer itself to the engine free
//   (shared tail, x0 never reloaded). Failures here
//   destroy image and raster. textureIn is untouched on
//   every failure.

// RwRasterType (baraster.h:72, DWARF enumerators TERAMATI;
// no canonical header defines it yet).
enum RwRasterType : int32 {
    rwRASTERTYPENORMAL = 0,
    rwRASTERTYPEZBUFFER = 1,
    rwRASTERTYPECAMERA = 2,
    rwRASTERTYPETEXTURE = 4,
    rwRASTERTYPECAMERATEXTURE = 5,
    rwRASTERTYPEMASK = 7,
    rwRASTERDONTALLOCATE = 128,
    rwRASTERTYPEFORCEENUMSIZEINT = 2147483647,
};

// _rwD3D8NativeTexture (d3d8tex.cpp:23, size 0x48). Only
// the bytes from filterAndAddress on are read from the
// stream (0x44 bytes); id is preset to rwID_PCD3D8 (8).
struct _rwD3D8NativeTexture {
    int32 id;               // 0x00 preset 8, unused
    int32 filterAndAddress; // 0x04
    char name[32];          // 0x08
    char mask[32];          // 0x28
};
VALIDATE_SIZE(_rwD3D8NativeTexture, 0x48);
VALIDATE_OFFSET(_rwD3D8NativeTexture, filterAndAddress, 0x04);
VALIDATE_OFFSET(_rwD3D8NativeTexture, name, 0x08);
VALIDATE_OFFSET(_rwD3D8NativeTexture, mask, 0x28);

// _rwD3D8NativeRaster (d3d8tex.cpp:32, size 0x10).
// Streamed whole (0x10 bytes); alpha is never read and a
// nonzero dxtFormat aborts the read.
struct _rwD3D8NativeRaster {
    int32 format;       // 0x00
    RwBool alpha;       // 0x04 never read
    uint16 width;       // 0x08
    uint16 height;      // 0x0A
    uint8 depth;        // 0x0C
    uint8 numMipLevels; // 0x0D
    uint8 type;         // 0x0E
    uint8 dxtFormat;    // 0x0F must be 0
};
VALIDATE_SIZE(_rwD3D8NativeRaster, 0x10);
VALIDATE_OFFSET(_rwD3D8NativeRaster, alpha, 0x04);
VALIDATE_OFFSET(_rwD3D8NativeRaster, width, 0x08);
VALIDATE_OFFSET(_rwD3D8NativeRaster, height, 0x0A);
VALIDATE_OFFSET(_rwD3D8NativeRaster, depth, 0x0C);
VALIDATE_OFFSET(_rwD3D8NativeRaster, numMipLevels, 0x0D);
VALIDATE_OFFSET(_rwD3D8NativeRaster, type, 0x0E);
VALIDATE_OFFSET(_rwD3D8NativeRaster, dxtFormat, 0x0F);

// ---- d3d8tex.cpp API (addresses TERAMATI) -------------------
// Corrects the raster format in flags for texture/normal
// rasters (PAL8 forcing, 8888 default); other types pass
// flags & 0xFF00 through, invalid ones after setting
// error 0x8000000D. :45
int32 _rwD3D8FindCorrectRasterFormat(RwRasterType type,
                                     int32 flags); // 0x2431E0
// Converts one pixel to RwRGBA. PAL8 formats copy 4 bytes
// verbatim; pixel formats 1555/565/4444/LUM8/8888/888/555
// (and DEFAULT as 8888) convert; anything else sets error
// 0x8000000D and returns 0. :248
RwBool _rwD3D8PixelToRGB(void* rgbOut, void* pixel,
                         int32 format); // 0x2432BC
// Native D3D8 texture read: _rwD3D8NativeTexture (minus
// id) + _rwD3D8NativeRaster headers, then per-mip
// size-prefixed data, either straight into the locked
// raster (fast path) or via a converted RwImage (slow
// path). On success stores the RwTexture in *inTexture
// and returns 1; failures return 0. :308
RwBool _rwOpenGLNativeTextureReadD3D8(void* inStream,
                                      void* inTexture); // 0x243444
