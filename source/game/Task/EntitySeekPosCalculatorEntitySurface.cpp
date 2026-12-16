// CEntitySeekPosCalculatorEntitySurface::ComputeEntitySeekPos
// reimplementation from the arm64 disassembly of the locked
// target build (0x66291C, 16 bytes). Status: reversed, NOT
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The whole original body is four instructions:
//
//     66291c: mov x0, x1   ; ped    (was arg 2, after `this`)
//     662920: mov x1, x2   ; entity
//     662924: mov x2, x3   ; outSeekPos
//     662928: b   0x21cc00 ; PLT tail-call
//
// The PLT slot's GOT entry (0x83F6B0) carries an
// R_AARCH64_JUMP_SLOT relocation for
// _ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK4CPedR7CEntityR7CVector
// (0x5A9554), i.e. the seek position is simply the closest
// point on the entity's surface to the ped, as computed by
// CPedGeometryAnalyser (already reversed; see
// Peds/PedGeometryAnalyser.h).
//
// Quirks kept, exactly as the register shuffle shows:
// - `this` is never read: the calculator holds no state (no
//   data members, DWARF size 0x08 = vptr only).
// - The entity parameter is const CEntity& here but the
//   callee takes CEntity&, so constness is cast away; the
//   callee is free to mutate the entity.
// - The callee returns bool (whether a surface point was
//   found) but this function returns void and the tail-call
//   leaves the result in w0 for a caller that cannot see it:
//   failure is silently swallowed and outSeekPos holds
//   whatever the callee left there. Do not "fix" this by
//   falling back to the entity position — that would change
//   behaviour for callers of the original.

#include "EntitySeekPosCalculatorEntitySurface.h"

#include "../Peds/PedGeometryAnalyser.h"

void CEntitySeekPosCalculatorEntitySurface::ComputeEntitySeekPos(
    const CPed& ped, const CEntity& entity,
    CVector& outSeekPos) const {
    CPedGeometryAnalyser::ComputeClosestSurfacePoint(
        ped, const_cast<CEntity&>(entity), outSeekPos);
}
