// CEntitySeekPosCalculatorXYOffset::ComputeEntitySeekPos
// reimplementation from the arm64 disassembly of the locked
// target build (0x662644, 112 bytes, strong T symbol).
// Status: reversed, NOT verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Disassembly summary (x0=this, x1=ped, x2=entity, x3=out):
//   ldr x9, [entity, #0x18]        ; entity.m_pMat
//   add x10, entity, #0x8          ; &entity.m_transform.m_translate
//   add x11, x9, #0x30             ; &m_pMat->tx
//   cmp x9, #0; csel x9, x10, x11, eq
//   temp.x = pos[0] + this->m_vOffset.x   ; [x0,#0x8]
//   temp.y = pos[1] + this->m_vOffset.y   ; [x0,#0xc]
//   temp.z = pos[2] + this->m_vOffset.z   ; [x0,#0x10]
//   bl CPedGeometryAnalyser::ComputeClearTarget(ped, temp, out)
//        ; PLT 0x22DD20 -> GOT 0x847F40 -> 0x5AA608
//
// That position select is exactly CEntity::GetPosition()
// inlined (matrix translation when allocated, else the simple
// transform), so the canonical inline is reused rather than
// open-coding the offsets again.
//
// Quirks kept:
// - Despite the XY name, the z offset is added too
//   (m_vOffset.z at +0x10); nothing zeroes or drops it.
// - The offset is added in world axes: the entity matrix
//   basis / heading never rotates it, even when m_pMat is
//   allocated (only its translation is read).
// - The summed point is NOT written to outSeekPos directly;
//   it goes through ComputeClearTarget, which may move it.
//   outSeekPos is only ever written by that callee.
// - Addition order is position + offset per component
//   (fadd s0, s1, s0 etc.), preserved below.
// - No null checks on ped/entity/out, as in the original.

#include "EntitySeekPosCalculatorXYOffset.h"

#include "../Core/Entity.h"              // CEntity::GetPosition
#include "../Peds/PedGeometryAnalyser.h" // ComputeClearTarget

void CEntitySeekPosCalculatorXYOffset::ComputeEntitySeekPos(
    const CPed& ped, const CEntity& entity,
    CVector& outSeekPos) const {
    const CVector entityPos = entity.GetPosition();
    const CVector target(entityPos.x + m_vOffset.x,
                         entityPos.y + m_vOffset.y,
                         entityPos.z + m_vOffset.z);
    CPedGeometryAnalyser::ComputeClearTarget(ped, target,
                                             outSeekPos);
}
