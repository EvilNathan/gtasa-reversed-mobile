#pragma once

// CPlaneTrail (Renderer/fluff.h:273, size 0x100) — the 3
// ledger functions are defined in PlaneTrail.cpp from the
// arm64 disassembly of the locked target: Init 0x6CA5D4,
// Render 0x6CA5E4, RegisterPoint 0x6CA734. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (DWARF/
// disassembly/relocations/nm of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The class layout is canonical in Renderer/MovingThings.h
// and is reused here, not redeclared: aPoints CVector[16]
// @0x00, aTimeWhenAdded uint32[16] @0xC0. No vtable, no
// ctor/dtor symbol in the locked binary (nm, TERAMATI);
// the 3 methods above are its only symbols.
//
// Quirks preserved (TERAMATI, details in PlaneTrail.cpp):
// - Init zeroes only aTimeWhenAdded; aPoints are left stale.
// - RegisterPoint: with aTimeWhenAdded[0] == 0, or younger
//   than 2001 ms (unsigned age), only aPoints[0] is
//   overwritten — in the young case the timestamp is NOT
//   refreshed, so points keep replacing slot 0 until the
//   original stamp is 2001 ms old. Only then do all 16
//   points/times shift one slot older (slot 15 dropped)
//   and slot 0 take the new point + a fresh time read. A
//   future timestamp wraps to a huge age and shifts.
// - Render: alpha is scaled by 110.0f and truncated
//   (fcvtzs); a zero result (incl. NaN alpha) draws and
//   expires nothing. Points with unsigned age >= 30001 ms
//   are expired in place (time zeroed) even if fewer than
//   2 vertices survive and nothing is drawn; age exactly
//   30000 still emits a vertex with colour alpha 0. Vertex
//   colour is white with alpha byte trunc(min((30000-age)
//   /10000, 1) * (float)scaledAlpha), low byte only, so a
//   negative alpha wraps into the byte. Only pos+colour of
//   each TempVertexBuffer vertex are written; normal/u/v
//   stay stale. Render states are set before the transform
//   and never restored; if RwIm3DTransform returns null,
//   neither the indexed draw nor RwIm3DEnd runs.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/MovingThings.h comments claim these methods
//   have "no symbol in the locked binary (inlined)" and
//   Renderer/PlaneTrails.h calls them "not yet reversed";
//   nm proves all 3 exist (0x6CA5D4/0x6CA5E4/0x6CA734) —
//   update those comments. CPlaneTrails::Init duplicates
//   the Init zeroing inline (as the original inlines it).
// - tests/test_plane_trails.cpp and tests/
//   collision_stubs.cpp weak-stub Render/RegisterPoint;
//   the strong definitions here win where linked.
//   collision_stubs.cpp also weak-stubs the RwIm3D*/state
//   externals and TempVertexBuffer (as a function-shaped
//   stub) — same addresses, dedupe deliberately.
// - TempVertexBuffer is declared with other vertex types
//   in Sprite2d.cpp/Shadows.h/WaterLevel.cpp; here it is
//   RxObjSpace3DVertex[] (0x24 stride, as in Mirrors.h/
//   Rope.cpp/BrightLights.cpp), redeclared locally in the
//   .cpp to avoid their header chains.
//
// BELUM TERBUKTI: device behaviour (no A/B run); the
// symbolic names of render states 12/10/11/1, primitive
// type 1 and transform flags 0x18 (values TERAMATI, names
// not checked against RenderWare headers here); original
// ctor semantics (none emitted; aPoints relies on
// CVector's canonical zero default / .bss zeroing).

#include "MovingThings.h" // CPlaneTrail (canonical)

VALIDATE_SIZE(CPlaneTrail, 0x100);
VALIDATE_OFFSET(CPlaneTrail, aPoints, 0x0);
VALIDATE_OFFSET(CPlaneTrail, aTimeWhenAdded, 0xC0);
