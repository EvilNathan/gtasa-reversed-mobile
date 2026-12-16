// CEntitySeekPosCalculatorVehicleId::ComputeEntitySeekPos
// reimplementation from the arm64 disassembly of the locked
// target build (0x6627D0, 332 bytes). Status: reversed, NOT
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Register map: x0=this, x1=ped (never read), x2=entity,
// x3=outSeekPos. What the original does, in order:
//
// 1. Position and local axes. If entity.m_pMat (+0x18) is
//    set, pos = m_pMat->tx/ty/tz (+0x30), xAxis = the matrix
//    x column (xx/yx/zx, +0x00) and yAxis = the y column
//    (xy/yy/zy, +0x10). Otherwise pos =
//    m_transform.m_translate (+0x08) and the axes are rebuilt
//    from m_transform.m_heading (+0x14) with two PLT calls
//    (GOT relocations TERAMATI: sinf, then cosf):
//    xAxis = (cos h, sin h, 0), yAxis = (-sin h, cos h, 0).
//    The axes are used as-is: no normalisation, so a scaled
//    matrix scales the offsets too (quirk kept).
//
// 2. Collision box. The model info is
//    CModelInfo::ms_modelInfoPtrs[entity.m_nModelIndex]
//    (int16 at +0x32, sign-extended, unchecked — a negative
//    index reads before the array, as in the original) and
//    the box is its m_pColModel (+0x30) -> m_boxBound:
//    m_vecMin at +0x00, m_vecMax at +0x0C. Neither pointer
//    is null-checked. Only min.x, min.y, max.x and max.y are
//    read; the box z extent never participates, so the seek
//    z comes solely from pos/axes (quirk kept).
//
// 3. m_posId (+0x08) selects the spot beside the box, as
//    out = pos + xAxis * side [+ yAxis * along], computed
//    with fused multiply-adds in that order:
//      id > 2:  side = max.x + 0.5f
//      id <= 2: side = min.x - 0.5f
//      along = max.y * 0.5f   for id 0 and 3
//      along = min.y * 0.5f   for id 2 and 5
//      no yAxis term at all   for id 1 and 4 — and for every
//      out-of-range id (negative ids take the min.x side,
//      ids >= 6 the max.x side; quirk kept, no clamping).
//    Note along is half of one box face alone, not the box
//    centre or half-length: with an asymmetric box the
//    front/rear spots are not symmetric (quirk kept). The
//    0.5f side clearance is likewise a flat constant, not
//    scaled by the box or the ped (the ped is never read).

#include "EntitySeekPosCalculatorVehicleId.h"

#include <cmath> // sinf/cosf (PLT calls in the original)

#include "../Core/Entity.h"        // CEntity (canonical)
#include "../ModelInfo/ModelInfo.h" // CModelInfo::ms_modelInfoPtrs,
                                    // CBaseModelInfo, CColModel

void CEntitySeekPosCalculatorVehicleId::ComputeEntitySeekPos(
    const CPed& /*ped*/, const CEntity& entity,
    CVector& outSeekPos) const {
    CVector pos;
    CVector xAxis;
    CVector yAxis;
    if (entity.m_pMat) {
        const CMatrix& mat = *entity.m_pMat;
        pos = CVector(mat.tx, mat.ty, mat.tz);
        xAxis = CVector(mat.xx, mat.yx, mat.zx);
        yAxis = CVector(mat.xy, mat.yy, mat.zy);
    } else {
        pos = entity.m_transform.m_translate;
        const float heading = entity.m_transform.m_heading;
        const float s = sinf(heading);
        const float c = cosf(heading);
        xAxis = CVector(c, s, 0.0f);
        yAxis = CVector(-s, c, 0.0f);
    }

    const CBox& box =
        CModelInfo::ms_modelInfoPtrs[entity.m_nModelIndex]
            ->m_pColModel->m_boxBound;

    const float side = (m_posId > 2) ? box.m_vecMax.x + 0.5f
                                     : box.m_vecMin.x - 0.5f;
    CVector out(pos.x + xAxis.x * side,
                pos.y + xAxis.y * side,
                pos.z + xAxis.z * side);

    float along;
    if (m_posId == 0 || m_posId == 3)
        along = box.m_vecMax.y * 0.5f;
    else if (m_posId == 2 || m_posId == 5)
        along = box.m_vecMin.y * 0.5f;
    else {
        outSeekPos = out;
        return;
    }
    outSeekPos = CVector(out.x + yAxis.x * along,
                         out.y + yAxis.y * along,
                         out.z + yAxis.z * along);
}
