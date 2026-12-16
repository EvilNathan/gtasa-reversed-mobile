#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TxdStore.h"       // CTxdStore, RwTexture/RwRaster/CRGBA
                            // (via TextureDatabaseRuntime.h ->
                            // Sprite2d.h, canonical layouts)

// CCustomRoadsignMgr — original in Renderer/CustomRoadsignMgr.cpp
// (DWARF decl CustomRoadsignMgr.h:34, size 0x01, static-only, no
// vtable; ctor/dtor declared at :37/:38 but no C1/C2/D1/D2 symbol
// exists in the locked build, so none is declared here). Bodies
// in CustomRoadsignMgr.cpp from the arm64 disassembly of the
// locked target at 0x6C908C..0x6C9C88 (libGTASA.so SHA-256
// 12527bfd...): all 12 ledger rows for this TU (10 methods plus
// the file-static SetTextureMatCB 0x6C95C8 and SetMaterialAlphaCB
// 0x6C9620, both defined in the .cpp with their _ZL mangling).
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Return types from DWARF: Initialise/RenderTest bool8 (typedef
// of uint8, Core/dma.h), CreateRoadsignTexture RwTexture*,
// SetupRoadsignAtomic/SetAtomicAlpha/CreateRoadsignAtomicA/
// CreateRoadsignAtomic/RenderRoadsignAtomic RpAtomic*,
// Shutdown/DebugDrawInternalTexture void. Accessibility from
// DWARF: CreateRoadsignTexture/CreateRoadsignAtomicA/
// SetupRoadsignAtomic/SetAtomicAlpha and pCharsetTex are
// private, the rest public.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Entity.cpp carries a partial stand-in spelling
//   CreateRoadsignAtomic's last parameter uint16 (mangled ...it)
//   instead of uint8 (...ih) and RenderRoadsignAtomic as void;
//   the ...it alias does not bind to the real symbol. Replace
//   with an include of this header. tests/test_entity.cpp and
//   tests/collision_stubs.cpp weak-stub the same wrong ...it
//   name plus the correct RenderRoadsignAtomic name; the strong
//   definitions in the .cpp win for the latter.
// - Sprite2d.h (pulled in via TxdStore.h) defines the canonical
//   RwRaster/RwTexture/CRGBA layouts used here; do not include
//   CarFXRenderer.h/PostEffects.h (duplicate layouts) in the
//   same TU. bool8 below duplicates Core/SurfaceInfos.h's alias
//   (same type, redeclaration is legal).

using bool8 = uint8; // Core/dma.h:154 (DWARF)

struct RpAtomic;   // RenderWare, incomplete here
struct RpGeometry; // RenderWare, incomplete here
struct RpMaterial; // RenderWare, incomplete here
struct RpTriangle; // RenderWare, incomplete here
struct RwFrame;    // RenderWare, incomplete here

class CCustomRoadsignMgr {
public:
    // 0x6C908C: FindTxdSlot("particle"), PushCurrentTxd,
    // SetCurrentTxd(slot, nullptr), pCharsetTex =
    // RwTextureRead("roadsignfont", nullptr) with the uint16 at
    // texture +0x60 (filterAddressing low half, INFERENSI name)
    // set to 0x3301, PopCurrentTxd, then pLockedCharsetRaster =
    // RwRasterLock(pCharsetTex->raster, 0, 2). Always returns 1;
    // no null check on the texture (quirk kept).
    static bool8 Initialise();
    // 0x6C9110: if pCharsetTex, unlock its raster when
    // pLockedCharsetRaster is set (and null that), then destroy
    // the texture and null pCharsetTex. A stale locked pointer
    // survives when pCharsetTex is already null (quirk kept).
    static void Shutdown();
    // 0x6C9B48: null line pointers are replaced by a shared
    // stack buffer holding " " before forwarding to
    // CreateRoadsignAtomicA with every other argument unchanged.
    static RpAtomic* CreateRoadsignAtomic(float width, float height,
                                          int32 numLines, char* line1,
                                          char* line2, char* line3,
                                          char* line4,
                                          int32 numLetters,
                                          uint8 palette);
    // 0x6C9BC0: squared distance from cameraPos to the atomic
    // frame's modelling position; > 250000 returns the atomic
    // untouched, < 1600 (or NaN, quirk) sets render state 30 to
    // 100 and alpha 255, otherwise alpha =
    // (int)((250000 - distSq) / 248400 * 254). Then tail-calls
    // the atomic's render callback at +0x70 and returns its
    // result.
    static RpAtomic* RenderRoadsignAtomic(RpAtomic* atomic,
                                          const CVector& cameraPos);
    // 0x6C915C: bare "return 1", argument ignored.
    static bool8 RenderTest(const CVector& pos);
    // 0x6C9164: bare ret.
    static void DebugDrawInternalTexture();

private:
    // 0x6C9168: raster numLetters*8 x 16, depth 32, flags
    // 0x1504; each of the numLetters bytes (read regardless of
    // any NUL, quirk) blits a 32-byte x 16-row glyph from the
    // locked charset raster via two 94-entry offset tables
    // (bytes outside 0x21..0x7E use offset 0xD000). Then unlock,
    // raster privateFlags (+0x40) |= 0x200, RwTextureCreate,
    // name = first 10 bytes of the text, filterAddressing low
    // byte = 2. Failure paths destroy the raster (without
    // unlocking when the lock had succeeded, quirk) and return
    // nullptr.
    static RwTexture* CreateRoadsignTexture(char* text,
                                            int32 numLetters);
    // 0x6C9628: one material + texture per line, a quad strip
    // geometry (4 verts / 2 triangles per line), white prelit,
    // per-line UVs (0,1)(1,1)(1,0)(0,0), bounding sphere from
    // the morph target, then atomic + identity frame. Palette
    // 1/2/3 tint the material colour, every other value leaves
    // it white (TERAMATI formula in the .cpp). numLines > 4
    // overruns the 4-entry stack arrays in the original too
    // (quirk, BELUM TERBUKTI what it corrupts); numLines <= 0
    // still creates geometry/atomic with wrapped counts.
    static RpAtomic* CreateRoadsignAtomicA(float width, float height,
                                           int32 numLines, char* line1,
                                           char* line2, char* line3,
                                           char* line4,
                                           int32 numLetters,
                                           uint8 palette);
    // 0x6C9574: CreateRoadsignTexture, then
    // RpGeometryForAllMaterials(atomic->geometry,
    // SetTextureMatCB, texture); returns the atomic, or nullptr
    // when the texture failed. The texture is not destroyed
    // here (the material keeps it, INFERENSI refcounting).
    static RpAtomic* SetupRoadsignAtomic(RpAtomic* atomic, char* text,
                                         int32 numLetters);
    // 0x6C95EC: RpGeometryForAllMaterials(atomic->geometry,
    // SetMaterialAlphaCB, (void*)(alpha & 0xFF)); returns the
    // atomic. No null check on atomic/geometry (quirk kept).
    static RpAtomic* SetAtomicAlpha(RpAtomic* atomic, uint8 alpha);

    static RwTexture* pCharsetTex; // 0xCC7EE0
};
VALIDATE_SIZE(CCustomRoadsignMgr, 0x1);
