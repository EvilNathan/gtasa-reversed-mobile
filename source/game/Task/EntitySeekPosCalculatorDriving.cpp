// CEntitySeekPosCalculatorDriving::ComputeEntitySeekPos
// reimplementation from the arm64 disassembly of the locked
// target build (0x6627AC, 36 bytes, strong T symbol). Status:
// reversed, NOT verified on device. Claims TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The whole original body is a position-pointer select plus
// a tail call through the PLT (GOT slot 0x847F40 resolves to
// CPedGeometryAnalyser::ComputeClearTarget, 0x5AA608):
//
//     6627ac: ldr  x8, [x2, #0x18]  ; entity.m_pMat
//     6627b0: add  x9, x2, #0x8     ; &entity.m_transform.m_translate
//     6627b4: mov  x0, x1            ; ped
//     6627b8: mov  x2, x3            ; outSeekPos
//     6627bc: add  x10, x8, #0x30   ; &m_pMat->tx
//     6627c0: cmp  x8, #0
//     6627c4: csel x8, x9, x10, eq  ; no matrix -> transform pos
//     6627c8: mov  x1, x8            ; target = entity position
//     6627cc: b    ComputeClearTarget (PLT)
//
// Quirks kept:
// - `this` is never read: m_vOffset (+0x08) plays no part,
//   unlike CEntitySeekPosCalculatorXYOffset which adds it.
//   "Fixing" this to apply the offset would change every
//   driving seek task.
// - The target is passed by reference to the entity's live
//   position storage, NOT a GetPosition() copy: if
//   outSeekPos aliases that storage, ComputeClearTarget
//   sees target and out as the same object, as in the
//   original. The select below reproduces the exact
//   pointers (matrix translation at m_pMat+0x30, else
//   m_transform.m_translate at entity+0x08).
// - Nothing is added, clamped or zeroed here; outSeekPos is
//   written only by ComputeClearTarget (already reversed,
//   Peds/PedGeometryAnalyser.h). No null checks on
//   ped/entity/out, as in the original.

#include "EntitySeekPosCalculatorDriving.h"

#include "../Core/Entity.h"              // CEntity layout (m_pMat/m_transform)
#include "../Peds/PedGeometryAnalyser.h" // ComputeClearTarget

void CEntitySeekPosCalculatorDriving::ComputeEntitySeekPos(
    const CPed& ped, const CEntity& entity,
    CVector& outSeekPos) const {
    const CVector& entityPos =
        entity.m_pMat
            ? reinterpret_cast<const CVector&>(entity.m_pMat->tx)
            : entity.m_transform.m_translate;
    CPedGeometryAnalyser::ComputeClearTarget(ped, entityPos,
                                             outSeekPos);
}
