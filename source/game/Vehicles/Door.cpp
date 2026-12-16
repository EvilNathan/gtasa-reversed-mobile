// CDoor — see Door.h for scope/status. Bodies from the arm64
// disassembly of the locked target build; addresses in the
// comments. Status: reversed, NOT verified on device.
//
// m_nDirn bits (TERAMATI from the masks in Process/
// ProcessImpact/Open; semantic names INFERENSI):
//   & 0x0F  direction 0..5 (axis/sign switch; >5 falls
//           through both switches)
//   & 0x10  with bit7 clear, enables the closed-limit slam
//           (state 4, return true) in Process
//   & 0x20  selects the second entry of the two 2-float
//           tables at 0x761B20 (gravity-ish rel.z term) and
//           0x761B28 (closed-limit bounce factor)
//   & 0x40  selects the spring/damping path in Process
//           (gain + powf damping + 0.02 cap) over the plain
//           damping path (0.97/0.98/0.92, capped speed)
//   & 0x80  door state is left untouched (Open and Process
//           skip every m_nDoorState store except the slam,
//           which requires this bit clear anyway)
//   & 0x100 plain-path speed cap is 0.05 instead of
//           DOOR_SPEED_MAX_CAPPED
//
// Externals (PLT/GOT TERAMATI): CPhysical::GetSpeed,
// CrossProduct, Multiply3x3(CVector, CMatrix), CMatrix copy
// ctor/dtor, CTimer::ms_fTimeStep, TheCamera (byte +0x43 =
// CCamera::m_WideScreenOn in Core/Camera.h, reached by raw
// offset because the CCamera visible here is the partial
// BaseModelInfo.h stub), sinf/cosf/powf/rand.

#include "Door.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

// CDoor::DOOR_SPEED_MAX_CAPPED (door.h:98, .data 0x88CFA4,
// initial 0.5f TERAMATI). Automobile.h's CDoor does not
// declare the static, so define it under its original
// mangled name; dedupe when the declaration moves into the
// class (see Door.h).
float doorSpeedMaxCapped
    asm("_ZN5CDoor21DOOR_SPEED_MAX_CAPPEDE") = 0.5f;

namespace {

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// Basis column of the vehicle matrix (columns are
// (xx,yx,zx), (xy,yy,zy), (xz,yz,zz) in Maths/Matrix.h).
CVector MatrixColumn(const CMatrix& mat, int column) {
    switch (column) {
    case 0:
        return CVector(mat.xx, mat.yx, mat.zx);
    case 1:
        return CVector(mat.xy, mat.yy, mat.zy);
    default:
        return CVector(mat.xz, mat.yz, mat.zz);
    }
}

} // namespace

