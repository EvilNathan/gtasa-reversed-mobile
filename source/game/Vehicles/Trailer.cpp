// CTrailer — see Trailer.h for scope/status. Bodies from the
// arm64 disassembly of the locked target build; addresses in
// the header. gta-reversed PC Trailer.cpp was the logic
// reference; where mobile differs (constants, quirks) the
// disassembly wins and the difference is noted.
// Status: reversed, NOT verified on device.

#include "Trailer.h"

#include <cmath>
#include <cstring>

namespace {

// Raw-offset access for fields of stand-in / partial classes
// (RwFrame, the audio entity member) whose layouts are not
// reversed yet; offsets TERAMATI at each use site.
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

// Position reference exactly as the original computes it
// (m_pMat ? &m_pMat->tx : &m_transform.m_translate).
CVector& PosRef(CPlaceable* p) {
    return p->m_pMat ? *reinterpret_cast<CVector*>(&p->m_pMat->tx)
                     : p->m_transform.m_translate;
}

// Heading exactly as the original computes it: atan2f of the
// matrix Y axis when a matrix is allocated, else the simple
// transform heading (TERAMATI in ProcessAI/SetTowLink).
float Heading(const CPlaceable* p) {
    return p->m_pMat ? std::atan2(-p->m_pMat->xy, p->m_pMat->yy)
                     : p->m_transform.m_heading;
}

// NoSupportRequired sentinel (INFERENSI name; the -1000.0f
// comparison itself is TERAMATI at every use site).
bool NoSupport(const CTrailer* trailer) {
    return trailer->m_fSupportExtension == -1000.0f;
}

float Magnitude(const CVector& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

} // namespace

// --- Externals with conflicting partial declarations in
// Automobile.h/Vehicle.h (see Trailer.h note): asm labels carry
// the original mangled names. ---
bool IsPlaybackGoingOnForCar(CVehicle* vehicle)
    asm("_ZN17CVehicleRecording23IsPlaybackGoingOnForCarEP8CVehicle");
void AddToMovingList(CPhysical* physical)
    asm("_ZN9CPhysical15AddToMovingListEv");
void RemoveFromMovingList(CPhysical* physical)
    asm("_ZN9CPhysical20RemoveFromMovingListEv");
void AudioAddEvent(void* audio, int32 event, float volume)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");

// Statics (addresses/init values in Trailer.h).
float CTrailer::m_fTrailerSuspensionForce = 1.5f;
float CTrailer::m_fTrailerDampingForce = 0.1f;

// 0x69E6A4. CAutomobile ctor with setupSuspensionLines=false;
// the virtual SetupSuspensionLines() call below therefore
// dispatches to CTrailer's override. Models 606/607 (the
// (model & ~1) == 0x25E pair) get the no-support sentinel.
// m_fSupportStartZ is NOT initialised here (quirk: only
// SetupSuspensionLines' frame path writes it).
CTrailer::CTrailer(int32 modelIndex, uint8 createdBy)
    : CAutomobile(modelIndex, createdBy, 0) {
    m_vehicleType = 11;
    m_aSupportRatios[0] = 1.0f;
    m_aSupportRatios[1] = 1.0f;
    m_fSupportExtension = 1.0f;
    m_fSupportMinRatio = 1.0f;
    if ((m_nModelIndex & ~1) == 0x25E)
        m_fSupportExtension = -1000.0f;
    SetupSuspensionLines();
    SetStatus(4);
}

// 0x69E728 (D1/D2, tail-call to ~CAutomobile) / 0x69E72C (D0,
// then CVehicle::operator delete). No own cleanup.
CTrailer::~CTrailer() = default;

// 0x69E750. Like CAutomobile::SetupSuspensionLines but 6 lines
// (4 wheel + 2 support), front wheel scale for every wheel,
// and the support lines/height derived from the col box. The
// no-support sentinel delegates to CAutomobile wholesale.
void CTrailer::SetupSuspensionLines() {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    CColModel* colModel = &GetColModel();
    if (NoSupport(this)) {
        CAutomobile::SetupSuspensionLines();
        return;
    }
    CCollisionData* colData = colModel->m_pColData;
    if (!colData->m_pLineArray) {
        colData->m_nNoOfLines = 6;
        colData->m_pLineArray = reinterpret_cast<CColLine*>(
            CMemoryMgr::Malloc(6 * sizeof(CColLine)));
    }

    for (int32 i = 0; i < 4; ++i) {
        CVector wheelPos;
        modelInfo->GetWheelPosn(i, wheelPos, false);
        m_aWheelSuspensionHeights[i] = wheelPos.z;
        CColLine& line = colData->m_pLineArray[i];
        line.m_vecStart = CVector(
            wheelPos.x, wheelPos.y,
            wheelPos.z + pHandling->fSuspensionUpperLimit);
        line.m_vecEnd = CVector(
            wheelPos.x, wheelPos.y,
            line.m_vecStart.z +
                std::fma(modelInfo->m_wheelScale, -0.5f,
                         pHandling->fSuspensionLowerLimit -
                             pHandling->fSuspensionUpperLimit));
        m_fSuspensionLength[i] = pHandling->fSuspensionUpperLimit -
                                 pHandling->fSuspensionLowerLimit;
        m_fLineLength[i] = line.m_vecStart.z - line.m_vecEnd.z;
    }

    if (colData->m_pLineArray[0].m_vecEnd.z <
        colModel->m_boxBound.m_vecMin.z)
        colModel->m_boxBound.m_vecMin.z =
            colData->m_pLineArray[0].m_vecEnd.z;
    float minMag = Magnitude(colModel->m_boxBound.m_vecMin);
    float maxMag = Magnitude(colModel->m_boxBound.m_vecMax);
    float boundMag = minMag > maxMag ? minMag : maxMag;
    if (colModel->m_sphereBound.m_fRadius < boundMag)
        colModel->m_sphereBound.m_fRadius = boundMag;

    // Support frame (m_aCarNodes[20]): walk its parent chain
    // accumulating the modelling matrices (RwFrame +0x20,
    // parent +0x08; chain ends when the parent is the frame
    // itself, quirk) only to read the resulting tz into
    // m_fSupportStartZ. The support line positions themselves
    // come from the col box max corner either way (TERAMATI).
    if (RwFrame* frame = m_aCarNodes[20]) {
        alignas(16) uint8 matrix[0x40];
        std::memcpy(matrix, &At<uint8>(frame, 0x20), sizeof(matrix));
        for (RwFrame* parent = At<RwFrame*>(frame, 0x8); parent;) {
            RwMatrixTransform(
                reinterpret_cast<RwMatrixTag*>(matrix),
                reinterpret_cast<const RwMatrixTag*>(
                    &At<uint8>(parent, 0x20)),
                static_cast<RwOpCombineType>(2));
            RwFrame* next = At<RwFrame*>(parent, 0x8);
            parent = next == frame ? nullptr : next;
        }
        m_fSupportStartZ = At<float>(matrix, 0x38);
    }

    const CVector& boxMin = colModel->m_boxBound.m_vecMin;
    const CVector& boxMax = colModel->m_boxBound.m_vecMax;
    CColLine& support0 = colData->m_pLineArray[4];
    CColLine& support1 = colData->m_pLineArray[5];
    // Both support legs negate their box x (batch54
    // trailer ctor/suspension aux @13059: line 4
    // start.x orig=-1.0 rev=+1.0 in the symmetric
    // fixture; rev had both legs at +x).
    support0.m_vecStart = CVector(-boxMax.x, boxMax.y, boxMax.z);
    support0.m_vecEnd = CVector(-boxMax.x, boxMax.y, boxMin.z);
    // -boxMin.x, not boxMin.x (TERAMATI asymmetry).
    support1.m_vecStart = CVector(-boxMin.x, boxMax.y, boxMax.z);
    support1.m_vecEnd = CVector(-boxMin.x, boxMax.y, boxMin.z);

    float supportY = std::fabs(support0.m_vecStart.y);
    float ratio = supportY /
                  (std::fabs(colData->m_pLineArray[0].m_vecStart.y +
                             colData->m_pLineArray[1].m_vecStart.y) *
                       0.5f +
                   supportY);
    float springFactor =
        1.0f + ratio / (pHandling->fSuspensionForce * -4.0f);
    // Orig fnmsub + fmadd 0x69EA78: fnmsub is
    // suspLen*spring - lineStart.z (Rn*Rm-Ra); rev
    // sign was flipped (batch53 suspension diff).
    m_fHeightAboveRoad = std::fma(
        modelInfo->m_wheelScale, 0.5f,
        std::fma(m_fSuspensionLength[0], springFactor,
                 -colData->m_pLineArray[0].m_vecStart.z));
    m_fRearHeightAboveRoad = m_fHeightAboveRoad;

    float endFactor = 1.0f + (1.0f - ratio) /
                                 (m_fTrailerSuspensionForce * -2.0f);
    support0.m_vecEnd.z =
        support0.m_vecStart.z -
        (support0.m_vecStart.z + m_fHeightAboveRoad) / endFactor;
    support1.m_vecEnd.z = support0.m_vecEnd.z;

    // Front height used for all four (same quirk as
    // automobile); orig fnmsub 0x69EACC.. is
    // wheelScale*0.5 - height.
    for (float& height : m_aWheelSuspensionHeights)
        height = std::fma(modelInfo->m_wheelScale, 0.5f,
                          -m_fHeightAboveRoad);
}

// 0x69EB18. Support extension retracts while towed, extends
// while free (slowly below 0.1, with no upper clamp on that
// path — quirk), then both support ratios are pinned to the
// min ratio (floored at TRAILER_TOWED_MINRATIO while status
// is 10, i.e. linked).
void CTrailer::ProcessControl() {
    CAutomobile::ProcessControl();
    if (m_nFlags.bWasPostponed || NoSupport(this))
        return;
    float extension = m_fSupportExtension;
    if (extension > 0.0f && m_pTowingVehicle) {
        extension += CTimer::ms_fTimeStep * -0.002f;
        m_fSupportExtension = extension > 0.0f ? extension : 0.0f;
    } else if (extension < 1.0f && !m_pTowingVehicle) {
        if (extension > 0.1f) {
            extension += CTimer::ms_fTimeStep * 0.002f;
            m_fSupportExtension = extension < 1.0f ? extension : 1.0f;
        } else {
            m_fSupportExtension =
                extension + CTimer::ms_fTimeStep * 0.0005f;
        }
        m_nNoOfStaticFrames = 0;
    }
    float minRatio = m_fSupportExtension;
    if (GetStatus() == 10 && TRAILER_TOWED_MINRATIO > minRatio)
        minRatio = TRAILER_TOWED_MINRATIO;
    m_fSupportMinRatio = minRatio;
    m_aSupportRatios[0] = minRatio;
    m_aSupportRatios[1] = minRatio;
}

// 0x69EC18. Linked (status 10): mirror the towing vehicle's
// brake pedal, or — no-support trailers only — steer towards
// its heading. Free (status 4) with the support mostly down
// (or no support): scan for a tow link.
bool CTrailer::ProcessAI(uint32& extraHandlingFlags) {
    bool result = CAutomobile::ProcessAI(extraHandlingFlags);
    if (GetStatus() == 10) {
        if (m_pTowingVehicle) {
            if (NoSupport(this)) {
                float diff = Heading(m_pTowingVehicle) - Heading(this);
                if (diff > 3.1415927f)
                    diff -= 6.2831855f;
                else if (diff < -3.1415927f)
                    diff += 6.2831855f;
                m_fSteerAngle = diff;
            } else {
                m_fBrakePedal = m_pTowingVehicle->m_fBrakePedal;
            }
        }
    } else if (GetStatus() == 4) {
        if (m_fSupportExtension > 0.5f || NoSupport(this))
            ScanForTowLink();
    }
    return result;
}

// 0x69ED3C. Model 610 never scans (TERAMATI constant; which
// trailer that is is BELUM TERBUKTI from this binary).
void CTrailer::ScanForTowLink() {
    if (m_pTowingVehicle || IsPlaybackGoingOnForCar(this) ||
        m_nModelIndex == 610)
        return;
    CVector towBarPos(0.0f, 0.0f, 0.0f);
    if (!GetTowBarPos(towBarPos, false, this))
        return;
    int16 count = 0;
    CEntity* entities[16];
    CWorld::FindObjectsInRange(towBarPos, 10.0f, true, &count, 16,
                               entities, false, true, false, false,
                               false);
    for (int16 i = 0; i < count; ++i) {
        CEntity* entity = entities[i];
        if (entity == this)
            continue;
        CVector towHitchPos(0.0f, 0.0f, 0.0f);
        if (!static_cast<CVehicle*>(entity)->GetTowHitchPos(
                towHitchPos, false, this))
            continue;
        float dx = towBarPos.x - towHitchPos.x;
        float dy = towBarPos.y - towHitchPos.y;
        if (std::sqrt(dx * dx + dy * dy) >=
            RELINK_TRAILER_DIFF_LIMIT_XY)
            continue;
        if (std::fabs(towBarPos.z - towHitchPos.z) <
            RELINK_TRAILER_DIFF_LIMIT_Z) {
            SetTowLink(static_cast<CVehicle*>(entity), false);
            return;
        }
    }
}

// 0x69EEC0. Automobile suspension first, then the two support
// springs (same ApplySpringCollisionAlt/ApplySpringDampening
// pattern as the wheels, bias 1.0, trailer force/damping
// statics). While linked (status 10) that is all; free, the
// support contact points are also fed through
// ProcessCarWheelPair as wheels 0/1 with the real wheel
// statuses saved and restored around it. m_pMat is
// dereferenced unchecked for the up vector (quirk, as in the
// original); the position reference still falls back to the
// simple transform.
void CTrailer::ProcessSuspension() {
    CAutomobile::ProcessSuspension();
    if (NoSupport(this))
        return;

    auto supportActive = [this](int32 i) {
        return m_aSupportRatios[i] < m_fSupportMinRatio &&
               m_fSupportMinRatio > 0.1f;
    };
    CVector points[2] = {CVector(0.0f, 0.0f, 0.0f),
                         CVector(0.0f, 0.0f, 0.0f)};
    CVector speeds[2] = {CVector(0.0f, 0.0f, 0.0f),
                         CVector(0.0f, 0.0f, 0.0f)};
    float impulses[2] = {0.0f, 0.0f};

    for (int32 i = 0; i < 2; ++i) {
        if (!supportActive(i))
            continue;
        CVector direction(-m_pMat->xz, -m_pMat->yz, -m_pMat->zz);
        CVector pos = PosRef(this);
        points[i] = CVector(m_aSupportColPoints[i].m_vecPosition.x - pos.x,
                            m_aSupportColPoints[i].m_vecPosition.y - pos.y,
                            m_aSupportColPoints[i].m_vecPosition.z - pos.z);
        ApplySpringCollisionAlt(
            m_fTrailerSuspensionForce, direction, points[i],
            m_aSupportRatios[i] / m_fSupportMinRatio, 1.0f,
            m_aSupportColPoints[i].m_vecNormal, impulses[i]);
    }
    for (int32 i = 0; i < 2; ++i)
        if (supportActive(i))
            speeds[i] = GetSpeed(points[i]);
    for (int32 i = 0; i < 2; ++i) {
        if (!supportActive(i))
            continue;
        CVector direction(-m_pMat->xz, -m_pMat->yz, -m_pMat->zz);
        if (m_aSupportColPoints[i].m_vecNormal.z > 0.35f) {
            const CVector& normal = m_aSupportColPoints[i].m_vecNormal;
            direction = CVector(-normal.x, -normal.y, -normal.z);
        }
        ApplySpringDampening(m_fTrailerDampingForce, impulses[i],
                             direction, points[i], speeds[i]);
    }

    if (GetStatus() == 10)
        return;

    uint32 wheelStatus[2];
    for (int32 i = 0; i < 2; ++i) {
        wheelStatus[i] = Damage.GetWheelStatus(i);
        if (supportActive(i)) {
            speeds[i] = GetSpeed(points[i]); // recomputed, quirk
            Damage.SetWheelStatus(i, 0);
        } else {
            Damage.SetWheelStatus(i, 2);
        }
    }
    // Steer/traction naming INFERENSI: the first float is
    // fTractionMultiplier * 0.004 and the second a quarter of
    // that (TERAMATI values/order); brake 1000.
    float steerAngle = pHandling->fTractionMultiplier * 0.004f;
    ProcessCarWheelPair(0, 1, steerAngle, speeds, points,
                        steerAngle * 0.25f, 0.0f, 1000.0f, true);
    for (int32 i = 0; i < 2; ++i)
        Damage.SetWheelStatus(
            i, static_cast<uint8>(wheelStatus[i]));
}

// 0x69F350. Support frame (m_aCarNodes[20]) is lowered by the
// mean support ratio unless the trailer is fully at rest.
// Model 610 spins PropRotate by the forward speed (clamped
// 0..0.1) and applies it to m_aCarNodes[21]. m_pMat is
// dereferenced unchecked in the model-610 path (quirk).
void CTrailer::PreRender() {
    CAutomobile::PreRender();
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    CCollisionData* colData = modelInfo->m_pColModel->m_pColData;
    CMatrix matrix;
    if (RwFrame* frame = m_aCarNodes[20]) {
        bool atRest = m_vecMoveSpeed.x == 0.0f &&
                      m_vecMoveSpeed.y == 0.0f &&
                      m_vecMoveSpeed.z == 0.0f &&
                      m_vecTurnSpeed.x == 0.0f &&
                      m_vecTurnSpeed.y == 0.0f &&
                      m_vecTurnSpeed.z == 0.0f &&
                      m_nNoOfStaticFrames != 0;
        if (static_cast<int8>(colData->m_nNoOfLines) >= 5 && !atRest) {
            matrix.Attach(
                reinterpret_cast<RwMatrixTag*>(&At<uint8>(frame, 0x20)),
                false);
            const CColLine& support = colData->m_pLineArray[4];
            float ratio = (m_aSupportRatios[0] + m_aSupportRatios[1]) *
                          0.5f;
            if (ratio > m_fSupportExtension)
                ratio = m_fSupportExtension;
            float supportZ = support.m_vecStart.z +
                             ratio * (support.m_vecEnd.z -
                                      support.m_vecStart.z);
            float factor = matrix.ty / support.m_vecStart.y;
            float z = factor * m_fHeightAboveRoad -
                      m_fHeightAboveRoad - factor * supportZ;
            if (z > m_fSupportStartZ)
                z = m_fSupportStartZ;
            matrix.SetTranslate(matrix.tx, matrix.ty, z);
            matrix.UpdateRW();
        }
    }
    if (m_nModelIndex == 610) {
        if (PropRotate > 6.2831855f)
            PropRotate -= 6.2831855f;
        float forwardSpeed = m_vecMoveSpeed.x * m_pMat->xy +
                             m_vecMoveSpeed.y * m_pMat->yy +
                             m_vecMoveSpeed.z * m_pMat->zy;
        float factor = forwardSpeed;
        if (factor > 0.1f)
            factor = 0.1f;
        else if (factor < 0.0f)
            factor = 0.0f;
        PropRotate -= factor * CTimer::ms_fTimeStep;
        SetComponentRotation(m_aCarNodes[21], 0, PropRotate, true);
    }
}

// 0x69F51C. Ratios back to 1; extension 0 when linked with
// support, else 1 — including overwriting the -1000 sentinel
// of an unlinked no-support trailer (quirk).
void CTrailer::ResetSuspension() {
    CAutomobile::ResetSuspension();
    m_aSupportRatios[0] = 1.0f;
    m_aSupportRatios[1] = 1.0f;
    m_fSupportExtension =
        (m_pTowingVehicle && m_fSupportExtension > -1000.0f) ? 0.0f
                                                              : 1.0f;
}

// 0x69F56C. Hitch dummy position (m_positions[9], index
// TERAMATI, name INFERENSI); pos is written before the
// tow-truck (model 525) rejection, so it stays filled on that
// false path (quirk). Zero dummy falls back to the col box
// max-y + 1 when checkModel is set. *m_pMat unchecked.
bool CTrailer::GetTowHitchPos(CVector& pos, bool checkModel,
                              CVehicle* vehicle) {
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    pos = modelInfo->m_pStructure->m_positions[9];
    if (vehicle && vehicle->m_nModelIndex == 525)
        return false;
    if (pos.x == 0.0f && pos.y == 0.0f && pos.z == 0.0f) {
        if (!checkModel)
            return false;
        pos = CVector(0.0f,
                      modelInfo->m_pColModel->m_boxBound.m_vecMax.y +
                          1.0f,
                      0.5f - m_fHeightAboveRoad);
    }
    pos = *m_pMat * pos;
    return true;
}

// 0x69F630. Only the 606/607 pair has a tow bar unless
// checkModel forces it; bar sits at col box min-y + 0.05.
// vehicle is unused. *m_pMat unchecked.
bool CTrailer::GetTowBarPos(CVector& pos, bool checkModel,
                            CVehicle* vehicle) {
    (void)vehicle;
    if (!checkModel && (m_nModelIndex & ~1) != 0x25E)
        return false;
    CVehicleModelInfo* modelInfo = ModelInfo(this);
    pos = CVector(0.0f,
                  modelInfo->m_pColModel->m_boxBound.m_vecMin.y + 0.05f,
                  0.5f - m_fHeightAboveRoad);
    pos = *m_pMat * pos;
    return true;
}

// 0x69F6BC. Only statuses 3/4/10 may link. The link (and
// status 10) is installed before the align-to-hitch path, so
// a failed GetTowBarPos/GetTowHitchPos there returns false
// with the link already in place (quirk). The non-align path
// just updates the tractor link; both paths play audio event
// 113 on the towing vehicle.
bool CTrailer::SetTowLink(CVehicle* vehicle, bool a) {
    if (!vehicle)
        return false;
    int32 status = GetStatus();
    if (status > 10 || !(0x418 & (1 << status)))
        return false;
    SetStatus(10);
    m_pTowingVehicle = vehicle;
    vehicle->RegisterReference(
        reinterpret_cast<CEntity**>(&m_pTowingVehicle));
    vehicle->m_pVehicleBeingTowed = this;
    RegisterReference(reinterpret_cast<CEntity**>(
        &vehicle->m_pVehicleBeingTowed));
    RemoveFromMovingList(this);
    RemoveFromMovingList(vehicle);
    AddToMovingList(this);
    AddToMovingList(vehicle);

    if (a) {
        if (m_fSupportExtension > -1000.0f)
            m_fSupportExtension = 0.0f;
        float heading = Heading(vehicle);
        if (m_pMat)
            m_pMat->SetRotateZOnly(heading);
        else
            m_transform.m_heading = heading;
        CVector towBarPos(0.0f, 0.0f, 0.0f);
        CVector towHitchPos(0.0f, 0.0f, 0.0f);
        if (!GetTowBarPos(towBarPos, true, this) ||
            !vehicle->GetTowHitchPos(towHitchPos, true, this))
            return false;
        CVector& pos = PosRef(this);
        pos = CVector(towHitchPos.x - (towBarPos.x - pos.x),
                      towHitchPos.y - (towBarPos.y - pos.y),
                      towHitchPos.z - (towBarPos.z - pos.z));
        m_vecMoveSpeed = vehicle->m_vecMoveSpeed;
        PlaceOnRoadProperly();
    } else {
        vehicle->UpdateTractorLink(true, false);
    }
    AudioAddEvent(&At<uint8>(vehicle, 0x198), 113, 0.0f);
    return true;
}

// 0x69F8C4. Audio event 114 on the towing vehicle, both link
// pointers cleaned up; returns true only when the status was
// 10 (and resets it to 4).
bool CTrailer::BreakTowLink() {
    if (m_pTowingVehicle) {
        AudioAddEvent(&At<uint8>(m_pTowingVehicle, 0x198), 114, 0.0f);
        if (m_pTowingVehicle) {
            if (m_pTowingVehicle->m_pVehicleBeingTowed) {
                m_pTowingVehicle->m_pVehicleBeingTowed
                    ->CleanUpOldReference(reinterpret_cast<CEntity**>(
                        &m_pTowingVehicle->m_pVehicleBeingTowed));
                m_pTowingVehicle->m_pVehicleBeingTowed = nullptr;
            }
            m_pTowingVehicle->CleanUpOldReference(
                reinterpret_cast<CEntity**>(&m_pTowingVehicle));
            m_pTowingVehicle = nullptr;
        }
    }
    if (GetStatus() == 10) {
        SetStatus(4);
        return true;
    }
    return false;
}

// 0x69F958. Automobile collision when no support; otherwise a
// 6-line variant of it: wheel + support ratios/colpoints are
// updated from the temp array, lines are suppressed for
// physical-flag/entity-type combinations and restored to 6
// (not the previous count) when they were, and triangle
// counts are zeroed while colliding with the linked vehicle.
// *m_pMat unchecked (quirk); the other entity's matrix is
// allocated if missing.
int32 CTrailer::ProcessEntityCollision(CEntity* entity,
                                       CColPoint* colPoints) {
    if (NoSupport(this))
        return CAutomobile::ProcessEntityCollision(entity, colPoints);

    if (GetStatus() != 2)
        At<uint64>(this, 0x568) |= 0x1000000; // bVehicleColProcessed
    CColModel& colModel = GetColModel();
    CCollisionData* colData = colModel.m_pColData;

    float ratios[6];
    for (int32 i = 0; i < 4; ++i)
        ratios[i] = m_aWheelRatios[i];
    ratios[4] = m_aSupportRatios[0];
    ratios[5] = m_aSupportRatios[1];

    if ((At<uint8>(this, 0x65) & 0x90) ||
        (entity->GetType() & 6) == 2)
        colData->m_nNoOfLines = 0;

    int16 savedTriangles = -1;
    int16 savedOtherTriangles = -1;
    if (m_pTowingVehicle == entity ||
        m_pVehicleBeingTowed == entity) {
        savedTriangles = colData->m_nNoOfTriangles;
        colData->m_nNoOfTriangles = 0;
        CCollisionData* otherData =
            entity->GetColModel().m_pColData;
        savedOtherTriangles = otherData->m_nNoOfTriangles;
        entity->GetColModel().m_pColData->m_nNoOfTriangles = 0;
    }

    if (!entity->m_pMat) {
        entity->AllocateMatrix();
        entity->m_transform.UpdateMatrix(entity->m_pMat);
    }
    CColPoint tempColPoints[6];
    int32 num = CCollision::ProcessColModels(
        *m_pMat, colModel, *entity->m_pMat, entity->GetColModel(),
        colPoints, tempColPoints, ratios, false);

    if (savedTriangles >= 0)
        colData->m_nNoOfTriangles = savedTriangles;
    if (savedOtherTriangles >= 0)
        entity->GetColModel().m_pColData->m_nNoOfTriangles =
            savedOtherTriangles;

    int32 count = 0;
    if (colData->m_nNoOfLines != 0) {
        for (int32 i = 0; i < 4; ++i) {
            if (ratios[i] >= 1.0f || ratios[i] >= m_aWheelRatios[i])
                continue;
            m_aWheelRatios[i] = ratios[i];
            m_aWheelColPoints[i] = tempColPoints[i];
            m_storedCollisionLighting[i] =
                tempColPoints[i].m_dataB.m_lighting;
            int32 type = entity->GetType();
            if (type == 4 || type == 2) {
                m_aGroundPhysicalPtrs[i] =
                    static_cast<CPhysical*>(entity);
                entity->RegisterReference(reinterpret_cast<CEntity**>(
                    &m_aGroundPhysicalPtrs[i]));
                CVector entityPos = PosRef(entity);
                const CVector& point =
                    m_aWheelColPoints[i].m_vecPosition;
                m_aGroundOffsets[i] =
                    CVector(point.x - entityPos.x,
                            point.y - entityPos.y,
                            point.z - entityPos.z);
            }
            m_LastMaterialToHaveBeenStandingOn =
                tempColPoints[i].m_dataB.m_nSurfaceType;
            ++count;
            if (type == 1) {
                pEntityWeAreOnForVisibilityCheck = entity;
                m_nFlags.bTunnel = entity->m_nFlags.bTunnel;
                m_nFlags.bTunnelTransition =
                    entity->m_nFlags.bTunnelTransition;
            }
        }
        for (int32 i = 0; i < 2; ++i) {
            if (ratios[4 + i] >= 1.0f ||
                ratios[4 + i] >= m_aSupportRatios[i])
                continue;
            m_aSupportRatios[i] = ratios[4 + i];
            m_aSupportColPoints[i] = tempColPoints[4 + i];
            ++count;
        }
    } else {
        colData->m_nNoOfLines = 6;
    }

    if (num > 0 || count >= 1) {
        AddCollisionRecord(entity);
        if (entity->GetType() != 1)
            static_cast<CPhysical*>(entity)->AddCollisionRecord(this);
    }
    if (num >= 1 &&
        (entity->GetType() == 1 ||
         (entity->GetType() == 4 && entity->m_nFlags.bIsStatic)))
        m_nFlags.bHasHitWall = true;
    return num;
}
