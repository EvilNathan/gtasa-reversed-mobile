#pragma once

#include "RQRenderTarget.h" // RQTexture / RQRenderTarget /
                            // RenderQueue (canonical)
#include "RwDevice.h"       // RwDevice / RwMemoryFunctions /
                            // RwBool / RwError (canonical)
#include "RwRaster.h"       // RwRaster (Sprite2d.h, canonical)

// BaIntoGl — original RWMBR/SDK/driver/mbr/baintogl.cpp
// (baintogl.h). All 19 ledger symbols of that TU
// (0x23ED58..0x240000) are reimplemented in BaIntoGl.cpp from
// the arm64 disassembly / DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test). Claims
// are TERAMATI (DWARF/disassembly/nm/.rodata of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// RwRaster fields past Sprite2d.h's pad are reached by byte
// offset in the .cpp (same pattern as RwRaster.cpp):
// nOffsetX +0x28, nOffsetY +0x2A, cType +0x2C, cFlags +0x2D,
// cFormat +0x2E, originalWidth +0x30, originalHeight +0x34,
// privateFlags +0x40 (all TERAMATI DWARF members). RwCamera
// (size 0x1B0, RwWorldObj.h) cannot be included next to
// RwRaster.h (both pull conflicting RwRaster/RwRGBA/RwLLLink
// definitions), so it is forward-declared here and its fields
// are reached by offset in the .cpp: object.parent (frame)
// +0x08, projectionType +0x28, frameBuffer +0x80, viewWindow
// +0x90, viewOffset +0xA0, nearPlane +0xA8, farPlane +0xAC
// (TERAMATI DWARF members; dedupe at integration).
//
// Integration conflicts (do not edit those files from here):
// - RwDevice.cpp declares _rwDeviceGetHandle returning
//   RwDevice* and test_rw_device.cpp defines it; the strong
//   definition here wins / would collide in one binary.
// - ClothesBuilder.cpp declares RwRasterSetKeepCPU(bool)
//   locally (matching mangling); test_clothes_builder.cpp and
//   tests/collision_stubs.cpp stub it weak/asm — the strong
//   definition here wins.
// - CustomBuildingDNPipeline.cpp / TextureDatabaseEntry.cpp
//   declare RasterExtOffset via asm("RasterExtOffset"); the
//   definition here is that symbol. Several tests define
//   their own RasterExtOffset strong — those TUs must not
//   link BaIntoGl.cpp until deduped.
//
// Quirks preserved (TERAMATI, details in BaIntoGl.cpp):
// - CameraBeginUpdate walks to the frameBuffer root raster
//   and discards the result; no viewport is set when the
//   camera is already current or the raster has no rt.
// - The parallel-projection matrix is a file static of which
//   only 6 entries are written per call.
// - CameraClear enqueues rqEnableDepthWrite around the clear
//   only when depth clearing was requested but z-write state
//   is off, and re-enables stencil test after the clear.
// - RasterLock (camera type) fails when pixels already
//   exist; the normal path returns 1 without writing *out
//   for a sub-raster with no pixels. Lock mode bit 1 sets
//   privateFlags bit 2 and vice versa.
// - RasterUnlock uploads mips generated in place over the
//   CPU buffer; a failed format switch in RasterCreate
//   leaks the render target it just created.
// - GetRasterFormat writes cType/cFlags before validating
//   the format, so they stay mutated on failure.
//
// BELUM TERBUKTI: the enumerator spellings for raster
// cType/cFormat values (values TERAMATI), the name of the
// file-static parallel matrix, and whether _rwOpenGLOpen /
// _rwOpenGLClose ever had bodies in other builds (here:
// return 1 / empty).

struct RwCamera; // bacamera.h, size 0x1B0 (see header note)

// _rwGlRasterExt (baintogl.h:28, size 0x28, DWARF members).
// Sits inline at raster + RasterExtOffset (plugin extension).
struct _rwGlRasterExt {
    RQTexture* tex;                    // 0x00
    int32 addressModeU;                // 0x08 RwTextureAddressMode
    int32 addressModeV;                // 0x0C RwTextureAddressMode
    int32 filterMode;                  // 0x10 RwTextureFilterMode
    int32 lockRefCount;                // 0x14
    uint8 dxtFormat;                   // 0x18
    uint8 cube;                        // 0x19
    uint8 alpha;                       // 0x1A
    uint8 pad1B[5];
    RQRenderTarget* rt;                // 0x20
};
VALIDATE_SIZE(_rwGlRasterExt, 0x28);
VALIDATE_OFFSET(_rwGlRasterExt, tex, 0x00);
VALIDATE_OFFSET(_rwGlRasterExt, lockRefCount, 0x14);
VALIDATE_OFFSET(_rwGlRasterExt, dxtFormat, 0x18);
VALIDATE_OFFSET(_rwGlRasterExt, rt, 0x20);

