// CBike — see Bike.h for scope/status. Bodies from the arm64
// disassembly of the locked target build; addresses in the
// header. gta-reversed PC Bike.cpp was the logic reference
// where it exists (DamageKnockOffRider, ProcessBuoyancy,
// ProcessEntityCollision and the small functions); the big
// functions are not reversed on PC and come from the mobile
// disassembly + DWARF line/local info alone. Where mobile
// differs (constants, call order, extra fields) the
// disassembly wins and the difference is noted. Status:
// reversed, NOT verified.

#include "Bike.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {

// Raw-offset access for fields of stand-in classes (CPed,
// CCamera, RwFrame, ...) whose layouts are not reversed yet;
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

CVehicleModelInfo* ModelInfo(const CEntity* entity) {
    return reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]);
}

// CVector has no operators in this repo yet; local helpers.
CVector VecAdd(const CVector& a, const CVector& b) {
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
CVector VecSub(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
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
CVector PosOf(const CMatrix& m) { return CVector(m.tx, m.ty, m.tz); }

float Clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

} // namespace

// CAEVehicleAudioEntity / CRideAnimData methods: the member
// types are the opaque stand-ins from Vehicle.h, so declare
// the real symbols with asm labels (original mangled names
// TERAMATI via PLT).
void AudioInitialise(void* audio, CEntity* entity)
    asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity");
void AudioTerminate(void* audio)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
void AudioService(void* audio)
    asm("_ZN21CAEVehicleAudioEntity7ServiceEv");
void AudioAddEvent(void* audio, int32 event, float volume)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
void RideAnimDataCtor(void* data) asm("_ZN13CRideAnimDataC1Ev");
void RideAnimDataDtor(void* data) asm("_ZN13CRideAnimDataD1Ev");

// CPhysical methods the Vehicle.h stand-in does not declare.
bool PhysicalCheckCollision(void* physical)
    asm("_ZN9CPhysical14CheckCollisionEv");
void PhysicalSkipPhysics(void* physical)
    asm("_ZN9CPhysical11SkipPhysicsEv");
void PhysicalApplyMoveSpeed(void* physical)
    asm("_ZN9CPhysical14ApplyMoveSpeedEv");
void PhysicalApplyTurnSpeed(void* physical)
    asm("_ZN9CPhysical14ApplyTurnSpeedEv");

// Event stand-ins (sizes from stack frames in the original,
// TERAMATI; buffers are oversized, never dereferenced here).
namespace {
struct EventKnockOffBike {
    alignas(8) uint8 m_pad[0x80];
};
struct EventVehicleOnFire {
    alignas(8) uint8 m_pad[0x20];
};
} // namespace
void EventKnockOffBikeCtor(void* e, CVehicle* v,
                           const CVector& a, const CVector& b,
                           float intensity, float c, int32 weapon,
                           int8 d, int32 f, CPed* ped, bool g,
                           bool h)
    asm("_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb");
void EventKnockOffBikeDtor(void* e)
    asm("_ZN18CEventKnockOffBikeD1Ev");
void EventVehicleOnFireCtor(void* event, CVehicle* vehicle)
    asm("_ZN19CEventVehicleOnFireC1EP8CVehicle");
void EventVehicleOnFireDtor(void* event)
    asm("_ZN19CEventVehicleOnFireD1Ev");
void PedDamageCalcCtor(void* c, const CEntity* e, float d,
                       int32 weapon, int32 piece, bool a)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void PedDamageCalcDtor(void* c)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void PedDamageCalcCompute(void* c, CPed* ped, void* response,
                          bool a)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void EventDamageCtor(void* e, CEntity* src, uint32 time,
                     int32 weapon, int32 piece, uint8 dir, bool a,
                     bool b)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
void EventDamageDtor(void* e) asm("_ZN12CEventDamageD1Ev");
bool EventDamageAffectsPed(void* e, CPed* ped)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
// CTask::GetTaskType is pure virtual (slot 5); dispatch
// through the vtable, there is no base definition to call.
int32 TaskGetTaskType(const void* task) {
    using TypeFn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(task, 0);
    return reinterpret_cast<TypeFn>(vtable[5])(task);
}
void CameraCamShake(void* camera, float a, float b, float c,
                    float d)
    asm("_ZN7CCamera8CamShakeEffff");

// 0x681404. Member-init in the original: CVehicle base,
// m_LeanMatrix m_pRwMat/m_owner zeroed only (our CMatrix
// default ctor also zeroes the floats — noted difference),
// RideAnimData ctor (zeroes the whole struct).
CBike::CBike(int32 modelIndex, uint8 createdBy)
    : CVehicle(createdBy) {
    RideAnimDataCtor(&RideAnimData);

    CVehicleModelInfo* modelInfo = reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[modelIndex]);
    uint8 handlingId = static_cast<uint8>(modelInfo->m_handlingId);

    if (modelInfo->m_vehicleType == 9) {
        int32 animGroup =
            CAnimManager::ms_aAnimBlocks[modelInfo->GetAnimFileIndex()]
                .m_firstAssocGroup;
        // Groups 2..6 collapse to 2 (quirk, TERAMATI).
        RideAnimData.m_animGroup =
            (static_cast<uint32>(animGroup - 2) > 4) ? animGroup : 2;
    }

    m_baseVehicleType = 9;
    m_vehicleType = 9;
    m_BlowUpTimer = 0.0f;
    nBrakesOn = 0;
    At<uint8>(this, 0x800) = 0; // whole bike-flag byte
    SetModelIndex(static_cast<uint32>(modelIndex)); // virtual

    // pHandling / pBikeHandling point into mod_HandlingManager
    // at +0x14 + handlingId * 0xE0 resp. +0x8F54 +
    // handlingId * 0x40 (TERAMATI); spelled as array elements.
    pHandling = reinterpret_cast<tHandlingData*>(
        reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(&mod_HandlingManager)) + 0x14 +
        handlingId * sizeof(tHandlingData));
    pBikeHandling = reinterpret_cast<tBikeHandlingData*>(
        reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(&mod_HandlingManager)) + 0x8F54 +
        handlingId * sizeof(tBikeHandlingData));
    hFlagsLocal = pHandling->hFlags;
    pFlyingHandling = mod_HandlingManager.GetFlyingPointer(handlingId);

    fBrakeCount = 20.0f;
    modelInfo->ChooseVehicleColour(m_colour1, m_colour2, m_colour3,
                                   m_colour4, 1);

    m_fSwingArmLength = 0.0f;
    m_fForkZOffset = 0.0f;
    m_fSteerAngleTan =
        std::tan(modelInfo->m_steerAngle * 3.1415927f / 180.0f);
    m_nFixLeftHand = 0;
    m_nFixRightHand = 0;
    // m_nTestPedCollision (0x9A6) is NOT initialised here
    // (quirk, TERAMATI: only the two hand bytes are stored).

    m_fMass = pHandling->fMass;
    m_fTurnMass = pHandling->fTurnMass;
    m_vecCOM = pHandling->CentreOfMass;
    m_vecCOM.z = 0.1f; // 0x3DCCCCCD, after the copy
    m_fAirResistance = pHandling->fDragCoeff;
    if (m_fAirResistance > 0.01f)
        m_fAirResistance = m_fAirResistance * 0.5f / 1000.0f;
    m_fElasticity = 0.05f; // 0x3D4CCCCD
    m_fBuoyancyConstant = pHandling->fBuoyancyConstant;

    m_fSteerAngle = 0.0f;
    m_fGasPedal = 0.0f;
    m_fBrakePedal = 0.0f;
    pEntityThatSetUsOnFire = nullptr;
    pBombOwner = nullptr;
    m_fGasPedalAudioRevs = 0.0f;
    m_fTyreTemp = 1.0f;
    fPrevSpeed = 0.0f;

    for (int32 i = 0; i < 2; ++i) {
        aWheelSkidmarkType[i] = static_cast<eSkidmarkType>(0);
        bWheelBloody[i] = false;
        bMoreSkidMarks[i] = false;
        m_aWheelPitchAngles[i] = 0.0f;
        m_aWheelAngularVelocity[i] = 0.0f;
        m_aWheelState[i] = WS_ROLLING;
        m_nWheelStatus[i] = 0;
    }
    for (int32 i = 0; i < 4; ++i) {
        m_aWheelRatios[i] = 1.0f;
        m_aRatioHistory[i] = 1.0f;
        m_aWheelCounts[i] = 0.0f;
        m_aGroundPhysicalPtrs[i] = nullptr;
        m_aGroundOffsets[i] = CVector(0.0f, 0.0f, 0.0f);
    }
    nNoOfContactWheels = 0;
    m_nDriveWheelsOnGround = 0;
    m_nDriveWheelsOnGroundLastFrame = 0;
    m_fHeightAboveRoad = 0.0f;
    m_fExtraTractionMult = 1.0f;

    CCollisionData* colData = modelInfo->m_pColModel->m_pColData;
    if (!colData->m_pLineArray) {
        colData->m_nNoOfLines = 4;
        colData->m_pLineArray = reinterpret_cast<CColLine*>(
            CMemoryMgr::Malloc(4 * sizeof(CColLine)));
        colData->m_pLineArray[1].m_vecStart.z = 99999.99f;
    }
    colData->m_pLineArray[0].m_vecStart.z = 99999.99f;
    SetupSuspensionLines(); // virtual slot, direct in original

    AutoPilot.Mission = 0;
    AutoPilot.TempAction = 0;
    AutoPilot.LastTimeNotStuck = CTimer::m_snTimeInMilliseconds;
    // AutoPilot flags byte 0x4B/0x4C: clear bit 2 of the pair.
    At<uint16>(&AutoPilot, 0x4B) &= static_cast<uint16>(~4u);
    m_nNumPassengers = 0;
    SetStatus(2);
    // bIsVan/bIsBus/bIsBig/bLowVehicle cleared as one mask.
    At<uint64>(this, 0x568) &= ~0xF00ull;
    m_bLeanMatrix = false;
    m_LeanMatrix = *m_pMat;
    m_vecOldSpeedForPlayback = CVector(0.0f, 0.0f, 0.0f);
    AudioInitialise(&m_VehicleAudioEntity, this);
}

// 0x68173C (D1/D2; D0 adds CVehicle::operator delete).
CBike::~CBike() {
    AudioTerminate(&m_VehicleAudioEntity);
    RideAnimDataDtor(&RideAnimData);
    // m_LeanMatrix and CVehicle base destruct automatically.
}

// 0x6817D4. SetupModelNodes inlined here in the original.
void CBike::SetModelIndex(uint32 index) {
    CVehicle::SetModelIndex(index);
    std::memset(m_aBikeNodes, 0, sizeof(m_aBikeNodes));
    CClumpModelInfo::FillFrameArray(
        reinterpret_cast<RpClump*>(m_pRwObject), m_aBikeNodes);
}

// 0x681810
void CBike::SetupModelNodes() {
    std::memset(m_aBikeNodes, 0, sizeof(m_aBikeNodes));
    CClumpModelInfo::FillFrameArray(
        reinterpret_cast<RpClump*>(m_pRwObject), m_aBikeNodes);
}

namespace {

// RwFrame modelling matrix accumulated up the parent chain
// until (not including) stopFrame; the frame's own matrix is
// included. RwFrame layout: parent +0x08, modelling +0x20
// (TERAMATI; RpAnimBlend.h RwFrame only pins modelling).
RwMatrixTag FrameMatrixTo(RwFrame* frame, RwFrame* stopFrame) {
    RwMatrixTag matrix = frame->modelling;
    RwFrame* parent = At<RwFrame*>(frame, 0x8);
    while (parent) {
        RwMatrixTransform(&matrix, &parent->modelling,
                          static_cast<RwOpCombineType>(2));
        parent = At<RwFrame*>(parent, 0x8);
        if (parent == stopFrame)
            parent = nullptr;
    }
    return matrix;
}

} // namespace

// 0x681848
void CBike::SetupSuspensionLines() {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    CColModel* colModel = modelInfo->m_pColModel;
    CCollisionData* colData = colModel->m_pColData;
    CColLine* lines = colData->m_pLineArray;
    float savedLine1StartZ = lines[1].m_vecStart.z;
    float line0StartZ = lines[0].m_vecStart.z;
    RwFrame* clumpFrame =
        At<RwFrame*>(reinterpret_cast<RpClump*>(m_pRwObject), 0x8);

    for (int32 i = 0; i < 4; ++i) {
        float offsetY = 0.0f;
        float wheelX, wheelY, wheelZ;
        if (line0StartZ != 99999.99f) {
            // Already set up: reuse the stored line start.
            wheelX = lines[i].m_vecStart.x;
            wheelY = lines[i].m_vecStart.y;
            wheelZ = m_aWheelOrigHeights[i > 1 ? 1 : 0];
        } else {
            RwFrame* node;
            float scale;
            switch (i) {
            case 0:
                node = m_aBikeNodes[BIKE_WHEEL_FRONT];
                scale = modelInfo->m_wheelScale;
                offsetY = 0.25f * scale;
                break;
            case 1:
                node = m_aBikeNodes[BIKE_WHEEL_FRONT];
                scale = modelInfo->m_wheelScale;
                offsetY = -0.25f * scale;
                break;
            case 2:
                node = m_aBikeNodes[BIKE_WHEEL_REAR];
                scale = modelInfo->m_wheelScaleRear;
                offsetY = 0.25f * scale;
                break;
            default: // 3: +0.25 again, not -0.25 (quirk)
                node = m_aBikeNodes[BIKE_WHEEL_REAR];
                scale = modelInfo->m_wheelScaleRear;
                offsetY = 0.25f * scale;
                break;
            }
            RwMatrixTag matrix = FrameMatrixTo(node, clumpFrame);
            wheelX = matrix.pos.x;
            wheelY = matrix.pos.y;
            wheelZ = matrix.pos.z;
            if (i == 0) {
                m_aWheelOrigHeights[0] = wheelZ;
            } else if (i == 2) {
                m_aWheelOrigHeights[1] = wheelZ;
                if (m_aBikeNodes[BIKE_FORKS_REAR]) {
                    RwMatrixTag fork = FrameMatrixTo(
                        m_aBikeNodes[BIKE_FORKS_REAR], clumpFrame);
                    float dy = wheelY - fork.pos.y;
                    float dz = wheelZ - fork.pos.z;
                    m_fSwingArmLength = std::sqrt(dy * dy + dz * dz);
                } else {
                    m_fSwingArmLength = 0.0f;
                }
            }
        }
        CColLine& line = lines[i];
        line.m_vecStart = CVector(
            wheelX, wheelY + offsetY,
            wheelZ + pHandling->fSuspensionUpperLimit);
        float wheelScale = i < 2 ? modelInfo->m_wheelScale
                                 : modelInfo->m_wheelScaleRear;
        line.m_vecEnd = CVector(
            line.m_vecStart.x, line.m_vecStart.y,
            line.m_vecStart.z +
                std::fma(wheelScale, -0.5f,
                         pHandling->fSuspensionLowerLimit -
                             pHandling->fSuspensionUpperLimit));
        m_fSuspensionLength[i] = pHandling->fSuspensionUpperLimit -
                                 pHandling->fSuspensionLowerLimit;
        m_fLineLength[i] = line.m_vecStart.z - line.m_vecEnd.z;
    }

    if (line0StartZ == 99999.99f) {
        // No null check on the forks node (TERAMATI).
        RwFrame* forks = m_aBikeNodes[BIKE_FORKS_FRONT];
        RwMatrixTag matrix = FrameMatrixTo(forks, forks);
        m_fForkYOffset = matrix.pos.y;
        m_fForkZOffset = matrix.pos.z;
    }

    // Orig 0x681B58..0x681BA8: spring is
    // 1 + 1/(force*-4), height fnmsub is
    // suspLen*spring - lineStart.z (Rn*Rm-Ra), wheel
    // heights fnmsub wheelScale*0.5 - height. Rev had
    // both signs flipped (batch53 suspension diff).
    float springFactor =
        1.0f + 1.0f / (pHandling->fSuspensionForce * -4.0f);
    m_fHeightAboveRoad = std::fma(
        modelInfo->m_wheelScale, 0.5f,
        std::fma(m_fSuspensionLength[0], springFactor,
                 -lines[0].m_vecStart.z));
    m_aWheelSuspensionHeights[0] = std::fma(
        modelInfo->m_wheelScale, 0.5f, -m_fHeightAboveRoad);
    m_aWheelSuspensionHeights[1] = std::fma(
        modelInfo->m_wheelScaleRear, 0.5f,
        -m_fHeightAboveRoad);

    if (lines[0].m_vecEnd.z < colModel->m_boxBound.m_vecMin.z)
        colModel->m_boxBound.m_vecMin.z = lines[0].m_vecEnd.z;
    float minMag = Magnitude(colModel->m_boxBound.m_vecMin);
    float maxMag = Magnitude(colModel->m_boxBound.m_vecMax);
    float boundMag = minMag > maxMag ? minMag : maxMag;
    if (colModel->m_sphereBound.m_fRadius < boundMag)
        colModel->m_sphereBound.m_fRadius = boundMag;

    // mFlags bit 30 = force ground clearance; the gate reads
    // line 1's saved start z, not line 0's (quirk).
    if (savedLine1StartZ == 99999.99f &&
        (pHandling->mFlags & 0x40000000)) {
        float minZ = 0.25f - m_fHeightAboveRoad;
        for (int32 i = 0; i < colData->m_nNoOfSpheres; ++i) {
            CColSphere& sphere = colData->m_pSphereArray[i];
            if (sphere.m_vecCentre.z - sphere.m_fRadius < minZ) {
                if (sphere.m_fRadius > 0.4f) {
                    float radius = sphere.m_vecCentre.z - minZ;
                    sphere.m_fRadius = radius > 0.4f ? radius : 0.4f;
                }
                sphere.m_vecCentre.z = minZ + sphere.m_fRadius;
            }
        }
    }
}

