#pragma once

#include "RwTexture.h" // RwRaster / RwTexture (Sprite2d.h, canonical),
                       // RwPluginRegistry / RwError / RwFreeList (fwd) /
                       // RwBool / plugin typedefs / RwEngineInstance

// RwRaster free functions — original in RWMBR/SDK/src/baraster.cpp.
// All 24 ledger symbols of that TU (0x2728CC..0x273110) are
// reimplemented in RwRaster.cpp from the arm64 disassembly of the
// locked target. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// RwRaster itself is reused from Sprite2d.h (size 0x48, DWARF
// baraster.h:191); fields past its pad are reached by byte offset
// in the .cpp: nOffsetX +0x28, nOffsetY +0x2A, cType +0x2C,
// cFlags +0x2D, cFormat +0x2E, originalWidth +0x30,
// originalHeight +0x34, dbEntry +0x38, privateFlags +0x40
// (all TERAMATI DWARF members). Do not redefine RwRaster here.
//
// Integration conflicts (do not edit those files from here):
// - Renderer/PostEffects.h defines its own RwRect and RwRaster;
//   including it next to this header is a redefinition until
//   deduped (same DWARF layouts).
// - Several TUs declare RwRasterCreate/RwRasterDestroy as
//   externals (RwTexture.cpp, Sprite2d.cpp, Mirrors.cpp, ...)
//   with matching mangling; the definitions here win. Some
//   declare RwRasterDestroy returning void/int32 instead of
//   RwBool — same mangling, return ignored there.
// - tests/collision_stubs.cpp weak-stubs RwRasterCreate /
//   RwRasterDestroy; the strong definitions here win.
//
// Module state lives inside the RwGlobals block pointed to by
// RwEngineInstance at byte offset rasterModule.globalsOffset
// (TERAMATI). Engine function pointers used by this TU (TERAMATI
// offsets, INFERENSI names): +0xA0 rasterCreate, +0xA8
// rasterDestroy, +0xD8 rasterSetContext, +0xE0 rasterSubRaster,
// +0xE8 rasterClearRect, +0xF0 rasterClear, +0xF8 rasterLock,
// +0x100 rasterUnlock, +0x108 rasterRender, +0x110
// rasterRenderScaled, +0x118 rasterRenderFast, +0x120
// rasterShowRaster, +0x138 rasterLockPalette, +0x140
// rasterUnlockPalette, +0x160 rasterGetNumLevels, +0x268
// freeListAlloc, +0x270 freeListFree. Most take a leading
// nullptr "out" slot (TERAMATI); lock-style ones take a real
// out-pointer and return RwBool success.

// RwRect (plcore/batypes.h:429, size 0x10, DWARF members).
struct RwRect {
    int32 x; // 0x00
    int32 y; // 0x04
    int32 w; // 0x08
    int32 h; // 0x0C
};
VALIDATE_SIZE(RwRect, 0x10);
VALIDATE_OFFSET(RwRect, w, 0x8);
VALIDATE_OFFSET(RwRect, h, 0xC);

// rwRasterGlobals (baraster.h:217, size 0xA8, DWARF members).
// rasterStack[0] points at dummyRaster after _rwRasterOpen.
struct rwRasterGlobals {
    RwRaster* rasterStack[10]; // 0x00
    int32 rasterSP;            // 0x50
    uint8 pad54[4];
    RwRaster dummyRaster;      // 0x58
    RwFreeList* rasterFreeList; // 0xA0
};
VALIDATE_SIZE(rwRasterGlobals, 0xA8);
VALIDATE_OFFSET(rwRasterGlobals, rasterSP, 0x50);
VALIDATE_OFFSET(rwRasterGlobals, dummyRaster, 0x58);
VALIDATE_OFFSET(rwRasterGlobals, rasterFreeList, 0xA0);

// ---- baraster.cpp API (addresses TERAMATI) -----------------------
int32 RwRasterGetPluginOffset(uint32 pluginID);            // 0x2728CC
// rasterStack[rasterSP], no bounds check (quirk).
RwRaster* RwRasterGetCurrentContext();                     // 0x2728E4
// Engine +0x110(raster, rect, 0); returns raster regardless.
RwRaster* RwRasterRenderScaled(RwRaster* raster,
                               RwRect* rect);              // 0x272908
RwRaster* RwRasterGetOffset(RwRaster* raster, int16* x,
                            int16* y);                     // 0x272940
