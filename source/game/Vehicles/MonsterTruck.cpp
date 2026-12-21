// CMonsterTruck — see MonsterTruck.h for scope/status.
// Bodies from the arm64 disassembly of the locked target
// build; addresses in the header. gta-reversed PC
// MonsterTruck.cpp was the logic reference; where mobile
// differs (constants, quirks) the disassembly wins and the
// difference is noted. Status: reversed, NOT verified on
// device.

#include "MonsterTruck.h"

#include <cmath>

namespace {

// The wheel-extension loop of ExtendSuspension, inlined by
// the original into ProcessControl and
// ProcessControlCollisionCheck as well. The delta's
// multiplication order differs between the inlined copies
// (timeStep * (rate * radius)) and ExtendSuspension itself
// ((rate * radius) * timeStep), TERAMATI, so callers
// compute it.
void ExtendWheels(CMonsterTruck& truck, float delta) {
    for (int32 i = 0; i < 4; ++i) {
        float height = truck.m_aWheelSuspensionHeights[i] - delta;
        truck.m_aWheelSuspensionHeights[i] = height;
        if (height < truck.m_fLineLength[i])
            truck.m_aWheelSuspensionHeights[i] =
                truck.m_fLineLength[i];
        else if (!(height <= truck.m_fSuspensionLength[i]))
            truck.m_aWheelSuspensionHeights[i] =
                truck.m_fSuspensionLength[i];
        truck.m_aWheelRatios[i] = 1.0f;
    }
}

// Ratio recompute shared by ProcessControl (clampLow) and
// ProcessControlCollisionCheck (no clamp, quirk TERAMATI:
// a negative ratio survives there). The numerator is
// stored into the ratio before being overwritten by the
// quotient in the original; kept.
void RecomputeRatios(CMonsterTruck& truck, bool clampLow) {
    for (int32 i = 0; i < 4; ++i) {
        if (!(truck.m_aWheelRatios[i] >= 1.0f)) {
            float numerator = truck.m_fSuspensionLength[i] -
                              truck.m_aWheelSuspensionHeights[i];
            truck.m_aWheelRatios[i] = numerator;
            float ratio = numerator /
                          (truck.m_fSuspensionLength[i] -
                           truck.m_fLineLength[i]);
            truck.m_aWheelRatios[i] =
                clampLow && !(ratio >= 0.0f) ? 0.0f : ratio;
        } else {
            truck.m_aWheelRatios[i] = 1.0f;
        }
    }
}

float Magnitude(const CVector& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

} // namespace

float CMonsterTruck::DUMPER_COL_ANGLEMULT = 0.0002f;
float fWheelExtensionRate = 0.1f;

// 0x697D68. CAutomobile ctor with setupSuspensionLines=
// false, big-tyre compression reset, own
// SetupSuspensionLines (direct call), then m_vehicleType
// = 1 and bIsMonsterTruck. m_baseVehicleType is NOT set
// (stays whatever CAutomobile left, quirk TERAMATI).
CMonsterTruck::CMonsterTruck(int32 modelIndex, uint8 createdBy)
    : CAutomobile(modelIndex, createdBy, 0) {
    for (int32 i = 0; i < 4; ++i)
        m_aBigTyreCompression[i] = 1.0f;
    SetupSuspensionLines();
    m_vehicleType = 1;
    m_nAutomobileFlags.bIsMonsterTruck = true;
}

// 0x697DC4 (D0 0x697DC8 adds CVehicle::operator delete).
// Nothing of its own; the CAutomobile base dtor runs.
CMonsterTruck::~CMonsterTruck() = default;

// 0x697DEC. Unlike CAutomobile, the suspension "lengths"
// are absolute wheel z positions (wheelPos.z + handling
// limits) and the col model gets 4 CColDisks instead of
// lines. The disk array is (re)allocated unless one
// already exists AND m_useDisksNotLines is set; an
// existing line array is freed through the same pointer
// (quirk TERAMATI). Piece types end up 13/15/14/16.
void CMonsterTruck::SetupSuspensionLines() {
    CVehicleModelInfo* modelInfo =
        reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    CColModel* colModel = modelInfo->m_pColModel;
    m_fWheelRadius = modelInfo->m_wheelScale * 0.5f;
    CCollisionData* colData = colModel->m_pColData;
    if (!colData->m_pDiskArray || !colData->m_useDisksNotLines) {
        if (colData->m_pDiskArray)
            CMemoryMgr::Free(colData->m_pDiskArray);
        colData->m_useDisksNotLines = 1;
        colData->m_nNoOfDisks = 4;
        colData->m_pDiskArray = reinterpret_cast<CColDisk*>(
            CMemoryMgr::Malloc(4 * sizeof(CColDisk)));
    }

    static const uint8 pieceTypes[3] = {15, 14, 16};
    for (int32 i = 0; i < 4; ++i) {
        CVector wheelPos;
        modelInfo->GetWheelPosn(i, wheelPos, false);
        CColDisk& disk = colData->m_pDiskArray[i];
        disk.Set(m_fWheelRadius, wheelPos,
                 CVector(i < 2 ? -1.0f : 1.0f, 0.0f, 0.0f),
                 m_fWheelRadius * 0.6f, 60, 13, 255);
        if (i > 0)
            disk.m_data.m_nPieceType = pieceTypes[i - 1];
        m_fSuspensionLength[i] =
            wheelPos.z + pHandling->fSuspensionUpperLimit;
        m_fLineLength[i] =
            wheelPos.z + pHandling->fSuspensionLowerLimit;
    }

    float springFactor =
        1.0f + 1.0f / (pHandling->fSuspensionForce * -4.0f);
    // Orig fnmsub 0x697F68 is (suspLen-lineLen)*spring
    // - suspLen, then fadd wheelRadius; wheel heights
    // fnmsub 0x697F80.. wheelScale*0.5 - height. Rev
    // had both signs flipped (batch53 suspension diff).
    float height = m_fWheelRadius + std::fma(
        m_fSuspensionLength[0] - m_fLineLength[0],
        springFactor, -m_fSuspensionLength[0]);
    m_fHeightAboveRoad = height;
    m_fRearHeightAboveRoad = height;
    for (int32 i = 0; i < 4; ++i) {
        m_aWheelRatios[i] = 1.0f;
        m_aWheelSuspensionHeights[i] = std::fma(
            modelInfo->m_wheelScale, 0.5f, -height);
    }

    if (!(height - m_fWheelRadius >=
          colModel->m_boxBound.m_vecMin.z))
        colModel->m_boxBound.m_vecMin.z = height - m_fWheelRadius;
    float minMag = Magnitude(colModel->m_boxBound.m_vecMin);
    float maxMag = Magnitude(colModel->m_boxBound.m_vecMax);
    float boundMag = minMag > maxMag ? minMag : maxMag;
    if (colModel->m_sphereBound.m_fRadius < boundMag)
        colModel->m_sphereBound.m_fRadius = boundMag;
}

// 0x698054. CAutomobile reset, then heights back to the
// line lengths and big-tyre compression to 1. The
// compression array is written here and in the ctor only;
// nothing in this class reads it (TERAMATI).
void CMonsterTruck::ResetSuspension() {
    CAutomobile::ResetSuspension();
    for (int32 i = 0; i < 4; ++i) {
        m_aWheelSuspensionHeights[i] = m_fLineLength[i];
        m_aBigTyreCompression[i] = 1.0f;
    }
}

// 0x698090. Ratios are recomputed (clamped at 0) before
// CAutomobile::ProcessControl; afterwards the suspension
// extends unless postponed or completely stationary
// (move and turn speed all exactly zero).
void CMonsterTruck::ProcessControl() {
    RecomputeRatios(*this, true);
    CAutomobile::ProcessControl();
    if (!m_nFlags.bWasPostponed &&
        (m_vecMoveSpeed.x != 0.0f || m_vecMoveSpeed.y != 0.0f ||
         m_vecMoveSpeed.z != 0.0f || m_vecTurnSpeed.x != 0.0f ||
         m_vecTurnSpeed.y != 0.0f || m_vecTurnSpeed.z != 0.0f)) {
        ExtendWheels(*this, CTimer::ms_fTimeStep *
                                (fWheelExtensionRate *
                                 m_fWheelRadius));
    }
}

// 0x6982E8
void CMonsterTruck::ExtendSuspension() {
    ExtendWheels(*this, fWheelExtensionRate * m_fWheelRadius *
                            CTimer::ms_fTimeStep);
}

// 0x6983D0. Extension first (inlined, ProcessControl's
// multiplication order), then the CAutomobile check, then
// ratios recomputed without the low clamp.
void CMonsterTruck::ProcessControlCollisionCheck(bool a) {
    ExtendWheels(*this, CTimer::ms_fTimeStep *
                            (fWheelExtensionRate *
                             m_fWheelRadius));
    CAutomobile::ProcessControlCollisionCheck(a);
    RecomputeRatios(*this, false);
}

// 0x69859C. Spring collision + dampening per wheel with
// ratio < 1, then a crush/force pass over whatever
// vehicle each wheel stands on. m_pMat is dereferenced
// unchecked (quirk TERAMATI). Ground pointers are always
// cleared at the end of the last loop.
void CMonsterTruck::ProcessSuspension() {
    CVector up(m_pMat->xz, m_pMat->yz, m_pMat->zz);
    CVector position = GetPosition();
    CVector aDir[4];
    CVector aWheelPos[4];
    float aImpulse[4] = {};
    for (int32 i = 0; i < 4; ++i) {
        aDir[i] = CVector(-up.x, -up.y, -up.z);
        if (!(m_aWheelRatios[i] >= 1.0f)) {
            const CVector& point =
                m_aWheelColPoints[i].m_vecPosition;
            aWheelPos[i] = CVector(point.x - position.x,
                                   point.y - position.y,
                                   point.z - position.z);
        } else {
            aWheelPos[i] = CVector(0.0f, 0.0f, 0.0f);
        }
    }

    for (int32 i = 0; i < 4; ++i) {
        if (m_aWheelRatios[i] >= 1.0f)
            continue;
        // Front wheels (0, 2) use the bias as-is, rear
        // wheels (1, 3) use 1 - bias (TERAMATI).
        float bias = (i == 1 || i == 3)
                         ? 1.0f - pHandling->fSuspensionBias
                         : pHandling->fSuspensionBias;
        ApplySpringCollisionAlt(
            pHandling->fSuspensionForce, aDir[i], aWheelPos[i],
            m_aWheelRatios[i], bias,
            m_aWheelColPoints[i].m_vecNormal, aImpulse[i]);
    }

    CVector aSpeed[4];
    for (int32 i = 0; i < 4; ++i) {
        aSpeed[i] = GetSpeed(aWheelPos[i]);
        if (m_aGroundPhysicalPtrs[i]) {
            CVector groundSpeed = m_aGroundPhysicalPtrs[i]->GetSpeed(
                m_aGroundOffsets[i]);
            aSpeed[i] = CVector(aSpeed[i].x - groundSpeed.x,
                                aSpeed[i].y - groundSpeed.y,
                                aSpeed[i].z - groundSpeed.z);
        }
        if (!(m_aWheelRatios[i] >= 1.0f) &&
            m_aWheelColPoints[i].m_vecNormal.z > 0.35f) {
            const CVector& normal =
                m_aWheelColPoints[i].m_vecNormal;
            aDir[i] = CVector(-normal.x, -normal.y, -normal.z);
        }
    }

    for (int32 i = 0; i < 4; ++i) {
        if (m_aWheelRatios[i] >= 1.0f)
            continue;
        ApplySpringDampening(pHandling->fSuspensionDamping,
                             aImpulse[i], aDir[i], aWheelPos[i],
                             aSpeed[i]);
    }

    for (int32 i = 0; i < 4; ++i) {
        CPhysical* ground = m_aGroundPhysicalPtrs[i];
        if (!(m_aWheelRatios[i] >= 1.0f) && ground &&
            ground->GetType() == 2) {
            if (!(m_aWheelRatios[i] >= 0.5f)) {
                float impulse =
                    (0.05f - m_aWheelRatios[i] * 0.05f) * m_fMass;
                static_cast<CVehicle*>(ground)->VehicleDamage(
                    impulse,
                    m_aWheelColPoints[i].m_dataB.m_nPieceType,
                    this, &m_aWheelColPoints[i].m_vecPosition,
                    &m_aWheelColPoints[i].m_vecNormal,
                    static_cast<eWeaponType>(49));
            }
            if (m_aWheelColPoints[i].m_vecNormal.z > 0.5f) {
                const CVector& normal =
                    m_aWheelColPoints[i].m_vecNormal;
                float rest = 1.0f - m_aWheelRatios[i];
                CVector force(
                    ground->m_fMass *
                        (normal.x * 0.25f * -0.05f * rest),
                    ground->m_fMass *
                        (normal.y * 0.25f * -0.05f * rest),
                    ground->m_fMass *
                        (normal.z * -0.05f * rest));
                CVector groundPos = ground->GetPosition();
                const CVector& point =
                    m_aWheelColPoints[i].m_vecPosition;
                ground->ApplyForce(
                    force,
                    CVector(point.x - groundPos.x,
                            point.y - groundPos.y,
                            point.z - groundPos.z),
                    true);
            }
        }
        m_aGroundPhysicalPtrs[i] = nullptr;
    }
}

// 0x698B2C. Heights clamped to the suspension lengths,
// CAutomobile::PreRender, transmission rotation on nodes
// 19 (front pair, flag true) and 20 (rear pair, flag
// false), and the Dumper (406) tipper rotation on node 22
// from the hydraulics counter. Node names BELUM TERBUKTI.
void CMonsterTruck::PreRender() {
    for (int32 i = 0; i < 4; ++i) {
        if (!(m_aWheelSuspensionHeights[i] <=
              m_fSuspensionLength[i]))
            m_aWheelSuspensionHeights[i] = m_fSuspensionLength[i];
    }
    CAutomobile::PreRender();
    CVehicleModelInfo* modelInfo =
        reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    CMatrix matrix;
    CVector wheelPos;
    modelInfo->GetWheelPosn(0, wheelPos, false);
    SetTransmissionRotation(m_aCarNodes[19],
                            m_aWheelSuspensionHeights[0],
                            m_aWheelSuspensionHeights[2], wheelPos,
                            true);
    modelInfo->GetWheelPosn(1, wheelPos, false);
    SetTransmissionRotation(m_aCarNodes[20],
                            m_aWheelSuspensionHeights[1],
                            m_aWheelSuspensionHeights[3], wheelPos,
                            false);
    if (static_cast<uint16>(m_nModelIndex) == 406 &&
        m_aCarNodes[22]) {
        SetComponentRotation(
            m_aCarNodes[22], 0,
            DUMPER_COL_ANGLEMULT *
                static_cast<float>(m_nSuspensionHydraulics),
            true);
    }
}

// 0x698F48 / 0x698F50. Weak in the original (inlined from
// the header); strong definitions here, as in QuadBike.
// Monster tyres never burst and the wheel col model is
// never set up through this path.
bool CMonsterTruck::SetUpWheelColModel(CColModel*) {
    return false;
}

bool CMonsterTruck::BurstTyre(uint8, bool) {
    return false;
}

// 0x698C6C. Disk-based variant of the CAutomobile
// collision pass: ProcessColModels writes new wheel
// heights into a local copy, wheels whose height grew
// adopt it with ratio 0. Quirks TERAMATI vs CAutomobile:
// status 2 (not 1) suppresses bVehicleColProcessed, own
// matrix is used unchecked (only the other entity's is
// allocated), the ground reference is registered without
// cleaning up the old one or checking for the same
// entity, m_nNoOfDisks is restored to a hardcoded 4, and
// there is no towing/hydraulics handling.
int32 CMonsterTruck::ProcessEntityCollision(CEntity* entity,
                                            CColPoint* colPoints) {
    if (GetStatus() != 2)
        m_nVehicleFlags.bVehicleColProcessed = true;
    CColModel& colModel = GetColModel();
    CCollisionData* colData = colModel.m_pColData;
    float aHeights[4];
    for (int32 i = 0; i < 4; ++i)
        aHeights[i] = m_aWheelSuspensionHeights[i];
    if (m_nPhysicalFlags.bSkipLineCol ||
        m_nPhysicalFlags.bHalfSpeedCollision ||
        entity->GetType() == 3)
        colData->m_nNoOfDisks = 0;

    CMatrix& entityMatrix = entity->GetMatrix();
    int32 numColPoints = CCollision::ProcessColModels(
        *m_pMat, colModel, entityMatrix, entity->GetColModel(),
        colPoints, m_aWheelColPoints, aHeights, false);

    int32 processedWheels = 0;
    if (colData->m_nNoOfDisks) {
        for (int32 i = 0; i < 4; ++i) {
            if (!(aHeights[i] > m_aWheelSuspensionHeights[i]))
                continue;
            if (numColPoints != 0 && !m_nFlags.bUsesCollision)
                continue;
            m_aWheelRatios[i] = 0.0f;
            m_aWheelSuspensionHeights[i] = aHeights[i];
            ++processedWheels;
            m_storedCollisionLighting[i] =
                m_aWheelColPoints[i].m_dataB.m_lighting;
            int32 type = entity->GetType();
            if (type == 4 || type == 2) {
                m_aGroundPhysicalPtrs[i] =
                    static_cast<CPhysical*>(entity);
                entity->RegisterReference(
                    reinterpret_cast<CEntity**>(
                        &m_aGroundPhysicalPtrs[i]));
                CVector entityPos = entity->GetPosition();
                const CVector& point =
                    m_aWheelColPoints[i].m_vecPosition;
                m_aGroundOffsets[i] =
                    CVector(point.x - entityPos.x,
                            point.y - entityPos.y,
                            point.z - entityPos.z);
                if (type == 2)
                    m_storedCollisionLighting[i] =
                        static_cast<CVehicle*>(entity)
                            ->m_storedCollisionLighting[i];
            }
            m_LastMaterialToHaveBeenStandingOn =
                m_aWheelColPoints[i].m_dataB.m_nSurfaceType;
            if (type == 1) {
                pEntityWeAreOnForVisibilityCheck = entity;
                m_nFlags.bTunnel = entity->m_nFlags.bTunnel;
                m_nFlags.bTunnelTransition =
                    entity->m_nFlags.bTunnelTransition;
            }
        }
    } else {
        colData->m_nNoOfDisks = 4;
    }

    if (numColPoints <= 0 && processedWheels < 1)
        return numColPoints;
    AddCollisionRecord(entity);
    if (entity->GetType() != 1)
        static_cast<CPhysical*>(entity)->AddCollisionRecord(this);
    if (numColPoints >= 1 &&
        (entity->GetType() == 1 ||
         (entity->GetType() == 4 &&
          static_cast<CPhysical*>(entity)
              ->m_nPhysicalFlags.bInfiniteMass)))
        m_nFlags.bHasHitWall = true;
    return numColPoints;
}
