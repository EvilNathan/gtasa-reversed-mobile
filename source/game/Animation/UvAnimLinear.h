#pragma once

#include "RpUvAnim.h" // RpUVAnimLinearKeyFrameData (0x18, uv[6]),
                      // RpUVAnimKeyFrame (0x28, data at 0x0C),
                      // RwMatrixTag via RtAnim.h

// RWMBR/SDK/plugin/uvanim/linear.cpp free functions (6 ledger
// symbols, 0x25E2F4..0x25E534) reimplemented in UvAnimLinear.cpp
// from the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF decl lines in linear.cpp: Apply 106, Interpolate 134,
// Blend 183, MulRecip 220, Add 280, DataInitFromMatrix 316
// (the last returns RpUVAnimLinearKeyFrameData*, TERAMATI).
// uv[6] is the 2x2 matrix rows (right.x/y, up.x/y) plus the
// translation (pos.x/y): TERAMATI in Apply/DataInitFromMatrix.
//
// Frame layouts: an anim keyframe (RpUVAnimKeyFrame, canonical
// in RpUvAnim.h) carries data at +0x0C after prevFrame/time; an
// interpolated keyframe carries it at +0x10 after the two frame
// pointers (size 0x28, the interpKeyFrameSize TERAMATI in
// _rpUVAnimLinearInterpolatorInfo). Interpolate reads anim
// frames and writes an interp frame; Apply/Blend/Add use interp
// frames throughout.
//
// Quirks preserved (TERAMATI):
// - Apply zeroes matrix at (not identity at.z = 1), leaves
//   flags/pads to the tail-called RwMatrixUpdate, which only
//   clears flag bits 0x20003.
// - Interpolate does not clamp alpha; equal frame times divide
//   by zero. customData is unused.
// - MulRecip reads BOTH frames at the anim layout (data +0x0C),
//   although RtAnimAnimationMakeDelta passes an interp frame as
//   `in` (data +0x10), so every `in` field is shifted by one
//   float (uv[0] read is the high half of keyFrame2). Its
//   second row is -(out.uv[0] + out.uv[2]) * in.uv[2] * recip
//   and -(out.uv[1] + out.uv[3]) * in.uv[2] * recip, i.e.
//   in.uv[2] serves both terms where an inverse multiply would
//   need in.uv[0]; reproduced exactly. A zero determinant skips
//   only the 2x2 part; the translation subtraction still runs.
// - No null checks anywhere.
//
// Integration conflicts (do not edit those files from here):
// - RpUvAnim.cpp declares the five callbacks locally with
//   identical signatures; compatible, dedupe by including this
//   header at integration.
//
// BELUM TERBUKTI: the interp-frame struct name below (no DWARF
// type of that spelling; layout TERAMATI, name INFERENSI).

// Interpolated UV keyframe, size 0x28 (layout TERAMATI).
struct RpUVAnimInterpKeyFrame {
    RpUVAnimKeyFrame* keyFrame1; // 0x00
    RpUVAnimKeyFrame* keyFrame2; // 0x08
    RpUVAnimKeyFrameData data;   // 0x10
};
VALIDATE_SIZE(RpUVAnimInterpKeyFrame, 0x28);
VALIDATE_OFFSET(RpUVAnimInterpKeyFrame, keyFrame2, 0x8);
VALIDATE_OFFSET(RpUVAnimInterpKeyFrame, data, 0x10);
VALIDATE_OFFSET(RpUVAnimKeyFrame, data, 0xC);
VALIDATE_OFFSET(RpUVAnimLinearKeyFrameData, uv, 0x0);

// --- linear.cpp API (addresses TERAMATI) -------------------------
void RpUVAnimLinearKeyFrameApply(void* matrix, void* keyFrame);
                                    // 0x25E2F4, tail RwMatrixUpdate
void RpUVAnimLinearKeyFrameInterpolate(void* out, void* in1,
                                       void* in2, float time,
                                       void* customData);
                                    // 0x25E330, customData unused
void RpUVAnimLinearKeyFrameBlend(void* out, void* in1, void* in2,
                                 float alpha); // 0x25E3B8
void RpUVAnimLinearKeyFrameMulRecip(void* out, void* in);
                                    // 0x25E434, see quirks above
void RpUVAnimLinearKeyFrameAdd(void* out, void* in1, void* in2);
                                    // 0x25E4B0, 2x2 mul + transl. add
RpUVAnimLinearKeyFrameData* RpUVAnimLinearKeyFrameDataInitFromMatrix(
    RpUVAnimLinearKeyFrameData* data, const RwMatrixTag* matrix);
                                    // 0x25E534, returns data