// Engine +0x100(nullptr, raster, 0); returns raster regardless.
RwRaster* RwRasterUnlock(RwRaster* raster);                // 0x272954
// rasterSP >= 1: engine +0xF0(nullptr, nullptr, colour), return 1.
// rasterSP < 1: error 0x15 via _rwerror/RwErrorSet, return
// rasterSP > 0 (so 0 here; computed before the branch, quirk).
RwBool RwRasterClear(int32 colour);                        // 0x272994
RwBool RwRasterValidatePlugins(const RwRaster* raster);    // 0x272A10, =1
// Engine +0x118(raster, &{x,y}, 0); returns raster regardless.
RwRaster* RwRasterRenderFast(RwRaster* raster, int32 x,
                             int32 y);                     // 0x272A18
// Engine +0xE8(nullptr, rect, colour); always returns 1, no
// context-depth check (unlike RwRasterClear).
RwBool RwRasterClearRect(RwRect* rect, int32 colour);      // 0x272A60
// Engine +0x108(raster, &{x,y}, 0); returns raster regardless.
RwRaster* RwRasterRender(RwRaster* raster, int32 x,
                         int32 y);                         // 0x272A9C
// Engine +0x140(nullptr, raster, 0); returns raster regardless.
RwRaster* RwRasterUnlockPalette(RwRaster* raster);         // 0x272AE4
// Plugin deinit + engine +0xA8(nullptr, raster, 0) + freelist
// free; returns 1. No null check (quirk).
RwBool RwRasterDestroy(RwRaster* raster);                  // 0x272B24
// Engine +0xD8(nullptr, raster, 0); on success rasterSP++ and
// rasterStack[rasterSP] = raster (no bounds check, quirk),
// returns raster; on failure returns nullptr, SP unchanged.
RwRaster* RwRasterPushContext(RwRaster* raster);           // 0x272B94
int32 RwRasterRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor ctor,
                             RwPluginObjectDestructor dtor,
                             RwPluginObjectCopy copy);     // 0x272C08
// Engine +0x138(&palette, raster, lockMode); palette on success,
// nullptr on failure.
uint8* RwRasterLockPalette(RwRaster* raster,
                           int32 lockMode);                // 0x272C40
// rasterSP-- first (even on failure / below zero, quirk), then
// engine +0xD8(nullptr, rasterStack[rasterSP], 0); returns the
// popped raster on success, nullptr on failure.
RwRaster* RwRasterPopContext();                            // 0x272C8C
// !(cFormat & 0x80): return 1 without calling the engine.
// Else engine +0x160(&levels, raster, 0); levels on success,
// -1 on failure.
int32 RwRasterGetNumLevels(RwRaster* raster);              // 0x272CF4
// _rwResourcesPurge() first, then engine +0x120(raster, dev,
// flags); raster on success, nullptr on failure.
RwRaster* RwRasterShowRaster(RwRaster* raster, void* dev,
                             uint32 flags);                // 0x272D4C
// !(raster->cFlags & 0x80): return nullptr untouched. Else
// width/height/offsets are written from rect+parent BEFORE the
// engine +0xE0(raster, parent, 0) call, so they stay mutated
// even when it fails and nullptr is returned (quirk). On success
// raster->parent = parent->parent.
RwRaster* RwRasterSubRaster(RwRaster* raster, RwRaster* parent,
                            RwRect* rect);                 // 0x272DA4
// Freelist alloc; parent = self, cpPixels/palette/dbEntry =
// nullptr, offsets/privateFlags/cFlags = 0, width/height/depth
// set; stride/cType/cFormat/originalWidth/originalHeight are
// NOT initialised here (quirk). Engine +0xA0(nullptr, raster,
// flags); success: plugin init, return raster. Failure:
// freelist free, return nullptr.
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags);                     // 0x272E34
// Engine +0xF8(&pixels, raster, lockMode | (level << 8));
// pixels on success, nullptr on failure.
uint8* RwRasterLock(RwRaster* raster, uint8 level,
                    int32 lockMode);                       // 0x272F18
// Destroys + nulls the raster freelist if present, decrements
// numInstances unconditionally, returns instance. offset/size
// ignored.
void* _rwRasterClose(void* instance, int32 offset,
                     int32 size);                          // 0x272F64
void RwRasterSetFreeListCreateParams(int32 blockSize,
                                     int32 preallocBlocks); // 0x272FD4
// globalsOffset = offset; dummyRaster zeroed except cFlags =
// 0x80; rasterSP = 0; rasterStack[0] = &dummyRaster (stack[1..9]
// NOT cleared, quirk); raster freelist created with
// rasterTKList.sizeOfStruct/blockSize/align 4/preallocBlocks.
// Success: numInstances++, return instance. Failure: return
// nullptr with the globals already reset (quirk).
void* _rwRasterOpen(void* instance, int32 offset,
                    int32 size);                           // 0x272FE8
