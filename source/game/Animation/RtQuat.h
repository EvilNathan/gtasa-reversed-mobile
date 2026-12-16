#pragma once

#include "RpAnimBlend.h" // RtQuat (0x10), RwBool, RwV3d /
                         // RwMatrixTag via AnimBlendAssociation.h

// RWMBR/SDK/tool/quat/rtquat.cpp free functions (8 ledger
// symbols, 0x2B6854..0x2B7060) reimplemented in RtQuat.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (see ledger). Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts (DWARF): RtQuat rtquat.h:61, size 0x10, x/y/z/w at
// 0x00/0x04/0x08/0x0C (canonical in RpAnimBlend.h);
// RwMatrixTag size 0x40, right/up/at/pos rows at
// 0x00/0x10/0x20/0x30 (canonical via AnimBlendAssociation.h);
// RwV3d size 0x0C. The 3 QuatFrom*DiagDomMatrix helpers are
// file-static in the target (_ZL... mangling) and live only in
// RtQuat.cpp.
//
// Behaviour (TERAMATI):
// - RtQuatConvertFromMatrix returns RwBool (quat && matrix),
//   no error report on null. Trace > 0 takes the w-dominant
//   path; otherwise the largest diagonal wins, ties broken
//   towards Z, then Y (m00 == m11 picks Y, max == m22 picks
//   Z). All paths use _rwSqrt (table approximation, not libm)
//   and scale = 0.5f / sqrtResult, dominant component =
//   0.5f * sqrtResult.
// - RtQuatRotate: angle is degrees; half-angle factor
//   0.008726646f (pi/360) at 0x71A1C0, sinf then cosf, axis
//   normalised into the imaginary part by RwV3dNormalize
//   (its error/length result ignored), imaginary part scaled
//   by sin(half). Combine 0 replaces, 1 is old (x) temp,
//   2 is temp (x) old (Hamilton product, w last). Null quat
//   or axis reports _rwerror(0x80000016) and returns null;
//   any other combine value reports
//   _rwerror(0x80000003, "Invalid combination type") and
//   returns null, quat untouched.
// - RtQuatQueryRotate: axis = imag / sinHalf (0 when
//   sinHalf <= 0, so a zero/identity quat yields a zero axis),
//   half = atan2f(sinHalf, w); when half > pi/2
//   (1.57079637f at 0x710A20) the axis is negated and the
//   angle is (pi - half) * 114.59155f, else half *
//   114.59155f (2*180/pi at 0x71A1C4), i.e. degrees in
//   [0, 180]. Null argument reports _rwerror(0x80000016)
//   and returns null; otherwise returns quat.
// - RtQuatTransformVectors: NO null checks; the quat is
//   dereferenced before the count test, so count <= 0 still
//   reads quat (and writes nothing). Per vector:
//   out = (w*w - |imag|^2) * in + 2*(imag.in) * imag
//         + 2w * (imag x in).
//   Quirk: the (w*w - |imag|^2) * in term re-reads `in`
//   AFTER the partial result was stored to `out`, so
//   out == in does NOT rotate correctly in the original
//   (scalar and NEON paths alike); preserved here.
//   Return type RwV3d* is INFERENSI (x0/out is preserved
//   untouched in the target, TERAMATI).
// - RtQuatModulus: _rwSqrt(x*x + y*y + z*z + w*w), no null
//   check. Sum order TERAMATI: y*y first, then + x*x,
//   + z*z, + w*w (fused multiply-adds).
//
// Integration conflicts (do not edit those files from here):
// - Renderer/RwMatrix.h and Renderer/RwFrame.h define their
//   own RwOpCombineType (same values); do not include either
//   next to this header until deduped at integration.
// - Objects/Object.h, Core/Physical.h, Peds/Ped.h carry
//   identical local RtQuat copies; same restriction.

VALIDATE_OFFSET(RtQuat, x, 0x0);
VALIDATE_OFFSET(RtQuat, y, 0x4);
VALIDATE_OFFSET(RtQuat, z, 0x8);
VALIDATE_OFFSET(RtQuat, w, 0xC);
VALIDATE_OFFSET(RwMatrixTag, right, 0x0);
VALIDATE_OFFSET(RwMatrixTag, up, 0x10);
VALIDATE_OFFSET(RwMatrixTag, at, 0x20);
VALIDATE_OFFSET(RwV3d, z, 0x8);

// RwOpCombineType (bamatrix.h). Values TERAMATI here:
// 0 replace, 1 old (x) temp, 2 temp (x) old; enumerator
// names INFERENSI (agree with RwMatrix.h).
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

RwBool RtQuatConvertFromMatrix(RtQuat* quat,
                               const RwMatrixTag* matrix); // 0x2B6854
RtQuat* RtQuatRotate(RtQuat* quat, const RwV3d* axis,
                     float angle,
                     RwOpCombineType combineOp); // 0x2B6AF8
const RtQuat* RtQuatQueryRotate(const RtQuat* quat, RwV3d* axis,
                                float* angle); // 0x2B6D20
RwV3d* RtQuatTransformVectors(RwV3d* out, const RwV3d* in,
                              int32 count,
                              const RtQuat* quat); // 0x2B6E3C
float RtQuatModulus(RtQuat* quat);                 // 0x2B7044
