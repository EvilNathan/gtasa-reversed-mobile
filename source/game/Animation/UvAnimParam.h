#pragma once

#include "UvAnimLinear.h" // RpUVAnimInterpKeyFrame (0x28, data at
                          // 0x10), RpUVAnimKeyFrame (0x28, data
                          // at 0x0C), RpUVAnimParamKeyFrameData
                          // (0x18) and rpUVAnimPivot/InvPivot via
                          // RpUvAnim.h

// RWMBR/SDK/plugin/uvanim/param.cpp free functions (6 ledger
// symbols, 0x25E568..0x25E7B0) reimplemented in UvAnimParam.cpp
// from the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF decl lines in param.cpp: Apply 101, Interpolate 129,
// Blend 178, MulRecip 215, Add 277, DataInitFromMatrix 313
// (the last returns RpUVAnimParamKeyFrameData*, TERAMATI).
// Param data is theta/s0/s1/skew/x/y (rpuvanim.h:186, layout
// canonical in RpUvAnim.h).
//
// Frame layouts (TERAMATI, cf. UvAnimLinear.h): an anim
// keyframe carries data at +0x0C after prevFrame/time; an
// interpolated keyframe carries it at +0x10 after the two frame
// pointers (size 0x28, the interpKeyFrameSize in
// _rpUVAnimParamInterpolatorInfo). Interpolate reads anim
// frames and writes an interp frame; Blend uses interp frames
// throughout.
//
// Quirks preserved (TERAMATI):
// - Apply reads its keyframe at the ANIM layout (theta at
//   +0x0C, s0/s1/skew/x/y at +0x10..+0x20), although the
//   caller passes an interp frame (data at +0x10), so theta
//   is the high half of keyFrame2 and every other field is
//   shifted by one float (s0 read is the interp theta, etc.;
//   interp y at +0x24 is never read). Reproduced exactly;
//   the inlined param path in RpMaterialUVAnimApplyUpdate
//   reads +0x0C the same way. Matrix built before the pivot
//   rotation: right=(s0,skew,0), up=(0,s1,0), at=(0,0,0)
//   (not identity at.z=1), pos=(x,y,0), flags/pads untouched;
//   then RwMatrixUpdate, translate by rpUVAnimPivot
//   (-0.5,-0.5,0), rotate about (0,0,1) by theta/pi*180
//   degrees, translate by rpUVAnimInvPivot (0.5,0.5,0), all
//   POSTCONCAT (2).
// - Interpolate/Blend wrap the theta delta by +-2pi only
//   when it is strictly outside [-pi, pi] (exactly +-pi and
//   NaN pass through unadjusted); the other five fields lerp
//   plainly. Interpolate does not clamp alpha; equal frame
//   times divide by zero. customData is unused.
// - Add and MulRecip are empty (a bare ret): they touch
//   nothing, unlike their linear counterparts.
// - DataInitFromMatrix copies the whole matrix (flags/pads
//   included), sets theta = atan2f(-up.x, right.x), then
//   pivot-translates, rotates by theta/pi*-180 degrees about
//   (0,0,1), inverse-pivot-translates (all POSTCONCAT), and
//   reads s0=right.x, skew=right.y, s1=up.y, x/y=pos.x/y
//   from the result. Returns data.
// - No null checks anywhere.
//
// Integration conflicts (do not edit those files from here):
// - RpUvAnim.cpp declares the five callbacks locally with
//   identical signatures; compatible, dedupe by including
//   this header at integration.
// - tests/test_rp_uv_anim.cpp strong-defines the five
//   callbacks as fakes; linking it together with
//   UvAnimParam.cpp would duplicate symbols until those
//   fakes are made weak/removed at integration.
// - tests/collision_stubs.cpp weak-stubs all five callbacks;
//   the strong definitions here win where linked.
//
// BELUM TERBUKTI: nothing beyond the interp-frame struct name
// inherited from UvAnimLinear.h (layout TERAMATI, name
// INFERENSI).

VALIDATE_OFFSET(RpUVAnimParamKeyFrameData, theta, 0x0);
VALIDATE_OFFSET(RpUVAnimParamKeyFrameData, s0, 0x4);
VALIDATE_OFFSET(RpUVAnimParamKeyFrameData, s1, 0x8);
VALIDATE_OFFSET(RpUVAnimParamKeyFrameData, x, 0x10);

// --- param.cpp API (addresses TERAMATI) --------------------------
void RpUVAnimParamKeyFrameApply(void* matrix, void* keyFrame);
                                    // 0x25E568, see quirks above
void RpUVAnimParamKeyFrameInterpolate(void* out, void* in1,
                                      void* in2, float time,
                                      void* customData);
                                    // 0x25E634, customData unused
void RpUVAnimParamKeyFrameBlend(void* out, void* in1, void* in2,
                                float alpha); // 0x25E6F4
void RpUVAnimParamKeyFrameMulRecip(void* out, void* in);
                                    // 0x25E7A8, empty (bare ret)
void RpUVAnimParamKeyFrameAdd(void* out, void* in1, void* in2);
                                    // 0x25E7AC, empty (bare ret)
RpUVAnimParamKeyFrameData* RpUVAnimParamKeyFrameDataInitFromMatrix(
    RpUVAnimParamKeyFrameData* data, const RwMatrixTag* matrix);
                                    // 0x25E7B0, returns data
