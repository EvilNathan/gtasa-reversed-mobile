// CEntitySeekPosCalculatorFixedPos::ComputeEntitySeekPos
// reimplementation from the arm64 disassembly of the locked
// target build (0x66292C, 20 bytes). Status: reversed, NOT
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The whole original body is a register shuffle plus a tail
// call through the PLT (GOT slot 0x847F40 resolves to
// CPedGeometryAnalyser::ComputeClearTarget, 0x5AA608):
//
//     66292c: add x8, x0, #0x8   ; &this->m_vecPos
//     662930: mov x0, x1         ; ped
//     662934: mov x1, x8         ; m_vecPos
//     662938: mov x2, x3         ; outSeekPos
//     66293c: b   ComputeClearTarget (PLT)
//
// x2 on entry (the entity) is overwritten without ever being
// read: the seek target is the fixed m_vecPos captured in
// the calculator, not wherever the entity currently is.
// That is the quirk to keep — "fixing" it to seek the
// entity's live position would change behaviour for every
// FixedPos seek task. ComputeClearTarget itself (already
// reversed, Peds/PedGeometryAnalyser.h) decides how the
// fixed pos is adjusted into a clear target for the ped;
// nothing is added, clamped or zeroed here, and outSeekPos
// is written only by that callee.

#include "EntitySeekPosCalculatorFixedPos.h"

#include "../Peds/PedGeometryAnalyser.h" // CPedGeometryAnalyser (canonical)

void CEntitySeekPosCalculatorFixedPos::ComputeEntitySeekPos(
    const CPed& ped, const CEntity& /*entity*/,
    CVector& outSeekPos) const {
    CPedGeometryAnalyser::ComputeClearTarget(ped, m_vecPos,
                                             outSeekPos);
}
