#pragma once

#include "RealTimeShadow.h" // CRealTimeShadow / CShadowCamera /
// RpAtomic fwd (canonical for this TU, reused as-is)

// RealTimeShadowFree — the 3 remaining game symbols of the
// original Renderer/RealTimeShadow.cpp TU that were still
// unmapped in the ledger (CShadowCamera, CRealTimeShadow and
// CRealTimeShadowManager are already reversed in
// ShadowCamera.cpp / RealTimeShadow.cpp /
// RealTimeShadowManager.cpp; the _GLOBAL__sub_I_ library row
// is not a game function). Reimplemented from the arm64
// disassembly/DWARF of the locked target build (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd6
// 61da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. DWARF decl lines: ShCamStdClumpRenderCB
// RealTimeShadow.cpp:217, ShCamStdClumpRenderVehicleCB :227,
// Im2DRenderQuad :1096; DWARF carries no parameter names for
// these three, so the names below are INFERENSI.
//
// Layouts (TERAMATI): RpAtomic flags byte +0x02 (bit 2 =
// renderable here, INFERENSI name) and renderCallBack +0x70
// (full RpAtomic layout size 0xA8 in Renderer/RwClump.h —
// not included here, it pulls ClothesBuilder.h whose
// RwSphere duplicates RealTimeShadow.h's; the two fields are
// reached by offset in the .cpp). RwOpenGLVertex stride
// 0x1C {x,y,z,rhw,colour,s,t} is defined in the .cpp
// (Renderer/PostEffects.h / Mirrors.h define it too).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - ShadowCamera.cpp already carries static copies of both
//   callbacks (shCamStdClumpRenderCB /
//   shCamStdClumpRenderVehicleCB) for CShadowCamera::Update;
//   those should be replaced by these originals, which is
//   also what keeps the statics referenced in the real TU.
// - Mirrors.cpp declares Im2DRenderQuad as returning void;
//   DWARF says RwBool (= int32) and the body returns 1.
//
// Quirks preserved (TERAMATI, details in the .cpp):
// - Neither callback null-checks the atomic; the void* data
//   argument is ignored by both.
// - ShCamStdClumpRenderCB restores a null old callback as
//   AtomicDefaultRenderCallBack, not as null.
// - ShCamStdClumpRenderVehicleCB renders only when flag bit
//   2 is set AND the current callback is not
//   CVisibilityPlugins::RenderVehicleReallyLowDetailCB; it
//   never swaps the callback.
// - Im2DRenderQuad ignores RwIm2DRenderPrimitive_BUGFIX's
//   result and always returns 1; all four vertices are
//   colour 0xFFFFFFFF and share z/rhw; UVs run
//   (uv,uv) (uv,uv+1) (uv+1,uv) (uv+1,uv+1) in tristrip
//   order (primitive type 4).

// 0x6DB6B0, size 72, static (_ZL...). Swaps the atomic's
// render callback to AtomicDefaultRenderCallBack, renders,
// restores the old callback (or the default when it was
// null), returns the atomic.
static RpAtomic* ShCamStdClumpRenderCB(RpAtomic* atomic,
                                       void* data);

// 0x6DB66C, size 68, static (_ZL...). Renders via
// AtomicDefaultRenderCallBack only under the quirk above;
// returns the atomic either way.
static RpAtomic* ShCamStdClumpRenderVehicleCB(RpAtomic* atomic,
                                              void* data);

// 0x6DBE74, size 120. RwBool (DWARF) = int32. Draws the
// axis-aligned quad (x1,y1)-(x2,y2) at depth z with the
// given rhw and UV base (arg7 name INFERENSI; Mirrors.cpp
// passes 0.0f) as a 4-vertex tristrip; always returns 1.
int32 Im2DRenderQuad(float x1, float y1, float x2, float y2,
                     float z, float rhw, float uv);
