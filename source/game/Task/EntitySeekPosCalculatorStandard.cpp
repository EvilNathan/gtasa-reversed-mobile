// CEntitySeekPosCalculatorStandard::ComputeEntitySeekPos
// reimplementation from the arm64 disassembly of the locked
// target build (0x3FECF8, 40 bytes, weak symbol). Status:
// reversed, NOT verified on device. Claims TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The whole original body (x0=this, x1=ped, x2=entity,
// x3=outSeekPos):
//
//     3fecf8: ldr  x8, [x2, #0x18]   ; entity.m_pMat
//     3fecfc: add  x9, x2, #0x8      ; &entity.m_transform
//     3fed00: add  x10, x8, #0x30    ; &m_pMat->tx
//     3fed04: cmp  x8, #0x0
//     3fed08: csel x8, x9, x10, eq   ; no matrix -> transform
//     3fed0c: ldr  w9, [x8, #0x8]    ; src.z
//     3fed10: str  w9, [x3, #0x8]    ; out.z stored FIRST
//     3fed14: ldr  x8, [x8]          ; src.x, src.y (one load)
//     3fed18: str  x8, [x3]          ; out.x, out.y
//     3fed1c: ret
//
// So the seek position is exactly the entity position (the
// same source CEntity::GetPosition reads, inlined here in the
// original): matrix translation when a matrix is allocated,
// else the simple transform's translation. Quirks kept:
// `this` and the ped are never read, and there is no offset
// or correction whatsoever. The component order is also kept
// as written below — z is stored before x/y are loaded, so
// even a pathological outSeekPos aliasing the source floats
// shifted by one component behaves as in the original; a
// plain `outSeekPos = entity.GetPosition()` would not
// guarantee that ordering. No null check on the entity or the
// out vector, as in the original.

#include "EntitySeekPosCalculatorStandard.h"

#include "../Core/Entity.h" // CEntity (canonical): m_transform, m_pMat

void CEntitySeekPosCalculatorStandard::ComputeEntitySeekPos(
    const CPed& /*ped*/, const CEntity& entity,
    CVector& outSeekPos) const {
    const float* src = entity.m_pMat
                           ? &entity.m_pMat->tx
                           : &entity.m_transform.m_translate.x;
    outSeekPos.z = src[2];
    outSeekPos.x = src[0];
    outSeekPos.y = src[1];
}
