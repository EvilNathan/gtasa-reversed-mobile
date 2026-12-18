// CBmx — see Bmx.h for scope/status. Bodies from the arm64
// disassembly of the locked target build; addresses in the
// header. Where the original reads a field through a raw
// offset that conflicts with a repo header layout, the
// disassembly wins and the conflict is noted at the use
// site. Status: reversed, NOT verified.

#include "Bmx.h"

#include <cmath>
#include <cstring>

namespace {

// Raw-offset access for fields of stand-in classes (CPed,
// CPad is real, ...) whose layouts are not reversed yet;
// offsets TERAMATI at each use site.
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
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
float Magnitude(const CVector& a) {
    return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
}
CVector RightOf(const CMatrix& m) { return CVector(m.xx, m.yx, m.zx); }
CVector ForwardOf(const CMatrix& m) {
    return CVector(m.xy, m.yy, m.zy);
}
CVector UpOf(const CMatrix& m) { return CVector(m.xz, m.yz, m.zz); }

// CEntityInfo byte at +0x5A (type low 3 bits, status high
// 5). The original compares the whole byte (<= 7 means
// status 0 for a vehicle, TERAMATI), so read it raw instead
// of GetStatus() whose repo spelling returns only nStatus.
uint8 InfoByte(const CEntity* entity) {
    return At<uint8>(entity, 0x5A);
}
int32 StatusOf(const CEntity* entity) {
    return InfoByte(entity) >> 3;
}

CAnimBlendAssociation* Assoc(CPed* ped, uint32 animId) {
    return RpAnimBlendClumpGetAssociation(
        reinterpret_cast<RpClump*>(ped->m_pRwObject), animId);
}

// RwFrame modelling matrix accumulated up the parent chain;
// the original stops when the next parent is the starting
// frame itself (never true for a real frame tree, so this
// walks to the root — quirk TERAMATI in the ctor).
// RwFrame layout: parent +0x08, modelling +0x20 (TERAMATI).
RwMatrixTag FrameMatrixToRoot(RwFrame* frame) {
    RwMatrixTag matrix = frame->modelling;
    RwFrame* parent = At<RwFrame*>(frame, 0x8);
    while (parent) {
        RwMatrixTransform(&matrix, &parent->modelling,
                          static_cast<RwOpCombineType>(2));
        parent = At<RwFrame*>(parent, 0x8);
        if (parent == frame)
            parent = nullptr;
    }
    return matrix;
}

// File-static in the original (_ZL20fHackedBunnyHopTimer,
// .bss 0xCA26D8): set to 0.5 by LaunchBunnyHopCB, counted
// down in ProcessControl, gates ProcessBunnyHop in
// ProcessAI.
float fHackedBunnyHopTimer = 0.0f;

} // namespace

// Lean globals (.data values TERAMATI; BMX_PEDAL_LEANSTART
// is .bss, zero at load).
float BMX_SPRINT_LEANSTART = 1.5707964f; // pi/2
float BMX_SPRINT_LEANMULT = 0.3f;
float BMX_PEDAL_LEANMULT = 0.07f;
float MTB_SPRINT_LEANMULT = 0.087f;
float MTB_PEDAL_LEANMULT = 0.02f;
float BMX_PEDAL_LEANSTART = 0.0f;