// 0x681CF4. Missing node: pos left untouched (no log here).
void CBike::GetComponentWorldPosition(int32 component, CVector& pos) {
    if (m_aBikeNodes[component]) {
        RwMatrixTag* ltm = RwFrameGetLTM(m_aBikeNodes[component]);
        pos = CVector(ltm->pos.x, ltm->pos.y, ltm->pos.z);
    }
}

// 0x681D30
bool CBike::IsComponentPresent(int32 component) const {
    return m_aBikeNodes[component] != nullptr;
}

// 0x681D44
void CBike::dmgDrawCarCollidingParticles(const CVector& pos,
                                         float impulse,
                                         eWeaponType weapon) {
    (void)pos;
    (void)impulse;
    (void)weapon;
}

namespace {

// CPed CantBeKnockedOffBike: 2 bits at byte 0x58F bits 3..4
// (TERAMATI mask 0x18000000 on the qword at +0x58C). Values
// INFERENSI: 1 normal, 2 never, 3 always-hard.
int32 CantBeKnockedOff(const CPed* ped) {
    return (At<uint8>(ped, 0x58F) >> 3) & 3;
}

void KnockOffEvent(CPed* ped, CVehicle* vehicle, const CVector& normal,
                   float impulse, float force, int8 direction,
                   bool isDriver) {
    EventKnockOffBike event;
    EventKnockOffBikeCtor(&event, vehicle, vehicle->m_vecMoveSpeed,
                          normal, impulse, 0.05f * force,
                          static_cast<eWeaponType>(49), direction, 0,
                          nullptr, isDriver, false);
    // ped intelligence +0x538, its event group at +0xC8.
    void* intelligence = At<void*>(ped, 0x538);
    CEventGroup* group = reinterpret_cast<CEventGroup*>(
        static_cast<char*>(intelligence) + 0xC8);
    group->Add(*reinterpret_cast<CEvent*>(&event), false);
    EventKnockOffBikeDtor(&event);
}

} // namespace

// 0x681D48. Static. pos is unused; normal is the impact
// velocity. Mobile constants differ from PC (0.42 player
// factor, quad up-weight 0.005) — disassembly wins.
bool CBike::DamageKnockOffRider(CVehicle* vehicle, float impulse,
                                uint16 piece, CEntity* entity,
                                CVector& pos, CVector& normal) {
    (void)piece;
    (void)entity;
    (void)pos;
    CPed* driver = vehicle->pDriver;
    CPed* passenger = vehicle->pPassengers[0];
    float force = impulse * 800.0f / vehicle->m_fMass;

    if (vehicle->GetStatus() == 0) { // STATUS_PLAYER (INFERENSI)
        if (!driver)
            return false;
        force *= 0.42f;
        force -= driver->GetBikeRidingSkill() * 0.5f * force;
    } else {
        if (!driver)
            return false;
        if (CantBeKnockedOff(driver) != 1)
            force -= driver->GetBikeRidingSkill() * 0.6f * force;
    }

    if (!driver || force <= 10.0f)
        return false;
    if (At<uint32>(driver, 0x54C) != 50) // ped state driving
        return false;
    {
        void* intelligence = At<void*>(driver, 0x538);
        CTaskManager* taskManager = reinterpret_cast<CTaskManager*>(
            static_cast<char*>(intelligence) + 0x8);
        // GetActiveTask called twice in the original (quirk).
        if (taskManager->GetActiveTask()) {
            CTask* task = taskManager->GetActiveTask();
            int32 taskType = TaskGetTaskType(task);
            if (taskType == 1022 && At<uint32>(driver, 0x720) != 6)
                return false; // be-hit task, not a cop (type 6)
        }
    }

    const CMatrix& mat = *vehicle->m_pMat;
    float impactFwd = Dot(ForwardOf(mat), normal);
    float impactRight = Dot(RightOf(mat), normal);
    float impactUp = Dot(UpOf(mat), normal);

    float fwdWeight = 0.6f;
    if (std::fabs(impactFwd) > 0.85f) {
        float vertical = normal.z > 0.0f ? normal.z : 0.0f;
        if (vertical < 0.85f)
            vertical = 0.0f;
        fwdWeight = 7.0f * vertical * vertical + 0.6f;
    }
    if (mat.zz < 0.0f)
        fwdWeight = 5.0f;

    float backWeight = 1.5f;
    float upWeight = 0.05f;
    if (vehicle->m_nModelIndex == 468) { // Sanchez (INFERENSI)
        fwdWeight *= 0.65f;
        upWeight = 0.0375f;
    } else if (vehicle->m_vehicleType == 2) { // quad
        fwdWeight *= 0.65f;
        upWeight = 0.005f;
        backWeight = 3.0f;
    }
    if (impactFwd > 0.0f)
        fwdWeight += driver->GetBikeRidingSkill() * -0.6f * fwdWeight;

    float force2;
    if (driver->IsPlayer() && CCullZones::CamStairsForPlayer() &&
        CCullZones::FindZoneWithStairsAttributeForPlayer()) {
        force2 = 0.0f;
    } else {
        force2 = force *
                 (std::fabs(impactFwd) * fwdWeight +
                  std::fabs(impactRight) * 0.45f +
                  (impactUp > 0.0f ? impactUp : 0.0f) * upWeight -
                  (impactUp < 0.0f ? impactUp : 0.0f) * backWeight);
    }

    if (force2 <= 75.0f) {
        if (force2 <= 20.0f)
            return false;
        if (CantBeKnockedOff(driver) != 3)
            return false;
    }
    if (CantBeKnockedOff(driver) == 2)
        return false;
    if (passenger && CantBeKnockedOff(passenger) == 2)
        return false;

    CVector2D dirVec(-normal.x, -normal.y);
    int8 direction = -10;
    if (driver) {
        direction = driver->GetLocalDirection(dirVec);
        KnockOffEvent(driver, vehicle, normal, impulse, force2,
                      direction, true);
    }
    if (passenger) {
        if (direction == -10)
            direction = passenger->GetLocalDirection(dirVec);
        KnockOffEvent(passenger, vehicle, normal, impulse, force2,
                      direction, false);
        // Extra driver event when the driver is the player
        // (quirk, TERAMATI: only on the passenger path).
        if (driver == FindPlayerPed(-1)) {
            int8 playerDir = driver->GetLocalDirection(dirVec);
            KnockOffEvent(driver, vehicle, normal, impulse, force2,
                          playerDir, true);
        }
    }
    return true;
}

// 0x682288. Only the stored damage impulse counts; the
// impulse argument must be <= 0 to proceed at all (quirk:
// callers pass the stored magnitude through the member).
void CBike::VehicleDamage(float impulse, uint16 piece,
                          CEntity* entity, CVector* pos,
                          CVector* normal, eWeaponType weapon) {
    (void)normal;
    (void)weapon;
    if (impulse > 0.0f)
        return;
    float damage = m_fDamageImpulseMagnitude;
    if (damage < 1.0f)
        return;
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;
    ReduceVehicleDamage(damage);
    if (m_nBikeFlags.bOnSideStand && damage > 20.0f)
        m_nBikeFlags.bOnSideStand = false;

    DamageKnockOffRider(this, m_fDamageImpulseMagnitude, piece,
                        entity, *pos, m_vecDamageNormal);

    if (m_pDamageEntity && m_pDamageEntity->GetType() == 2) {
        LastDamagedWeaponType = 49;
        pLastDamageEntity = m_pDamageEntity;
        m_pDamageEntity->RegisterReference(&pLastDamageEntity);
    }
    if (m_nPhysicalFlags.bNotDamagedByCollisions)
        return;
    if (m_pDamageEntity && m_pDamageEntity->GetType() == 1 &&
        Dot(m_vecDamageNormal, UpOf(*m_pMat)) > 0.6f)
        return;

    if (damage > 25.0f && GetStatus() != 5) {
        if (m_nVehicleFlags.bIsLawEnforcer &&
            FindPlayerVehicle(-1, false) &&
            m_pDamageEntity == FindPlayerVehicle(-1, false) &&
            GetStatus() != 4 &&
            Magnitude(m_vecMoveSpeed) <=
                Magnitude(FindPlayerVehicle(-1, false)->m_vecMoveSpeed) &&
            Magnitude(FindPlayerVehicle(-1, false)->m_vecMoveSpeed) >
                0.1f) {
            static_cast<CPlayerPed*>(FindPlayerPed(-1))->SetWantedLevelNoDrop(1);
        }
        damage = (damage - 25.0f) *
                 pHandling->fCollisionDamageMultiplier;
        if (damage > 0.0f) {
            if (damage > 5.0f && pDriver && m_pDamageEntity &&
                m_pDamageEntity->GetType() == 2 &&
                !(FindPlayerVehicle(-1, false) == this &&
                  static_cast<CVehicle*>(m_pDamageEntity)
                          ->VehicleCreatedBy == 2) &&
                static_cast<CVehicle*>(m_pDamageEntity)->pDriver) {
                pDriver->Say(0x42, 0, 1.0f, 0, 0, 0);
            }
            float oldHealth = m_nHealth;
            if (this == FindPlayerVehicle(-1, false)) {
                damage /= m_nVehicleFlags.bTakeLessDamage ? 6.0f
                                                          : 2.0f;
            } else if (m_nVehicleFlags.bTakeLessDamage) {
                damage /= 12.0f;
            } else if (m_pDamageEntity &&
                       m_pDamageEntity ==
                           FindPlayerVehicle(-1, false)) {
                damage /= 1.5f;
            } else {
                damage *= 0.25f;
            }
            m_nHealth -= damage;
            if (m_nHealth <= 1.0f && oldHealth > 1.0f)
                m_nHealth = 1.0f;
        }
    }

    if (m_nHealth < 250.0f && !m_nBikeFlags.bEngineOnFire) {
        m_nBikeFlags.bEngineOnFire = true;
        m_BlowUpTimer = 0.0f;
        pEntityThatSetUsOnFire = m_pDamageEntity;
        if (pEntityThatSetUsOnFire)
            pEntityThatSetUsOnFire->RegisterReference(
                &pEntityThatSetUsOnFire);
    }
}

// 0x6825F0
CPed* CBike::KnockOffRider(eWeaponType weapon, uint8 a, CPed* ped,
                           bool b) {
    (void)weapon;
    (void)a;
    (void)b;
    return ped;
}

// 0x6825F8. ped is dereferenced unchecked; type must be ped.
void CBike::SetRemoveAnimFlags(CPed* ped) {
    if (ped->GetType() != 3)
        return;
    CAnimBlendAssociation* assoc = RpAnimBlendClumpGetFirstAssociation(
        reinterpret_cast<RpClump*>(ped->m_pRwObject), 0x1000);
    while (assoc) {
        assoc->SetFlag(4);
        assoc = RpAnimBlendGetNextAssociation(assoc, 0x1000);
    }
}

// 0x682640
void CBike::ReduceHornCounter() {
    if (m_cHorn)
        --m_cHorn;
}

// operator*(CMatrix, CMatrix) has no declaration in Maths.h
// yet; original symbol TERAMATI via PLT.
CMatrix operator*(const CMatrix& a, const CMatrix& b);

// 0x685EAC. AutoPilot byte +0x4B bits 0..1 (names BELUM
// TERBUKTI in this context).
void CBike::PlayHornIfNecessary() {
    if (At<uint8>(&AutoPilot, 0x4B) & 3)
        PlayCarHorn(); // virtual slot 55
}

// 0x685EC8
void CBike::ProcessControlCollisionCheck(bool applySpeed) {
    CMatrix saved = *m_pMat; // no null check (TERAMATI)
    m_nFlags.bIsStuck = false;
    PhysicalSkipPhysics(this);
    m_fTrueDistanceTravelled = 0.0f;
    m_nPhysicalFlags.bSkipLineCol = false;
    m_nPhysicalFlags.bHalfSpeedCollision = false;
    for (int32 i = 0; i < 4; ++i)
        m_aWheelRatios[i] = 1.0f;

    if (applySpeed) {
        PhysicalApplyMoveSpeed(this);
        PhysicalApplyTurnSpeed(this);
        int32 count = 0;
        while (PhysicalCheckCollision(this)) {
            *m_pMat = saved;
            PhysicalApplyMoveSpeed(this);
            PhysicalApplyTurnSpeed(this);
            if (!PhysicalCheckCollision(this))
                break;
            if (++count >= 5)
                break;
        }
    } else {
        bool usesCollision = m_nFlags.bUsesCollision;
        m_nFlags.bUsesCollision = false;
        PhysicalCheckCollision(this);
        m_nFlags.bUsesCollision = usesCollision;
    }
    m_nFlags.bIsStuck = false;
    m_nFlags.bIsInSafePosition = true;
}

// 0x685FC8
void CBike::Teleport(CVector pos, uint8 resetRotation) {
    CWorld::Remove(this);
    if (m_pMat) {
        m_pMat->tx = pos.x;
        m_pMat->ty = pos.y;
        m_pMat->tz = pos.z;
    } else {
        m_transform.m_translate = pos;
    }
    if (resetRotation) {
        if (m_pMat) {
            CVector saved(m_pMat->tx, m_pMat->ty, m_pMat->tz);
            m_pMat->SetRotate(0.0f, 0.0f, 0.0f);
            m_pMat->tx += saved.x;
            m_pMat->ty += saved.y;
            m_pMat->tz += saved.z;
        } else {
            m_transform.m_heading = 0.0f;
        }
    }
    ResetSuspension();
    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    CWorld::Add(this);
}

// 0x6860AC. Only pitch angles, wheel states, ratios and
// counts are reset (TERAMATI).
void CBike::ResetSuspension() {
    m_aWheelPitchAngles[0] = 0.0f;
    m_aWheelPitchAngles[1] = 0.0f;
    m_aWheelState[0] = WS_ROLLING;
    m_aWheelState[1] = WS_ROLLING;
    for (int32 i = 0; i < 4; ++i) {
        m_aWheelRatios[i] = 1.0f;
        m_aWheelCounts[i] = 0.0f;
    }
}

// 0x686C20
void CBike::CalculateLeanMatrix() {
    if (m_bLeanMatrix)
        return;
    CMatrix lean;
    lean.SetRotateX(std::fabs(RideAnimData.m_fLeanAngle) * -0.05f);
    lean.RotateY(RideAnimData.m_fLeanAngle);
    m_LeanMatrix = *m_pMat;
    m_LeanMatrix = m_LeanMatrix * lean;
    float minZ = GetColModel().m_boxBound.m_vecMin.z;
    float factor = 1.0f - std::cos(RideAnimData.m_fLeanAngle);
    m_LeanMatrix.tx += minZ * m_pMat->xz * factor;
    m_LeanMatrix.ty += minZ * m_pMat->yz * factor;
    m_LeanMatrix.tz += minZ * m_pMat->zz * factor;
    m_bLeanMatrix = true;
}

// 0x686D28
void CBike::Render() {
    int32 saved = 0;
    RwRenderStateGet(static_cast<RwRenderState>(0x1E), &saved);
    RwRenderStateSet(static_cast<RwRenderState>(0x1E),
                     reinterpret_cast<void*>(static_cast<intptr_t>(1)));
    DontUseSmallerRemovalRange = CTimer::m_snTimeInMilliseconds + 3000;
    CVehicle::Render();
    if (m_bLightOnFR) {
        CalculateLeanMatrix();
        DoHeadLightBeam(0, m_LeanMatrix, 1);
    }
    RwRenderStateSet(static_cast<RwRenderState>(0x1E),
                     reinterpret_cast<void*>(static_cast<intptr_t>(saved)));
}

// 0x6876F4. Reads drive wheels, not contact wheels (quirk).
bool CBike::GetAllWheelsOffGround() {
    return m_nDriveWheelsOnGround == 0;
}

// 0x687704
void CBike::DebugCode() {}

// 0x687834. Base version not called (TERAMATI).
void CBike::RemoveRefsToVehicle(CEntity* entity) {
    for (int32 i = 0; i < 4; ++i) {
        if (m_aGroundPhysicalPtrs[i] == entity)
            m_aGroundPhysicalPtrs[i] = nullptr;
    }
}

// 0x6880E8
void CBike::Fix() {
    m_nVehicleFlags.bIsDamaged = false;
    m_nBikeFlags.bEngineOnFire = false;
    m_nWheelStatus[0] = 0;
    m_nWheelStatus[1] = 0;
}

// 0x68810C
void CBike::SetupDamageAfterLoad() {}

// 0x6884C8
bool CBike::IsRoomForPedToLeaveCar(uint32 door, CVector* pos) {
    (void)door;
    (void)pos;
    return true;
}

// 0x688640. Returns when offscreen AND status != 0 (mobile;
// PC tests the opposite status). blend is ignored and the
// fifth ProcessRiderAnims argument is whatever the caller
// left in the register in the original (BELUM TERBUKTI);
// 0 is passed here.
void CBike::ProcessDrivingAnims(CPed* ped, uint8 blend) {
    (void)blend;
    if (m_nFlags.bOffscreen && GetStatus() != 0)
        return;
    ProcessRiderAnims(ped, this, &RideAnimData, pBikeHandling, 0);
}

// 0x689738
float CBike::FindWheelWidth(bool rear) {
    (void)rear;
    return 0.15f;
}

// 0x68A748
void CBike::ProcessOpenDoor(CPed* ped, uint32 component,
                            uint32 animGroup, uint32 animId,
                            float time) {
    (void)ped;
    (void)component;
    (void)animGroup;
    (void)animId;
    (void)time;
}

// 0x68A74C / 0x68A774
bool CBike::IsDoorReady(eDoors door) const {
    (void)door;
    return true;
}
bool CBike::IsDoorReady(uint32 door) const {
    (void)door;
    return true;
}

// 0x68A754 / 0x68A77C
bool CBike::IsDoorFullyOpen(eDoors door) const {
    (void)door;
    return false;
}
bool CBike::IsDoorFullyOpen(uint32 door) const {
    (void)door;
    return false;
}

