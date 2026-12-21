// CQuadBike — see QuadBike.h for scope/status. Bodies from the
// arm64 disassembly of the locked target build; addresses in
// the header. gta-reversed PC QuadBike.cpp was the logic
// reference; where mobile differs (constants, quirks) the
// disassembly wins and the difference is noted.
// Status: reversed, NOT verified on device.

#include "QuadBike.h"

#include <cmath>

namespace {

// Raw-offset access for fields of stand-in classes (CPed)
// whose layouts are not reversed yet; offsets TERAMATI at
// each use site.
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

CVector VecAdd(const CVector& a, const CVector& b) {
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
CVector VecScale(const CVector& a, float s) {
    return CVector(a.x * s, a.y * s, a.z * s);
}
float Dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
CVector RightOf(const CMatrix& m) { return CVector(m.xx, m.yx, m.zx); }
CVector ForwardOf(const CMatrix& m) {
    return CVector(m.xy, m.yy, m.zy);
}
CVector UpOf(const CMatrix& m) { return CVector(m.xz, m.yz, m.zz); }

} // namespace

// --- Externals with conflicting partial declarations (see
// QuadBike.h note): asm labels carry the original mangled
// names TERAMATI via PLT. ---
void RideAnimDataCtor(void* data) asm("_ZN13CRideAnimDataC1Ev");
void RideAnimDataDtor(void* data) asm("_ZN13CRideAnimDataD1Ev");
void BikeProcessRiderAnims(CPed* ped, CVehicle* vehicle,
                           CRideAnimData* rideData,
                           tBikeHandlingData* handling, int16 a)
    asm("_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas");
extern uint8 VehicleRecordingUseCarAI[]
    asm("_ZN17CVehicleRecording9bUseCarAIE");

// Tuning globals (addresses/init values in QuadBike.h).
CVector vecQuadResistance(0.995f, 0.995f, 1.0f);
bool bDoQuadDamping = true;
float QUAD_HBSTEER_ANIM_MULT = -0.4f;

// 0x69DA18. CAutomobile ctor with setupSuspensionLines=false;
// RideAnimData ctor is member-init in the original (called
// first here, same observable order). m_baseVehicleType is
// NOT set (stays 0 from CAutomobile, quirk TERAMATI), only
// m_vehicleType = 2. The virtual SetupSuspensionLines() call
// dispatches to CQuadBike's override, which sets
// m_fSwingArmLength = 1 after the zeroing below.
CQuadBike::CQuadBike(int32 modelIndex, uint8 createdBy)
    : CAutomobile(modelIndex, createdBy, 0) {
    RideAnimDataCtor(&RideAnimData);
    RideAnimData.m_animGroup = 10;
    m_vehicleType = 2;

    CVehicleModelInfo* modelInfo = reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[modelIndex]);
    // Low byte of m_handlingId only (ldrb at +0x7A, TERAMATI).
    uint8 handlingId = At<uint8>(modelInfo, 0x7A);
    // pBikeHandling points into mod_HandlingManager at
    // +0x8F54 + handlingId * 0x40 (TERAMATI, as in CBike).
    pBikeHandling = reinterpret_cast<tBikeHandlingData*>(
        reinterpret_cast<char*>(&mod_HandlingManager) + 0x8F54 +
        handlingId * sizeof(tBikeHandlingData));

    m_fSwingArmLength = 0.0f;
    m_fForkYOffset = 0.0f;
    m_fForkZOffset = 0.0f;
    m_fSteerAngleTan = 0.0f;
    SetupSuspensionLines(); // virtual, slot 49
    bWheelieForCamera = false;
    m_fSteerAngle = 0.0f;
}

// 0x69DABC (D0 0x69DAF4 adds CVehicle::operator delete).
// RideAnimData dtor, then the CAutomobile base dtor.
CQuadBike::~CQuadBike() {
    RideAnimDataDtor(&RideAnimData);
}

// 0x69DB34
void CQuadBike::SetupSuspensionLines() {
    m_fSwingArmLength = 1.0f;
    CAutomobile::SetupSuspensionLines();
}

// 0x69DB40. Bare tail call in the original.
void CQuadBike::ResetSuspension() {
    CAutomobile::ResetSuspension();
}

// 0x69E374. Bare tail call in the original.
void CQuadBike::ProcessSuspension() {
    CAutomobile::ProcessSuspension();
}

