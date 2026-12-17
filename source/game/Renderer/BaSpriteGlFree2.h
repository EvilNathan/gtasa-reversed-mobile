#pragma once

#include "BaSpriteGl.h" // RwRaster / RwRect / _rwGlRasterExt /
                        // RenderQueue (canonical)

// BaSpriteGlFree2 — the 2 file-static helpers of
// RWMBR/SDK/driver/mbr/basprigl.cpp left in the ledger
// (0x241E10, 0x242AA0), reimplemented in BaSpriteGlFree2.cpp
// from the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs arm64 copy before starting).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Types/layouts are canonical via BaSpriteGl.h; RwRaster
// fields past the pad are reached by DWARF byte offset in the
// .cpp (nOffsetX +0x28, nOffsetY +0x2A, cType +0x2C,
// cFormat +0x2E, privateFlags +0x40). Param names
// scaled/opaque are INFERENSI (see BaSpriteGl.h).
//
// Behaviour/quirks (TERAMATI, details in the .cpp): dispatch
// on CurrRasterTarget cType (0/4/5 CPU copy; 2 + raster
// 0/4/5 GL quad; 2 + raster 2 CPU copy; anything else 0);
// root-vs-curr size/offset mismatch resets viewport/scissor
// after any path; LockAndCopy ignores rect/scaled/opaque,
// copies raster->stride bytes x raster->height rows
// (unsigned) at the raster nOffset, paletted formats lock
// palettes then still fail the copy-format key and return 0,
// already-locked roots keep a null pixel base.
//
// Integration: BaSpriteGl.cpp holds anonymous-namespace
// copies of both helpers plus CurrRasterTarget (mangling
// _ZN12_GLOBAL__N_1..., not the ledger _ZL... names) and its
// wrappers use that copy. Delete those copies at integration
// and point the wrappers + _rwOpenGLSetRasterContext at the
// definitions here (asm labels keep _ZL mangling with global
// binding, FileLoaderFree pattern); until then linking both
// TUs gives two CurrRasterTarget states.
//
// BELUM TERBUKTI: original param names of both helpers.

// basprigl.cpp:53, 0x8901B8. Dereferenced unchecked (quirk).
extern RwRaster* CurrRasterTarget asm("_ZL16CurrRasterTarget");

// 0x241E10, basprigl.cpp:477.
RwBool OpenGLRasterRenderFunc(RwRaster* raster, RwRect* rect,
                              int32 scaled, int32 opaque)
    asm("_ZL22OpenGLRasterRenderFuncP8RwRasterP6RwRectii");
// 0x242AA0, basprigl.cpp:84. rect/scaled/opaque unread.
RwBool OpenGLLockAndCopyRasters(RwRaster* raster, RwRect* rect,
                                int32 scaled, int32 opaque)
    asm("_ZL24OpenGLLockAndCopyRastersP8RwRasterP6RwRectii");