// 0x68A75C / 0x68A784
bool CBike::IsDoorClosed(eDoors door) const {
    (void)door;
    return false;
}
bool CBike::IsDoorClosed(uint32 door) const {
    (void)door;
    return false;
}

// 0x68A764 / 0x68A78C
bool CBike::IsDoorMissing(eDoors door) const {
    (void)door;
    return true;
}
bool CBike::IsDoorMissing(uint32 door) const {
    (void)door;
    return true;
}

// 0x68A7A0
CRideAnimData* CBike::GetRideAnimData() {
    return &RideAnimData;
}

// 0x68A7B8
float CBike::GetHeightAboveRoad() const {
    return m_fHeightAboveRoad;
}

// 0x68A7C0
int32 CBike::GetNumContactWheels() {
    return nNoOfContactWheels;
}

// 0x682654
void CBike::ProcessBuoyancy() {
    CVector pos;
    CVector force;
    if (!mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancyConstant,
                                      &pos, &force)) {
        m_nVehicleFlags.bIsDrowning = false;
        m_nPhysicalFlags.bIsInWater = false;
        m_nPhysicalFlags.bUsesCollisionRecords = false;
        return;
    }
    m_nPhysicalFlags.bUsesCollisionRecords = true;
    ApplyMoveForce(force);
    ApplyTurnForce(force, pos);

    float massFactor = m_fMass * 0.008f;
    float timeStep = CTimer::ms_fTimeStep > 0.01f
                         ? CTimer::ms_fTimeStep
                         : 0.01f;
    float resistance = force.z / (massFactor * timeStep);
    if (m_fBuoyancyConstant < massFactor)
        resistance *= massFactor * 1.05f / m_fBuoyancyConstant;
    if (!m_nPhysicalFlags.bExtraHeavy)
        resistance *= 1.5f;

    float base = 1.0f + resistance * -0.05f;
    if (base < 0.5f)
        base = 0.5f;
    float factor = std::pow(base, timeStep);
    m_vecMoveSpeed = VecScale(m_vecMoveSpeed, factor);
    m_vecTurnSpeed = VecScale(m_vecTurnSpeed, factor);

    bool anyRatioFull = false;
    bool anyRatioUnder = false;
    for (int32 i = 0; i < 4; ++i) {
        if (m_aWheelRatios[i] == 1.0f)
            anyRatioFull = true;
        if (m_aWheelRatios[i] < 1.0f)
            anyRatioUnder = true;
    }
    if (!(resistance > 0.8f ||
          (resistance > 0.4f && anyRatioFull))) {
        m_nPhysicalFlags.bIsInWater = false;
        m_nVehicleFlags.bIsDrowning = false;
        return;
    }

    m_nPhysicalFlags.bIsInWater = true;
    m_nVehicleFlags.bIsDrowning = true;
    if (m_vecMoveSpeed.z < -0.1f)
        m_vecMoveSpeed.z = -0.1f;

    // One occupant: breath / drowning damage / knock-off.
    auto processPed = [this, anyRatioUnder](CPed* ped,
                                            bool isDriver) -> bool {
        At<uint32>(ped, 0x64) |= 0x8000000u;
        if (ped->IsPlayer()) {
            static_cast<CPlayerPed*>(ped)->HandlePlayerBreath(true,
                                                              1.0f);
        } else if (m_nBikeFlags.bWaterTight) {
            return false;
        }
        if (!anyRatioUnder) {
            EventKnockOffBike event;
            EventKnockOffBikeCtor(&event, this, m_vecMoveSpeed,
                                  m_vecDamageNormal,
                                  m_fDamageImpulseMagnitude, 0.0f,
                                  static_cast<eWeaponType>(53), 0, 0,
                                  nullptr, isDriver, false);
            void* intelligence = At<void*>(ped, 0x538);
            reinterpret_cast<CEventGroup*>(
                static_cast<char*>(intelligence) + 0xC8)
                ->Add(*reinterpret_cast<CEvent*>(&event), false);
            EventKnockOffBikeDtor(&event);
            return true;
        }
        if (ped->IsPlayer())
            return false;
        alignas(8) uint8 calc[0x30];
        alignas(8) uint8 event[0x60];
        PedDamageCalcCtor(calc, this, CTimer::ms_fTimeStep, 53, 3,
                          false);
        EventDamageCtor(event, this,
                        CTimer::m_snTimeInMilliseconds, 53, 3, 0,
                        false, true);
        if (EventDamageAffectsPed(event, ped)) {
            PedDamageCalcCompute(calc, ped, event + 0x40, true);
        } else {
            event[0x4A] = 1; // response flag (TERAMATI offset)
        }
        void* intelligence = At<void*>(ped, 0x538);
        reinterpret_cast<CEventGroup*>(
            static_cast<char*>(intelligence) + 0xC8)
            ->Add(*reinterpret_cast<CEvent*>(event), false);
        EventDamageDtor(event);
        PedDamageCalcDtor(calc);
        return false;
    };

    if (pDriver) {
        if (processPed(pDriver, true))
            m_nVehicleFlags.bEngineOn = false;
    } else {
        m_nVehicleFlags.bEngineOn = false;
    }
    for (int32 i = 0; i < m_nMaxPassengers; ++i) {
        if (pPassengers[i])
            processPed(pPassengers[i], false);
    }
}

void SetClumpForAllAtomicsFlag(RpClump* clump, int32 flag)
    asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");

// 0x687708
void CBike::BlowUpCar(CEntity* entity, uint8 hideExplosion) {
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;
    m_vecMoveSpeed.z += 0.13f;
    SetStatus(5);
    m_nPhysicalFlags.bRenderScorched = true;
    SetClumpForAllAtomicsFlag(reinterpret_cast<RpClump*>(m_pRwObject),
                              0x4000);
    m_nHealth = 0.0f;
    DelayedExplosion = 0;
    CameraCamShake(&TheCamera, 0.4f, GetPosition().x,
                   GetPosition().y, GetPosition().z);
    KillPedsInVehicle();
    OverrideLights = 0;
    m_nVehicleFlags.bIsLawEnforcer = false;
    m_nVehicleFlags.bEngineOn = false;
    m_nVehicleFlags.bLightsOn = false;
    ChangeLawEnforcerState(0);
    CExplosion::AddExplosion(this, entity,
                             static_cast<eExplosionType>(4),
                             GetPosition(), 0, 1, -1.0f,
                             hideExplosion);
    CDarkel::RegisterCarBlownUpByPlayer(this, 0);
}

// 0x68787C
bool CBike::SetUpWheelColModel(CColModel* colModel) {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    CCollisionData* colData = colModel->m_pColData;
    CColModel& own = GetColModel();
    colModel->m_boxBound = own.m_boxBound;
    colModel->m_sphereBound = own.m_sphereBound;

    RwMatrixTag front =
        FrameMatrixTo(m_aBikeNodes[BIKE_WHEEL_FRONT],
                      m_aBikeNodes[BIKE_CHASSIS]);
    colData->m_pSphereArray[0].Set(
        modelInfo->m_wheelScale * 0.5f,
        CVector(front.pos.x, front.pos.y, front.pos.z), 0x43, 0xD,
        0xFF);
    RwMatrixTag rear =
        FrameMatrixTo(m_aBikeNodes[BIKE_WHEEL_REAR],
                      m_aBikeNodes[BIKE_CHASSIS]);
    colData->m_pSphereArray[1].Set(
        modelInfo->m_wheelScaleRear * 0.5f,
        CVector(rear.pos.x, rear.pos.y, rear.pos.z), 0x43, 0xF,
        0xFF);
    colData->m_nNoOfSpheres = 2;
    return true;
}

// 0x688110
void CBike::PlayCarHorn() {
    if (CarAlarmState != 0 && CarAlarmState != 0xFFFF &&
        GetStatus() != 5)
        return;
    if (m_cHorn)
        return;
    if (m_NoHornCount) {
        --m_NoHornCount;
        return;
    }
    int32 count = (std::rand() & 0x7F) + 0x96;
    m_NoHornCount = static_cast<uint8>(count);
    int32 pattern = count & 7;
    if (pattern <= 1) {
        m_cHorn = 0x2D;
    } else if (pattern <= 3) {
        if (pDriver && (At<uint8>(&AutoPilot, 0x4B) & 1))
            pDriver->Say(0x16, 0, 1.0f, 0, 0, 0);
        m_cHorn = 0x2D;
    } else if (pDriver) {
        pDriver->Say(0x16, 0, 1.0f, 0, 0, 0);
    }
}

// 0x6881F0
void CBike::PlaceOnRoadProperly() {
    float maxY = GetColModel().m_boxBound.m_vecMax.y;
    float minY = GetColModel().m_boxBound.m_vecMin.y;
    CVector pos = GetPosition();
    CVector forward(m_pMat->xy, m_pMat->yy, m_pMat->zy);

    CVector front(pos.x + forward.x * maxY,
                  pos.y + forward.y * maxY, pos.z + 5.0f);
    CVector rear(pos.x + forward.x * minY,
                 pos.y + forward.y * minY, pos.z + 5.0f);

    CColPoint colPoint;
    CEntity* entity = nullptr;
    float frontZ = pos.z;
    if (CWorld::ProcessVerticalLine(front, pos.z - 5.0f, colPoint,
                                    entity, true, false, false,
                                    false, false, false, nullptr)) {
        At<uint32>(this, 0x6D4) = At<uint8>(&colPoint, 0x25);
        pEntityWeAreOnForVisibilityCheck = entity;
        m_nFlags.bTunnel = entity->m_nFlags.bTunnel;
        m_nFlags.bTunnelTransition =
            entity->m_nFlags.bTunnelTransition;
        frontZ = colPoint.m_vecPosition.z;
    }
    float rearZ = pos.z;
    if (CWorld::ProcessVerticalLine(rear, pos.z - 5.0f, colPoint,
                                    entity, true, false, false,
                                    false, false, false, nullptr)) {
        At<uint32>(this, 0x700) = At<uint8>(&colPoint, 0x25);
        pEntityWeAreOnForVisibilityCheck = entity;
        m_nFlags.bTunnel = entity->m_nFlags.bTunnel;
        m_nFlags.bTunnelTransition =
            entity->m_nFlags.bTunnelTransition;
        rearZ = colPoint.m_vecPosition.z;
    }

    float length = maxY - minY;
    float angle = std::atan((frontZ - rearZ) / length);
    float cosAngle = std::cos(angle);
    float sinAngle = std::sin(angle);

    m_pMat->xx = (front.y - rear.y) / length;
    m_pMat->yx = -(front.x - rear.x) / length;
    m_pMat->zx = 0.0f;
    m_pMat->xy = -cosAngle * m_pMat->yx;
    m_pMat->yy = cosAngle * m_pMat->xx;
    m_pMat->zy = sinAngle;
    CVector up = CrossProduct(RightOf(*m_pMat), ForwardOf(*m_pMat));
    m_pMat->xz = up.x;
    m_pMat->yz = up.y;
    m_pMat->zz = up.z;

    CVector newPos((front.x + rear.x) * 0.5f,
                   (front.y + rear.y) * 0.5f,
                   (frontZ + rearZ) * 0.5f + GetHeightAboveRoad());
    if (m_pMat) {
        m_pMat->tx = newPos.x;
        m_pMat->ty = newPos.y;
        m_pMat->tz = newPos.z;
    } else {
        m_transform.m_translate = newPos;
    }
}

// 0x6884D0
void CBike::GetCorrectedWorldDoorPosition(CVector& out, CVector a,
                                          CVector b) {
    CVector forward = ForwardOf(*m_pMat);
    CVector side = CrossProduct(forward, CVector(0.0f, 0.0f, 1.0f));
    CVector corrected = CrossProduct(side, forward);
    float dot = Dot(side, UpOf(*m_pMat));
    CColModel& colModel = GetColModel();
    float height = colModel.m_boxBound.m_vecMax.z >
                           colModel.m_boxBound.m_vecMax.x
                       ? colModel.m_boxBound.m_vecMax.z -
                             colModel.m_boxBound.m_vecMax.x
                       : 0.0f;
    float xCoeff = (b.x - a.x) + dot * height;
    out = VecAdd(VecAdd(VecScale(forward, b.y - a.y), VecScale(side, xCoeff)),
              VecAdd(VecScale(corrected, b.z - a.z), GetPosition()));
}

// 0x687A04. Tyre ids 13/15 map to wheel 0/1 first; the
// later 13/14 tests then only fire for an unmapped 14
// (which also indexes m_nWheelStatus out of bounds) —
// preserved as in the original (quirk, TERAMATI).
bool CBike::BurstTyre(uint8 tyre, bool physicalEffect) {
    if (m_nVehicleFlags.bTyresDontBurst ||
        m_nPhysicalFlags.bRenderScorched)
        return false;
    if (tyre == 15)
        tyre = 1;
    else if (tyre == 13)
        tyre = 0;

    bool result;
    if (m_nWheelStatus[tyre]) {
        result = false;
    } else {
        m_nWheelStatus[tyre] = 1;
        AudioAddEvent(&m_VehicleAudioEntity, 0x5A, 0.0f);
        if (GetStatus() == 2)
            CCarCtrl::SwitchVehicleToRealPhysics(this);
        if (physicalEffect) {
            float random = fBikeBurstForceMult -
                           2.0f * fBikeBurstForceMult *
                               (std::rand() * 4.656612873077393e-10f);
            ApplyMoveForce(VecScale(RightOf(*m_pMat),
                                    m_fMass * random));
            random = fBikeBurstForceMult -
                     2.0f * fBikeBurstForceMult *
                         (std::rand() * 4.656612873077393e-10f);
            ApplyTurnForce(VecScale(RightOf(*m_pMat),
                                    m_fTurnMass * random),
                           ForwardOf(*m_pMat));
        }
        result = true;
    }

    if (!pDriver)
        return result;
    if (tyre == 13) {
        if (m_aRatioHistory[0] >= 1.0f &&
            m_aRatioHistory[1] >= 1.0f)
            return result;
    } else if (tyre == 14) {
        if (m_aRatioHistory[2] >= 1.0f &&
            m_aRatioHistory[3] >= 1.0f)
            return result;
    } else {
        return result;
    }
    float speed = Magnitude(m_vecMoveSpeed);
    if (speed <= fBikeBurstFallSpeed)
        return result;
    if (GetStatus() == 0 && speed <= fBikeBurstFallSpeedPlayer)
        return result;

    if (tyre == 13) {
        auto knockOff = [this](CPed* ped) {
            EventKnockOffBike event;
            EventKnockOffBikeCtor(&event, this, m_vecMoveSpeed,
                                  m_vecDamageNormal, 0.0f, 0.0f,
                                  static_cast<eWeaponType>(49), 0, 0,
                                  nullptr, false, false);
            void* intelligence = At<void*>(ped, 0x538);
            reinterpret_cast<CEventGroup*>(
                static_cast<char*>(intelligence) + 0xC8)
                ->Add(*reinterpret_cast<CEvent*>(&event), false);
            EventKnockOffBikeDtor(&event);
        };
        knockOff(pDriver);
        if (pPassengers[0])
            knockOff(pPassengers[0]);
    } else {
        ApplyTurnForce(VecScale(RightOf(*m_pMat),
                                m_fTurnMass * 2.0f *
                                    fBikeBurstForceMult),
                       ForwardOf(*m_pMat));
    }
    return result;
}

// 0x685C64
void CBike::DoSoftGroundResistance(uint32& extraHandlingFlags) {
    auto surfaceOf = [this](int32 i) {
        return At<uint8>(&m_aWheelColPoints[i], 0x23);
    };
    bool soft = false;
    bool rail = false;
    for (int32 i = 0; i < 4; ++i) {
        if (m_aWheelRatios[i] < 1.0f &&
            g_surfaceInfos.GetAdhesionGroup(surfaceOf(i)) == 4)
            soft = true;
    }
    if (!soft) {
        for (int32 i = 0; i < 4; ++i) {
            if (m_aWheelRatios[i] < 1.0f && surfaceOf(i) == 0xB2)
                rail = true;
        }
        if (!rail)
            return;
    }

    CVector up = UpOf(*m_pMat);
    CVector vel = VecSub(m_vecMoveSpeed,
                         VecScale(up, Dot(m_vecMoveSpeed, up)));
    if (soft) {
        if (m_fGasPedal > 0.3f) {
            if (Dot(vel, vel) < 0.09f)
                extraHandlingFlags += 4;
            CVector forward = ForwardOf(*m_pMat);
            vel = VecSub(vel, VecScale(forward, Dot(vel, forward)));
        }
        ApplyMoveForce(VecScale(
            vel, m_fMass * -0.02f * CTimer::ms_fTimeStep));
    } else {
        ApplyMoveForce(VecScale(vel, -(ms_fRailTrackResistance *
                                       m_fMass *
                                       CTimer::ms_fTimeStep)));
    }
}

extern float WetRoads asm("_ZN8CWeather8WetRoadsE");