// 0x69DB44. Extra turn damping before CAutomobile's
// ProcessControl, only in status 0 (m_info byte <= 7) and
// when bDoQuadDamping. Wheel order is eWheels (FL, RL, FR,
// RR): front pair ratios[0]/[2], rear pair ratios[1]/[3].
void CQuadBike::ProcessControl() {
    if (GetStatus() == 0 && bDoQuadDamping) {
        CVector localTurn = Multiply3x3(m_vecTurnSpeed, *m_pMat);
        float resX = vecQuadResistance.x;
        float resY = vecQuadResistance.y;
        float factor = 0.995f;
        if (m_aWheelRatios[0] == 1.0f && m_aWheelRatios[2] == 1.0f) {
            // Wheelie branch; !(ratios[3] >= 1) also covers
            // NaN, mirroring the original compares.
            if (m_aWheelRatios[1] < 1.0f ||
                !(m_aWheelRatios[3] >= 1.0f)) {
                if (m_pMat->zy > 0.0f) {
                    float diff = std::fabs(
                        pBikeHandling->fWheelieBalancePoint -
                        m_pMat->zy);
                    resX -= std::fmin(diff * 0.25f, 0.07f);
                } else {
                    resX = 0.995f;
                }
            } else {
                resX = 0.995f; // all wheels down
            }
        } else {
            factor = 0.5f;
            if (m_aWheelCounts[1] == 1.0f &&
                m_aWheelCounts[3] == 1.0f) {
                factor = 0.995f;
                if (m_pMat->zy < 0.0f) {
                    // Stoppie branch.
                    float diff = std::fabs(
                        pBikeHandling->fStoppieBalancePoint -
                        m_pMat->zy);
                    float scale = diff * 0.3f;
                    resX *= scale > 0.1f ? 1.0f : scale + 0.9f;
                }
            }
        }
        float ts = CTimer::ms_fTimeStep;
        float xFactor = std::pow(
            resX / (1.0f + localTurn.x * localTurn.x * factor), ts);
        float yFactor = std::pow(
            resY / (1.0f + localTurn.y * localTurn.y), ts);
        float turnX = localTurn.x - localTurn.x * xFactor;
        float turnY = localTurn.y - localTurn.y * yFactor;
        // Multiply3x3(*m_pMat, m_vecCOM) is computed twice in
        // the original, once per force; kept that way.
        ApplyTurnForce(
            VecScale(UpOf(*m_pMat), -turnY * m_fTurnMass),
            VecAdd(RightOf(*m_pMat),
                   Multiply3x3(*m_pMat, m_vecCOM)));
        ApplyTurnForce(
            VecScale(UpOf(*m_pMat), turnX * m_fTurnMass),
            VecAdd(ForwardOf(*m_pMat),
                   Multiply3x3(*m_pMat, m_vecCOM)));
    }
    CAutomobile::ProcessControl();
}

