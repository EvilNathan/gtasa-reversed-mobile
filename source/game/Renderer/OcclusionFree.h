#pragma once

#include "Occlusion.h" // COcclusionLine / CActiveOccluder layout
                       // (canonical, VALIDATE_SIZE/OFFSET there)

// OcclusionFree — the 7 remaining Renderer/occlusion.cpp
// symbols that were still unmapped in the ledger: the 5 free
// helpers plus the 2 CActiveOccluder methods (declared in
// Occlusion.h, defined in OcclusionFree.cpp). Reimplemented
// from the arm64 disassembly of the locked target build
// (SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348
// bd661da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// DWARF (Renderer/occlusion.cpp): CalcScreenCoors :66 and
// :91, DoesInfiniteLineCrossFiniteLine :113,
// DoesInfiniteLineTouchScreen :125, IsPointInsideLine :441,
// CActiveOccluder::IsPointWithinOcclusionArea :918
// (occlusion.h:96), CActiveOccluder::IsPointBehindOccluder
// :938 (occlusion.h:97). Parameter names are the DWARF
// names; CalcScreenCoors' COccVector is a DWARF typedef for
// CVector (occlusion.cpp:38, see Occluder.h), so the
// mangling is the CVector one. The side value shared by
// IsPointInsideLine / DoesInfiniteLineCrossFiniteLine /
// IsPointWithinOcclusionArea is
//   (TestX - BaseX) * DeltaY - (TestY - BaseY) * DeltaX
// computed with a fused multiply-subtract (fnmsub =
// Sn*Sm - Sa; batch67 sign correction, see
// OcclusionFree.cpp IsPointInsideLine).
//
// Quirks preserved (TERAMATI, details in OcclusionFree.cpp):
// - CalcScreenCoors stores the camera-space point into
//   *pResult before the z test, so a rejected point (z <= 1,
//   NaN included) still leaves the raw camera-space xyz
//   there; the scales are not touched on rejection.
// - DoesInfiniteLineCrossFiniteLine returns true for a NaN
//   side product (ARM cset lt is true when unordered), and
//   DoesInfiniteLineTouchScreen inherits that: a NaN base
//   "touches" the screen. IsPointInsideLine is the mirror:
//   NaN never counts as inside.
// - IsPointWithinOcclusionArea / IsPointBehindOccluder
//   return true when LinesUsed / FacesUsed is < 1 (zero or
//   negative), and loop past the 6 lines / 3 faces if the
//   count says so, as the original does.
// - DoesInfiniteLineTouchScreen's inlined edge tests use
//   plain multiply/subtract, not the fnmsub of the
//   out-of-line DoesInfiniteLineCrossFiniteLine, so the two
//   can disagree in the last ulp (INFERENSI: compiler
//   algebra on the inlined calls, DWARF call lines
//   130..133).

// 0x6D2D80, size 240 (ledger says 280; the symbol size and
// DWARF high_pc 0x6D2E70 both say 240). Projects In through
// TheCamera.m_viewMatrix; on success pResult->x/y are screen
// coordinates, pResult->z stays the camera-space depth, and
// *pScaleX / *pScaleY are recipZ * screen size * 70 / FOV.
bool CalcScreenCoors(const CVector& In, CVector* pResult,
                     float* pScaleX, float* pScaleY);

// 0x6D2E70, size 136. Same projection without the scales.
bool CalcScreenCoors(const CVector& In, CVector* pResult);

// 0x6D2EF8, size 48. True when the finite segment's
// endpoints lie on strictly opposite sides of the infinite
// line (Base, Delta); an endpoint on the line is false, a
// NaN product is true (quirk above).
bool DoesInfiniteLineCrossFiniteLine(float Finite1X,
                                     float Finite1Y,
                                     float Finite2X,
                                     float Finite2Y, float BaseX,
                                     float BaseY, float DeltaX,
                                     float DeltaY);

// 0x6D2F28, size 200. True when Base is strictly inside the
// RsGlobal screen rectangle (Delta ignored, even NaN), or
// the infinite line (Base, Delta) crosses any screen edge.
bool DoesInfiniteLineTouchScreen(float BaseX, float BaseY,
                                 float DeltaX, float DeltaY);

// 0x6D3274, size 28. True when the side value of the test
// point against the line is >= Radius.
bool IsPointInsideLine(float LineBaseX, float LineBaseY,
                       float LineDeltaX, float LineDeltaY,
                       float TestPointX, float TestPointY,
                       float Radius);

// CActiveOccluder::IsPointWithinOcclusionArea (0x6D4A78,
// size 92) and CActiveOccluder::IsPointBehindOccluder
// (0x6D4AD4, size 172) are declared in Occlusion.h and
// defined in OcclusionFree.cpp.