// 0x687D20
void CBike::DoBurstAndSoftGroundRatios() {
    bool applySoft[4] = {true, true, true, true};
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    float fwdSpeed = std::fabs(Dot(m_vecMoveSpeed,
                                   ForwardOf(*m_pMat)));
    float burstChance =
        static_cast<float>(static_cast<int32>(fwdSpeed * 40.0f) +
                           0x62);

    for (int32 wheel = 0; wheel < 2; ++wheel) {
        int32 a = wheel * 2;
        int32 b = a + 1;
        if (m_nWheelStatus[wheel] == 1) {
            int32 roll = static_cast<int32>(
                (std::rand() & 0xFFFF) * 1.52587890625e-05f *
                burstChance);
            if (roll < 100) {
                float delta = (m_fLineLength[a] -
                               m_fSuspensionLength[a]) *
                              0.2f / m_fLineLength[a];
                m_aWheelRatios[a] =
                    std::fmin(m_aWheelRatios[a] + delta, 1.0f);
                m_aWheelRatios[b] =
                    std::fmin(m_aWheelRatios[b] + delta, 1.0f);
            }
            applySoft[a] = false;
            applySoft[b] = false;
        } else if (m_nWheelStatus[wheel] == 2) {
            m_aWheelRatios[a] = 1.0f;
            m_aWheelRatios[b] = 1.0f;
            applySoft[a] = false;
            applySoft[b] = false;
        } else if ((m_aWheelRatios[a] < 1.0f &&
                    At<uint8>(&m_aWheelColPoints[a], 0x23) == 0xB2) ||
                   (m_aWheelRatios[b] < 1.0f &&
                    At<uint8>(&m_aWheelColPoints[b], 0x23) == 0xB2)) {
            float scale = wheel == 0 ? modelInfo->m_wheelScale
                                     : modelInfo->m_wheelScaleRear;
            float circumference = 1.5f / (scale * 0.5f);
            if (fwdSpeed > 0.3f)
                circumference *= fwdSpeed / 0.3f;
            float pitch = m_aWheelPitchAngles[wheel];
            float angVel = m_aWheelAngularVelocity[wheel];
            float frac1 = pitch / circumference -
                          std::floor(pitch / circumference);
            float next = (pitch + angVel * CTimer::ms_fTimeStep) /
                         circumference;
            float frac2 = next - std::floor(next);
            if ((angVel > 0.0f && frac2 < frac1) ||
                (angVel < 0.0f && frac2 > frac1)) {
                float delta = (m_fLineLength[a] -
                               m_fSuspensionLength[a]) *
                              0.3f / m_fLineLength[a];
                m_aWheelRatios[a] =
                    std::fmax(m_aWheelRatios[a] - delta, 0.2f);
                m_aWheelRatios[b] =
                    std::fmax(m_aWheelRatios[b] - delta, 0.2f);
            }
            applySoft[a] = false;
            applySoft[b] = false;
        }
    }

    float factor = 1.0f - 0.7f * (fwdSpeed / 0.3f) -
                   0.7f * WetRoads;
    if (factor < 0.4f)
        factor = 0.4f;
    for (int32 i = 0; i < 4; ++i) {
        if (!applySoft[i] || m_aWheelRatios[i] >= 1.0f)
            continue;
        if (g_surfaceInfos.GetAdhesionGroup(
                At<uint8>(&m_aWheelColPoints[i], 0x23)) != 4)
            continue;
        if (m_nModelIndex == 432)
            continue;
        float rate = 0.15f;
        if (hFlagsLocal & 0x200000)
            rate = 0.1f;
        else if (hFlagsLocal & 0x100000)
            rate = 0.25f;
        float delta = (m_fLineLength[i] - m_fSuspensionLength[i]) *
                      rate * factor / m_fLineLength[i];
        m_aWheelRatios[i] =
            std::fmin(m_aWheelRatios[i] + delta, 1.0f);
    }
}

void TransmissionCalculateGearForSimpleCar(void* transmission,
                                           float speed,
                                           uint8& gear)
    asm("_ZN13cTransmission25CalculateGearForSimpleCarEfRh");
float TransmissionCalculateDriveAcceleration(
    void* transmission, const float& gasPedal, uint8& gear,
    float& revs, const float& speed, float* a, float* b,
    uint8 driveWheels, uint8 cheatType)
    asm("_ZN13cTransmission26CalculateDriveAccelerationERKfRhRfS1_PfS4_hh");

// 0x6856B4
bool CBike::ProcessAI(uint32& extraHandlingFlags) {
    At<uint16>(&AutoPilot, 0x4B) &= static_cast<uint16>(~3u);
    int8 recordingId = At<int8>(this, 0x560);
    if (recordingId >= 0 &&
        !reinterpret_cast<uint8*>(&CVehicleRecording::bUseCarAI)
             [recordingId]) {
        extraHandlingFlags += 2;
        return false;
    }

    switch (GetStatus()) {
    case 1:
        extraHandlingFlags += 2;
        return true;
    case 2: { // on rails
        CCarAI::UpdateCarAI(this);
        CPhysical::ProcessControl();
        CCarCtrl::UpdateCarOnRails(this);
        nNoOfContactWheels = 2;
        m_nDriveWheelsOnGroundLastFrame = m_nDriveWheelsOnGround;
        m_nDriveWheelsOnGround = 2;
        TransmissionCalculateGearForSimpleCar(
            reinterpret_cast<char*>(pHandling) + 0x2C,
            AutoPilot.CruiseSpeed / 50.0f, m_nCurrentGear);
        CVehicleModelInfo* modelInfo = ModelInfo(this);
        m_aWheelPitchAngles[0] +=
            CTimer::ms_fTimeStep *
            ProcessWheelRotation(WS_ROLLING, ForwardOf(*m_pMat),
                                 m_vecMoveSpeed,
                                 modelInfo->m_wheelScale * 0.5f);
        m_aWheelPitchAngles[1] +=
            CTimer::ms_fTimeStep *
            ProcessWheelRotation(WS_ROLLING, ForwardOf(*m_pMat),
                                 m_vecMoveSpeed,
                                 modelInfo->m_wheelScaleRear * 0.5f);
        PlayHornIfNecessary();
        ReduceHornCounter();
        m_nVehicleFlags.bIsLawEnforcer = false;
        m_nVehicleFlags.bCanBeDamaged = false;
        m_nVehicleFlags.bIsCarParkVehicle = false;
        m_nBikeFlags.bWheelieForCamera = false;
        return true;
    }
    case 3:
    case 12: {
        CCarAI::UpdateCarAI(this);
        CCarCtrl::SteerAICarWithPhysics(this);
        PlayHornIfNecessary();
        extraHandlingFlags += 2;
        m_nBikeFlags.bWheelieForCamera = false;
        if (m_nVehicleFlags.bIsBeingCarJacked) {
            m_fGasPedal = 0.0f;
            m_fBrakePedal = 1.0f;
            m_nVehicleFlags.bIsHandbrakeOn = true;
        } else {
            m_nBikeFlags.bGettingPickedUp = false;
        }
        return true;
    }
    case 4: {
        m_fBrakePedal = 0.0f;
        bool slow = Dot(m_vecMoveSpeed, m_vecMoveSpeed) < 0.01f;
        m_nVehicleFlags.bIsHandbrakeOn =
            slow || m_nBikeFlags.bOnSideStand;
        m_fGasPedal = 0.0f;
        m_cHorn = 0;
        if ((pDriver || pPassengers[0] ||
             m_nVehicleFlags.bIsBeingCarJacked) &&
            !m_nBikeFlags.bOnSideStand)
            extraHandlingFlags += 2;
        RideAnimData.m_fAnimLeanLeft = 0.0f;
        RideAnimData.m_fAnimLeanFwd = 0.0f;
        m_nBikeFlags.bWheelieForCamera = false;
        if (m_nVehicleFlags.bIsBeingCarJacked) {
            m_fGasPedal = 0.0f;
            m_fBrakePedal = 1.0f;
            m_nVehicleFlags.bIsHandbrakeOn = true;
        }
        return true;
    }
    case 5:
        m_fGasPedal = 0.0f;
        m_fBrakePedal = 0.05f;
        m_nVehicleFlags.bIsHandbrakeOn = true;
        m_fSteerAngle = 0.0f;
        m_cHorn = 0;
        m_nBikeFlags.bWheelieForCamera = false;
        RideAnimData.m_fAnimLeanLeft = 0.0f;
        RideAnimData.m_fAnimLeanFwd = 0.0f;
        return true;
    case 9: {
        bool slow = Dot(m_vecMoveSpeed, m_vecMoveSpeed) < 0.01f;
        m_fBrakePedal = slow ? 1.0f : 0.0f;
        m_nVehicleFlags.bIsHandbrakeOn = slow;
        m_fSteerAngle = 0.0f;
        m_fGasPedal = 0.0f;
        m_cHorn = 0;
        extraHandlingFlags += 2;
        m_nBikeFlags.bWheelieForCamera = false;
        return true;
    }
    case 0: { // player
        extraHandlingFlags += 2;
        m_nBikeFlags.bGettingPickedUp = false;
        int32 playerState = At<int32>(FindPlayerPed(-1), 0x54C);
        if (playerState == 0x3D || playerState == 0x3A)
            break; // straight to the bomb check
        if (pDriver) {
            int32 pedType = At<int32>(pDriver, 0x720);
            if (pedType <= 1)
                ProcessControlInputs(static_cast<uint8>(pedType));
        }
        float leanFwd = RideAnimData.m_fLeanFwd;
        float speed = Magnitude(m_vecMoveSpeed);
        float cappedSpeed = speed < 0.1f ? speed : 0.1f;
        bool applyForce;
        float force;
        float pedalFactor;
        if (leanFwd < 0.0f) {
            m_vecCOM.z = leanFwd * pBikeHandling->fLeanBakCOMMult +
                         pHandling->CentreOfMass.z;
            applyForce = (m_fBrakePedal == 0.0f &&
                          !m_nVehicleFlags.bIsHandbrakeOn) ||
                         nNoOfContactWheels == 0;
            force = leanFwd * m_fTurnMass *
                    pBikeHandling->fLeanBakForceMult * cappedSpeed;
            pedalFactor = cappedSpeed / 0.1f;
            if (pedalFactor < m_fGasPedal)
                pedalFactor = m_fGasPedal;
            pedalFactor = pedalFactor * 0.5f + m_fGasPedal * 0.5f;
        } else {
            m_vecCOM.z = leanFwd * pBikeHandling->fLeanFwdCOMMult +
                         pHandling->CentreOfMass.z;
            applyForce = m_fBrakePedal < 0.0f ||
                         nNoOfContactWheels == 0;
            force = leanFwd * m_fTurnMass *
                    pBikeHandling->fLeanFwdForceMult * cappedSpeed;
            pedalFactor = cappedSpeed / 0.1f;
            if (pedalFactor < m_fBrakePedal)
                pedalFactor = m_fBrakePedal;
            pedalFactor = pedalFactor * 0.5f + m_fBrakePedal * 0.5f;
        }
        if (applyForce) {
            float statMod = CStats::GetFatAndMuscleModifier(
                static_cast<eStatModAbilities>(11));
            ApplyTurnForce(
                VecScale(UpOf(*m_pMat),
                         -(CTimer::ms_fTimeStep * force *
                           pedalFactor * statMod)),
                VecAdd(m_vecCOM, ForwardOf(*m_pMat)));
        }
        PruneReferences();
        if (GetStatus() == 0)
            DoDriveByShootings();
        DoSoftGroundResistance(extraHandlingFlags);
        break;
    }
    default:
        return true;
    }

    if (BombOnBoard >= 1 && BombOnBoard <= 2 &&
        CPad::GetPad(0)->UseBomb())
        ActivateBomb();
    return true;
}

// 0x686DAC
int32 CBike::ProcessEntityCollision(CEntity* entity,
                                    CColPoint* colPoints) {
    if (GetStatus() != 2)
        m_nVehicleFlags.bVehicleColProcessed = true;
    CColModel& colModel = GetColModel();
    CCollisionData* colData = colModel.m_pColData;
    float originalRatios[4];
    for (int32 i = 0; i < 4; ++i)
        originalRatios[i] = m_aWheelRatios[i];
    if (m_nPhysicalFlags.bSkipLineCol ||
        m_nPhysicalFlags.bHalfSpeedCollision ||
        entity->GetType() == 3)
        colData->m_nNoOfLines = 0;

    int32 numColPoints = CCollision::ProcessColModels(
        *m_pMat, colModel, entity->GetMatrix(),
        entity->GetColModel(), colPoints, m_aWheelColPoints,
        m_aWheelRatios, false);

    if (pDriver && m_nTestPedCollision) {
        static CColPoint aPedColPoints[32];
        CColModel& driverColModel = pDriver->GetColModel();
        if (driverColModel.m_pColData->m_nNoOfLines == 0) {
            CMatrix mat = *m_pMat;
            CVehicleModelInfo* modelInfo = ModelInfo(this);
            // Dummy position table at modelInfo+0x90, entry
            // +0x30 unless vehicle type 5 (TERAMATI offsets).
            const CVector* dummyPos = reinterpret_cast<const CVector*>(
                At<char*>(modelInfo, 0x90) +
                (modelInfo->m_vehicleType == 5 ? 0 : 0x30));
            CVector offset = Multiply3x3(*m_pMat, *dummyPos);
            mat.tx += offset.x;
            mat.ty += offset.y;
            mat.tz += offset.z;
            int32 pedNum = CCollision::ProcessColModels(
                mat, driverColModel, entity->GetMatrix(),
                entity->GetColModel(), aPedColPoints, nullptr,
                nullptr, false);
            if (pedNum >= 1) {
                if (m_nTestPedCollision == 1) {
                    m_nTestPedCollision = 0;
                } else if (numColPoints <= 30) {
                    for (int32 i = 0; i < pedNum; ++i) {
                        if (At<uint8>(&aPedColPoints[i], 0x21))
                            colPoints[numColPoints++] =
                                aPedColPoints[i];
                        if (numColPoints >= 31)
                            break;
                    }
                }
            }
        }
    }

    int32 processedWheels = 0;
    if (colData->m_nNoOfLines) {
        for (int32 i = 0; i < 4; ++i) {
            if (m_aWheelRatios[i] >= 1.0f ||
                m_aWheelRatios[i] >= originalRatios[i])
                continue;
            ++processedWheels;
            m_storedCollisionLighting[i] =
                At<uint8>(&m_aWheelColPoints[i], 0x25);
            if (entity->GetType() == 4 || entity->GetType() == 2) {
                m_aGroundPhysicalPtrs[i] =
                    static_cast<CPhysical*>(entity);
                entity->RegisterReference(reinterpret_cast<CEntity**>(
                    &m_aGroundPhysicalPtrs[i]));
                m_aGroundOffsets[i] =
                    VecSub(m_aWheelColPoints[i].m_vecPosition,
                           entity->GetPosition());
                if (entity->GetType() == 2)
                    m_storedCollisionLighting[i] =
                        At<uint8>(entity, 0x704 + i);
            }
            At<uint8>(this, 0xEA) =
                At<uint8>(&m_aWheelColPoints[i], 0x23);
            if (entity->GetType() == 1) {
                pEntityWeAreOnForVisibilityCheck = entity;
                m_nFlags.bTunnel = entity->m_nFlags.bTunnel;
                m_nFlags.bTunnelTransition =
                    entity->m_nFlags.bTunnelTransition;
            }
        }
    } else {
        colData->m_nNoOfLines = 4;
    }

    if (numColPoints > 0 || processedWheels >= 1) {
        AddCollisionRecord(entity);
        if (entity->GetType() != 1)
            static_cast<CPhysical*>(entity)->AddCollisionRecord(this);
        if (numColPoints >= 1 &&
            (entity->GetType() == 1 ||
             (entity->GetType() == 4 &&
              At<uint32>(entity, 0x64) & 0x4)))
            m_nFlags.bHasHitWall = true;
    }
    return numColPoints;
}

// 0x687214
void CBike::ProcessControlInputs(uint8 player) {
    auto knockOffAll = [this](const CVector& dir, float intensity,
                              int32 weapon, int8 direction,
                              bool isDriver) {
        EventKnockOffBike event;
        EventKnockOffBikeCtor(&event, this, m_vecMoveSpeed, dir,
                              intensity, 0.0f,
                              static_cast<eWeaponType>(weapon),
                              direction, 0, nullptr, isDriver, false);
        CPed* occupants[2] = {pDriver, pPassengers[0]};
        for (CPed* ped : occupants) {
            if (!ped)
                continue;
            void* intelligence = At<void*>(ped, 0x538);
            reinterpret_cast<CEventGroup*>(
                static_cast<char*>(intelligence) + 0xC8)
                ->Add(*reinterpret_cast<CEvent*>(&event), false);
        }
        EventKnockOffBikeDtor(&event);
    };

    if (pBikeHandling->fWheelieBalancePoint - m_pMat->zy > 0.36f) {
        bool anyCount = false;
        for (int32 i = 0; i < 4; ++i)
            if (m_aWheelCounts[i] != 0.0f)
                anyCount = true;
        if (anyCount)
            knockOffAll(CVector(0.0f, 0.0f, 1.0f), 0.0f, 54, 1,
                        true);
    } else if (m_nVehicleFlags.bIsDrowning) {
        CVector dir = VecScale(m_vecMoveSpeed, -1.0f);
        dir.Normalise();
        knockOffAll(dir, m_fMass * Magnitude(m_vecMoveSpeed), 53, 0,
                    false);
    }

    float fwdSpeed = Dot(m_vecMoveSpeed, ForwardOf(*m_pMat));
    CPad* pad = CPad::GetPad(player);
    m_nVehicleFlags.bIsHandbrakeOn =
        pad->GetExitVehicle() || pad->GetHandBrake() != 0;

    // Smoothing as compiled (signs TERAMATI): the input term
    // is added to the current value before scaling.
    fSteer += CTimer::ms_fTimeStep *
              (fSteer + pad->GetSteeringLeftRight() * 0.0078125f) *
              0.2f;
    RideAnimData.m_fLeanFwd +=
        CTimer::ms_fTimeStep *
        (RideAnimData.m_fLeanFwd +
         pad->GetSteeringUpDown() * 0.0078125f) *
        0.2f;
    fSteer += GetNewSteeringAmt();
    fSteer = Clamp(fSteer, -1.0f, 1.0f);
    RideAnimData.m_fLeanFwd =
        Clamp(RideAnimData.m_fLeanFwd, -1.0f, 1.0f);

    int32 accelerate = pad->GetAccelerate();
    int32 brake = pad->GetBrake();
    float input = (accelerate - brake) / 255.0f;
    if (std::fabs(fwdSpeed) < 0.01f) {
        if (accelerate >= 151 && brake >= 151 &&
            m_vehicleType != 10) {
            m_fGasPedal = accelerate / 255.0f;
            m_fBrakePedal = brake / 255.0f;
            nBrakesOn = 1;
        } else {
            m_fGasPedal = input;
            m_fBrakePedal = 0.0f;
        }
    } else if (fwdSpeed < 0.0f) {
        if (input < 0.0f) {
            m_fGasPedal = input;
            m_fBrakePedal = 0.0f;
        } else {
            m_fGasPedal = 0.0f;
            m_fBrakePedal = input;
        }
    } else {
        if (input < 0.0f) {
            m_fGasPedal = 0.0f;
            m_fBrakePedal = -input;
        } else {
            m_fGasPedal = input;
            m_fBrakePedal = 0.0f;
        }
    }

    int8 recordingId = At<int8>(this, 0x560);
    if (recordingId < 0 ||
        reinterpret_cast<uint8*>(&CVehicleRecording::bUseCarAI)
            [recordingId]) {
        m_fSteerAngle = fSteer * pHandling->fSteeringLock *
                        3.1415927f / 180.0f;
    }

    if (m_nVehicleFlags.bComedyControls) {
        uint32 now = CTimer::m_snTimeInMilliseconds;
        if (((now >> 12) & 3) <= 2)
            m_fGasPedal = 1.0f;
        if ((((now >> 10) + 6) & 0xC) <= 11)
            m_fBrakePedal = 0.0f;
        m_nVehicleFlags.bIsHandbrakeOn = false;
        static const float kDrunkSteer[2] = {-0.03f, 0.08f};
        m_fSteerAngle += kDrunkSteer[(now >> 11) & 1];
    }

    if (CPad::GetPad(0)->DisablePlayerControls &&
        CGameLogic::SkipState != 2) {
        m_fGasPedal = 0.0f;
        m_fBrakePedal = 1.0f;
        m_nVehicleFlags.bIsHandbrakeOn = true;
        static_cast<CPlayerPed*>(FindPlayerPed(-1))
            ->KeepAreaAroundPlayerClear();
        float speed = Magnitude(m_vecMoveSpeed);
        if (speed > 0.28f)
            m_vecMoveSpeed = VecScale(m_vecMoveSpeed, 0.28f / speed);
    }
}