// 0x69DDC4. Status != 0 delegates to CAutomobile::ProcessAI;
// status 0 (player) is handled here and always returns
// false. extraHandlingFlags is never touched on this path
// (quirk vs CBike, TERAMATI).
bool CQuadBike::ProcessAI(uint32& extraHandlingFlags) {
    if (GetStatus() != 0)
        return CAutomobile::ProcessAI(extraHandlingFlags);

    GetColModel(); // result discarded in the original
    At<uint16>(&AutoPilot, 0x4B) &= static_cast<uint16>(~3u);
    int8 recordingId = AutoPilot.RecordingNumber;
    if (recordingId >= 0 && !VehicleRecordingUseCarAI[recordingId])
        return false;

    m_vecCOM = pHandling->CentreOfMass;
    if (!pDriver)
        return false;

    CPad* pad = nullptr;
    if (pDriver->IsPlayer()) {
        PruneReferences();
        void* intelligence = At<void*>(pDriver, 0x538);
        CTaskManager* taskManager = reinterpret_cast<CTaskManager*>(
            static_cast<char*>(intelligence) + 0x8);
        // Tasks 809/823/825 or ped state 63: full gas +
        // handbrake, then out (names BELUM TERBUKTI).
        if (taskManager->FindActiveTaskByType(809) ||
            taskManager->FindActiveTaskByType(823) ||
            taskManager->FindActiveTaskByType(825) ||
            At<int32>(pDriver, 0x54C) == 63) {
            m_fGasPedal = 1.0f;
            m_fBrakePedal = 0.0f;
            m_nVehicleFlags.bIsHandbrakeOn = true;
            return false;
        }
        // Virtual slot 25; argument is the ped-type word at
        // +0x720 truncated to uint8 by the call (TERAMATI).
        ProcessControlInputs(
            static_cast<uint8>(At<int32>(pDriver, 0x720)));
        pad = reinterpret_cast<CPlayerPed*>(pDriver)
                  ->GetPadFromPlayer();
    }

    // Lean forward/back turn force. The force is still
    // applied (with scalar 0) when the pedals/handbrake
    // suppress it, as in the original.
    float leanFwd = RideAnimData.m_fLeanFwd;
    float turnRight = Dot(m_vecTurnSpeed, RightOf(*m_pMat));
    bool applyLean = true;
    float leanScalar = 0.0f;
    if (!(leanFwd >= 0.0f)) {
        if (turnRight < pBikeHandling->fLeanBakCOMMult) {
            if (nNoOfContactWheels == 0) {
                leanScalar =
                    leanFwd * m_fTurnMass * 0.0015f;
            } else if (m_fBrakePedal == 0.0f &&
                       !m_nVehicleFlags.bIsHandbrakeOn) {
                float speed = std::sqrt(Dot(m_vecMoveSpeed,
                                            m_vecMoveSpeed));
                leanScalar = leanFwd * m_fTurnMass *
                             pBikeHandling->fLeanBakForceMult *
                             std::fmin(speed, 0.1f);
            }
        } else {
            applyLean = false;
        }
    } else if (leanFwd <= 0.0f) {
        applyLean = false;
    } else if (turnRight > -pBikeHandling->fLeanFwdCOMMult) {
        if (nNoOfContactWheels == 0) {
            leanScalar = leanFwd * m_fTurnMass * 0.0015f;
        } else if (m_fBrakePedal > 0.0f) {
            float speed = std::sqrt(Dot(m_vecMoveSpeed,
                                        m_vecMoveSpeed));
            leanScalar = leanFwd * m_fTurnMass *
                         pBikeHandling->fLeanFwdForceMult *
                         std::fmin(speed, 0.1f);
        }
    } else {
        applyLean = false;
    }
    if (applyLean) {
        ApplyTurnForce(
            VecScale(UpOf(*m_pMat),
                     -leanScalar * CTimer::ms_fTimeStep),
            VecAdd(m_vecCOM, ForwardOf(*m_pMat)));
    }

    // Steering turn force, only with all wheel ratios at 1
    // (in the air) and a player pad. Handbrake switches the
    // tested turn axis and the force point from forward to
    // up and back; GetAccelerate is only consulted without
    // the handbrake (TERAMATI).
    if (m_aWheelRatios[0] == 1.0f && m_aWheelRatios[1] == 1.0f &&
        m_aWheelRatios[2] == 1.0f && pad &&
        m_aWheelRatios[3] == 1.0f) {
        float steer = static_cast<float>(
                          static_cast<int16>(
                              pad->GetSteeringLeftRight())) *
                      0.0078125f;
        if (CHID::GetInputType() == 2 &&
            std::fabs(steer) < 0.05f) {
            float mouse =
                CPad::NewMouseControllerState.m_AmountMoved.x *
                0.01f;
            steer = std::fmin(std::fmax(mouse, -1.5f), 1.5f);
        }
        bool handbrake = m_nVehicleFlags.bIsHandbrakeOn;
        if (handbrake ||
            (pad->GetAccelerate() & 0xFFFF) == 0) {
            float turnAxis = Dot(m_vecTurnSpeed,
                                 handbrake ? UpOf(*m_pMat)
                                           : ForwardOf(*m_pMat));
            bool applySteer;
            if (steer < 0.0f && turnAxis < 0.03f)
                applySteer = true;
            else if (steer <= 0.0f)
                applySteer = false;
            else
                applySteer = turnAxis > -0.03f;
            if (applySteer) {
                float scalar = steer * CTimer::ms_fTimeStep *
                               0.0015f;
                ApplyTurnForce(
                    VecScale(RightOf(*m_pMat),
                             m_fTurnMass * scalar),
                    VecAdd(m_vecCOM, handbrake
                                         ? ForwardOf(*m_pMat)
                                         : UpOf(*m_pMat)));
            }
        }
    }

    // Bar-steer lean angle easing towards the steer angle.
    float decay = std::pow(pBikeHandling->fDesLeanReturnFrac,
                           CTimer::ms_fTimeStep);
    float target = pBikeHandling->fFullAnimAngle * m_fSteerAngle /
                   (pHandling->fSteeringLock * -3.1415927f /
                    180.0f);
    RideAnimData.m_fLeanAngle =
        decay * RideAnimData.m_fLeanAngle -
        (1.0f - decay) * target;

    DoDriveByShootings();
    if (CCheat::m_aCheatsActive[41])
        DoHoverSuspensionRatios(); // virtual, slot 70
    return false;
}