// RwRwDeviceGlobals (barwtyp.h:58, size 0x10, DWARF members).
struct RwRwDeviceGlobals {
    RwCamera* curCamera;               // 0x00
    RwMemoryFunctions* memFuncs;       // 0x08
};
VALIDATE_SIZE(RwRwDeviceGlobals, 0x10);
VALIDATE_OFFSET(RwRwDeviceGlobals, curCamera, 0x00);
VALIDATE_OFFSET(RwRwDeviceGlobals, memFuncs, 0x08);

// TU globals (baintogl.cpp, plain symbols TERAMATI via nm).
extern RwRwDeviceGlobals dgGGlobals;   // 0x8900F8, :69
extern int32 RasterExtOffset;          // 0x890108, :72
extern RQRenderTarget* oldTarget;      // 0x890110, :242
extern bool keepingCPU;                // 0x890118, :1165

// ---- baintogl.cpp API (addresses TERAMATI) ------------------
// cFormat low nibble 1..6 -> {5551, 565, 4444, 8888, 8888,
// 888}; anything else TF_RGBA_8888 (0). No null check.
RQTextureFormat GetRQFormatForRaster(RwRaster* raster); // 0x23ED58
// Address of the file-static RwDevice (0x852068).
RwDevice* _rwDeviceGetHandle();                         // 0x23ED8C
// out ignored, in = RwCamera*, numIn ignored.
RwBool _rwOpenGLCameraBeginUpdate(void* out, void* in,
                                  int32 numIn);         // 0x23ED98
RwBool _rwOpenGLCameraEndUpdate(void* out, void* in,
                                int32 numIn);           // 0x23F008
// NOTE argument order differs: in = RwCamera*, out = RwRGBA*
// clear colour, numIn = clear mode bits (1 colour, 2 depth,
// 4 stencil) — TERAMATI from the body.
RwBool _rwOpenGLCameraClear(void* in, void* out,
                            int32 numIn);               // 0x23F03C
// out = uint8** pixels, in = RwRaster*, numIn = lock mode
// (bits 0/1) | level << 8.
RwBool _rwOpenGLRasterLock(void* out, void* in,
                           int32 numIn);                // 0x23F3A0
RwBool _rwOpenGLRasterUnlock(void* out, void* in,
                             int32 numIn);              // 0x23F6C8
RwBool _rwOpenGLRasterLockPalette(void* out, void* in,
                                  int32 numIn);         // 0x23FB90, =0
RwBool _rwOpenGLRasterUnlockPalette(void* out, void* in,
                                    int32 numIn);       // 0x23FB98, =1
// *out (int32) = _rwOpenGLDetermineMaxMipLevel(w, h).
RwBool _rwOpenGLRasterGetMipLevels(void* out, void* in,
                                   int32 numIn);        // 0x23FBA0
// in = RwRaster*, numIn = create flags (type | cFlags |
// format << 8). Sets cType/cFlags/cFormat/depth.
RwBool _rwOpenGLGetRasterFormat(void* out, void* in,
                                int32 numIn);           // 0x23FBD4
uint32 _rwOpenGLNextPowerOf2(uint32 value);             // 0x23FD00
void RwRasterSetKeepCPU(bool keep);                     // 0x23FD20
RwBool _rwOpenGLRasterCreate(void* out, void* in,
                             int32 numIn);              // 0x23FD34
RwBool _rwOpenGLRasterDestroy(void* out, void* in,
                              int32 numIn);             // 0x23FEB4
// *(RwRaster**)out = in (texture->raster = raster).
RwBool _rwOpenGLTextureSetRaster(void* out, void* in,
                                 int32 numIn);          // 0x23FF80
// out = sub-raster, in = parent raster; copies depth/stride/
// cType/cFormat, lock+unlocks type-0 rasters.
RwBool _rwOpenGLRasterSubRaster(void* out, void* in,
                                int32 numIn);           // 0x23FF90
RwBool _rwOpenGLOpen();                                 // 0x23FFF4, =1
void _rwOpenGLClose();                                  // 0x23FFFC, empty