// 0x6860C8
void CBike::PreRender() {
    CVehicle::PreRender();
    CColModel& colModel = GetColModel();
    CCollisionData* colData = colModel.m_pColData;
    CVehicleModelInfo* modelInfo = ModelInfo(this);

    if (m_nVehicleFlags.bVehicleColProcessed) {
        DoBurstAndSoftGroundRatios();
        for (int32 wheel = 0; wheel < 2; ++wheel) {
            int32 line = wheel * 2;
            float ratio = std::fmin(m_aWheelRatios[line],
                                    m_aWheelRatios[line + 1]);
            float base = 1.0f - m_fSuspensionLength[line] /
                                    m_fLineLength[line];
            float t = (ratio - base) / (1.0f - base);
            float startZ = colData->m_pLineArray[line].m_vecStart.z;
            float target = t > 0.0f
                               ? startZ - m_fSuspensionLength[line] * t
                               : startZ;
            m_aWheelSuspensionHeights[wheel] +=
                (target - m_aWheelSuspensionHeights[wheel]) * 0.75f;
        }
    }

    if (GetStatus() < 4) {
        float speed = Magnitude(m_vecMoveSpeed);
        for (int32 wheel = 0; wheel < 2; ++wheel) {
            int32 a = wheel * 2;
            (void)a; // dummy nol-codegen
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
            uint32 flags = (wheel == 0 && m_aWheelState[1] == 2)
                               ? 4
                               : 0;
            flags |= bWheelBloody[wheel] ? 1 : 0;
            if (!bMoreSkidMarks[wheel])
                flags |= 2;
            bool bloody = bWheelBloody[wheel];
            AddSingleWheelParticles(
                m_aWheelState[wheel], m_nWheelStatus[wheel],
                m_aRatioHistory[index], speed,
                &m_aWheelColPoints[index], &pos,
                RideAnimData.m_fLeanAngle > 0.0f ? -1.0f : 1.0f,
                wheel, aWheelSkidmarkType[wheel], &bloody, flags);
            bWheelBloody[wheel] = bloody;
        }
    }

    m_bLeanMatrix = false;
    CalculateLeanMatrix();

    if (m_nVehicleFlags.bEngineOn &&
        !m_nVehicleFlags.bIsDrowning &&
        !(pHandling->mFlags & 0x1000) &&
        Dot(m_vecMoveSpeed, ForwardOf(*m_pMat)) / 0.00555556f <
            130.0f)
        AddExhaustParticles();
    AddDamagedVehicleParticles();

    if (m_nModelIndex == 523 && m_nVehicleFlags.bEngineOn &&
        m_nVehicleFlags.bTakeLessDamage &&
        m_nVehicleFlags.bSirenOrAlarm &&
        !m_nPhysicalFlags.bRenderScorched) {
        uint32 phase = CTimer::m_snTimeInMilliseconds & 0x1FF;
        int32 colour = static_cast<int32>(
            At<float>(&CTimeCycle::m_CurrentColours, 0x44) / 10.0f *
            255.0f);
        CVector left(-0.28f, 0.6f, 0.3f);
        CVector right(0.28f, 0.6f, 0.3f);
        if (phase <= 255) {
            CCoronas::RegisterCorona(
                reinterpret_cast<uint64>(this) + 0x15, this,
                static_cast<uint8>(colour), 0, 0, 255, left, 0.4f,
                40.0f, 0, 0, 0, 0, 0, 1.5f, false, 30.0f, false,
                0.0f, false, true);
        } else {
            CCoronas::RegisterCorona(
                reinterpret_cast<uint64>(this) + 0x16, this, 0,
                static_cast<uint8>(colour), 0, 255, right, 0.4f,
                40.0f, 0, 0, 0, 0, 0, 1.5f, false, 30.0f, false,
                0.0f, false, true);
        }
        CVector lightPos = VecAdd(
            VecAdd(GetPosition(), ForwardOf(*m_pMat)),
            VecScale(UpOf(*m_pMat), 0.5f));
        CPointLights::AddLight(
            0, lightPos, CVector(0.0f, 0.0f, 0.0f), 10.0f,
            (phase & 0xFF) * 0.0009765625f,
            ((~phase) & 0xFF) * 0.0009765625f, 0.0f, 0, true,
            nullptr);
    }

    DoVehicleLights(m_LeanMatrix, 4);
    CShadows::StoreShadowForVehicle(
        this, static_cast<VEH_SHD_TYPE>(1));

    CVector steerRight = Multiply3x3(
        *m_pMat, CVector(-std::sin(m_fSteerAngle),
                         std::cos(m_fSteerAngle), 0.0f));
    for (int32 wheel = 0; wheel < 2; ++wheel) {
        int32 a = wheel * 2;
        if (m_aWheelCounts[a] <= 0.0f &&
            m_aWheelCounts[a + 1] <= 0.0f)
            continue;
        // Batch61 TERAMATI (orig 0x68667C/0x686718):
        // point.y uses line[a+1].start.y (lines+0x24/
        // +0x64), not end.x.
        const CColLine& line = colData->m_pLineArray[a];
        float history = std::fmin(m_aRatioHistory[a],
                                  m_aRatioHistory[a + 1]);
        CVector point(
            0.0f,
            (line.m_vecStart.y +
             colData->m_pLineArray[a + 1].m_vecStart.y) *
                0.5f,
            modelInfo->m_wheelScale * 0.5f -
                (line.m_vecStart.z -
                 m_fSuspensionLength[a] * history));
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
        float lockRad = modelInfo->m_steerAngle * 3.1415927f /
                        180.0f;
        CVector axis(0.0f, std::sin(lockRad), -std::cos(lockRad));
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

        if (m_aBikeNodes[BIKE_HANDLEBARS]) {
            matrix.Attach(&m_aBikeNodes[BIKE_HANDLEBARS]->modelling,
                          false);
            CVector barPos(matrix.tx, matrix.ty, matrix.tz);
            // Batch61 TERAMATI (orig 0x6868A8): rotate
            // lane is (m_info & 0xF0) == 0x20, i.e.
            // status 4, not 2 (aux node7 modelling).
            if (GetStatus() == 4) {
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

    // Front wheel + mudguard (node dereferenced unchecked).
    {
        const CColLine& line = colData->m_pLineArray[0];
        float y = m_fForkYOffset -
                  (line.m_vecStart.y +
                   colData->m_pLineArray[1].m_vecStart.y) *
                      0.5f;
        float z = m_aWheelSuspensionHeights[0] - m_fForkZOffset;
        // Front tx is the front node's own tx, not the
        // rear fork's (batch54 aux @8144: orig retained
        // seeded 10.4, rev wrote rear-fork 10.3).
        matrix.Attach(&m_aBikeNodes[BIKE_WHEEL_FRONT]->modelling,
                      false);
        CVector wheelPos(
            matrix.tx,
            y - (m_aWheelSuspensionHeights[0] -
                 m_aWheelOrigHeights[0]) *
                    m_fSteerAngleTan,
            z);
        if (m_nWheelStatus[0] == 1) {
            matrix.SetRotate(m_aWheelPitchAngles[0], 0.0f,
                             std::sin(m_aWheelPitchAngles[0]) *
                                 0.05f);
        } else {
            matrix.SetRotateX(m_aWheelPitchAngles[0]);
        }
        matrix.tx = wheelPos.x;
        matrix.ty = wheelPos.y;
        matrix.tz = wheelPos.z;
        matrix.UpdateRW();

        matrix.Attach(&m_aBikeNodes[BIKE_MUDGUARD]->modelling,
                      false);
        matrix.tx = wheelPos.x;
        matrix.ty = wheelPos.y;
        matrix.tz = wheelPos.z;
        matrix.UpdateRW();
    }

    // Rear wheel.
    {
        matrix.Attach(&m_aBikeNodes[BIKE_WHEEL_REAR]->modelling,
                      false);
        CVector savedPos(matrix.tx, matrix.ty, matrix.tz);
        if (m_nWheelStatus[1] == 1) {
            matrix.SetRotate(m_aWheelPitchAngles[1], 0.0f,
                             std::sin(m_aWheelPitchAngles[1]) *
                                 0.07f);
        } else {
            matrix.SetRotateX(m_aWheelPitchAngles[1]);
        }
        matrix.tx += savedPos.x;
        matrix.ty += savedPos.y;
        matrix.tz += savedPos.z;
        matrix.UpdateRW();
    }

    if (m_aBikeNodes[BIKE_CHASSIS]) {
        matrix.Attach(&m_aBikeNodes[BIKE_CHASSIS]->modelling,
                      false);
        CVector savedPos(matrix.tx, matrix.ty, matrix.tz);
        matrix.SetRotateX(
            std::fabs(RideAnimData.m_fLeanAngle) * -0.05f);
        matrix.RotateY(RideAnimData.m_fLeanAngle);
        matrix.tx += savedPos.x;
        matrix.ty += savedPos.y;
        matrix.tz += colModel.m_boxBound.m_vecMin.z * 0.9f *
                     (1.0f - std::cos(RideAnimData.m_fLeanAngle));
        matrix.UpdateRW();
    }
}

// 0x688670. Static; the short argument is unused in the
// original. Animation ids are raw (names BELUM TERBUKTI).
void CBike::ProcessRiderAnims(CPed* ped, CVehicle* vehicle,
                              CRideAnimData* rideData,
                              tBikeHandlingData* handling,
                              int16 a) {
    (void)a;
    bool isPlayer = ped->IsPlayer();
    CBike* bike = vehicle->m_baseVehicleType == 9
                      ? static_cast<CBike*>(vehicle)
                      : nullptr;
    CVehicle* quad = vehicle->m_baseVehicleType == 0 ? vehicle
                                                     : nullptr;
    int32 contactWheels = 0;
    if (bike)
        contactWheels = bike->nNoOfContactWheels;
    else if (quad)
        contactWheels = At<uint8>(quad, 0xB94);

    RpClump* clump = reinterpret_cast<RpClump*>(ped->m_pRwObject);
    auto getAssoc = [clump](uint32 id) {
        return RpAnimBlendClumpGetAssociation(clump, id);
    };
    CAnimBlendAssociation* leanLeft = getAssoc(0xC4);
    CAnimBlendAssociation* leanRight = getAssoc(0xC5);
    CAnimBlendAssociation* sit = getAssoc(0xC3);
    CAnimBlendAssociation* leanFwdAnim =
        isPlayer ? getAssoc(0xC7) : nullptr;
    CAnimBlendAssociation* leanBackAnim =
        isPlayer ? getAssoc(0xC6) : nullptr;
    CAnimBlendAssociation* still = getAssoc(0xC8);
    CAnimBlendAssociation* pedal = getAssoc(0xCA);
    if (!pedal)
        pedal = getAssoc(0xCB);
    if (!pedal)
        pedal = getAssoc(0xCC);

    if (vehicle->m_vehicleType == 10 && (still || pedal))
        At<uint8>(vehicle, 0x9A5) = 0;

    float fwdSpeed = Dot(vehicle->m_vecMoveSpeed,
                         ForwardOf(*vehicle->m_pMat));
    auto knockOff = [ped, vehicle](CPed* target, bool isDriver) {
        EventKnockOffBike event;
        EventKnockOffBikeCtor(&event, vehicle,
                              vehicle->m_vecMoveSpeed,
                              CVector(0.0f, 0.0f, 1.0f), 0.0f, 0.0f,
                              static_cast<eWeaponType>(54), 2, 0,
                              nullptr, isDriver, false);
        void* intelligence = At<void*>(target, 0x538);
        reinterpret_cast<CEventGroup*>(
            static_cast<char*>(intelligence) + 0xC8)
            ->Add(*reinterpret_cast<CEvent*>(&event), false);
        EventKnockOffBikeDtor(&event);
        (void)ped;
    };
    auto knockOffBoth = [&]() {
        knockOff(ped, true);
        CPed* passenger = vehicle->pPassengers[0];
        if (passenger && passenger != ped)
            knockOff(passenger, false);
    };

    float skill = ped->GetBikeRidingSkill();
    float turnLimit = skill * 0.3f + 0.3f;
    if (Dot(vehicle->m_vecTurnSpeed, vehicle->m_vecTurnSpeed) >
        turnLimit * turnLimit)
        knockOffBoth();

    float desiredLeanFwd = 0.0f;
    auto blendSit = [&]() {
        sit = CAnimManager::BlendAnimation(
            clump, static_cast<AssocGroupId>(rideData->m_animGroup),
            static_cast<AnimationId>(0xC3), 2.0f);
    };
    if (std::fabs(fwdSpeed) < 0.02f && !pedal) {
        if (!sit || (sit->m_fBlendAmount < 1.0f &&
                     sit->m_fBlendDelta <= 0.0f))
            blendSit();
    } else if (fwdSpeed < 0.0f) {
        float brakeDecel = vehicle->pHandling->fBrakeDeceleration;
        float factor = 3.5f + ped->GetBikeRidingSkill() * 3.5f;
        if (vehicle->m_vehicleType == 2)
            factor *= 2.0f;
        if (fwdSpeed < brakeDecel * factor) {
            if (contactWheels != 0 ||
                (vehicle->m_pMat->zz < -0.5f &&
                 CTimer::m_snTimeInMilliseconds -
                         vehicle->m_LastCollisionTime >
                     99))
                knockOffBoth();
        } else if (vehicle->m_fGasPedal < 0.0f &&
                   static_cast<double>(brakeDecel) * 1.5 <
                       static_cast<double>(fwdSpeed)) {
            if (!still || (still->m_fBlendAmount < 1.0f &&
                           still->m_fBlendDelta <= 0.0f)) {
                still = CAnimManager::BlendAnimation(
                    clump,
                    static_cast<AssocGroupId>(rideData->m_animGroup),
                    static_cast<AnimationId>(0xC8), 4.0f);
            }
        } else {
            if (isPlayer &&
                static_cast<double>(brakeDecel) * 1.5 >
                    static_cast<double>(fwdSpeed))
                desiredLeanFwd = -1.0f;
            if (sit && sit->m_fBlendDelta >= 0.0f)
                sit->m_fBlendDelta = -1.0f;
            if (still && still->m_fBlendDelta >= 0.0f)
                still->m_fBlendDelta = -1.0f;
        }
    } else {
        if (sit && sit->m_fBlendDelta >= 0.0f)
            sit->m_fBlendDelta = -1.0f;
        if (still && still->m_fBlendDelta >= 0.0f)
            still->m_fBlendDelta = -1.0f;
    }

    float blendLeft = 1.0f;
    auto consumeBlend = [&blendLeft](CAnimBlendAssociation* assoc) {
        if (!assoc)
            return;
        float amount = assoc->m_fBlendAmount +
                       assoc->m_fBlendDelta *
                           CTimer::ms_fTimeStepNonClipped / 50.0f;
        blendLeft -= std::fmin(blendLeft, amount);
    };
    if (sit) {
        float amount = sit->m_fBlendAmount +
                       sit->m_fBlendDelta *
                           CTimer::ms_fTimeStepNonClipped / 50.0f;
        blendLeft = 1.0f - std::fmin(amount, 1.0f);
    }
    consumeBlend(pedal);
    consumeBlend(still);

    float leanRatio = desiredLeanFwd == -1.0f
                          ? 0.0f
                          : rideData->m_fLeanAngle /
                                handling->fFullAnimAngle;
    leanRatio = Clamp(leanRatio, -1.0f, 1.0f);
    float pow86 = std::pow(0.86f, CTimer::ms_fTimeStep);
    rideData->m_fAnimLeanLeft =
        pow86 * rideData->m_fAnimLeanLeft +
        leanRatio * (1.0f - pow86);

    if (isPlayer && !vehicle->pPassengers[0]) {
        if (desiredLeanFwd > -1.0f) {
            desiredLeanFwd = rideData->m_fLeanFwd;
            float balanceDiff = 1.0f;
            bool wheelie = false;
            if (bike) {
                bike->m_nBikeFlags.bWheelieForCamera = false;
                float zy = vehicle->m_pMat->zy;
                if (bike->m_aWheelCounts[0] <= 0.0f &&
                    bike->m_aWheelCounts[1] <= 0.0f && zy > 0.0f &&
                    (bike->m_aWheelCounts[2] > 0.0f ||
                     bike->m_aWheelCounts[3] > 0.0f)) {
                    balanceDiff =
                        handling->fWheelieBalancePoint - zy;
                    if (balanceDiff <
                        handling->fWheelieBalancePoint * 0.5f)
                        bike->m_nBikeFlags.bWheelieForCamera = true;
                    wheelie = true;
                } else if (bike->m_aWheelCounts[2] <= 0.0f &&
                           bike->m_aWheelCounts[3] <= 0.0f &&
                           zy < 0.0f &&
                           (bike->m_aWheelCounts[0] > 0.0f ||
                            bike->m_aWheelCounts[1] > 0.0f)) {
                    balanceDiff =
                        handling->fStoppieBalancePoint - zy;
                    if (balanceDiff >
                        handling->fStoppieBalancePoint * 0.6f)
                        bike->m_nBikeFlags.bWheelieForCamera = true;
                    wheelie = true;
                }
            } else if (quad) {
                float zy = vehicle->m_pMat->zy;
                const float* counts = &At<float>(quad, 0xA10);
                if (counts[0] <= 0.0f && counts[1] <= 0.0f &&
                    zy > 0.0f &&
                    (counts[2] > 0.0f || counts[3] > 0.0f)) {
                    balanceDiff =
                        handling->fWheelieBalancePoint - zy;
                    wheelie = true;
                }
            }
            if (wheelie && balanceDiff < 0.15f) {
                if (desiredLeanFwd < 0.25f)
                    desiredLeanFwd = 0.25f;
            } else if (fwdSpeed > 0.01f &&
                       vehicle->m_fBrakePedal > 0.5f) {
                if (desiredLeanFwd < 0.1f)
                    desiredLeanFwd = 0.1f;
            } else if (desiredLeanFwd <= 0.0f &&
                       vehicle->m_fGasPedal > 0.5f &&
                       fwdSpeed <
                           vehicle->pHandling->fBrakeBias * 0.3f) {
                if (desiredLeanFwd > -0.3f)
                    desiredLeanFwd = -0.3f;
            }
            if (std::fabs(leanRatio) > 0.3f) {
                float scale = 1.0f + (std::fabs(leanRatio) - 0.3f) /
                                         -0.26f;
                if (scale < 0.0f)
                    scale = 0.0f;
                desiredLeanFwd *= scale;
            }
        }
    } else if (bike) {
        bike->m_nBikeFlags.bWheelieForCamera = false;
        desiredLeanFwd = 0.0f;
    }

    if (isPlayer) {
        float pow89 = std::pow(0.89f, CTimer::ms_fTimeStep);
        rideData->m_fAnimLeanFwd =
            pow89 * rideData->m_fAnimLeanFwd +
            desiredLeanFwd * (1.0f - pow89);
    } else {
        rideData->m_fAnimLeanFwd = 0.0f;
    }

    float animLeanLeft = rideData->m_fAnimLeanLeft;
    float animLeanFwd = rideData->m_fAnimLeanFwd;
    float leftWeight;
    float fwdWeight;
    if (std::fabs(animLeanLeft) > 0.56f) {
        leftWeight = 1.0f;
        fwdWeight = 0.0f;
    } else if (!isPlayer && std::fabs(animLeanFwd) > 0.56f) {
        leftWeight = 0.0f;
        fwdWeight = 1.0f;
    } else {
        float length = std::sqrt(animLeanLeft * animLeanLeft +
                                 animLeanFwd * animLeanFwd);
        if (length > 0.01f) {
            animLeanLeft /= length;
            animLeanFwd /= length;
        }
        leftWeight = std::fabs(animLeanLeft);
        fwdWeight = std::fabs(animLeanFwd);
    }

    auto setAnim = [](CAnimBlendAssociation* assoc,
                      CAnimBlendAssociation* other, float blend,
                      float time) {
        assoc->m_fBlendAmount = blend;
        assoc->SetCurrentTime(time);
        assoc->m_bitsFlag &= static_cast<uint16>(~1u);
        other->m_fBlendAmount = 0.0f;
    };
    auto totalTime = [](CAnimBlendAssociation* assoc) {
        return At<float>(assoc->m_pAnimBlendHierarchy, 0x18);
    };

    if (isPlayer) {
        if (!leanFwdAnim)
            leanFwdAnim = CAnimManager::AddAnimation(
                clump,
                static_cast<AssocGroupId>(rideData->m_animGroup),
                static_cast<AnimationId>(0xC7));
        if (!leanBackAnim)
            leanBackAnim = CAnimManager::AddAnimation(
                clump,
                static_cast<AssocGroupId>(rideData->m_animGroup),
                static_cast<AnimationId>(0xC6));
        if (rideData->m_fAnimLeanFwd < 0.0f) {
            setAnim(leanBackAnim, leanFwdAnim,
                    blendLeft * fwdWeight,
                    -totalTime(leanBackAnim) *
                        rideData->m_fAnimLeanFwd);
        } else {
            setAnim(leanFwdAnim, leanBackAnim,
                    blendLeft * fwdWeight,
                    totalTime(leanFwdAnim) *
                        rideData->m_fAnimLeanFwd);
        }
    }

    if (!leanLeft)
        leanLeft = CAnimManager::AddAnimation(
            clump, static_cast<AssocGroupId>(rideData->m_animGroup),
            static_cast<AnimationId>(0xC4));
    if (!leanRight)
        leanRight = CAnimManager::AddAnimation(
            clump, static_cast<AssocGroupId>(rideData->m_animGroup),
            static_cast<AnimationId>(0xC5));
    if (rideData->m_fAnimLeanLeft < 0.0f) {
        setAnim(leanLeft, leanRight, blendLeft * leftWeight,
                -totalTime(leanLeft) * rideData->m_fAnimLeanLeft);
    } else {
        setAnim(leanRight, leanLeft, blendLeft * leftWeight,
                totalTime(leanRight) * rideData->m_fAnimLeanLeft);
    }

    if (fwdSpeed > 0.3f) {
        RtQuat* quat = At<RtQuat*>(ped, 0x5B8);
        float range = 6.0f * fwdSpeed;
        float angleX = -range + 2.0f * range *
                                    (std::rand() *
                                     4.656612873077393e-10f);
        RtQuatRotate(quat,
                     reinterpret_cast<const RwV3d*>(&CPedIK::XaxisIK),
                     angleX, static_cast<RwOpCombineType>(2));
        float angleY = -range + 2.0f * range *
                                    (std::rand() *
                                     4.656612873077393e-10f);
        RtQuatRotate(quat,
                     reinterpret_cast<const RwV3d*>(&CPedIK::YaxisIK),
                     angleY, static_cast<RwOpCombineType>(2));
        At<uint64>(ped, 0x584) |= 1ull << 46;
    }
}

// 0x689154. Bone ids are raw (names BELUM TERBUKTI). The
// right/left chains use different weight ladders in the
// original; preserved as observed.
void CBike::FixHandsToBars(CPed* ped) {
    if (!m_nFixRightHand && !m_nFixLeftHand)
        return;

    CMatrix barsMatrix;
    CMatrix bikeMatrix;
    RwFrame* barsNode = m_aBikeNodes[BIKE_HANDLEBARS];
    if (!barsNode)
        return;
    barsMatrix.Attach(&barsNode->modelling, false);
    bikeMatrix = *m_pMat;
    bikeMatrix = bikeMatrix * barsMatrix;

    RpHAnimHierarchy* hierarchy = GetAnimHierarchyFromSkinClump(
        reinterpret_cast<RpClump*>(ped->m_pRwObject));
    CVector handleBarPos =
        At<CVector>(At<void*>(ModelInfo(this), 0x90), 0x78);
    if (handleBarPos.x == 0.0f && handleBarPos.y == 0.0f &&
        handleBarPos.z == 0.0f) {
        if (m_nModelIndex == 509)
            handleBarPos = vecChopperHandleBarPos;
        else if (m_nModelIndex == 510)
            handleBarPos = vecMtbHandleBarPos;
        else
            handleBarPos = vecBmxHandleBarPos;
    } else {
        RwMatrixTag* bone = &RpHAnimHierarchyGetMatrixArray(
            hierarchy)[RpHAnimIDGetIndex(hierarchy, 0x18)];
        TestMatrix(bone);
        CMatrix boneMatrix(bone, false);
        CVector tweak = Multiply3x3(boneMatrix, vecTweakHandleBarPos2);
        handleBarPos = VecAdd(handleBarPos, Multiply3x3(tweak, bikeMatrix));
    }

    auto bonePos = [hierarchy](int32 id) -> CVector& {
        RwMatrixTag* bone = &RpHAnimHierarchyGetMatrixArray(
            hierarchy)[RpHAnimIDGetIndex(hierarchy, id)];
        TestMatrix(bone);
        return *reinterpret_cast<CVector*>(&bone->pos);
    };

    if (m_nFixRightHand) {
        CVector target = bikeMatrix * handleBarPos;
        CVector& hand = bonePos(0x18);
        CVector delta = VecSub(target, hand);
        hand = VecAdd(hand, delta);
        bonePos(0x19) = VecAdd(bonePos(0x19), delta);
        bonePos(0x1A) = VecAdd(bonePos(0x1A), delta);
        bonePos(0x17) = VecAdd(bonePos(0x17), delta);
        bonePos(0x16) = VecAdd(bonePos(0x16), VecScale(delta, 0.667f));
        CVector third = VecScale(delta, 0.333f);
        bonePos(0x15) = VecAdd(bonePos(0x15), third);
        if (ped->IsPlayer())
            bonePos(0x12D) = VecAdd(bonePos(0x12D), third);
    }
    if (m_nFixLeftHand) {
        handleBarPos.x = -handleBarPos.x;
        CVector target = bikeMatrix * handleBarPos;
        CVector& hand = bonePos(0x22);
        CVector delta = VecSub(target, hand);
        hand = VecAdd(hand, delta);
        bonePos(0x23) = VecAdd(bonePos(0x23), delta);
        bonePos(0x24) = VecAdd(bonePos(0x24), delta);
        bonePos(0x21) = VecAdd(bonePos(0x21), delta);
        bonePos(0x20) = VecAdd(bonePos(0x20), VecScale(delta, 0.75f));
        CVector part = VecScale(delta, 0.4f);
        bonePos(0x1F) = VecAdd(bonePos(0x1F), part);
        if (ped->IsPlayer())
            bonePos(0x12E) = VecAdd(bonePos(0x12E), part);
    }
    m_nFixLeftHand = 0;
    m_nFixRightHand = 0;
}

// 0x682BC8. The largest CBike function; structure follows the
// original line order (Bike.cpp:1676-3372). Static fThrust /
// WheelState are function-local statics in the original.
// Some register-level details of the lean/stabilise blocks
// are BELUM TERBUKTI; constants and call order are TERAMATI.
void CBike::ProcessControl() {
    static float fThrust = 0.0f;
    static tWheelState WheelState[4] = {};

    CColModel* colModel = &GetColModel();
    CCollisionData* colData = colModel->m_pColData;
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    uint32 extraFlags = 0;

    AudioService(&m_VehicleAudioEntity);
    m_bLeanMatrix = false;
    nBrakesOn = 0;
    m_nBikeFlags.bEngineOnFire = false;
    At<uint64>(this, 0x568) &= ~0x200000003ull;
    ProcessCarAlarm();
    ActivateBombWhenEntered();
    UpdateClumpAlpha();

    bool playerAboard = (pDriver && pDriver->IsPlayer()) ||
                        (pPassengers[0] &&
                         pPassengers[0]->IsPlayer());
    if (playerAboard) {
        if (m_nTestPedCollision == 0)
            m_nTestPedCollision = 1;
        else if (m_nTestPedCollision == 1)
            m_nTestPedCollision = 2;
    } else {
        m_nTestPedCollision = 0;
    }

    ProcessAI(extraFlags);
    if (GetStatus() == 2)
        return;

    if (m_nBikeFlags.bOnSideStand &&
        (std::fabs(m_pMat->zx) > 0.35f ||
         std::fabs(m_pMat->zy) > 0.5f))
        m_nBikeFlags.bOnSideStand = false;

    bool stabilise = (extraFlags & 2) || m_nBikeFlags.bGettingPickedUp ||
                     m_nBikeFlags.bOnSideStand;
    if (!stabilise) {
        m_vecCOM.x = pHandling->CentreOfMass.x;
        m_vecCOM.y = pHandling->CentreOfMass.y;
        m_vecCOM.z = pBikeHandling->fNoRiderCOMz;
    } else {
        CVector resistance = Multiply3x3(vecTestResistance, *m_pMat);
        float leanScale = 1.0f;
        if (GetStatus() <= 7) {
            if (m_aWheelRatios[0] < 1.0f ||
                m_aWheelRatios[1] < 1.0f) {
                if (m_aWheelCounts[2] <= 0.0f &&
                    m_aWheelCounts[3] <= 0.0f && m_pMat->zy < 0.0f) {
                    float modifier =
                        CStats::GetFatAndMuscleModifier(
                            static_cast<eStatModAbilities>(13));
                    float other =
                        CStats::GetFatAndMuscleModifier(
                            static_cast<eStatModAbilities>(13));
                    float diff = std::fabs(
                        pBikeHandling->fStoppieBalancePoint -
                        m_pMat->zy);
                    leanScale = 0.9f + std::fmin(modifier * 0.075f,
                                                 other * 0.25f * diff);
                }
            } else if (m_aWheelRatios[2] < 1.0f ||
                       m_aWheelRatios[3] < 1.0f) {
                if (m_pMat->zy > 0.0f) {
                    float modifier =
                        CStats::GetFatAndMuscleModifier(
                            static_cast<eStatModAbilities>(13));
                    float diff = std::fabs(
                        pBikeHandling->fWheelieBalancePoint -
                        m_pMat->zy);
                    leanScale = 0.88f -
                                std::fmin(modifier * 0.2f * diff,
                                          0.05f);
                }
            } else {
                leanScale = 0.88f;
            }
        }
        float ts = CTimer::ms_fTimeStep;
        float xFactor = std::pow(
            resistance.x / (1.0f + resistance.x * resistance.x *
                                       leanScale),
            ts);
        float yFactor = std::pow(
            resistance.y / (1.0f + resistance.y * resistance.y *
                                       1000.0f),
            ts);
        float turnX = resistance.x - resistance.x * xFactor;
        float turnY = resistance.y - resistance.y * yFactor;
        CVector comWorld = Multiply3x3(*m_pMat, m_vecCOM);
        ApplyTurnForce(
            VecScale(UpOf(*m_pMat), -turnY * m_fTurnMass),
            VecAdd(RightOf(*m_pMat), comWorld));
        ApplyTurnForce(
            VecScale(UpOf(*m_pMat), turnX * m_fTurnMass),
            VecAdd(ForwardOf(*m_pMat), comWorld));
        if (GetStatus() >= 8)
            m_vecCOM = pHandling->CentreOfMass;
    }

    bool skipPhysics = false;
    if (!At<uint32>(this, 0x28) /* flags */) {
    }
    if (!(At<uint32>(this, 0x28) & 0x10) && GetStatus() == 4 &&
        !m_nBikeFlags.bGettingPickedUp) {
        bool still = false;
        if (!m_nVehicleFlags.bIsDamaged) {
            still = m_vecMoveSpeed.x == 0.0f &&
                    m_vecMoveSpeed.y == 0.0f &&
                    m_vecMoveSpeed.z == 0.0f &&
                    m_aRatioHistory[3] == 1.0f;
            if (m_vecMoveSpeed.x == 0.0f &&
                m_vecMoveSpeed.y == 0.0f &&
                m_vecMoveSpeed.z == 0.0f &&
                m_aRatioHistory[3] != 1.0f)
                still = true;
        }
        if (still || m_nVehicleFlags.bIsDamaged) {
            CVector oldMove = m_vecMoveSpeed;
            CVector oldTurn = m_vecTurnSpeed;
            m_vecMoveSpeed = VecScale(
                VecAdd(m_vecMoveSpeed, oldTurn), 0.5f);
            m_vecTurnSpeed = VecScale(
                VecAdd(m_vecTurnSpeed, oldMove), 0.5f);
            float limit = GetStatus() == 5 ? 0.003f : 0.001f;
            float moveSq = Dot(m_vecMoveSpeed, m_vecMoveSpeed);
            float turnSq = Dot(m_vecTurnSpeed, m_vecTurnSpeed);
            float ts = CTimer::ms_fTimeStep;
            if (moveSq <= (limit * ts) * (limit * ts) &&
                turnSq > (0.0009f * ts) * (0.0009f * ts)) {
                m_nNoOfStaticFrames++;
                if (still || m_nNoOfStaticFrames > 10) {
                    if (CCarCtrl::MapCouldMoveInThisArea(
                            PosOf(*m_pMat).x, PosOf(*m_pMat).y)) {
                        skipPhysics = false;
                    } else {
                        if (!still && m_nNoOfStaticFrames < 11)
                            m_nNoOfStaticFrames = 10;
                        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                        m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
                        skipPhysics = true;
                    }
                }
            } else if (m_fTrueDistanceTravelled < 0.005f || still) {
                m_nNoOfStaticFrames++;
                if (still || m_nNoOfStaticFrames > 10) {
                    if (!CCarCtrl::MapCouldMoveInThisArea(
                            PosOf(*m_pMat).x, PosOf(*m_pMat).y)) {
                        if (!still && m_nNoOfStaticFrames < 11)
                            m_nNoOfStaticFrames = 10;
                        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                        m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
                        skipPhysics = true;
                    }
                }
            } else {
                m_nNoOfStaticFrames = 0;
            }
        }
    }

    for (int32 i = 0; i < 4; i++) {
        CPhysical* ground = m_aGroundPhysicalPtrs[i];
        if (!ground)
            continue;
        At<uint64>(this, 0x568) |= 0x200000000ull;
        if (CWorld::bForceProcessControl &&
            (At<uint8>(ground, 0x28) & 0x20)) {
            At<uint32>(this, 0x28) |= 0x40;
            return;
        }
    }
    if (At<uint64>(this, 0x568) & 0x200000000ull) {
        skipPhysics = false;
        m_nNoOfStaticFrames = 0;
    }

    ProcessControlCollisionCheck(false);
    bool gettingPickedUp = m_nBikeFlags.bGettingPickedUp;
    if (m_fDamageImpulseMagnitude > 0.0f &&
        std::fabs(Dot(m_vecDamageNormal, RightOf(*m_pMat))) > 0.5f &&
        Dot(m_vecMoveSpeed, m_vecMoveSpeed) < 0.1f)
        gettingPickedUp = true;

    if (skipPhysics) {
        PhysicalSkipPhysics(this);
        At<uint64>(this, 0x568) &= ~0x210000001ull;
        if (m_nBikeFlags.bOnSideStand) {
            if (RideAnimData.m_fBarSteerAngle < 0.34906587f)
                RideAnimData.m_fBarSteerAngle +=
                    CTimer::ms_fTimeStep * 0.017453292f;
            float p = std::pow(0.97f, CTimer::ms_fTimeStep);
            float lean = std::asin(Clamp(m_pMat->zx, -1.0f, 1.0f)) +
                         0.2617994f;
            RideAnimData.m_fDesiredLeanAngle =
                lean - p * (lean + RideAnimData.m_fDesiredLeanAngle);
            RideAnimData.m_fLeanAngle =
                RideAnimData.m_fDesiredLeanAngle;
        }
        goto tail;
    }

    if (!m_nVehicleFlags.bIsDamaged)
        ProcessControlInputs(1);
    if (!stabilise) {
        if (m_pMat->zx < 0.0f && m_fSteerAngle > -0.4363323f)
            m_fSteerAngle -= CTimer::ms_fTimeStep * 0.008726646f;
        else if (m_pMat->zx >= 0.0f && m_fSteerAngle < 0.4363323f)
            m_fSteerAngle += CTimer::ms_fTimeStep * 0.008726646f;
    }

    {
        float savedAirResistance = m_fAirResistance;
        if (GetStatus() <= 7 && pDriver) {
            auto* assoc = RpAnimBlendClumpGetAssociation(
                reinterpret_cast<RpClump*>(pDriver->m_pRwObject),
                0xC7);
            if (assoc && assoc->m_fBlendAmount > 0.5f &&
                assoc->m_fCurrentTime > 0.06f &&
                assoc->m_fCurrentTime < 0.14f) {
                m_fAirResistance *= CCullZones::
                                        DoExtraAirResistanceForPlayer()
                                        ? 0.85f
                                        : 0.6f;
                if (m_fGasPedal > 0.5f &&
                    Dot(m_vecMoveSpeed, ForwardOf(*m_pMat)) >
                        0.25f) {
                    ApplyMoveForce(VecScale(
                        ForwardOf(*m_pMat),
                        CTimer::ms_fTimeStep * m_fMass * 0.2f *
                            0.008f));
                    m_nBikeFlags.bPlayerBoost = true;
                }
            }
        }
        uint32 savedPhysicalFlags = At<uint32>(this, 0x64);
        CPhysical::ProcessControl();
        m_fAirResistance = savedAirResistance;
        ProcessBuoyancy();
        if (!(savedPhysicalFlags & 0x100) &&
            (At<uint8>(this, 0x65) & 1)) {
            if (pDriver && pDriver->IsPlayer())
                static_cast<CPlayerPed*>(pDriver)
                    ->ResetPlayerBreath();
            else {
                for (int32 i = 0; i < m_nMaxPassengers; i++) {
                    if (pPassengers[i] &&
                        pPassengers[i]->IsPlayer())
                        static_cast<CPlayerPed*>(pPassengers[i])
                            ->ResetPlayerBreath();
                }
            }
        }
    }

    {
        CVector wheelDir[4];
        CVector wheelPoint[4];
        float impulses[4] = {};
        for (int32 i = 0; i < 4; i++) {
            float ratio = (m_aWheelRatios[i] -
                           (1.0f - m_fSuspensionLength[i] /
                                       m_fLineLength[i])) /
                          (m_fSuspensionLength[i] /
                           m_fLineLength[i]);
            m_aWheelRatios[i] = ratio;
        }
        for (int32 i = 0; i < 4; i++) {
            if (m_aWheelRatios[i] >= 1.0f)
                continue;
            wheelPoint[i] = VecSub(m_aWheelColPoints[i].m_vecPosition,
                                   PosOf(*m_pMat));
            CColLine& line = colData->m_pLineArray[i];
            CVector lineDir = VecSub(line.m_vecEnd, line.m_vecStart);
            wheelDir[i] = Multiply3x3(*m_pMat, lineDir);
            wheelDir[i].Normalise();
        }
        aWheelSkidmarkType[0] = aWheelSkidmarkType[1] =
            static_cast<eSkidmarkType>(0);
        bMoreSkidMarks[0] = bMoreSkidMarks[1] = false;
        for (int32 i = 0; i < 4; i++) {
            if (m_aWheelRatios[i] < 1.0f) {
                float bias = pHandling->fSuspensionBias;
                if ((i | 1) == 3)
                    bias = 1.0f - bias;
                if (m_aWheelColPoints[i].m_vecNormal.z > 0.35f) {
                    ApplySpringCollisionAlt(
                        pHandling->fSuspensionForce, wheelDir[i],
                        wheelPoint[i], m_aWheelRatios[i], bias,
                        m_aWheelColPoints[i].m_vecNormal,
                        impulses[i]);
                } else {
                    ApplySpringCollision(
                        pHandling->fSuspensionForce, wheelDir[i],
                        wheelPoint[i], m_aWheelRatios[i], bias,
                        impulses[i]);
                }
                int32 wheel = i > 1 ? 1 : 0;
                aWheelSkidmarkType[wheel] =
                    static_cast<eSkidmarkType>(
                        g_surfaceInfos.GetSkidmarkType(
                            At<uint8>(&m_aWheelColPoints[i], 0x23)));
                if (aWheelSkidmarkType[wheel] ==
                    static_cast<eSkidmarkType>(2))
                    bMoreSkidMarks[wheel] = true;
            } else {
                wheelDir[i] = Multiply3x3(
                    *m_pMat, colData->m_pLineArray[i].m_vecStart);
            }
        }
        auto computeSpeeds = [&](CVector speeds[4]) {
            for (int32 i = 0; i < 4; i++) {
                speeds[i] = GetSpeed(wheelPoint[i]);
                if (m_aGroundPhysicalPtrs[i])
                    speeds[i] = VecSub(
                        speeds[i],
                        m_aGroundPhysicalPtrs[i]->GetSpeed(
                            m_aGroundOffsets[i]));
            }
        };
        CVector speeds[4];
        computeSpeeds(speeds);
        for (int32 i = 0; i < 4; i++) {
            if (m_aWheelRatios[i] < 1.0f &&
                m_aWheelColPoints[i].m_vecNormal.z > 0.35f)
                wheelDir[i] = VecScale(
                    m_aWheelColPoints[i].m_vecNormal, -1.0f);
        }
        for (int32 i = 0; i < 4; i++) {
            if (m_aWheelRatios[i] < 1.0f)
                ApplySpringDampening(
                    pHandling->fSuspensionDamping, impulses[i],
                    wheelDir[i], wheelPoint[i], speeds[i]);
        }
        computeSpeeds(speeds);

        float fwdSpeed = Dot(m_vecMoveSpeed, ForwardOf(*m_pMat));
        float driveAccel = 0.0f;
        {
            // cTransmission is opaque in Vehicle.h; call the
            // original symbol directly.
            driveAccel = TransmissionCalculateDriveAcceleration(
                pHandling->Transmission, m_fGasPedal,
                m_nCurrentGear, m_fGasPedalAudioRevs, fwdSpeed,
                nullptr, nullptr, m_nDriveWheelsOnGround,
                CCheat::m_aCheatsActive[0x23] ? 1 : 0);
        }
        float driveForce = driveAccel / m_fMassMultiplier;
        float brakeForce = m_fBrakePedal *
                           pHandling->fBrakeDeceleration *
                           CTimer::ms_fTimeStep;
        float frontBrake = 2.0f * pHandling->fBrakeBias;
        float rearBrake = 2.0f * (1.0f - pHandling->fBrakeBias);
        float tractionBias = 2.0f * pHandling->fTractionBias;
        float rearTraction = 2.0f - tractionBias;
        if (GetStatus() != 0 &&
            (pHandling->hFlags & 0x8))
            frontBrake = rearBrake = rearTraction = 1.0f;

        m_nDriveWheelsOnGroundLastFrame = m_nDriveWheelsOnGround;
        nNoOfContactWheels = 0;
        m_nDriveWheelsOnGround = 0;
        m_vecAveGroundNormal = CVector(0.0f, 0.0f, 0.0f);
        for (int32 i = 0; i < 4; i++) {
            if (m_aWheelRatios[i] < 1.0f) {
                m_aWheelCounts[i] = 4.0f;
            } else if (m_aWheelCounts[i] > CTimer::ms_fTimeStep) {
                m_aWheelCounts[i] -= CTimer::ms_fTimeStep;
            } else {
                m_aWheelCounts[i] = 0.0f;
                continue;
            }
            if (nNoOfContactWheels == 0)
                m_vecAveGroundNormal =
                    m_aWheelColPoints[i].m_vecNormal;
            else
                m_vecAveGroundNormal = VecAdd(
                    m_vecAveGroundNormal,
                    m_aWheelColPoints[i].m_vecNormal);
            nNoOfContactWheels++;
            if ((i & ~1) == 2)
                m_nDriveWheelsOnGround = 1;
        }
        if (nNoOfContactWheels > 0) {
            m_vecAveGroundNormal = VecScale(
                m_vecAveGroundNormal,
                1.0f / nNoOfContactWheels);
            if (Dot(m_vecAveGroundNormal, UpOf(*m_pMat)) < -0.5f)
                m_vecAveGroundNormal =
                    VecScale(m_vecAveGroundNormal, -1.0f);
        } else {
            m_vecAveGroundNormal = CVector(0.0f, 0.0f, 1.0f);
        }

        int32 frontWheel = m_aWheelRatios[0] >= m_aWheelRatios[1]
                               ? 1
                               : 0;
        int32 rearWheel = m_aWheelRatios[2] < m_aWheelRatios[3]
                              ? 2
                              : 3;
        CVector frontOffset(0.0f,
                            At<float>(At<void*>(colData, 0x18), 4),
                            0.0f);
        {
            const CVector& lineStart =
                colData->m_pLineArray[0].m_vecStart;
            frontOffset = CVector(
                0.0f, lineStart.y,
                lineStart.z -
                    m_aWheelRatios[frontWheel] *
                        m_fSuspensionLength[0] -
                    modelInfo->m_wheelScale * 0.5f);
            frontOffset = Multiply3x3(*m_pMat, frontOffset);
        }
        CVector rearOffset;
        {
            const CVector& lineStart =
                colData->m_pLineArray[2].m_vecStart;
            rearOffset = CVector(
                0.0f, lineStart.y,
                lineStart.z -
                    m_aWheelRatios[rearWheel] *
                        m_fSuspensionLength[2] -
                    modelInfo->m_wheelScaleRear * 0.5f);
            rearOffset = Multiply3x3(*m_pMat, rearOffset);
        }

        float adhesionBase = m_fExtraTractionMult * 0.004f *
                             pHandling->fTractionMultiplier *
                             0.25f;
        float barSteer = RideAnimData.m_fBarSteerAngle;
        if (GetStatus() >= 8 && !m_nBikeFlags.bGettingPickedUp &&
            m_nBikeFlags.bOnSideStand) {
            if (barSteer < 0.34906587f)
                barSteer += CTimer::ms_fTimeStep * 0.02617994f;
        } else if (std::fabs(m_vecMoveSpeed.x) < 0.01f &&
                   std::fabs(m_vecMoveSpeed.y) < 0.01f &&
                   m_fSteerAngle == 0.0f) {
            barSteer *= std::pow(0.96f, CTimer::ms_fTimeStep);
        } else if (fwdSpeed > 0.01f &&
                   (m_aWheelCounts[0] > 0.0f ||
                    m_aWheelCounts[1] > 0.0f) &&
                   GetStatus() <= 7) {
            CColPoint fakePoint;
            At<uint8>(&fakePoint, 0x20) = 0x3C;
            At<uint8>(&fakePoint, 0x23) = 1;
            float limit = adhesionBase *
                          pBikeHandling->fSpeedSteerFrac * 4.0f *
                          g_surfaceInfos.GetAdhesiveLimit(
                              fakePoint);
            int32 group = g_surfaceInfos.GetAdhesionGroup(
                At<uint8>(&m_aWheelColPoints[rearWheel], 0x23));
            if (group == 3 || group == 4)
                limit *= pBikeHandling->fSlippySpeedSteerMult;
            float ratio = std::fmin(limit / (fwdSpeed * fwdSpeed),
                                    1.0f);
            float steerLimit = std::asin(ratio) /
                               (pHandling->fSteeringLock *
                                3.1415927f / 180.0f);
            if ((m_fSteerAngle < 0.0f &&
                 RideAnimData.m_fLeanAngle < 0.0f) ||
                (m_fSteerAngle > 0.0f &&
                 RideAnimData.m_fLeanAngle > 0.0f))
                steerLimit *= 2.0f;
            barSteer = m_fSteerAngle *
                       std::fmin(steerLimit, 1.0f);
        } else {
            barSteer = m_fSteerAngle;
        }
        if (GetStatus() < 8)
            RideAnimData.m_fBarSteerAngle = barSteer;
        else
            RideAnimData.m_fBarSteerAngle = barSteer;

        CVector oldSpeed = m_vecMoveSpeed;
        bool frontDrive = !(pHandling->hFlags & 0x800000);
        if (frontDrive &&
            (m_aWheelCounts[0] > 0.0f ||
             m_aWheelCounts[1] > 0.0f)) {
            float sinSteer = std::sin(barSteer);
            float cosSteer = std::cos(barSteer);
            CVector forward = Multiply3x3(
                *m_pMat, CVector(-sinSteer, cosSteer, 0.0f));
            CVector normal =
                m_aWheelColPoints[frontWheel].m_vecNormal;
            forward = VecSub(forward,
                             VecScale(normal, Dot(forward, normal)));
            forward.Normalise();
            CVector right = CrossProduct(forward, normal);
            right.Normalise();
            if (gettingPickedUp)
                right.z = 0.0f;
            fThrust = 0.0f;
            At<uint8>(&m_aWheelColPoints[frontWheel], 0x20) = 0x3C;
            float adhesive = adhesionBase *
                             g_surfaceInfos.GetAdhesiveLimit(
                                 m_aWheelColPoints[frontWheel]);
            float slide = 1.0f;
            if (m_fBrakingSlide > 0.0f) {
                int32 group = g_surfaceInfos.GetAdhesionGroup(
                    At<uint8>(&m_aWheelColPoints[frontWheel],
                              0x23));
                if (group >= 1 && group <= 4)
                    slide = 0.7f;
            }
            if (GetStatus() <= 7)
                adhesive *= g_surfaceInfos.GetWetMultiplier(
                    At<uint8>(&m_aWheelColPoints[frontWheel],
                              0x23));
            if (m_nWheelStatus[0] == 1)
                adhesive *= 0.4f;
            WheelState[0] = m_aWheelState[0];
            CVector speed = GetSpeed(frontOffset);
            if (m_aGroundPhysicalPtrs[frontWheel])
                speed = VecSub(speed,
                               m_aGroundPhysicalPtrs[frontWheel]
                                   ->GetSpeed(
                                       m_aGroundOffsets[frontWheel]));
            ProcessBikeWheel(
                forward, right, speed, frontOffset, 2,
                driveForce * frontBrake, brakeForce * frontBrake,
                adhesive * tractionBias, slide, 0,
                &m_aWheelAngularVelocity[0], &WheelState[0],
                BIKE_WHEEL_F_STD, m_nWheelStatus[0]);
            if ((extraFlags & 4) &&
                (WheelState[0] == WS_SPINNING ||
                 WheelState[0] == WS_SKIDDING))
                WheelState[0] = WS_ROLLING;
        } else {
            m_aWheelAngularVelocity[0] *= 0.95f;
            m_aWheelPitchAngles[0] +=
                m_aWheelAngularVelocity[0];
        }

        if (m_aWheelCounts[2] > 0.0f ||
            m_aWheelCounts[3] > 0.0f) {
            CVector forward = ForwardOf(*m_pMat);
            CVector right = RightOf(*m_pMat);
            CVector normal =
                m_aWheelColPoints[rearWheel].m_vecNormal;
            forward = VecSub(forward,
                             VecScale(normal, Dot(forward, normal)));
            forward.Normalise();
            right = CrossProduct(forward, normal);
            right.Normalise();
            if (gettingPickedUp)
                right.z = 0.0f;
            float rearDriveForce = driveForce;
            float rearBrakeForce = brakeForce;
            if (m_nVehicleFlags.bIsHandbrakeOn) {
                m_fTyreTemp = 1.0f;
                rearDriveForce = 20000.0f;
            } else if (nBrakesOn != 0) {
                ApplyTurnForce(
                    VecScale(RightOf(*m_pMat),
                             m_fSteerAngle * m_fTurnMass *
                                 -0.0007f *
                                 CTimer::ms_fTimeStep),
                    VecAdd(PosOf(*m_pMat), m_vecCOM));
                rearDriveForce = 0.0f;
                rearBrakeForce = 0.0f;
            } else if (m_fTyreTemp < 1.0f &&
                       m_fGasPedal > 0.75f) {
                ApplyTurnForce(
                    VecScale(RightOf(*m_pMat),
                             (m_fSteerAngle -
                              m_fTyreTemp * m_fSteerAngle) *
                                 m_fTurnMass * -0.0007f *
                                 CTimer::ms_fTimeStep),
                    VecAdd(PosOf(*m_pMat), m_vecCOM));
            }
            float oldThrust = fThrust;
            fThrust = driveForce;
            if (oldThrust <= 0.0f && driveForce > 0.0f)
                rearDriveForce = 0.0f;
            At<uint8>(&m_aWheelColPoints[rearWheel], 0x20) = 0x3C;
            float adhesive = adhesionBase *
                             g_surfaceInfos.GetAdhesiveLimit(
                                 m_aWheelColPoints[rearWheel]);
            float slide = 1.0f;
            if (m_fBrakingSlide > 0.0f) {
                int32 group = g_surfaceInfos.GetAdhesionGroup(
                    At<uint8>(&m_aWheelColPoints[rearWheel],
                              0x23));
                if (group >= 1 && group <= 4)
                    slide = 0.7f;
            }
            if (GetStatus() <= 7)
                adhesive *= g_surfaceInfos.GetWetMultiplier(
                    At<uint8>(&m_aWheelColPoints[rearWheel],
                              0x23));
            if (m_nWheelStatus[1] == 1)
                adhesive *= 0.4f;
            WheelState[1] = m_aWheelState[1];
            CVector speed = GetSpeed(rearOffset);
            if (m_aGroundPhysicalPtrs[rearWheel])
                speed = VecSub(speed,
                               m_aGroundPhysicalPtrs[rearWheel]
                                   ->GetSpeed(
                                       m_aGroundOffsets[rearWheel]));
            ProcessBikeWheel(
                forward, right, speed, rearOffset, 2,
                rearDriveForce * rearBrake,
                rearBrakeForce * rearBrake,
                adhesive * rearTraction, slide, 1,
                &m_aWheelAngularVelocity[1], &WheelState[1],
                BIKE_WHEEL_R_STD, m_nWheelStatus[1]);
            if ((extraFlags & 4) &&
                (WheelState[1] == WS_SPINNING ||
                 WheelState[1] == WS_SKIDDING))
                WheelState[1] = WS_ROLLING;
        } else if (!m_nVehicleFlags.bIsHandbrakeOn) {
            if (driveForce > 0.0f) {
                if (m_aWheelAngularVelocity[1] < 1.0f)
                    m_aWheelAngularVelocity[1] -= 0.1f;
            } else if (driveForce < 0.0f) {
                if (m_aWheelAngularVelocity[1] > -1.0f)
                    m_aWheelAngularVelocity[1] += 0.05f;
            }
            m_aWheelPitchAngles[1] +=
                m_aWheelAngularVelocity[1] *
                CTimer::ms_fTimeStep;
        } else {
            m_aWheelAngularVelocity[1] = 0.0f;
            m_aWheelPitchAngles[1] +=
                m_aWheelAngularVelocity[1] *
                CTimer::ms_fTimeStep;
        }

        if (nBrakesOn != 0 && m_aWheelState[1] == WS_SPINNING) {
            m_fTyreTemp -= CTimer::ms_fTimeStep * 0.002f;
            if (m_fTyreTemp < 0.0f)
                m_fTyreTemp = 0.0f;
        } else if (m_fTyreTemp < 1.0f) {
            m_fTyreTemp += CTimer::ms_fTimeStep * 0.005f;
        }

        if ((pHandling->hFlags & 0x800000) &&
            (m_aWheelCounts[0] > 0.0f ||
             m_aWheelCounts[1] > 0.0f)) {
            float sinSteer = std::sin(barSteer);
            float cosSteer = std::cos(barSteer);
            CVector forward = Multiply3x3(
                *m_pMat, CVector(-sinSteer, cosSteer, 0.0f));
            CVector normal =
                m_aWheelColPoints[frontWheel].m_vecNormal;
            forward = VecSub(forward,
                             VecScale(normal, Dot(forward, normal)));
            forward.Normalise();
            CVector right = CrossProduct(forward, normal);
            right.Normalise();
            fThrust = 0.0f;
            At<uint8>(&m_aWheelColPoints[frontWheel], 0x20) = 0x3C;
            float adhesive = adhesionBase *
                             g_surfaceInfos.GetAdhesiveLimit(
                                 m_aWheelColPoints[frontWheel]);
            float slide = 1.0f;
            if (m_fBrakingSlide > 0.0f) {
                int32 group = g_surfaceInfos.GetAdhesionGroup(
                    At<uint8>(&m_aWheelColPoints[frontWheel],
                              0x23));
                if (group >= 1 && group <= 4)
                    slide = 0.7f;
            }
            if (GetStatus() <= 7)
                adhesive *= g_surfaceInfos.GetWetMultiplier(
                    At<uint8>(&m_aWheelColPoints[frontWheel],
                              0x23));
            if (m_nWheelStatus[0] == 1)
                adhesive *= 0.4f;
            WheelState[0] = m_aWheelState[0];
            CVector speed = GetSpeed(frontOffset);
            if (m_aGroundPhysicalPtrs[frontWheel])
                speed = VecSub(speed,
                               m_aGroundPhysicalPtrs[frontWheel]
                                   ->GetSpeed(
                                       m_aGroundOffsets[frontWheel]));
            ProcessBikeWheel(
                forward, right, speed, frontOffset, 2,
                driveForce * frontBrake, brakeForce * frontBrake,
                adhesive * tractionBias, slide, 0,
                &m_aWheelAngularVelocity[0], &WheelState[0],
                BIKE_WHEEL_F_STD, m_nWheelStatus[0]);
            if ((extraFlags & 4) &&
                (WheelState[0] == WS_SPINNING ||
                 WheelState[0] == WS_SKIDDING))
                WheelState[0] = WS_ROLLING;
        } else if (pHandling->hFlags & 0x800000) {
            m_aWheelAngularVelocity[0] *= 0.95f;
            m_aWheelPitchAngles[0] +=
                m_aWheelAngularVelocity[0] *
                CTimer::ms_fTimeStep;
        }

        for (int32 i = 0; i < 4; i++)
            m_aGroundPhysicalPtrs[i] = nullptr;

        float sitBlend = 0.0f;
        if (pDriver) {
            auto* assoc = RpAnimBlendClumpGetAssociation(
                reinterpret_cast<RpClump*>(pDriver->m_pRwObject),
                0xC3);
            if (assoc)
                sitBlend = assoc->m_fBlendAmount * 0.17453294f;
        }
        if (gettingPickedUp) {
            m_vecAveGroundNormal = CVector(0.0f, 0.0f, 1.0f);
            CVector right = CrossProduct(ForwardOf(*m_pMat),
                                         m_vecAveGroundNormal);
            right.Normalise();
            m_vecAveGroundNormal =
                CrossProduct(right, ForwardOf(*m_pMat));
            m_vecAveGroundNormal.Normalise();
        }
        if (!stabilise && !m_nBikeFlags.bGettingPickedUp) {
            if (m_nBikeFlags.bOnSideStand) {
                float p = std::pow(0.97f, CTimer::ms_fTimeStep);
                float lean =
                    std::asin(Clamp(m_pMat->zx, -1.0f, 1.0f)) +
                    0.2617994f + sitBlend;
                RideAnimData.m_fDesiredLeanAngle =
                    lean - p * (lean +
                                RideAnimData.m_fDesiredLeanAngle);
            } else {
                RideAnimData.m_fDesiredLeanAngle *=
                    std::pow(0.95f, CTimer::ms_fTimeStep);
            }
            RideAnimData.m_fLeanAngle =
                RideAnimData.m_fDesiredLeanAngle;
        } else {
            m_vecGroundRight = CrossProduct(ForwardOf(*m_pMat),
                                            m_vecAveGroundNormal);
            m_vecGroundRight.Normalise();
            float leanInput = 0.0f;
            if (At<void*>(this, 0x150) == nullptr &&
                nNoOfContactWheels > 0) {
                CVector delta;
                if (At<uint8>(this, 0x64) & 0x04) {
                    delta = VecSub(oldSpeed,
                                   m_vecOldSpeedForPlayback);
                    m_vecOldSpeedForPlayback = oldSpeed;
                } else {
                    delta = VecSub(m_vecMoveSpeed, oldSpeed);
                }
                leanInput = Dot(delta, m_vecGroundRight) /
                            (std::fmax(CTimer::ms_fTimeStep, 0.01f) *
                             0.008f);
            } else if (nNoOfContactWheels == 0) {
                leanInput = -0.5f * m_fSteerAngle /
                            (pHandling->fSteeringLock *
                             3.1415927f / 180.0f) *
                            0.008f * CTimer::ms_fTimeStep;
            }
            float maxBank = pBikeHandling->fMaxBankAngle;
            if (m_nWheelStatus[0] == 1)
                maxBank *= 0.4f;
            float clamped = Clamp(leanInput, -maxBank, maxBank);
            float p = std::pow(pBikeHandling->fDesLeanReturnFrac,
                               CTimer::ms_fTimeStep);
            float desired = std::asin(clamped) - sitBlend;
            RideAnimData.m_fDesiredLeanAngle =
                desired -
                p * (desired - RideAnimData.m_fDesiredLeanAngle);
            RideAnimData.m_fLeanAngle =
                RideAnimData.m_fDesiredLeanAngle;
        }

        m_aWheelState[0] = WheelState[0];
        m_aWheelState[1] = WheelState[1];
        if (m_aWheelState[1] == WS_SPINNING && m_fGasPedal == 0.0f)
            m_aWheelState[1] = WS_ROLLING;
        if (GetStatus() <= 7)
            ProcessSirenAndHorn(true);
        else if (m_cHorn != 0)
            m_cHorn--;
    }

tail:
    if (m_nHealth < 250.0f && GetStatus() != 5) {
        if (m_vehicleType != 10 && m_pRwObject &&
            !m_fxSysEngFire) {
            const CVector& dummy = At<CVector>(
                At<void*>(ModelInfo(this), 0x90), 0x54);
            m_fxSysEngFire = g_fxMan.CreateFxSystem(
                const_cast<char*>("fire_bike"),
                reinterpret_cast<RwV3d*>(
                    const_cast<CVector*>(&dummy)),
                &reinterpret_cast<RpClump*>(m_pRwObject)
                     ->frame->modelling,
                0);
            if (m_fxSysEngFire) {
                m_fxSysEngFire->Play();
                EventVehicleOnFire event;
                EventVehicleOnFireCtor(&event, this);
                GetEventGlobalGroup()->Add(
                    *reinterpret_cast<CEvent*>(&event), false);
                EventVehicleOnFireDtor(&event);
            }
        }
        m_BlowUpTimer += static_cast<float>(
            static_cast<uint32>(CTimer::ms_fTimeStep / 50.0f *
                                1000.0f));
        if (m_BlowUpTimer > 5000.0f)
            BlowUpCar(pEntityThatSetUsOnFire, 0);
    } else {
        m_BlowUpTimer = 0.0f;
        if (m_fxSysEngFire) {
            m_fxSysEngFire->Kill();
            m_fxSysEngFire = nullptr;
        }
    }
    ProcessDelayedExplosion();

    {
        float speedSq = Dot(m_vecMoveSpeed, m_vecMoveSpeed);
        float bump = 0.0f;
        float roughness = 0.0f;
        for (int32 i = 0; i < 4; i++) {
            float ratio = m_aWheelRatios[i];
            float history = m_aRatioHistory[i];
            if (speedSq > 0.04f && history - ratio > 0.3f &&
                GetStatus() == 0)
                bump = std::fmax(bump, history - ratio);
            if (ratio < 1.0f && GetStatus() <= 7)
                roughness = std::fmax(
                    roughness,
                    g_surfaceInfos.GetRoughness(
                        At<uint8>(&m_aWheelColPoints[i], 0x23)) *
                        0.1f);
            m_aRatioHistory[i] = ratio;
            m_aWheelRatios[i] = 1.0f;
        }
        bool shakePhase =
            (CTimer::m_snTimeInMilliseconds & 0x7FF) > 0x320;
        float shakeBump = shakePhase ? 0.0f : bump;
        float shakeRough = shakePhase ? roughness : 0.0f;
        if ((shakeBump > 0.0f || shakeRough > 0.0f) &&
            GetStatus() <= 7 && speedSq > 0.01f) {
            float speed = std::sqrt(speedSq);
            int32 shakeTime;
            float shakeFreq;
            if (shakeBump > 0.0f) {
                float v = std::fmin(
                    shakeBump * 200.0f * speed * 2000.0f /
                            m_fMass +
                        100.0f,
                    20000.0f);
                shakeTime = static_cast<int32>(v);
                shakeFreq = CTimer::ms_fTimeStep * 20000.0f /
                            shakeTime;
            } else {
                float v = std::fmin(
                    shakeRough * 200.0f * speed * 2000.0f /
                            m_fMass +
                        40.0f,
                    150.0f);
                shakeTime = static_cast<int32>(v);
                shakeFreq = CTimer::ms_fTimeStep * 5000.0f /
                            shakeTime;
            }
            CPad::GetPad(0)->StartShake(
                static_cast<int16>(shakeFreq),
                static_cast<uint8>(shakeTime), 0);
        }
    }

    At<uint64>(this, 0x568) &= ~0x210000001ull;
    if (!(At<uint8>(this, 0x569) & 0x20))
        CCarCtrl::ScanForPedDanger(this);
    if ((At<uint32>(this, 0x64) & 0x0C) == 0x0C) {
        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    } else if (!skipPhysics &&
               (m_fGasPedal == 0.0f || GetStatus() == 5) &&
               std::fabs(fThrust) < 0.005f &&
               std::fabs(m_vecMoveSpeed.y) < 0.005f &&
               std::fabs(m_vecMoveSpeed.z) < 0.005f &&
               !(m_fDamageImpulseMagnitude > 0.0f &&
                 m_pDamageEntity == FindPlayerPed(-1))) {
        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        m_vecTurnSpeed.z = 0.0f;
    }

    if (!stabilise && !m_nBikeFlags.bGettingPickedUp &&
        !m_nBikeFlags.bOnSideStand)
        return;
    {
        float dot = Clamp(Dot(m_vecAveGroundNormal,
                              RightOf(*m_pMat)),
                          -1.0f, 1.0f);
        CVector comWorld = Multiply3x3(*m_pMat, m_vecCOM);
        CVector point = VecAdd(comWorld, RightOf(*m_pMat));
        float factor = (extraFlags & 2) ? -0.07f : -0.1f;
        ApplyTurnForce(
            VecScale(UpOf(*m_pMat),
                     dot * factor * m_fTurnMass *
                         CTimer::ms_fTimeStep),
            point);
        if (extraFlags & 2)
            m_nBikeFlags.bOnSideStand = false;
    }
    if (GetStatus() > 7)
        return;
    bool wheelie = m_aWheelCounts[0] <= 0.0f &&
                   m_aWheelCounts[1] <= 0.0f && m_pMat->zy > 0.0f &&
                   (m_aWheelCounts[2] > 0.0f ||
                    m_aWheelCounts[3] > 0.0f);
    bool stoppie = !wheelie && m_aWheelCounts[2] <= 0.0f &&
                   m_aWheelCounts[3] <= 0.0f && m_pMat->zy < 0.0f &&
                   (m_aWheelCounts[0] > 0.0f ||
                    m_aWheelCounts[1] > 0.0f);
    if (!wheelie && !stoppie)
        return;
    float balance = wheelie
                        ? pBikeHandling->fWheelieBalancePoint
                        : pBikeHandling->fStoppieBalancePoint;
    float diff = balance - m_pMat->zy;
    float amount;
    if (diff > 0.15f)
        amount = std::fmax(0.3f - diff, 0.0f);
    else if (wheelie && diff < -0.08f)
        amount = std::fmin(-0.14f - diff, 0.0f);
    else if (!wheelie && diff < -0.15f)
        amount = std::fmin(-0.3f - diff, 0.0f);
    else
        amount = diff;
    float speed = std::fmin(Magnitude(m_vecMoveSpeed), 0.3f);
    float balanceMult = wheelie
                            ? pBikeHandling->fRearBalanceMult
                            : pBikeHandling->fFrontBalanceMult;
    float force = amount * balanceMult * speed *
                  CStats::GetFatAndMuscleModifier(
                      static_cast<eStatModAbilities>(12));
    CVector comWorld = Multiply3x3(*m_pMat, m_vecCOM);
    ApplyTurnForce(
        VecScale(UpOf(*m_pMat),
                 force * m_fTurnMass * CTimer::ms_fTimeStep *
                     0.5f),
        VecAdd(comWorld, ForwardOf(*m_pMat)));
    if (wheelie) {
        ApplyTurnForce(
            VecScale(RightOf(*m_pMat),
                     RideAnimData.m_fBarSteerAngle *
                         pBikeHandling->fWheelieSteerMult *
                         m_fTurnMass * CTimer::ms_fTimeStep *
                         0.5f),
            VecAdd(comWorld, ForwardOf(*m_pMat)));
        float moveForce = Magnitude(m_vecMoveSpeed) * 0.01f *
                          CTimer::ms_fTimeStep *
                          RideAnimData.m_fBarSteerAngle *
                          pBikeHandling->fWheelieSteerMult *
                          m_fMass;
        ApplyMoveForce(VecScale(RightOf(*m_pMat),
                                moveForce *
                                    Magnitude(m_vecMoveSpeed)));
        RideAnimData.m_fLeanAngle +=
            CTimer::ms_fTimeStep * -0.1f *
            RideAnimData.m_fBarSteerAngle;
    } else {
        float rightSpeed = Dot(m_vecMoveSpeed, RightOf(*m_pMat));
        CVector axis = CrossProduct(CVector(0.0f, 0.0f, 1.0f),
                                    m_vecAveGroundNormal);
        axis.Normalise();
        ApplyTurnForce(
            VecScale(RightOf(*m_pMat),
                     rightSpeed * -0.05f * m_fTurnMass *
                         CTimer::ms_fTimeStep),
            VecScale(axis, -1.0f));
    }
}
