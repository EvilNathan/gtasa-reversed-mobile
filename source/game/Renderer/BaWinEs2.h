#pragma once

#include "BaIntoGl.h" // _rwGlRasterExt / dgGGlobals /
                      // RasterExtOffset / RwDevice / RwBool
                      // (canonical)

// BaWinEs2 — original RWMBR/SDK/driver/mbr/bawines2.cpp.
// All 8 ledger symbols of that TU (0x242F2C..0x2431E0) are
// reimplemented in BaWinEs2.cpp from the arm64 disassembly /
// DWARF / relocations of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting). Status: reversed, NOT verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// No new struct is defined here: the only layouts touched
// are canonical ones with their own VALIDATEs —
// _rwGlRasterExt (0x28, BaIntoGl.h), RwDevice (0x68,
// RwDevice.h; case 4 below memcpy's exactly sizeof it),
// RwRwDeviceGlobals (0x10, BaIntoGl.h) and RenderQueue
// (0x430, RenderQueue.h via BaIntoGl.h). Return types are
// DWARF of the locked build (RwBool except RwInt32 for the
// window-height / z-buffer-depth getters and void* for the
// raster-context ctor); parameter types are exact from the
// mangled names. The RwDeviceSystemRequest enumerator
// spellings are BELUM TERBUKTI (see RwDevice.h), so the
// request codes stay numeric.
//
// _rwOpenGLSystem request table (TERAMATI jump table at
// 0x70BFE0, 23 entries; request compared unsigned against
// 22, so negative / > 22 requests return 0):
//   0  return _rwOpenGLOpen() != 0
//   1  _rwOpenGLClose(); return 1
//   2  texture type from RQCaps[5]/[4]/[3] (see .cpp), then
//      _rwOpenGLSetInitialRenderState(); return 1
//   3  _rwOpenGLRenderStateClose(); return 1
//   4  *(RwDevice*)out = *_rwDeviceGetHandle();
//      _rwOpenGLIm2DOpen((RwDevice*)out);
//      dgGGlobals.memFuncs = (RwMemoryFunctions*)in; return 1
//   5  *(int32*)out = 1; return 1
//   6  numIn != 0: return 0. Else *(int32*)out[4] =
//      {OS_ScreenGetWidth(), OS_ScreenGetHeight(), 32, 1};
//      return 1
//   7, 8, 9, 18   return 1 (no-op)
//   10, 15        *(int32*)out = 0; return 1
//   11 _rwOpenGLSetStandards((int32 (**)(void*, void*,
//      int32))out, numIn); return 1
//   19 *(int32*)out = _rwOpenGLGetMaxSupportedTextureSize();
//      return 1
//   22 *(uint16*)out = 2; return 1 (upper bytes untouched)
//   12, 13, 14, 16, 17, 20, 21 and everything else: return 0
//
// Quirks preserved (TERAMATI, details in BaWinEs2.cpp):
// - The raster plugin extension ctor is a bare ret: it
//   returns the object pointer and initialises nothing, so
//   the _rwGlRasterExt block keeps whatever the plugin
//   allocator left in it. No dtor / copy callbacks.
// - _rwDeviceRegisterPlugin stores the offset into
//   RasterExtOffset even on failure and returns
//   offset >= 0 (so offset 0 counts as success).
// - Case 2 checks RQCaps[5], then [4], then [3], calling
//   _rwSetES2TextureType for each set cap, so the last
//   matching cap wins (DXT over ATC over PVR).
// - _rwOpenGLRasterShowRaster ignores all three arguments.
//   It finishes the queue, then either decrements skipFrame
//   (queueing no swap) or queues rqSwapBuffers; the
//   emu_ArraysProcessQueue(0) + alt-target bind /
//   RQRenderTarget::Select(nullptr, true) tail runs either
//   way. The opcode is queued BEFORE the command mutex is
//   obtained (only the mainPointer commit is under it), and
//   the commit is an atomic fetch_add of the snapshot delta
//   mainWorkPointer - mainPointer, not a plain store.
// - Stencil depth is hard-coded: select always succeeds
//   (argument ignored), get always reports 8. Z-buffer
//   depth is hard-coded 16. Window height is just
//   OS_ScreenGetHeight() (tail call).
//
// Integration note: _rwGLRasterContextCtor is file-static
// in the target (_ZL22_rwGLRasterContextCtorPvii,
// 0x242F70); it is declared here with that asm label and
// external binding so the host test can reach it. The
// symbol name is exact; only the binding differs (T vs t).
// RwDevice.cpp already declares _rwDeviceRegisterPlugin
// locally (matching signature); BaIntoGl.cpp declares
// _rwOpenGLGetEngineWindowHeight /
// _rwOpenGLGetEngineZBufferDepth locally (matching).
// dgGGlobals / RasterExtOffset are defined in BaIntoGl.cpp,
// renderQueue / RQCaps / skipFrame in their original TUs;
// the host test defines its own copies and must not link
// those TUs until deduped.

RwBool _rwDeviceRegisterPlugin(); // 0x242F2C, bawines2.cpp:130
void* _rwGLRasterContextCtor(void* object, int32 offset,
                             int32 size)
    asm("_ZL22_rwGLRasterContextCtorPvii"); // 0x242F70, :77
RwBool _rwOpenGLSystem(int32 request, void* out, void* in,
                       int32 numIn); // 0x242F74, :169
RwBool _rwOpenGLRasterShowRaster(void* out, void* in,
                                 int32 numIn); // 0x2430B0, :367
int32 _rwOpenGLGetEngineWindowHeight();  // 0x2431B8, :418
int32 _rwOpenGLGetEngineZBufferDepth();  // 0x2431BC, :432
RwBool _rwOpenGLSelectStencilBufferDepth(
    uint8 depth); // 0x2431C4, :448
RwBool _rwOpenGLGetStencilBufferDepth(
    uint8* depth); // 0x2431CC, :471