// Externals not declared on the repo stand-ins; original
// mangled names TERAMATI via PLT. Helper C++ names are
// Bmx-prefixed so they cannot clash with the same-named
// helpers in Bike.cpp when both TUs are linked.
void BmxAudioTerminate(void* audio)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
CPad* BmxGetPadFromPlayer(CPed* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
float BmxControlButtonSprint(CPed* ped, int32 type)
    asm("_ZN10CPlayerPed19ControlButtonSprintE11eSprintType");
float BmxGetButtonSprintResults(CPed* ped, int32 type)
    asm("_ZN10CPlayerPed22GetButtonSprintResultsE11eSprintType");
bool BmxHandleSprintEnergy(CPed* ped, bool sprint, float amount)
    asm("_ZN10CPlayerPed18HandleSprintEnergyEbf");
void BmxPedSetMoveState(CPed* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void BmxHelpConditionSatisfied(uint32 condition)
    asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj");

// CMatrix multiply (Maths/Matrix.cpp in the original; not
// declared in Matrix.h yet).
CMatrix operator*(const CMatrix& a, const CMatrix& b);

// 0x68A7D8
CBmx::CBmx(int32 modelIndex, uint8 createdBy)
    : CBike(modelIndex, createdBy) {
    m_vehicleType = 10;

    CVehicleModelInfo* modelInfo =
        reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[modelIndex]);
    int32 animGroup =
        CAnimManager::ms_aAnimBlocks[modelInfo->GetAnimFileIndex()]
            .m_firstAssocGroup;
    // Groups 7..9 kept, everything else collapses to 7
    // (quirk, TERAMATI; cf. CBike's 2..6 -> 2).
    RideAnimData.m_animGroup =
        (static_cast<uint32>(animGroup - 7) > 2) ? 7 : animGroup;

    m_fControlJump = 0.0f;
    m_fControlPedaling = 0.0f;
    m_fSprintLeanAngle = 0.0f;
    m_fCrankAngle = 0.0f;
    m_fPedalAngleL = 0.0f;
    m_fPedalAngleR = 0.0f;
    m_bIsFreewheeling = false;
    m_nFixLeftHand = 0;
    m_nFixRightHand = 0;

    // Wheel nodes dereferenced unchecked (TERAMATI).
    float frontY =
        FrameMatrixToRoot(m_aBikeNodes[BIKE_WHEEL_FRONT]).pos.y;
    float rearY =
        FrameMatrixToRoot(m_aBikeNodes[BIKE_WHEEL_REAR]).pos.y;
    m_fMidWheelDistY = frontY - rearY;
    m_fMidWheelFracY = frontY / m_fMidWheelDistY;
}

// 0x68A934 (D1/D2; D0 adds CVehicle::operator delete).
// AudioTerminate runs here and again inside ~CBike (quirk,
// TERAMATI).
CBmx::~CBmx() {
    BmxAudioTerminate(&m_VehicleAudioEntity);
}

// 0x68CBE8
void CBmx::BlowUpCar(CEntity*, uint8) {}

// 0x68CBEC
bool CBmx::SetUpWheelColModel(CColModel*) { return false; }

// 0x68CBF4
bool CBmx::BurstTyre(uint8, bool) { return false; }

// 0x68CBFC
float CBmx::FindWheelWidth(bool) { return 0.07f; }

// 0x68C200. Inlined into PreRender in the original.
void CBmx::GetFrameOffset(float& offset, float& angle) {
    float front = m_aWheelSuspensionHeights[0] -
                  m_aWheelOrigHeights[0];
    float rear = m_aWheelSuspensionHeights[1] -
                 m_aWheelOrigHeights[1];
    offset = front - m_fMidWheelFracY * front +
             m_fMidWheelFracY * rear;
    angle = std::atan2(front - rear, m_fMidWheelDistY);
}

// 0x68C0DC. Static finish callback; data is the CBmx.
void CBmx::LaunchBunnyHopCB(CAnimBlendAssociation*, void* data) {
    CBmx* bmx = static_cast<CBmx*>(data);
    if (!((bmx->m_aWheelCounts[0] > 0.0f ||
           bmx->m_aWheelCounts[1] > 0.0f) &&
          (bmx->m_aWheelCounts[2] > 0.0f ||
           bmx->m_aWheelCounts[3] > 0.0f)))
        return;

    float power = bmx->m_fControlJump / 25.0f;
    float mult = power > 1.0f ? 2.0f : power + 1.0f;
    if (InfoByte(bmx) <= 7)
        mult *= CStats::GetFatAndMuscleModifier(
            static_cast<eStatModAbilities>(6));
    if (CCheat::m_aCheatsActive[0x39] != 0)
        mult *= 5.0f;

    bmx->ApplyMoveForce(VecScale(
        UpOf(*bmx->m_pMat), mult * 0.06f * bmx->m_fMass));
    bmx->ApplyTurnForce(
        VecScale(UpOf(*bmx->m_pMat),
                 mult * 0.01f * bmx->m_fTurnMass),
        ForwardOf(*bmx->m_pMat));
    fHackedBunnyHopTimer = 0.5f;
}

// 0x68A9AC
void CBmx::ProcessControl() {
    CBike::ProcessControl();

    if (m_nFlags.bWasPostponed)
        return;

    // Counts down from 0.5 (the original adds
    // ms_fTimeStep / -50.0f, TERAMATI), clamped to [0, 0.5].
    float timer = fHackedBunnyHopTimer +
                  CTimer::ms_fTimeStep / -50.0f;
    fHackedBunnyHopTimer =
        timer < 0.0f ? 0.0f : (timer > 0.5f ? 0.5f : timer);

    if (InfoByte(this) > 7 || !pDriver)
        return;

    const bool isMtb = GetModelIndex() == 510;
    CAnimBlendAssociation* sprintAssoc = Assoc(pDriver, 208);
    if (sprintAssoc && sprintAssoc->m_fBlendAmount > 0.01f) {
        float leanMult =
            isMtb ? MTB_SPRINT_LEANMULT : BMX_SPRINT_LEANMULT;
        m_fSprintLeanAngle =
            sprintAssoc->m_fBlendAmount * leanMult *
            std::sin(BMX_SPRINT_LEANSTART +
                     sprintAssoc->m_fCurrentTime * 6.2831855f /
                         sprintAssoc->m_pAnimBlendHierarchy
                             ->GetTotalTime());
        return;
    }

    float leanMult =
        isMtb ? MTB_PEDAL_LEANMULT : BMX_PEDAL_LEANMULT;
    CAnimBlendAssociation* pedalAssoc = Assoc(pDriver, 207);
    if (pedalAssoc && pedalAssoc->m_fBlendAmount > 0.01f) {
        RideAnimData.m_fLeanAngle +=
            pedalAssoc->m_fBlendAmount * leanMult *
            std::sin(BMX_PEDAL_LEANSTART +
                     pedalAssoc->m_fCurrentTime * 6.2831855f /
                         pedalAssoc->m_pAnimBlendHierarchy
                             ->GetTotalTime());
    }
    m_fSprintLeanAngle *= 0.95f;
}

// 0x68B684
void CBmx::ProcessBunnyHop() {
    CAnimBlendAssociation* assoc =
        pDriver ? Assoc(pDriver, 206) : nullptr;

    if (InfoByte(this) > 7 || !pDriver || !pDriver->IsPlayer()) {
        if (assoc) {
            assoc->SetBlendDelta(-8.0f);
            assoc->SetFlag(5);
        }
        return;
    }

    CPad* pad = BmxGetPadFromPlayer(pDriver);
    if (m_fControlJump == 0.0f && pad->GetBunnyHopDown()) {
        m_fControlJump += CTimer::ms_fTimeStep;
        assoc = CAnimManager::BlendAnimation(
            reinterpret_cast<RpClump*>(pDriver->m_pRwObject),
            static_cast<AssocGroupId>(RideAnimData.m_animGroup),
            static_cast<AnimationId>(206), 8.0f);
        assoc->SetCurrentTime(0.0f);
        assoc->ClearFlag(1);
    }

    bool bunnyHop = pad->GetBunnyHop();
    if (!bunnyHop && m_fControlJump <= 0.0f) {
        if (assoc) {
            assoc->SetBlendDelta(-8.0f);
            assoc->SetFlag(5);
            goto checkBlend;
        }
        return;
    }

    BmxHelpConditionSatisfied(0x20);
    if (pad->DisablePlayerControls != 0) {
        m_fControlJump = 0.0f;
        if (!assoc)
            return;
        assoc->SetBlendDelta(-8.0f);
        assoc->SetFlag(5);
        goto checkBlend;
    }

    if (bunnyHop) {
        assoc = CAnimManager::BlendAnimation(
            reinterpret_cast<RpClump*>(pDriver->m_pRwObject),
            static_cast<AssocGroupId>(RideAnimData.m_animGroup),
            static_cast<AnimationId>(206), 8.0f);
        assoc->SetCurrentTime(0.0f);
        assoc->ClearFlag(1);
        m_fControlJump = 25.0f;
        assoc->SetCurrentTime(0.2f);
        if (!assoc)
            return;
        goto checkBlend;
    }

    // Charging: bunnyHop released, control jump still > 0.
    if (!assoc) {
        m_fControlJump = 0.0f;
        return;
    }
    if (pad->GetBunnyHopDown() && !assoc->IsFlagSet(1)) {
        m_fControlJump += CTimer::ms_fTimeStep;
        if (m_fControlJump > 25.0f)
            m_fControlJump = 25.0f;
        assoc->SetCurrentTime(m_fControlJump * 0.2f / 25.0f);
        goto checkBlend;
    }
    if (!assoc->IsFlagSet(1)) {
        if (assoc->m_fCurrentTime < 0.2f) {
            assoc->SetCurrentTime(
                0.2f + (0.2f - assoc->m_fCurrentTime) / 0.2f *
                           (assoc->m_pAnimBlendHierarchy
                                    ->GetTotalTime() -
                                0.2f));
        }
        assoc->SetSpeed(1.5f);
        assoc->SetFlag(1);
        assoc->SetFinishCallback(&CBmx::LaunchBunnyHopCB, this);
    }

checkBlend:
    if (assoc->m_fBlendAmount > 0.5f) {
        m_fGasPedal = 0.0f;
        // FindPlayerPed(-1)->m_pPlayerData->m_fSprintControlCounter
        // (CPed +0x540, CPlayerPedData +0x28, TERAMATI).
        CPed* player = FindPlayerPed(-1);
        At<float>(At<void*>(player, 0x540), 0x28) = 0.0f;
        if (!m_nVehicleFlags.bIsHandbrakeOn &&
            (m_aWheelRatios[0] < 1.0f || m_aWheelRatios[1] < 1.0f ||
             m_aWheelRatios[2] < 1.0f || m_aWheelRatios[3] < 1.0f))
            m_bIsFreewheeling = true;
    }
}

void BmxTransmissionCalculateGearForSimpleCar(
    void* transmission, float speed, uint8& gear)
    asm("_ZN13cTransmission25CalculateGearForSimpleCarEfRh");

// 0x68AB64. Always returns true (TERAMATI).
bool CBmx::ProcessAI(uint32& extraHandlingFlags) {
    // AutoPilot flags at +0x4B (unaligned uint16 in the
    // original): clear SlowingDownForCar/Ped bits.
    At<uint16>(&AutoPilot, 0x4B) &= static_cast<uint16>(~3u);
    CVehicleModelInfo* modelInfo =
        reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    m_bIsFreewheeling = false;

    switch (StatusOf(this)) {
    case 0: { // player
        extraHandlingFlags += 2;
        At<uint8>(this, 0x800) &= 0xF7; // clear bGettingPickedUp
        if (!pDriver || !pDriver->IsPlayer())
            goto tail;
        // m_nPedType at CPed +0x720 (TERAMATI).
        ProcessControlInputs(
            static_cast<uint8>(At<int32>(pDriver, 0x720)));
        {
            CPad* pad = BmxGetPadFromPlayer(pDriver);
            float leanFwd = RideAnimData.m_fLeanFwd;
            float speed = Magnitude(m_vecMoveSpeed);
            float cappedSpeed = speed < 0.1f ? speed : 0.1f;
            bool applyForce;
            float force;
            // COM longitudinal component at +0xCC and
            // CentreOfMass.y (pHandling +0x18), TERAMATI;
            // Vehicle.h spells +0xCC m_vecCOM.y.
            if (leanFwd < 0.0f) {
                At<float>(this, 0xCC) =
                    pHandling->CentreOfMass.y +
                    leanFwd * pBikeHandling->fLeanBakCOMMult;
                applyForce =
                    (m_fBrakePedal == 0.0f &&
                     !m_nVehicleFlags.bIsHandbrakeOn) ||
                    nNoOfContactWheels == 0;
                float factor;
                if (GetModelIndex() == 468)
                    factor = 0.3f + m_fGasPedal * 0.7f;
                else
                    factor = 0.5f + m_fGasPedal * 0.5f;
                force = factor * leanFwd * m_fTurnMass *
                        pBikeHandling->fLeanBakForceMult;
            } else {
                At<float>(this, 0xCC) =
                    pHandling->CentreOfMass.y +
                    leanFwd * pBikeHandling->fLeanFwdCOMMult;
                applyForce = m_fBrakePedal < 0.0f ||
                             nNoOfContactWheels == 0;
                force = leanFwd * m_fTurnMass *
                        pBikeHandling->fLeanFwdForceMult;
            }
            if (applyForce) {
                ApplyTurnForce(
                    VecScale(UpOf(*m_pMat),
                             -(CTimer::ms_fTimeStep * force *
                               cappedSpeed)),
                    VecAdd(m_vecCOM, ForwardOf(*m_pMat)));
            }

            PruneReferences();
            if (InfoByte(this) <= 7)
                DoDriveByShootings();
            DoSoftGroundResistance(extraHandlingFlags);

            if (m_aWheelRatios[0] == 1.0f &&
                m_aWheelRatios[1] == 1.0f &&
                m_aWheelRatios[2] == 1.0f &&
                m_aWheelRatios[3] == 1.0f) {
                float turnDot = Dot(m_vecTurnSpeed, UpOf(*m_pMat));
                bool steer = false;
                if (turnDot < 0.04f &&
                    pad->GetSteeringLeftRight() < 0)
                    steer = true;
                else if (turnDot > -0.04f &&
                         pad->GetSteeringLeftRight() >= 1)
                    steer = true;
                if (steer) {
                    ApplyTurnForce(
                        VecScale(RightOf(*m_pMat),
                                 pad->GetSteeringLeftRight() *
                                     0.0078125f *
                                     CTimer::ms_fTimeStep * 0.002f *
                                     m_fTurnMass),
                        ForwardOf(*m_pMat));
                }
            }

            if (fHackedBunnyHopTimer == 0.0f)
                ProcessBunnyHop();

            if (std::fabs(m_fSteerAngle) < 0.0001f)
                m_fSteerAngle = 0.0f;

            bool accelerateStraight =
                (BmxGetPadFromPlayer(pDriver)->GetAccelerate() &
                 0xFFFF) != 0 &&
                m_fSteerAngle == 0.0f;
            CAnimBlendAssociation* sprintAssoc = Assoc(pDriver, 208);
            if (BmxControlButtonSprint(pDriver, 1) > 1.2f ||
                (sprintAssoc &&
                 BmxGetButtonSprintResults(pDriver, 1) > 1.0f &&
                 sprintAssoc->m_fBlendAmount > 0.5f)) {
                m_nBikeFlags.bPlayerBoost = true;
                // m_pPlayerData->m_fSprintControlCounter.
                m_fControlPedaling =
                    At<float>(At<void*>(pDriver, 0x540), 0x28);
            } else if (accelerateStraight) {
                m_nBikeFlags.bPlayerBoost = true;
                // Exact original constant bits 0x40A000D2
                // (5.00003f); source spelling BELUM TERBUKTI.
                uint32 bits = 0x40A000D2u;
                std::memcpy(&m_fControlPedaling, &bits, 4);
            } else {
                BmxHandleSprintEnergy(
                    pDriver, false,
                    std::fmax(0.5f,
                              1.0f + pad->GetAccelerate() /
                                         -255.0f * 0.5f));
                if (BmxGetButtonSprintResults(pDriver, 1) > 0.0f) {
                    m_fControlPedaling = 4.9f;
                    if (m_fGasPedal == 0.0f &&
                        m_fBrakePedal == 0.0f)
                        m_fGasPedal = 1.0f;
                } else if (At<float>(At<void*>(pDriver, 0x540),
                                     0x24) < 0.0f) {
                    // m_pPlayerData->m_fSprintEnergy < 0.
                    if (pad->GetAccelerateJustDown())
                        m_fControlPedaling = 4.9f;
                    else
                        m_fControlPedaling = std::fmax(
                            0.0f, m_fControlPedaling - 0.4f);
                } else {
                    m_fControlPedaling = 0.0f;
                }
            }

            CStats::UpdateStatsWhenCycling(
                m_nBikeFlags.bPlayerBoost, this);
            uint32 bomb = At<uint8>(this, 0x61A) & 7;
            if ((bomb == 1 || bomb == 2) &&
                CPad::GetPad(0)->UseBomb())
                ActivateBomb();
        }
        goto tail;
    }
    case 1:
        extraHandlingFlags += 2;
        goto tailDriver;
    case 2: // on rails
        CCarAI::UpdateCarAI(this);
        CPhysical::ProcessControl();
        CCarCtrl::UpdateCarOnRails(this);
        m_nDriveWheelsOnGroundLastFrame = m_nDriveWheelsOnGround;
        nNoOfContactWheels = 2;
        m_nDriveWheelsOnGround = 2;
        BmxTransmissionCalculateGearForSimpleCar(
            pHandling->Transmission, AutoPilot.ActualSpeed / 50.0f,
            m_nCurrentGear);
        m_aWheelPitchAngles[0] += ProcessWheelRotation(
            WS_ROLLING, ForwardOf(*m_pMat), m_vecMoveSpeed,
            modelInfo->m_wheelScale * 0.5f);
        m_aWheelPitchAngles[1] += ProcessWheelRotation(
            WS_ROLLING, ForwardOf(*m_pMat), m_vecMoveSpeed,
            modelInfo->m_wheelScaleRear * 0.5f);
        PlayHornIfNecessary();
        ReduceHornCounter();
        // Clear vehicle flag bits 24 and 29 (TERAMATI).
        At<uint64>(this, 0x568) &= ~0x21000000ull;
        At<uint8>(this, 0x800) &= 0x7F;
        m_fControlPedaling = 0.0f;
        goto tailDriver;
    case 3: // AI driver
        CCarAI::UpdateCarAI(this);
        CCarCtrl::SteerAICarWithPhysics(this);
        PlayHornIfNecessary();
        extraHandlingFlags += 2;
        At<uint8>(this, 0x800) &= 0x7F;
        if (At<uint32>(this, 0x568) & (1u << 19)) {
            m_fGasPedal = 0.0f;
            m_fBrakePedal = 1.0f;
            m_nVehicleFlags.bIsHandbrakeOn = true;
        } else {
            At<uint8>(this, 0x800) &= 0x77;
        }
        if (m_fControlPedaling <= 0.0f)
            goto tail;
        {
            float decay;
            if (m_fControlPedaling > 5.0f)
                decay = 0.02f;
            else
                // Flag bit 57 (byte 7 bit 1) selects the
                // faster decay; name INFERENSI.
                decay = (At<uint64>(this, 0x568) >> 57) & 1
                            ? 0.02f
                            : 0.01f;
            m_fControlPedaling -= CTimer::ms_fTimeStep * decay;
            if (m_fControlPedaling < 0.0f) {
                m_fControlPedaling = 0.0f;
                goto tailDriver;
            }
        }
        goto tail;
    case 4: {
        float speedSq = Dot(m_vecMoveSpeed, m_vecMoveSpeed);
        m_fBrakePedal = 0.0f;
        if (speedSq >= 0.01f && !m_nBikeFlags.bOnSideStand)
            m_nVehicleFlags.bIsHandbrakeOn = false;
        else
            m_nVehicleFlags.bIsHandbrakeOn = true;
        m_fGasPedal = 0.0f;
        m_cHorn = 0;
        if ((pDriver || pPassengers[0] ||
             (At<uint32>(this, 0x568) & (1u << 19))) &&
            !m_nBikeFlags.bOnSideStand)
            extraHandlingFlags += 2;
        RideAnimData.m_fAnimLeanLeft = 0.0f;
        RideAnimData.m_fAnimLeanFwd = 0.0f;
        At<uint8>(this, 0x800) &= 0x7F;
        m_fControlPedaling = 0.0f;
        if (At<uint32>(this, 0x568) & (1u << 19)) {
            m_fGasPedal = 0.0f;
            m_fBrakePedal = 1.0f;
            m_nVehicleFlags.bIsHandbrakeOn = true;
            goto tailDriver;
        }
        goto tail;
    }
    case 5:
        m_fGasPedal = 0.0f;
        m_fBrakePedal = 0.05f;
        m_nVehicleFlags.bIsHandbrakeOn = true;
        m_fSteerAngle = 0.0f;
        m_cHorn = 0;
        At<uint8>(this, 0x800) &= 0x7F;
        m_fControlPedaling = 0.0f;
        RideAnimData.m_fAnimLeanLeft = 0.0f;
        RideAnimData.m_fAnimLeanFwd = 0.0f;
        goto tailDriver;
    case 9: {
        float speedSq = Dot(m_vecMoveSpeed, m_vecMoveSpeed);
        if (speedSq < 0.01f) {
            m_fBrakePedal = 1.0f;
            m_nVehicleFlags.bIsHandbrakeOn = true;
        } else {
            m_fBrakePedal = 0.0f;
            m_nVehicleFlags.bIsHandbrakeOn = false;
        }
        m_fSteerAngle = 0.0f;
        m_fGasPedal = 0.0f;
        m_cHorn = 0;
        extraHandlingFlags += 2;
        At<uint8>(this, 0x800) &= 0x7F;
        m_fControlPedaling = 0.0f;
        goto tailDriver;
    }
    default:
        goto tail;
    }

tail:
    if (!pDriver)
        goto tailNoDriver;
tailDriver:
    if (pDriver) {
        CAnimBlendAssociation* assocA = Assoc(pDriver, 199);
        if (!assocA || assocA->m_fBlendAmount < 0.5f)
            assocA = Assoc(pDriver, 198);
        CAnimBlendAssociation* assocB = Assoc(pDriver, 202);
        if (!assocB || assocB->m_fBlendAmount < 0.5f) {
            assocB = Assoc(pDriver, 203);
            if (!assocB || assocB->m_fBlendAmount < 0.5f)
                assocB = Assoc(pDriver, 204);
        }
        if ((assocA && assocA->m_fBlendAmount > 0.5f) ||
            (assocB && assocB->m_fBlendAmount > 0.5f)) {
            m_fGasPedal = 0.0f;
            if (!m_nVehicleFlags.bIsHandbrakeOn &&
                (m_aWheelRatios[0] < 1.0f ||
                 m_aWheelRatios[1] < 1.0f ||
                 m_aWheelRatios[2] < 1.0f ||
                 m_aWheelRatios[3] < 1.0f))
                m_bIsFreewheeling = true;
            return true;
        }
    }
tailNoDriver:
    if (m_fControlPedaling > 5.0f &&
        (m_aWheelRatios[2] < 1.0f || m_aWheelRatios[3] < 1.0f)) {
        // Divisor at pHandling +0x88, inside the opaque
        // cTransmission block (field name BELUM TERBUKTI).
        float force = 2.4f - 1.5f * (Dot(m_vecMoveSpeed,
                                         ForwardOf(*m_pMat)) /
                                     At<float>(pHandling, 0x88));
        force = force > 2.0f ? 2.0f : (force < 0.0f ? 0.0f : force);
        if (InfoByte(this) <= 7)
            force *= CStats::GetFatAndMuscleModifier(
                static_cast<eStatModAbilities>(5));
        else if (At<uint8>(this, 0x56F) & 2)
            force *= 1.25f;
        ApplyMoveForce(VecScale(
            ForwardOf(*m_pMat),
            CTimer::ms_fTimeStep *
                (force * 0.25f * m_fMass * 0.008f)));
    }
    return true;
}

// 0x68B948. The blend argument is never read (TERAMATI).
void CBmx::ProcessDrivingAnims(CPed* ped, uint8) {
    // Entity flag bit 17 (byte +0x2A bit 1, TERAMATI).
    if ((At<uint8>(this, 0x2A) & 2) &&
        (!ped || !ped->IsPlayer()))
        return;

    m_nFixLeftHand = 1;
    m_nFixRightHand = 1;

    CAnimBlendAssociation* bunnyAssoc = Assoc(ped, 206);
    if (bunnyAssoc) {
        float blend = bunnyAssoc->m_fBlendAmount;
        m_fCrankAngle = m_fCrankAngle - blend * m_fCrankAngle +
                        blend * 1.5707964f;
        goto pedalAngles;
    }

    if (At<void*>(ped, 0x540)) // m_pPlayerData
        BmxPedSetMoveState(ped, 0);

    {
        float fwdSpeed = Dot(m_vecMoveSpeed, ForwardOf(*m_pMat));
        CAnimBlendAssociation* pedalAssoc = Assoc(ped, 207);
        CAnimBlendAssociation* sprintAssoc = Assoc(ped, 208);
        CAnimBlendAssociation* assoc196 = Assoc(ped, 196);
        CAnimBlendAssociation* assoc197 = Assoc(ped, 197);
        CAnimBlendAssociation* assoc199 = Assoc(ped, 199);
        CAnimBlendAssociation* leanAssoc = Assoc(ped, 202);
        if (!leanAssoc)
            leanAssoc = Assoc(ped, 203);
        if (!leanAssoc)
            leanAssoc = Assoc(ped, 204);

        float threshold = m_fControlPedaling > 5.0f ? 0.7f : 0.4f;
        if (std::fabs(RideAnimData.m_fLeanAngle) < threshold &&
            !leanAssoc && fwdSpeed > 0.01f &&
            RideAnimData.m_fLeanFwd < threshold) {
            // Pedaling / sprinting.
            float speedFactor;
            if (GetModelIndex() == 510) {
                if (m_nCurrentGear == 0)
                    speedFactor = 0.0f;
                else
                    // Denominator field at pHandling +0x88
                    // (inside cTransmission, name BELUM
                    // TERBUKTI) times gear, minus 0.25.
                    speedFactor =
                        fwdSpeed * 5.0f /
                        (At<float>(pHandling, 0x88) *
                             m_nCurrentGear -
                         0.25f);
                if (speedFactor >= 2.0f)
                    goto pedalAnim;
            } else {
                speedFactor = fwdSpeed * 3.0f;
                if (speedFactor >= 2.5f)
                    goto pedalAnim;
            }
            CAnimBlendAssociation* active;
            bool isNew;
            if (m_fControlPedaling > 5.0f) {
                // Sprint animation (208).
                if (sprintAssoc &&
                    (sprintAssoc->m_fBlendAmount >= 1.0f ||
                     sprintAssoc->m_fBlendDelta > 0.0f)) {
                    isNew = false;
                } else {
                    sprintAssoc = CAnimManager::BlendAnimation(
                        reinterpret_cast<RpClump*>(
                            ped->m_pRwObject),
                        static_cast<AssocGroupId>(
                            RideAnimData.m_animGroup),
                        static_cast<AnimationId>(208), 4.0f);
                    isNew = true;
                }
                sprintAssoc->SetFlag(1);
                if (pedalAssoc) {
                    pedalAssoc->SetSpeed(speedFactor);
                    pedalAssoc->SetFlag(1);
                    active = pedalAssoc;
                } else {
                    sprintAssoc->SetSpeed(speedFactor);
                    active = sprintAssoc;
                }
                goto crankFromNewOrCurrent;
            }
            pedalAnim:;
                bool isNew2;
                CAnimBlendAssociation* active2;
                if (!(m_fControlPedaling > 0.0f ||
                      m_fGasPedal != 0.0f ||
                      (InfoByte(this) & 0xF8) == 0x10)) {
                    // Coasting.
                    if (pedalAssoc &&
                        (pedalAssoc->m_fBlendAmount >= 1.0f ||
                         pedalAssoc->m_fBlendDelta > 0.0f)) {
                        isNew2 = false;
                        active2 = pedalAssoc;
                    } else {
                        active2 = CAnimManager::BlendAnimation(
                            reinterpret_cast<RpClump*>(
                                ped->m_pRwObject),
                            static_cast<AssocGroupId>(
                                RideAnimData.m_animGroup),
                            static_cast<AnimationId>(207), 4.0f);
                        isNew2 = true;
                    }
                    active2->ClearFlag(1);
                    if (!m_nVehicleFlags.bIsHandbrakeOn &&
                        (m_aRatioHistory[0] < 1.0f ||
                         m_aRatioHistory[1] < 1.0f ||
                         m_aRatioHistory[2] < 1.0f ||
                         m_aRatioHistory[3] < 1.0f))
                        m_bIsFreewheeling = true;
                } else {
                    if (pedalAssoc &&
                        (pedalAssoc->m_fBlendAmount >= 1.0f ||
                         pedalAssoc->m_fBlendDelta > 0.0f)) {
                        isNew2 = false;
                    } else {
                        pedalAssoc = CAnimManager::BlendAnimation(
                            reinterpret_cast<RpClump*>(
                                ped->m_pRwObject),
                            static_cast<AssocGroupId>(
                                RideAnimData.m_animGroup),
                            static_cast<AnimationId>(207), 4.0f);
                        isNew2 = true;
                    }
                    pedalAssoc->SetSpeed(speedFactor);
                    pedalAssoc->SetFlag(1);
                    active2 = pedalAssoc;
                }
                active = active2;
                isNew = isNew2;
            crankFromNewOrCurrent:
                if (!active) {
                    m_fCrankAngle *=
                        std::pow(0.97f, CTimer::ms_fTimeStep);
                } else if (isNew) {
                    float offset;
                    bool haveOffset = true;
                    if (assoc196 &&
                        assoc196->m_fBlendAmount > 0.5f)
                        offset = 3.1415927f;
                    else if (assoc197 &&
                             assoc197->m_fBlendAmount > 0.5f)
                        offset = 0.0f;
                    else if (assoc199 &&
                             assoc199->m_fBlendAmount > 0.5f)
                        offset = 1.5707964f;
                    else
                        haveOffset = false;
                    if (haveOffset) {
                        float frac = -offset / 6.2831855f;
                        if (frac < 0.0f)
                            frac += 1.0f;
                        active->SetCurrentTime(
                            active->m_pAnimBlendHierarchy
                                    ->GetTotalTime() *
                                frac);
                        m_fCrankAngle = frac;
                    } else {
                        m_fCrankAngle =
                            active->m_fCurrentTime * -6.2831855f /
                            active->m_pAnimBlendHierarchy
                                ->GetTotalTime();
                    }
                } else {
                    m_fCrankAngle =
                        active->m_fCurrentTime * -6.2831855f /
                        active->m_pAnimBlendHierarchy
                            ->GetTotalTime();
                }
                if (std::fabs(RideAnimData.m_fAnimLeanLeft) >
                        0.05f ||
                    std::fabs(RideAnimData.m_fAnimLeanFwd) > 0.05f) {
                    RideAnimData.m_fAnimLeanLeft *= 0.95f;
                    RideAnimData.m_fAnimLeanFwd *= 0.95f;
                }
        } else {
            // Not pedaling: blend pedal/sprint out, or run
            // the generic rider animations.
            bool blendedOut = false;
            if (pedalAssoc && pedalAssoc->m_fBlendDelta >= 0.0f &&
                pedalAssoc->m_fBlendAmount > 0.0f) {
                pedalAssoc->SetBlendDelta(-8.0f);
                pedalAssoc->ClearFlag(1);
                if (sprintAssoc) {
                    sprintAssoc->SetBlendDelta(-8.0f);
                    sprintAssoc->ClearFlag(1);
                }
                blendedOut = true;
            } else if (sprintAssoc &&
                       sprintAssoc->m_fBlendDelta >= 0.0f &&
                       sprintAssoc->m_fBlendAmount > 0.0f) {
                if (pedalAssoc) {
                    pedalAssoc->SetBlendDelta(-8.0f);
                    pedalAssoc->ClearFlag(1);
                }
                sprintAssoc->SetBlendDelta(-8.0f);
                sprintAssoc->ClearFlag(1);
                blendedOut = true;
            }
            if (blendedOut) {
                RideAnimData.m_fAnimLeanLeft *= 0.95f;
                RideAnimData.m_fAnimLeanFwd *= 0.95f;
            } else {
                CBike::ProcessRiderAnims(ped, this, &RideAnimData,
                                         pBikeHandling, 0);
            }
            float crank = 0.0f;
            CAnimBlendAssociation* assoc =
                pedalAssoc ? pedalAssoc : sprintAssoc;
            if (assoc)
                crank = assoc->m_fCurrentTime * -6.2831855f /
                        assoc->m_pAnimBlendHierarchy
                            ->GetTotalTime();
            m_fCrankAngle = crank;
            if (assoc196 && assoc196->m_fBlendAmount > 0.1f) {
                float blend = assoc196->m_fBlendAmount;
                m_fCrankAngle = crank - blend * crank +
                                blend * 3.1415927f;
                m_bIsFreewheeling = true;
            } else if (assoc197 &&
                       assoc197->m_fBlendAmount > 0.1f) {
                float blend = assoc197->m_fBlendAmount;
                m_fCrankAngle = crank - blend * crank;
                m_bIsFreewheeling = true;
            } else if (assoc199 &&
                       assoc199->m_fBlendAmount > 0.1f) {
                float blend = assoc199->m_fBlendAmount;
                m_fCrankAngle = crank - blend * crank +
                                blend * 1.5707964f;
            } else {
                m_fCrankAngle =
                    crank * std::pow(0.97f, CTimer::ms_fTimeStep);
            }
            if (leanAssoc) {
                m_nFixRightHand = 0;
                m_bIsFreewheeling = true;
            }
        }
    }

    if (ped->IsPlayer()) {
        uint8 bikeFlags = At<uint8>(this, 0x800);
        At<uint8>(this, 0x800) = bikeFlags & 0x7F;
        bool wheelie = false;
        bool frontCounts = m_aWheelCounts[0] > 0.0f ||
                           m_aWheelCounts[1] > 0.0f;
        bool rearCounts = m_aWheelCounts[2] > 0.0f ||
                          m_aWheelCounts[3] > 0.0f;
        float forwardZ = m_pMat->zy;
        if (!frontCounts && forwardZ > 0.0f && rearCounts) {
            float balance = pBikeHandling->fWheelieBalancePoint;
            if (balance - forwardZ < balance * 0.5f)
                wheelie = true;
        } else if (!rearCounts && forwardZ < 0.0f &&
                   frontCounts) {
            float balance = pBikeHandling->fStoppieBalancePoint;
            if (balance - forwardZ > balance * 0.6f)
                wheelie = true;
        }
        if (wheelie)
            At<uint8>(this, 0x800) = bikeFlags | 0x80;
    }

pedalAngles:
    m_fPedalAngleL = -m_fCrankAngle;
    m_fPedalAngleR = -m_fCrankAngle;
}

// 0x68C254
void CBmx::PreRender() {
    CVehicle::PreRender();
    CColModel& colModel = GetColModel();
    CCollisionData* colData = colModel.m_pColData;
    CVehicleModelInfo* modelInfo =
        reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);

    if (m_nVehicleFlags.bVehicleColProcessed) {
        DoBurstAndSoftGroundRatios();
        for (int32 wheel = 0; wheel < 2; ++wheel) {
            int32 line = wheel * 2;
            float ratio = std::fmin(m_aWheelRatios[line],
                                    m_aWheelRatios[line + 1]);
            float base = 1.0f - m_fSuspensionLength[line] /
                                    m_fLineLength[line];
            float t = (ratio - base) / (1.0f - base);
            float startZ =
                colData->m_pLineArray[line].m_vecStart.z;
            float target = t > 0.0f
                               ? startZ -
                                     m_fSuspensionLength[line] * t
                               : startZ;
            m_aWheelSuspensionHeights[wheel] +=
                (target - m_aWheelSuspensionHeights[wheel]) *
                0.75f;
        }
    }

    if (InfoByte(this) < 0x20) {
        float speed = Magnitude(m_vecMoveSpeed);
        for (int32 wheel = 0; wheel < 2; ++wheel) {
            int32 index;
            if (wheel == 0) {
                index = (m_aRatioHistory[0] >= 1.0f &&
                         m_aRatioHistory[1] < 1.0f)
                            ? 1
                            : 0;
            } else {
                index = (m_aRatioHistory[3] >= 1.0f &&
                         m_aRatioHistory[2] < 1.0f)
                            ? 2
                            : 3;
            }
            CVector pos = VecAdd(
                m_aWheelColPoints[index].m_vecPosition,
                VecScale(RightOf(*m_pMat),
                         colModel.m_boxBound.m_vecMin.z * 0.8f *
                             std::sin(RideAnimData.m_fLeanAngle)));
            // Flag bit 2: always for the front wheel, for
            // the rear only when its state is WS_LOCKED
            // (TERAMATI; differs from CBike::PreRender).
            uint32 flags =
                (wheel == 0 || m_aWheelState[1] == WS_LOCKED)
                    ? 4
                    : 0;
            flags |= bWheelBloody[wheel] ? 1 : 0;
            if (!bMoreSkidMarks[wheel])
                flags |= 2;
            AddSingleWheelParticles(
                m_aWheelState[wheel], m_nWheelStatus[wheel],
                m_aRatioHistory[index], speed,
                &m_aWheelColPoints[index], &pos,
                RideAnimData.m_fLeanAngle > 0.0f ? -1.0f : 1.0f,
                wheel, aWheelSkidmarkType[wheel],
                &bWheelBloody[wheel], flags);
        }
    }

    m_bLeanMatrix = false;
    CalculateLeanMatrix();
    CShadows::StoreShadowForVehicle(
        this, static_cast<VEH_SHD_TYPE>(1));

    CVector steerRight = Multiply3x3(
        *m_pMat, CVector(-std::sin(m_fSteerAngle),
                         std::cos(m_fSteerAngle), 0.0f));
    for (int32 wheel = 0; wheel < 2; ++wheel) {
        int32 line = wheel * 2;
        if (m_aWheelCounts[line] <= 0.0f &&
            m_aWheelCounts[line + 1] <= 0.0f)
            continue;
        const CColLine& colLine = colData->m_pLineArray[line];
        float history = std::fmin(m_aRatioHistory[line],
                                  m_aRatioHistory[line + 1]);
        // Point y uses line[line].start.y and
        // line[line+1].start.y (+0x24 from line base,
        // TERAMATI); z uses m_wheelScale for both wheels
        // (quirk, TERAMATI), radius uses the rear scale
        // for the rear wheel.
        CVector point(
            0.0f,
            (colLine.m_vecStart.y +
             colData->m_pLineArray[line + 1].m_vecStart.y) *
                0.5f,
            modelInfo->m_wheelScale * 0.5f -
                (colLine.m_vecStart.z -
                 m_fSuspensionLength[line] * history));
        CVector speed = GetSpeed(point);
        float scale = wheel == 0 ? modelInfo->m_wheelScale
                                 : modelInfo->m_wheelScaleRear;
        m_aWheelAngularVelocity[wheel] = ProcessWheelRotation(
            wheel == 0 ? WS_ROLLING : m_aWheelState[1],
            wheel == 0 ? steerRight : ForwardOf(*m_pMat), speed,
            scale * 0.5f);
        m_aWheelPitchAngles[wheel] +=
            m_aWheelAngularVelocity[wheel] * CTimer::ms_fTimeStep;
    }

    CMatrix matrix;
    CMatrix steerMatrix;
    if (m_aBikeNodes[BIKE_FORKS_FRONT]) {
        matrix.Attach(&m_aBikeNodes[BIKE_FORKS_FRONT]->modelling,
                      false);
        CVector savedPos(matrix.tx, matrix.ty, matrix.tz);
        RwMatrixTag rwMatrix;
        steerMatrix.m_pRwMat = &rwMatrix;
        steerMatrix.SetUnity();
        steerMatrix.UpdateRW();
        float lockRad =
            modelInfo->m_steerAngle * 3.1415927f / 180.0f;
        CVector axis(0.0f, std::sin(lockRad),
                     -std::cos(lockRad));
        axis.Normalise();
        CQuaternion quat;
        RwV3d axisRw{axis.x, axis.y, axis.z};
        quat.Set(&axisRw, -RideAnimData.m_fBarSteerAngle);
        quat.Get(&rwMatrix);
        steerMatrix.Update();
        matrix.SetUnity();
        matrix = matrix * steerMatrix;
        matrix.tx += savedPos.x;
        matrix.ty += savedPos.y;
        matrix.tz += savedPos.z;
        matrix.UpdateRW();

        // Node 6 (handlebars on a BMX, INFERENSI; CBike
        // uses BIKE_HANDLEBARS=7 here).
        if (m_aBikeNodes[6]) {
            matrix.Attach(&m_aBikeNodes[6]->modelling, false);
            CVector barPos(matrix.tx, matrix.ty, matrix.tz);
            if ((InfoByte(this) & 0xF0) == 0x20) {
                matrix.SetUnity();
                matrix = matrix * steerMatrix;
                matrix.tx += barPos.x;
                matrix.ty += barPos.y;
                matrix.tz += barPos.z;
            } else {
                matrix.SetTranslate(barPos.x, barPos.y, barPos.z);
            }
            matrix.UpdateRW();
        }
    }

    if (m_aBikeNodes[BIKE_FORKS_REAR]) {
        float angle = -std::asin(
            (m_aWheelSuspensionHeights[1] -
             m_aWheelOrigHeights[1]) /
            m_fSwingArmLength);
        matrix.Attach(&m_aBikeNodes[BIKE_FORKS_REAR]->modelling,
                      false);
        CVector savedPos(matrix.tx, matrix.ty, matrix.tz);
        matrix.SetRotate(angle, 0.0f, 0.0f);
        matrix.tx += savedPos.x;
        matrix.ty += savedPos.y;
        matrix.tz += savedPos.z;
        matrix.UpdateRW();
    }

    // Front/rear wheels (nodes dereferenced unchecked).
    for (int32 wheel = 0; wheel < 2; ++wheel) {
        RwFrame* node = m_aBikeNodes[BIKE_WHEEL_FRONT + wheel];
        matrix.Attach(&node->modelling, false);
        CVector savedPos(matrix.tx, matrix.ty, matrix.tz);
        float pitch = m_aWheelPitchAngles[wheel];
        if (m_nWheelStatus[wheel] == 1) {
            matrix.SetRotate(pitch, 0.0f,
                             std::sin(pitch) *
                                 (wheel == 0 ? 0.02f : 0.04f));
        } else {
            matrix.SetRotateX(pitch);
        }
        matrix.tx += savedPos.x;
        matrix.ty += savedPos.y;
        matrix.tz += savedPos.z;
        matrix.UpdateRW();
    }

    // Chassis (node 1): frame offset/angle inlined from
    // GetFrameOffset in the original.
    if (m_aBikeNodes[BIKE_CHASSIS]) {
        float offset, angle;
        GetFrameOffset(offset, angle);
        matrix.Attach(&m_aBikeNodes[BIKE_CHASSIS]->modelling,
                      false);
        float savedX = matrix.tx;
        float savedY = matrix.ty;
        offset += colModel.m_boxBound.m_vecMin.z * 0.9f *
                  (1.0f - std::cos(RideAnimData.m_fLeanAngle));
        matrix.SetRotateX(angle + std::fabs(
                                      RideAnimData.m_fLeanAngle) *
                                      -0.05f);
        matrix.RotateY(RideAnimData.m_fLeanAngle +
                       m_fSprintLeanAngle);
        matrix.tx += savedX;
        matrix.ty += savedY;
        matrix.tz += offset;
        matrix.UpdateRW();
    }

    // Crank and pedals (nodes 7/8/9, INFERENSI).
    const float crankAngles[3] = {m_fCrankAngle, m_fPedalAngleL,
                                  m_fPedalAngleR};
    for (int32 i = 0; i < 3; ++i) {
        RwFrame* node = m_aBikeNodes[7 + i];
        if (!node)
            continue;
        matrix.Attach(&node->modelling, false);
        CVector savedPos(matrix.tx, matrix.ty, matrix.tz);
        matrix.SetRotate(crankAngles[i], 0.0f, 0.0f);
        matrix.tx += savedPos.x;
        matrix.ty += savedPos.y;
        matrix.tz += savedPos.z;
        matrix.UpdateRW();
    }
}
