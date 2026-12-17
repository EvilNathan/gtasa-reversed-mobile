#pragma once

#include "RpAnimBlend.h" // RtQuat (0x10), RwBool, RwV3d /
                         // RwMatrixTag (0x40) via the canonical
                         // Maths/Quaternion.h chain

// RWMBR/SDK/tool/slerp/rtslerp.cpp free functions (7 ledger
// symbols, 0x2B7060..0x2B7990) reimplemented in RtSlerp.cpp
// from the arm64 disassembly of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (see ledger). Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. This header is the canonical
// owner of RtSlerp / RtQuatSlerpCache / RtQuatSlerpArgandCache.
//
// Layouts (DWARF rtslerp.h): RtSlerp :60 size 0x30,
// RtQuatSlerpCache :82 size 0x28, RtQuatSlerpArgandCache :104
// size 0x20; member names/offsets below are the DWARF ones.
// RwMatrix is the DWARF typedef of RwMatrixTag (startMat /
// endMat are RwMatrix* in DWARF, RwMatrixTag* in mangling).
//
// Behaviour (TERAMATI):
// - RtSlerpCreate: engine alloc (RwEngineInstance block
//   +0x248) of 0x30; on failure reports _rwerror(0x80000013,
//   0x30) via RwErrorSet({0, code}) and returns null. Bit 0/1
//   of matRefMask mean startMat/endMat are references: the
//   pointer is left null here (Initialize fills it), otherwise
//   RwMatrixCreate() allocates an owned matrix. axis/angle/
//   useLerp are left uninitialised. The mask is re-read from
//   the struct after the first RwMatrixCreate.
// - RtSlerpInitialize: reference bits store mpMat1/mpMat2
//   directly, clear bits copy the full 0x40 matrix. Then
//   scratch = identity (flags 0xFFFFFFFF, pad words
//   uninitialised in the original, zero here -- deviation),
//   RwMatrixInvert(scratch, startMat),
//   RwMatrixTransform(scratch, endMat, POSTCONCAT),
//   RwMatrixQueryRotate(scratch, &axis, &angle, &vCentre)
//   (centre discarded). useLerp = (angle < 2.0f); a NaN angle
//   gives 0. Returns spSlerp. No null checks.
// - RtSlerpDestroy: RwMatrixDestroy on each owned (bit-clear)
//   matrix, then tail-calls the engine free (+0x250). Void in
//   DWARF; the free result is left in the return register.
//   No null check (matRefMask is dereferenced first).
// - RtSlerpGetMatrix: delta <= 0 copies startMat, delta >= 1
//   copies endMat (full 0x40, skipped when result already is
//   that matrix); a NaN delta falls into the middle path.
//   Middle + useLerp: the 12 vector floats (right/up/at/pos,
//   flags/pads of the result untouched) are lerped
//   start + (end - start) * delta, then right/up/at are
//   RwV3dNormalize'd in place (pos is not). End/start
//   components are preloaded but the start addend (and the
//   startMat pointer) is re-read per element (preserved;
//   result aliasing start/end still lerps correctly since
//   each element is read before its own store). Middle +
//   slerp: result = *startMat with pos zeroed (pad3 kept),
//   RwMatrixRotate(result, &axis, angle * delta, POSTCONCAT),
//   then pos = lerp of the preloaded start/end positions.
//   Always returns mpResultMat. No null checks.
// - RtSlerpSetLerp: useLerp = argument verbatim (any int32,
//   GetMatrix tests != 0). Void in DWARF, spSlerp left in the
//   return register.
// - RtQuatSetupSlerpCache: raFrom = *qpFrom; cosOm = dot
//   (order y, x, z, w fused); cosOm < 0 negates qpTo into
//   raTo and clamps cosOm to at most 1 from below -1,
//   otherwise raTo = *qpTo and cosOm = min(cosOm, 1).
//   omega = acosf(cosOm); nearlyZeroOm = (cosOm >= 0.99999f,
//   constant at 0x71A1C8); when not nearly zero both quats
//   are scaled by 1 / sinf(omega) so callers can weight by
//   sin((1-t)*omega) / sin(t*omega) directly. The original
//   inlines acosf/sinf polynomials; libm here is
//   mathematically equivalent, not bit-identical (same
//   deviation as StdKeyHAnim). No null checks.
// - RtQuatSetupSlerpArgandCache: qpTo is negated in a local
//   copy when dot(qpFrom, qpTo) < 0; logTo = log of that
//   copy, logBase = logTo - log(qpFrom), where
//   log(q) = (q.xyz * atan2f(|q.xyz|, q.w) / |q.xyz|, 0)
//   with the factor forced to 0 when |q.xyz| <= 0 (so an
//   identity quat logs to zero). |q.xyz| uses _rwSqrt
//   (table approximation), atan2f is the libm PLT call.
//   No null checks.
//
// Integration conflicts (do not edit those files from here):
// - Peds/BoneNode.h defines its own RtQuatSlerpCache (same
//   0x28 layout, fields q1/q2/theta/flag) and
//   Task/TaskUtilityLineUpPedWithCar.cpp a third local copy;
//   do not include either next to this header until deduped
//   at integration. BoneNode.cpp / the Task file declare
//   RtQuatSetupSlerpCache through asm labels with compatible
//   signatures.
// - RtQuat.h and Renderer/RwMatrix.h each define
//   RwOpCombineType (same values); RtSlerp.cpp defines its
//   own copy for the matrix externals, so do not include
//   either header into that TU until deduped.