// 0x6910FC. Quirks TERAMATI, kept:
// - m_fPrevAngle is never written here (only Open writes
//   it), and m_nDoorState is reset to 0 on every call
//   (unless dirn bit7) before the limit checks, so a state
//   set by Open survives at most one Process call.
// - m_nAxis other than 0/2 skips the cross product and the
//   impact term is cosf(m_fAngle) itself (the cosf result
//   register is reused).
// - Direction >5 gives a zero axis vector, so the impact
//   term is 0 on the axis 0/2 paths.
// - The plain path (dirn bit6 clear) adds the impact only
//   when |impact| > 0.001f or |m_fAngVel| > 0.001f, then
//   damps: base vehicle type 5 -> *0.98f, model 0x220 ->
//   *0.92f - angle*0.01f*dt, else *0.97f. Its speed cap
//   clamps a NaN angular velocity to +cap (the <= test
//   fails unordered and falls into the +cap store).
// - The spring path (bit6 set) reads vehicle byte +0xB94
//   (CAutomobile::nNoOfContactWheels; past the end of
//   CVehicle, so this assumes an automobile layout) and
//   TheCamera+0x43; its 0.02f clamp leaves NaN untouched,
//   unlike the plain path.
// - Hitting the open limit bounces with *-0.8f and state 1;
//   hitting the closed limit bounces with *-0.4f/*-0.9f
//   (dirn bit5) and state 2, except the slam case
//   ((dirn & 0x90) == 0x10 and |angVel| > 0.1f) which
//   zeroes the velocity, sets state 4 and returns true.
//   Landing exactly on a limit is not a hit.
// - rel.z gets += ms_fTimeStep * 0.008f (dirn bit5 clear)
//   or * 0.0016f (set), table at 0x761B20, before the
//   Multiply3x3 into vehicle space; the matrix used is the
//   local copy, not vehicle->m_pMat itself.
bool CDoor::Process(CVehicle* vehicle, CVector& vecA,
                    CVector& vecB, CVector& vecC) {
    CVector speed = vehicle->GetSpeed(vecC);
    CVector cross = CrossProduct(vecB, vecC);
    CVector rel(speed.x - (vecA.x + cross.x),
                speed.y - (vecA.y + cross.y),
                speed.z - (vecA.z + cross.z));
    rel.z += CTimer::ms_fTimeStep *
             ((m_nDirn & 0x20) ? 0.0016f : 0.008f); // fmadd
    CMatrix mat(*vehicle->m_pMat);
    rel = Multiply3x3(rel, mat);

    CVector axis(0.0f, 0.0f, 0.0f);
    switch (m_nDirn & 0xF) {
    case 0:
        axis.x = 1.0f;
        break;
    case 1:
        axis.y = 1.0f;
        break;
    case 2:
        axis.z = 1.0f;
        break;
    case 3:
        axis.x = -1.0f;
        break;
    case 4:
        axis.y = -1.0f;
        break;
    case 5:
        axis.z = -1.0f;
        break;
    default:
        break;
    }

    float sinAngle = std::sin(m_fAngle);
    float cosAngle = std::cos(m_fAngle);
    float impact;
    if (m_nAxis == 0) {
        float y = sinAngle * axis.z - cosAngle * axis.y;
        float z = sinAngle * axis.y + cosAngle * axis.z;
        axis.y = y;
        axis.z = z;
        impact = CrossProduct(rel, axis).x;
    } else if (m_nAxis == 2) {
        float x = sinAngle * axis.y - cosAngle * axis.x;
        float y = sinAngle * axis.x + cosAngle * axis.y;
        axis.x = x;
        axis.y = y;
        impact = CrossProduct(rel, axis).z;
    } else {
        impact = cosAngle;
    }

    float angVel;
    if (!(m_nDirn & 0x40)) {
        angVel = m_fAngVel;
        if (std::fabs(impact) > 0.001f ||
            std::fabs(angVel) > 0.001f) {
            angVel += impact;
            m_fAngVel = angVel;
        }
        if (vehicle->m_baseVehicleType == 5) {
            angVel = angVel * 0.98f;
        } else if (static_cast<uint16>(vehicle->m_nModelIndex) ==
                   0x220) {
            angVel = angVel * 0.92f +
                     m_fAngle * -0.01f * CTimer::ms_fTimeStep;
        } else {
            angVel = angVel * 0.97f;
        }
        m_fAngVel = angVel;
        float cap = (m_nDirn & 0x100) ? 0.05f : doorSpeedMaxCapped;
        if (!(angVel <= cap)) {
            angVel = cap;
        } else if (angVel < -cap) {
            angVel = -cap;
        }
        m_fAngVel = angVel;
    } else {
        float gain;
        if (At<uint8>(&TheCamera, 0x43) != 0) {
            gain = 0.0f;
        } else if (vehicle->m_baseVehicleType != 0) {
            gain = 0.025f;
        } else {
            gain = At<uint8>(vehicle, 0xB94) == 0 ? 0.0f : 0.025f;
        }
        angVel = impact * gain + m_fAngVel; // fmadd
        m_fAngVel = angVel;
        float damp;
        if (At<uint8>(&TheCamera, 0x43) != 0) {
            damp = 0.95f;
        } else if (vehicle->m_baseVehicleType != 0) {
            damp = 0.98f;
        } else {
            damp = At<uint8>(vehicle, 0xB94) == 0 ? 0.95f : 0.98f;
        }
        angVel = std::pow(damp, CTimer::ms_fTimeStep) * angVel +
                 m_fAngle * -0.06f * CTimer::ms_fTimeStep; // fmadd
        m_fAngVel = angVel;
        if (angVel > 0.02f) {
            angVel = 0.02f;
        } else if (angVel < -0.02f) {
            angVel = -0.02f;
        }
        m_fAngVel = angVel;
    }

    float angle = m_fAngle + angVel;
    m_fAngle = angle;
    if (!(m_nDirn & 0x80)) {
        m_nDoorState = 0;
    }

    bool hitOpen = false;
    bool hitClosed = false;
    if (m_fOpenAngle < m_fClosedAngle) {
        hitOpen = angle < m_fOpenAngle;
        hitClosed = !hitOpen && angle > m_fClosedAngle;
    } else {
        hitOpen = angle > m_fOpenAngle;
        hitClosed = !hitOpen && angle < m_fClosedAngle;
    }
    if (hitOpen) {
        m_fAngle = m_fOpenAngle;
        m_fAngVel = angVel * -0.8f;
        if (!(m_nDirn & 0x80)) {
            m_nDoorState = 1;
        }
        return false;
    }
    if (hitClosed) {
        m_fAngle = m_fClosedAngle;
        if ((m_nDirn & 0x90) == 0x10 &&
            std::fabs(angVel) > 0.1f) {
            m_fAngVel = 0.0f;
            m_nDoorState = 4;
            return true;
        }
        m_fAngVel = angVel * ((m_nDirn & 0x20) ? -0.9f : -0.4f);
        if (!(m_nDirn & 0x80)) {
            m_nDoorState = 2;
        }
        return false;
    }
    return false;
}

