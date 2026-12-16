// CBouncingPanel — see BouncingPanel.h for scope/status.
// Bodies from the arm64 disassembly of the locked target
// build; addresses in the comments. Status: reversed, NOT
// verified on device.
//
// Externals (PLT/GOT TERAMATI): CMatrix(RwMatrixTag*, bool)
// ctor, CMatrix::UpdateRW, CMatrix dtor, Multiply3x3 both
// overloads, CrossProduct, CPhysical::GetSpeed,
// CTimer::ms_fTimeStep, powf. All but powf are already
// reversed elsewhere in this repo.

#include "BouncingPanel.h"

#include <cmath>

// The five BOUNCE_* statics (door.h:160-165, .data initial
// values TERAMATI). Automobile.h's CBouncingPanel does not
// declare them, so define them under their original mangled
// names; dedupe when the declarations move into the class
// (see BouncingPanel.h).
float bounceSpringDampMult
    asm("_ZN14CBouncingPanel23BOUNCE_SPRING_DAMP_MULTE") = 0.95f;
float bounceSpringReturnMult
    asm("_ZN14CBouncingPanel25BOUNCE_SPRING_RETURN_MULTE") = 0.1f;
float bounceVelChangeLimit
    asm("_ZN14CBouncingPanel23BOUNCE_VEL_CHANGE_LIMITE") = 0.1f;
float bounceHangingDampMult
    asm("_ZN14CBouncingPanel24BOUNCE_HANGING_DAMP_MULTE") = 0.98f;
float bounceHangingReturnMult
    asm("_ZN14CBouncingPanel26BOUNCE_HANGING_RETURN_MULTE") = 0.02f;

namespace {

// fmaxnm/fminnm clamp to +-BOUNCE_VEL_CHANGE_LIMIT, in that
// order: a NaN input becomes -limit (fmaxnm returns the
// non-NaN operand), quirk TERAMATI, kept via fmax/fmin.
float ClampVelChange(float v) {
    return std::fmin(bounceVelChangeLimit,
                     std::fmax(v, -bounceVelChangeLimit));
}

} // namespace

// 0x691914. Only the component index is reset; axis, mult,
// angle and turn speed keep their old values (quirk
// TERAMATI).
void CBouncingPanel::ResetPanel() { m_nComponentIndex = -1; }

// 0x691920. Angle and turn speed are zeroed (0x08..0x1F).
void CBouncingPanel::SetPanel(int16 component, int16 axis,
                              float mult) {
    m_nComponentIndex = component;
    m_nBounceAxis = axis;
    m_fBounceApplyMult = mult;
    m_vecBounceAngle = CVector(0.0f, 0.0f, 0.0f);
    m_vecBounceTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
}

