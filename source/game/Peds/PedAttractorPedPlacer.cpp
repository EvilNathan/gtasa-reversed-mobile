// CPedAttractorPedPlacer::PlacePedAtEffect -- reimplemented from
// the arm64 disassembly at 0x5A4C44 (440 bytes) of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11). Status:
// reversed, NOT yet verified on device. Claims TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// PLT calls resolved via GOT relocations (TERAMATI):
//   CPlaceable::AllocateMatrix            0x4EBFD8
//   CSimpleTransform::UpdateMatrix        0x4EBCA8
//   CMatrix::operator=                    0x5371B0
//   CMatrix::SetUnity                     0x5377C8
//   CVector::FromMultiply                 0x538F80
//   Multiply3x3(CMatrix, CVector)         0x538EF0
//   CPedPlacement::FindZCoorForPed        0x5BFC3C
//   CGeneral::GetRadianAngleBetweenPoints 0x4D6D7C
//   CGeneral::LimitRadianAngle            0x4D6E54
//   CMatrix::SetRotateZOnly               0x537958
//   CMatrix::~CMatrix (D1)                0x537438
//
// CPed is reached by raw offset (Ped.h is not included: it
// carries stand-in CPhysical/CPed definitions that conflict);
// offsets TERAMATI from the disassembly, names from the
// canonical Peds/Ped.h + Core/Placeable.h layouts:
//   +0x08 m_transform.m_translate, +0x14 m_transform.m_heading,
//   +0x18 m_pMat, +0x6C4 m_fCurrentHeading,
//   +0x6C8 m_fDesiredHeading.
#include "PedAttractorPedPlacer.h"

#include "../Core/General.h" // CGeneral
#include "../Maths/Maths.h"  // Multiply3x3
#include "PedPlacement.h"    // CPedPlacement

namespace {
template <typename T>
T& At(CPed* ped, std::size_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(ped) +
                                 offset);
}
} // namespace

void CPedAttractorPedPlacer::PlacePedAtEffect(const C2dEffect& effect,
                                              CEntity* entity,
                                              CPed* ped, float dist) {
    CMatrix matrix;
    if (entity) {
        if (!entity->m_pMat) {
            entity->AllocateMatrix();
            entity->m_transform.UpdateMatrix(entity->m_pMat);
        }
        matrix = *entity->m_pMat;
    } else {
        matrix.SetUnity();
    }

    CVector pos;
    pos.FromMultiply(matrix, effect.m_posn);
    // Transform order TERAMATI: use, forward, queue. The queue
    // result is discarded in the original (dead computation,
    // quirk kept); only forward offsets the position and only
    // use (x/y) sets the heading.
    const CVector useDir = Multiply3x3(matrix, effect.attr.q.m_useDir);
    const CVector forwardDir =
        Multiply3x3(matrix, effect.attr.q.m_forwardDir);
    Multiply3x3(matrix, effect.attr.q.m_queueDir);

    pos.x += forwardDir.x * dist;
    pos.y += forwardDir.y * dist;
    pos.z += forwardDir.z * dist;
    CPedPlacement::FindZCoorForPed(&pos); // return ignored

    if (CMatrix* pedMat = At<CMatrix*>(ped, 0x18)) {
        pedMat->tx = pos.x;
        pedMat->ty = pos.y;
        pedMat->tz = pos.z;
    } else {
        At<CVector>(ped, 0x8) = pos;
    }

    float heading = CGeneral::LimitRadianAngle(
        CGeneral::GetRadianAngleBetweenPoints(useDir.x, useDir.y,
                                              0.0f, 0.0f));
    At<float>(ped, 0x6C8) = heading; // m_fDesiredHeading
    At<float>(ped, 0x6C4) = heading; // m_fCurrentHeading
    if (CMatrix* pedMat = At<CMatrix*>(ped, 0x18))
        pedMat->SetRotateZOnly(heading);
    else
        At<float>(ped, 0x14) = heading; // m_transform.m_heading

    // Quirk TERAMATI: the heading is recomputed identically and
    // stored to the ped again; the matrix / simple transform
    // are NOT updated a second time.
    heading = CGeneral::LimitRadianAngle(
        CGeneral::GetRadianAngleBetweenPoints(useDir.x, useDir.y,
                                              0.0f, 0.0f));
    At<float>(ped, 0x6C8) = heading;
    At<float>(ped, 0x6C4) = heading;
}