// 0x691578. Quirks TERAMATI, kept:
// - The local CMatrix copy of *vehicle->m_pMat is made (and
//   destroyed) but never read; the axis vector comes from
//   vehicle->m_pMat directly: direction 0..2 picks basis
//   column 0..2, 3..5 negates it. Direction >5 leaves the
//   axis vector uninitialised stack in the original; it is
//   zero here (deviation, BELUM TERBUKTI what the original
//   reads).
// - m_nAxis other than 0/2 skips the cross product and the
//   impact term is speed.x (the GetSpeed result register is
//   reused), not zero.
// - The threshold is randomised per call:
//   (0.75f + 0.75f * rand() * 2^-31) * 0.1f, constants
//   0x70C0E0 (2^-31) and 0x713514 (0.1f); rand() is consumed
//   even when the impact is NaN. The sign tested depends
//   only on open vs closed angle order: open < closed
//   reports impact < -threshold, otherwise impact >
//   threshold (a NaN impact reports false; a NaN open angle
//   takes the open >= closed branch).
bool CDoor::ProcessImpact(CVehicle* vehicle, CVector& vecA,
                          CVector& vecB, CVector& vecC) {
    CVector speed = vehicle->GetSpeed(vecC);
    CVector cross = CrossProduct(vecB, vecC);
    CVector rel(speed.x - (vecA.x + cross.x),
                speed.y - (vecA.y + cross.y),
                speed.z - (vecA.z + cross.z));
    CMatrix mat(*vehicle->m_pMat);
    (void)mat;

    CVector axis(0.0f, 0.0f, 0.0f);
    switch (m_nDirn & 0xF) {
    case 0:
    case 1:
    case 2:
        axis = MatrixColumn(*vehicle->m_pMat, m_nDirn & 0xF);
        break;
    case 3:
    case 4:
    case 5: {
        CVector column =
            MatrixColumn(*vehicle->m_pMat, (m_nDirn & 0xF) - 3);
        axis = CVector(-column.x, -column.y, -column.z);
        break;
    }
    default:
        break;
    }

    float impact = speed.x;
    if (m_nAxis == 0) {
        impact = CrossProduct(rel, axis).x;
    } else if (m_nAxis == 2) {
        impact = CrossProduct(rel, axis).z;
    }

    float threshold =
        (static_cast<float>(std::rand()) * 0x1p-31f * 0.75f +
         0.75f) *
        0.1f;
    if (m_fOpenAngle < m_fClosedAngle) {
        return impact < -threshold;
    }
    return impact > threshold;
}

// 0x691770. Quirks TERAMATI, kept:
// - m_fPrevAngle is overwritten with the old m_fAngle on
//   every call, before the ratio branch.
// - ratio >= 1.0f snaps to m_fOpenAngle and sets
//   m_nDoorState = 1, unless dirn bit7 is set, in which
//   case the state is left untouched. m_fAngVel is not
//   touched on this path.
// - Any smaller ratio (including negative ratios and NaN,
//   which fail the >= test) sets m_fAngle = m_fOpenAngle *
//   ratio with no clamping and no closed-angle offset, and
//   leaves m_nDoorState untouched; if the result is exactly
//   0.0f (including -0.0f) m_fAngVel is zeroed.
void CDoor::Open(float ratio) {
    m_fPrevAngle = m_fAngle;
    if (ratio >= 1.0f) {
        m_fAngle = m_fOpenAngle;
        if (!(m_nDirn & 0x80)) {
            m_nDoorState = 1;
        }
    } else {
        float angle = m_fOpenAngle * ratio;
        m_fAngle = angle;
        if (angle == 0.0f) {
            m_fAngVel = 0.0f;
        }
    }
}

// 0x6917B8. m_fOpenAngle == 0 (including -0.0f) reports 0
// instead of dividing; a NaN open angle divides and reports
// NaN. The closed angle is never subtracted.
float CDoor::GetAngleOpenRatio() const {
    if (m_fOpenAngle == 0.0f) {
        return 0.0f;
    }
    return m_fAngle / m_fOpenAngle;
}

// 0x6917D8. Exact float equality against m_fClosedAngle; no
// epsilon (quirk TERAMATI).
bool CDoor::IsClosed() const {
    return m_fAngle == m_fClosedAngle;
}

// 0x6917EC. Quirk TERAMATI: "fully open" is an absolute
// 0.5-unit window under |m_fOpenAngle|, computed in double
// precision: (double)|open| - 0.5 <= (double)|m_fAngle|. A
// door whose open magnitude is under 0.5 therefore reports
// fully open even at the closed angle, and a NaN m_fAngle
// (or NaN open angle) reports false.
bool CDoor::IsFullyOpen() const {
    return static_cast<double>(std::fabs(m_fOpenAngle)) - 0.5 <=
           static_cast<double>(std::fabs(m_fAngle));
}