// 0x691938. Callers (TERAMATI in Automobile.cpp/Plane.cpp):
// vecMove/vecTurn are the vehicle's old move/turn speeds;
// returnMult/dampMult are DoorRotation[i]/1.0f for cars and
// 0.03f/0.98f for planes (parameter names INFERENSI from
// their use below). Quirks TERAMATI, kept:
// - m_nBounceAxis is loaded unsigned (ldrh): values outside
//   0..2 (including negative) skip the impact application
//   and the frame-matrix write, but the spring integration
//   below still runs, on the SPRING constants when the
//   returnMult/dampMult branch is not taken (axis != 2).
// - The custom return/damp pair is used only when BOTH are
//   > -1.0f; otherwise axis 2 uses the HANGING pair and
//   every other axis the SPRING pair. NaN takes the
//   constants branch (fcmp unordered -> b.le; the > tests
//   below are likewise false for NaN).
// - Damping is powf(damp, ms_fTimeStep) applied to the turn
//   speed first; the angle then integrates the already
//   damped turn speed, and the damped value is what stays
//   stored.
// - Only two off-diagonal entries of the frame matrix are
//   overwritten with angle components (axis 0: yx/zx,
//   axis 1: xy/zy, axis 2: yz/xz); the diagonal and the
//   third off-diagonal pair keep the modelling matrix's
//   values, so no orthonormal rotation is built.
void CBouncingPanel::ProcessPanel(CVehicle* vehicle,
                                  RwFrame* frame, CVector vecMove,
                                  CVector vecTurn, float returnMult,
                                  float dampMult) {
    CMatrix frameMat(&frame->modelling, false);
    // Frame origin in vehicle space (rotation only), then
    // the speed of that point relative to the old speeds:
    // delta = GetSpeed(point) - (vecMove + vecTurn x point),
    // rotated back into vehicle space.
    CVector point = Multiply3x3(
        *vehicle->m_pMat,
        CVector(frameMat.tx, frameMat.ty, frameMat.tz));
    CVector speed = vehicle->GetSpeed(point);
    CVector cross = CrossProduct(vecTurn, point);
    CVector delta(speed.x - (vecMove.x + cross.x),
                  speed.y - (vecMove.y + cross.y),
                  speed.z - (vecMove.z + cross.z));
    delta = Multiply3x3(delta, *vehicle->m_pMat);

    // Impact: two turn-speed components per axis, each
    // clamped to +-BOUNCE_VEL_CHANGE_LIMIT and scaled by
    // m_fBounceApplyMult. Axis read unsigned, see above.
    const uint16 axis = static_cast<uint16>(m_nBounceAxis);
    switch (axis) {
    case 0:
        m_vecBounceTurnSpeed.y +=
            m_fBounceApplyMult * ClampVelChange(delta.z);
        m_vecBounceTurnSpeed.z +=
            m_fBounceApplyMult * ClampVelChange(delta.y);
        break;
    case 1:
        m_vecBounceTurnSpeed.x +=
            m_fBounceApplyMult * ClampVelChange(delta.z);
        m_vecBounceTurnSpeed.z +=
            m_fBounceApplyMult * ClampVelChange(delta.y);
        break;
    case 2:
        m_vecBounceTurnSpeed.x +=
            m_fBounceApplyMult * ClampVelChange(delta.y);
        m_vecBounceTurnSpeed.y +=
            m_fBounceApplyMult * ClampVelChange(delta.x);
        break;
    default:
        break;
    }

    float ret = returnMult;
    float damp = dampMult;
    if (!(returnMult > -1.0f && dampMult > -1.0f)) {
        if (axis == 2) {
            ret = bounceHangingReturnMult;
            damp = bounceHangingDampMult;
        } else {
            ret = bounceSpringReturnMult;
            damp = bounceSpringDampMult;
        }
    }
    const float dt = CTimer::ms_fTimeStep;
    m_vecBounceTurnSpeed.x -= m_vecBounceAngle.x * ret * dt;
    m_vecBounceTurnSpeed.y -= m_vecBounceAngle.y * ret * dt;
    m_vecBounceTurnSpeed.z -= m_vecBounceAngle.z * ret * dt;

    const float dampPow = std::pow(damp, dt);
    m_vecBounceTurnSpeed.x *= dampPow;
    m_vecBounceTurnSpeed.y *= dampPow;
    m_vecBounceTurnSpeed.z *= dampPow;
    m_vecBounceAngle.x += dt * m_vecBounceTurnSpeed.x;
    m_vecBounceAngle.y += dt * m_vecBounceTurnSpeed.y;
    m_vecBounceAngle.z += dt * m_vecBounceTurnSpeed.z;

    switch (axis) {
    case 0:
        frameMat.yx = m_vecBounceAngle.z;
        frameMat.zx = m_vecBounceAngle.y;
        break;
    case 1:
        frameMat.xy = m_vecBounceAngle.z;
        frameMat.zy = m_vecBounceAngle.x;
        break;
    case 2:
        frameMat.yz = m_vecBounceAngle.x;
        frameMat.xz = m_vecBounceAngle.y;
        break;
    default:
        break;
    }
    frameMat.UpdateRW();
}