// 0x69E2C0. CAutomobile inputs, then lean-forward easing
// from steering up/down; DisablePlayerControls zeroes it.
void CQuadBike::ProcessControlInputs(uint8 player) {
    CAutomobile::ProcessControlInputs(player);
    int16 steerUpDown = CPad::GetPad(player)->GetSteeringUpDown();
    float leanFwd = RideAnimData.m_fLeanFwd;
    // lean += ts * (lean + steer / 128) * 0.2 (TERAMATI),
    // then clamped to [-1, 1].
    leanFwd += CTimer::ms_fTimeStep *
               (leanFwd + static_cast<float>(steerUpDown) *
                              0.0078125f) *
               0.2f;
    if (leanFwd > 1.0f)
        leanFwd = 1.0f;
    else if (leanFwd < -1.0f)
        leanFwd = -1.0f;
    RideAnimData.m_fLeanFwd = leanFwd;
    if (CPad::GetPad(player)->DisablePlayerControls != 0)
        RideAnimData.m_fLeanFwd = 0.0f;
}

// 0x69E378. Offscreen check only (no status test, unlike
// CBike); blend is ignored, fifth argument is 0.
void CQuadBike::ProcessDrivingAnims(CPed* ped, uint8 blend) {
    (void)blend;
    if (m_nFlags.bOffscreen)
        return;
    BikeProcessRiderAnims(ped, this, &RideAnimData,
                          pBikeHandling, 0);
}

// 0x69E69C (weak in the original, inlined from the header;
// strong definition here, as in Bike.cpp).
CRideAnimData* CQuadBike::GetRideAnimData() {
    return &RideAnimData;
}

// 0x69E3A0. CAutomobile PreRender, then transmission
// rotation on node 16, swing-arm pitch on nodes 15/14
// (angle sign flips between them, TERAMATI) and handlebar
// steer on node 17. Node names BELUM TERBUKTI.
void CQuadBike::PreRender() {
    CAutomobile::PreRender();
    CVehicleModelInfo* modelInfo = reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    CMatrix matrix;
    CVector wheelPos;
    modelInfo->GetWheelPosn(1, wheelPos, false);
    // Batch61 TERAMATI (orig 0x69E3F0): heights[1]/[3]
    // (0xA58/0xA60), not pitch angles -- aux node16
    // modelling diff in every _ai.._al run.
    SetTransmissionRotation(m_aCarNodes[16],
                            m_aWheelSuspensionHeights[1],
                            m_aWheelSuspensionHeights[3],
                            wheelPos, false);
    modelInfo->GetWheelPosn(0, wheelPos, false);

    if (m_aCarNodes[15]) {
        matrix.Attach(&m_aCarNodes[15]->modelling, false);
        CVector saved(matrix.tx, matrix.ty, matrix.tz);
        matrix.SetRotateY(std::atan2(
            m_aWheelSuspensionHeights[0] - wheelPos.z,
            std::fabs(wheelPos.x)));
        matrix.tx += saved.x;
        matrix.ty += saved.y;
        matrix.tz += saved.z;
        matrix.UpdateRW();
    }
    if (m_aCarNodes[14]) {
        matrix.Attach(&m_aCarNodes[14]->modelling, false);
        CVector saved(matrix.tx, matrix.ty, matrix.tz);
        matrix.SetRotateY(-std::atan2(
            m_aWheelSuspensionHeights[2] - wheelPos.z,
            std::fabs(wheelPos.x)));
        matrix.tx += saved.x;
        matrix.ty += saved.y;
        matrix.tz += saved.z;
        matrix.UpdateRW();
    }
    if (m_aCarNodes[17]) {
        matrix.Attach(&m_aCarNodes[17]->modelling, false);
        CVector saved(matrix.tx, matrix.ty, matrix.tz);
        matrix.SetRotateZ(QUAD_HBSTEER_ANIM_MULT *
                          RideAnimData.m_fAnimLeanLeft);
        matrix.tx += saved.x;
        matrix.ty += saved.y;
        matrix.tz += saved.z;
        matrix.UpdateRW();
    }
}

// 0x69E584. Like CAutomobile::Fix but unconditional door
// status and no node/bouncing-panel reset (TERAMATI).
void CQuadBike::Fix() {
    Damage.ResetDamageStatus();
    Damage.SetDoorStatus(FRONT_LEFT_DOOR, 4);
    Damage.SetDoorStatus(FRONT_RIGHT_DOOR, 4);
    Damage.SetDoorStatus(REAR_LEFT_DOOR, 4);
    Damage.SetDoorStatus(REAR_RIGHT_DOOR, 4);
    m_nVehicleFlags.bIsDamaged = false;
    RpClumpForAllAtomics(
        reinterpret_cast<RpClump*>(m_pRwObject),
        CVehicleModelInfo::HideAllComponentsAtomicCB,
        reinterpret_cast<void*>(2));
    for (int32 i = 0; i < 4; ++i)
        Damage.SetWheelStatus(i, 0);
}

// 0x69E648
void CQuadBike::SetupDamageAfterLoad() {
    if (m_aCarNodes[12])
        SetBumperDamage(FRONT_BUMPER, false);
    if (m_aCarNodes[13])
        SetDoorDamage(BONNET, false);
}
