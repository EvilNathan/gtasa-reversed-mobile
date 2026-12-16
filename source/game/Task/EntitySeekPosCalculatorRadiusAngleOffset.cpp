// CEntitySeekPosCalculatorRadiusAngleOffset::
// ComputeEntitySeekPos reimplementation from the arm64
// disassembly of the locked target build (0x6626B4, 248
// bytes, strong T symbol). Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Disassembly summary (x0=this, x1=ped, x2=entity, x3=out):
//   ldr x8, [entity, #0x18]        ; entity.m_pMat
//   cbz x8, heading
//   ldp s8, s1, [x8, #0x10]        ; forward = (m_pMat->xy,
//                                  ;   m_pMat->yy)
//   b angle
// heading:
//   ldr s9, [entity, #0x14]        ; m_transform.m_heading
//   s8 = -sinf(s9)                 ; PLT 0x21EC10 -> sinf
//   s1 = cosf(s9)                  ; PLT 0x21BB80 -> cosf
// angle:
//   s0 = CGeneral::GetRadianAngleBetweenPoints(s8, s1, 0, 0)
//                                  ; PLT 0x228DE0 -> 0x4D6D7C
//   s0 = CGeneral::LimitRadianAngle(s0)
//                                  ; PLT 0x221C80 -> 0x4D6E54
//   s0 = CGeneral::LimitRadianAngle(s0 + this->m_fAngle)
//                                  ; [this,#0xc], same PLT
//   s9 = sinf(s0); s0 = cosf(s0)
//   pos = entity.m_pMat ? &m_pMat->tx
//                       : &entity.m_transform.m_translate
//                                  ; m_pMat reloaded here
//   s1 = this->m_fRadius           ; [this,#0x8]
//   temp.x = fmsub s9, s1, pos.x   ; pos.x - sin*radius
//   temp.y = fmadd s0, s1, pos.y   ; pos.y + cos*radius
//   temp.z = fmadd s1, 0.0f, pos.z ; pos.z + radius*0
//   CPedGeometryAnalyser::ComputeClearTarget(ped, temp, out)
//                                  ; PLT 0x22DD20 -> 0x5AA608
//
// The position select is exactly CEntity::GetPosition()
// inlined (matrix translation when allocated, else the simple
// transform), so the canonical inline is reused; it is called
// after the trig, matching the original's m_pMat reload.
//
// Quirks kept:
// - LimitRadianAngle runs twice: once on the entity angle and
//   again after adding m_fAngle. Collapsing them changes the
//   result for offsets that push the sum past +-pi (and for
//   the clamp inside LimitRadianAngle).
// - The angle comes from GetRadianAngleBetweenPoints(forward,
//   origin), i.e. the delta is -forward in that callee; the
//   heading branch likewise negates only the sin component
//   (forward = (-sin h, cos h)). Together they make angle 0
//   point along +Y and the target land m_fRadius ahead of the
//   entity, rotated by m_fAngle.
// - With a matrix, forward is the matrix xy/yy column, not
//   the simple-transform heading (which may be stale); the
//   heading is read only in the no-matrix branch, and only
//   xy/yy — never xz/yz/zz — so a pitched entity still seeks
//   in the horizontal plane.
// - temp.z is fmadd(radius, 0.0f, pos.z), not a plain copy:
//   an infinite or NaN m_fRadius poisons z with NaN even
//   though the seek is planar. std::fma below keeps the fused
//   single rounding of all three components.
// - m_fAngle is read before the second limit, m_fRadius only
//   after the trig; the summed point is NOT written to
//   outSeekPos directly — it goes through ComputeClearTarget,
//   which may move it. outSeekPos is only written by that
//   callee, and ped is only forwarded to it.
// - No null checks on ped/entity/out, as in the original.
// - The compiler may merge each sin/cos pair into sincosf
//   (observed in the arm64 build); that is an ulp-level
//   libm difference from the original's separate calls, not
//   a logic change.

#include "EntitySeekPosCalculatorRadiusAngleOffset.h"

#include <cmath>

#include "../Core/Entity.h"              // CEntity::GetPosition
#include "../Core/General.h"             // CGeneral angle helpers
#include "../Peds/PedGeometryAnalyser.h" // ComputeClearTarget

void CEntitySeekPosCalculatorRadiusAngleOffset::
    ComputeEntitySeekPos(const CPed& ped,
                         const CEntity& entity,
                         CVector& outSeekPos) const {
    float forwardX;
    float forwardY;
    if (entity.m_pMat) {
        forwardX = entity.m_pMat->xy;
        forwardY = entity.m_pMat->yy;
    } else {
        const float heading = entity.m_transform.m_heading;
        forwardX = -std::sin(heading);
        forwardY = std::cos(heading);
    }

    float angle = CGeneral::LimitRadianAngle(
        CGeneral::GetRadianAngleBetweenPoints(forwardX, forwardY,
                                              0.0f, 0.0f));
    angle = CGeneral::LimitRadianAngle(angle + m_fAngle);

    const float sinAngle = std::sin(angle);
    const float cosAngle = std::cos(angle);

    const CVector entityPos = entity.GetPosition();
    const CVector target(
        std::fma(-sinAngle, m_fRadius, entityPos.x),
        std::fma(cosAngle, m_fRadius, entityPos.y),
        std::fma(m_fRadius, 0.0f, entityPos.z));
    CPedGeometryAnalyser::ComputeClearTarget(ped, target,
                                             outSeekPos);
}