struct RtSlerp {
    int32 matRefMask;       // 0x00
    uint32 pad0;            // 0x04
    RwMatrixTag* startMat;  // 0x08
    RwMatrixTag* endMat;    // 0x10
    RwV3d axis;             // 0x18
    float angle;            // 0x24
    RwBool useLerp;         // 0x28
    uint32 pad1;            // 0x2C
};
VALIDATE_SIZE(RtSlerp, 0x30);
VALIDATE_OFFSET(RtSlerp, matRefMask, 0x0);
VALIDATE_OFFSET(RtSlerp, startMat, 0x8);
VALIDATE_OFFSET(RtSlerp, endMat, 0x10);
VALIDATE_OFFSET(RtSlerp, axis, 0x18);
VALIDATE_OFFSET(RtSlerp, angle, 0x24);
VALIDATE_OFFSET(RtSlerp, useLerp, 0x28);

struct RtQuatSlerpCache {
    RtQuat raFrom;       // 0x00
    RtQuat raTo;         // 0x10
    float omega;         // 0x20
    RwBool nearlyZeroOm; // 0x24
};
VALIDATE_SIZE(RtQuatSlerpCache, 0x28);
VALIDATE_OFFSET(RtQuatSlerpCache, raFrom, 0x0);
VALIDATE_OFFSET(RtQuatSlerpCache, raTo, 0x10);
VALIDATE_OFFSET(RtQuatSlerpCache, omega, 0x20);
VALIDATE_OFFSET(RtQuatSlerpCache, nearlyZeroOm, 0x24);

struct RtQuatSlerpArgandCache {
    RtQuat logTo;   // 0x00
    RtQuat logBase; // 0x10
};
VALIDATE_SIZE(RtQuatSlerpArgandCache, 0x20);
VALIDATE_OFFSET(RtQuatSlerpArgandCache, logTo, 0x0);
VALIDATE_OFFSET(RtQuatSlerpArgandCache, logBase, 0x10);

RtSlerp* RtSlerpCreate(int32 nMatRefMask); // 0x2B7060
RtSlerp* RtSlerpInitialize(RtSlerp* spSlerp, RwMatrixTag* mpMat1,
                           RwMatrixTag* mpMat2); // 0x2B7100
void RtSlerpDestroy(RtSlerp* spSlerp);           // 0x2B71FC
RwMatrixTag* RtSlerpGetMatrix(RtSlerp* spSlerp,
                              RwMatrixTag* mpResultMat,
                              float nDelta); // 0x2B724C
void RtSlerpSetLerp(RtSlerp* spSlerp, RwBool useLerp); // 0x2B74C4
void RtQuatSetupSlerpCache(RtQuat* qpFrom, RtQuat* qpTo,
                           RtQuatSlerpCache* sCache); // 0x2B74CC
void RtQuatSetupSlerpArgandCache(
    RtQuat* qpFrom, RtQuat* qpTo,
    RtQuatSlerpArgandCache* sArgandCache); // 0x2B786C
