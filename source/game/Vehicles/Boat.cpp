// CBoat — see Boat.h for scope/status. Bodies from the arm64
// disassembly of the locked target build; addresses in the
// header. gta-reversed PC boat.cpp was the logic reference;
// where mobile differs (constants, quirks) the disassembly
// wins and the difference is noted.
// Status: reversed, NOT verified on device.

#include "Boat.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

// Raw-offset access for fields of stand-in / partial classes
// (CPed, CCamera, RwFrame/RpAtomic, CObject, ...) whose
// layouts are not reversed yet; offsets TERAMATI at each use.
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Position reference exactly as the original computes it
// (m_pMat ? &m_pMat->tx : &m_transform.m_translate).
CVector& PosRef(CPlaceable* p) {
    return p->m_pMat ? *reinterpret_cast<CVector*>(&p->m_pMat->tx)
                     : p->m_transform.m_translate;
}

float Magnitude(const CVector& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

// KeepWaterOut polygon (Render): TU statics in the original
// (_ZL20KeepWaterOutVertices / _ZL19KeepWaterOutIndices,
// RxObjSpace3DVertex stride 0x24: pos, normal, color, uv).
struct KeepWaterVertex {
    float x, y, z;       // 0x00
    float nx, ny, nz;    // 0x0C, never written (stale, quirk)
    uint32 color;        // 0x18
    float u, v;          // 0x1C
};
KeepWaterVertex KeepWaterOutVertices[4];
uint16 KeepWaterOutIndices[6];

// Wake skip counters (IsVertexAffectedByWake /
// CheckForSkippingCalculations TU statics, 4 entries).
int16 nWakeSkipCounters[4];
int16 nWakeSkipCounterVertex[4];

} // namespace

// --- Externals with conflicting partial declarations in
// Automobile.h (see Boat.h note): asm labels carry the
// original mangled names. ---
void AudioInitialise(void* audio, CEntity* entity)
    asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity");
void AudioTerminate(void* audio)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
void AudioService(void* audio)
    asm("_ZN21CAEVehicleAudioEntity7ServiceEv");
void CamShake(void* camera, float strength, float x, float y,
              float z)
    asm("_ZN7CCamera8CamShakeEffff");
void SetClumpForAllAtomicsFlag(RpClump* clump, int32 flag)
    asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
extern char TheCameraStorage[] asm("TheCamera"); // 0xBBA8D0-ish
extern void* gpWaterTex asm("gpWaterTex");
extern char VehiclePoolPtr[] asm("_ZN6CPools15ms_pVehiclePoolE");
extern float PlaneMinPropSpeed
    asm("_ZN6CPlane20PLANE_MIN_PROP_SPEEDE");
extern float PlaneStdPropSpeed
    asm("_ZN6CPlane20PLANE_STD_PROP_SPEEDE");
extern float PlaneMaxPropSpeed
    asm("_ZN6CPlane20PLANE_MAX_PROP_SPEEDE");
extern float PlaneRocPropSpeed
    asm("_ZN6CPlane20PLANE_ROC_PROP_SPEEDE");
void FxCopyParentMatrix(FxSystem_c* system)
    asm("_ZN10FxSystem_c16CopyParentMatrixEv");
void FxSetMatrix(FxSystem_c* system, RwMatrixTag* matrix)
    asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag");
void ObjectCtor(void* object) asm("_ZN7CObjectC1Ev");

// CEventVehicleOnFire stack object (size INFERENSI from the
// Automobile.cpp pattern; ctor/dtor external).
struct EventVehicleOnFire {
    alignas(8) uint8 m_pad[0x30];
};
void EventVehicleOnFireCtor(void* event, CVehicle* vehicle)
    asm("_ZN19CEventVehicleOnFireC1EP8CVehicle");
void EventVehicleOnFireDtor(void* event)
    asm("_ZN19CEventVehicleOnFireD1Ev");

// Statics (addresses/init values in Boat.h).
CBoat* CBoat::apFrameWakeGeneratingBoats[4];
float CBoat::MAX_WAKE_LENGTH = 50.0f;
float CBoat::MIN_WAKE_INTERVAL = 2.0f;
float CBoat::WAKE_LIFETIME = 150.0f;

// 0x68CC18
CBoat::CBoat(int32 modelIndex, uint8 createdBy)
    : CVehicle(createdBy) {
    CVehicleModelInfo* modelInfo =
        reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[modelIndex]);
    // Only the low byte of m_handlingId is read (TERAMATI).
    uint8 handlingId = At<uint8>(modelInfo, 0x7A);
    std::memset(&BoatDoor, 0, sizeof(BoatDoor));
    m_baseVehicleType = 5;
    m_vehicleType = 5;
    nPadNum = 0;
    m_fScan = 0.0f;
    m_fEngineSpeed = 0.0f;
    m_fPropellerAngle = 0.0f;
    m_vecOldMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecOldTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_nNextTalkTimer = CTimer::m_snTimeInMilliseconds;
    // Direct CVehicle:: call, not the virtual (TERAMATI).
    CVehicle::SetModelIndex(static_cast<uint32>(modelIndex));
    SetupModelNodes();
    pHandling = reinterpret_cast<tHandlingData*>(
        reinterpret_cast<char*>(&mod_HandlingManager) + 0x14 +
        handlingId * sizeof(tHandlingData));
    hFlagsLocal = pHandling->hFlags;
    pFlyingHandling = mod_HandlingManager.GetFlyingPointer(handlingId);
    pBoatHandling = mod_HandlingManager.GetBoatPointer(handlingId);
    modelInfo->ChooseVehicleColour(m_colour1, m_colour2, m_colour3,
                                   m_colour4, 1);
    m_fMass = pHandling->fMass;
    m_fTurnMass = pHandling->fTurnMass * 0.5f;
    m_vecCOM = pHandling->CentreOfMass;
    m_fElasticity = 0.1f;
    m_fBuoyancyConstant = pHandling->fBuoyancyConstant;
    m_fAirResistance = pHandling->fDragCoeff;
    if (m_fAirResistance > 0.01f)
        m_fAirResistance = m_fAirResistance * 0.5f / 1000.0f;
    fPrevVolume = 7.0f;
    fLockedHeading = -9999.99f;
    m_nPhysicalFlags.bIsInWater = true;
    m_nPhysicalFlags.bForceFullWaterCheck = true;
    // All three boat flags set, other bits preserved (quirk:
    // nCurrentLOD is never initialised here).
    At<uint8>(this, 0x764) |= 0x7;
    std::memset(m_fWakePtCounters, 0, sizeof(m_fWakePtCounters));
    m_fSteerAngle = 0.0f;
    m_fGasPedal = 0.0f;
    m_fBrakePedal = 0.0f;
    fSteer = 0.0f;
    nCurrentField = 0;
    TimeOfLastParticle = 0;
    m_BlowUpTimer = 0.0f;
    pEntityThatSetUsOnFire = nullptr;
    m_nNumWakeCoords = 0;
    AmmoInClip = 20;
    if (m_nModelIndex == 484) { // Reefer
        BoatDoor.m_fOpenAngle = 0.31415927f;
        BoatDoor.m_fClosedAngle = -0.31415927f;
        BoatDoor.m_nDirn = 4;
    } else {
        BoatDoor.m_fOpenAngle = 0.62831855f;
        BoatDoor.m_fClosedAngle = -0.62831855f;
        BoatDoor.m_nDirn = 3;
    }
    BoatDoor.m_nAxis = 2;
    AudioInitialise(&m_VehicleAudioEntity, this);
    m_fxSysProp[0] = nullptr;
    m_fxSysProp[1] = nullptr;
}

// 0x68CE60 (D0 0x68CEC8 adds CVehicle::operator delete)
CBoat::~CBoat() {
    if (m_fxSysEngFire) {
        m_fxSysEngFire->Kill();
        m_fxSysEngFire = nullptr;
    }
    for (int32 i = 0; i < 2; ++i) {
        if (m_fxSysProp[i]) {
            m_fxSysProp[i]->Kill();
            m_fxSysProp[i] = nullptr;
        }
    }
    AudioTerminate(&m_VehicleAudioEntity);
    // ~CVehicle runs as the base dtor.
}

// 0x68CF38
void CBoat::SetModelIndex(uint32 index) {
    CVehicle::SetModelIndex(index);
    SetupModelNodes();
}

// 0x68CF74
void CBoat::SetupModelNodes() {
    std::memset(m_aBoatNodes, 0, sizeof(m_aBoatNodes));
    CClumpModelInfo::FillFrameArray(
        reinterpret_cast<RpClump*>(m_pRwObject), m_aBoatNodes);
}

// 0x68CFAC (no bounds/null check, quirk)
void CBoat::GetComponentWorldPosition(int32 component,
                                      CVector& pos) {
    RwMatrixTag* ltm = RwFrameGetLTM(m_aBoatNodes[component]);
    pos = At<CVector>(ltm, 0x30);
}

// 0x68CFE4 (always true, quirk)
bool CBoat::IsComponentPresent(int32) const {
    return true;
}

// 0x68F1C8
void CBoat::ProcessOpenDoor(CPed*, uint32, uint32, uint32, float) {
}

// 0x68CFEC
void CBoat::PreRender() {
    CVehicle::PreRender();
    m_lightingFromCollision = 0.5f;
    SetComponentRotation(m_aBoatNodes[3], 2, -m_fSteerAngle, true);
    SetComponentRotation(m_aBoatNodes[6], 2, -m_fSteerAngle, true);
    SetComponentRotation(m_aBoatNodes[7], 2, -m_fSteerAngle, true);
    m_fPropellerAngle += m_fEngineSpeed * CTimer::ms_fTimeStep;
    // Alpha pair (TERAMATI, signs as-is): alphaA is <= 0,
    // alphaB = abs(150 - alphaA); SetComponentAtomicAlpha
    // receives them unclamped (quirk).
    float ratio = 2.0f * m_fEngineSpeed / 0.39269909f;
    if (ratio > 1.0f)
        ratio = 1.0f;
    int32 alphaA = static_cast<int32>(ratio * 255.0f - 255.0f);
    int32 alphaB = 150 - alphaA;
    if (alphaB < 0)
        alphaB = -alphaB;
    while (m_fPropellerAngle > 6.2831855f)
        m_fPropellerAngle -= 6.2831855f;
    const struct {
        int32 node;
        float mult;
        int32 alpha;
    } props[4] = {
        {8, 2.0f, alphaA}, {9, -1.0f, alphaB},
        {10, -2.0f, alphaA}, {11, 1.0f, alphaB},
    };
    for (const auto& prop : props) {
        RwFrame* frame = m_aBoatNodes[prop.node];
        if (!frame)
            continue;
        SetComponentRotation(frame, 1,
                             m_fPropellerAngle * prop.mult, true);
        RpAtomic* atomic = nullptr;
        RwFrameForAllObjects(frame, GetCurrentAtomicObjectCB,
                             &atomic);
        if (atomic)
            SetComponentAtomicAlpha(atomic, prop.alpha);
    }
    if (m_nModelIndex == 484 && m_aBoatNodes[4]) {
        CMatrix matrix;
        // RwFrame modelling matrix is embedded at +0x20.
        matrix.Attach(reinterpret_cast<RwMatrixTag*>(
                          &At<char>(m_aBoatNodes[4], 0x20)),
                      false);
        CVector pos(matrix.tx, matrix.ty, matrix.tz);
        CVector vec = Multiply3x3(*m_pMat, pos);
        BoatDoor.Process(this, m_vecOldMoveSpeed,
                         m_vecOldTurnSpeed, vec);
        CVector rot(0.0f, 0.0f, 0.0f);
        At<float>(&rot, BoatDoor.m_nAxis * 4) = BoatDoor.m_fAngle;
        matrix.SetRotate(rot.x, rot.y, rot.z);
        matrix.tx += pos.x;
        matrix.ty += pos.y;
        matrix.tz += pos.z;
        matrix.UpdateRW();
    }
    if (m_nModelIndex == 430 || m_nModelIndex == 453 ||
        m_nModelIndex == 454) {
        if (m_aBoatNodes[1]) {
            SetComponentRotation(m_aBoatNodes[1], 2, m_fScan, true);
            if (CCheat::m_aCheatsActive[0x22]) {
                // Virtual call through [atomic + 0x70]
                // (TERAMATI; slot name BELUM TERBUKTI).
                RpAtomic* atomic = GetFirstObject(m_aBoatNodes[1]);
                using Fn = void (*)(RpAtomic*);
                At<Fn>(atomic, 0x70)(GetFirstObject(m_aBoatNodes[1]));
            }
        }
        m_fScan += CTimer::ms_fTimeStep * 0.02f;
    }
    m_vecOldMoveSpeed = CVector(
        m_vecMoveSpeed.x + m_vecMoveFriction.x,
        m_vecMoveSpeed.y + m_vecMoveFriction.y,
        m_vecMoveSpeed.z + m_vecMoveFriction.z);
    m_vecOldTurnSpeed = CVector(
        m_vecTurnSpeed.x + m_vecTurnFriction.x,
        m_vecTurnSpeed.y + m_vecTurnFriction.y,
        m_vecTurnSpeed.z + m_vecTurnFriction.z);
    float constTime = Magnitude(m_vecMoveSpeed) * 2.0f;
    if (constTime > 1.0f)
        constTime = 1.0f;
    for (int32 i = 0; i < 2; ++i) {
        RwMatrixTag* matrix = nullptr;
        if (m_pRwObject) {
            RwFrame* clumpFrame = At<RwFrame*>(m_pRwObject, 0x8);
            matrix = reinterpret_cast<RwMatrixTag*>(
                &At<char>(clumpFrame, 0x20));
            if (!m_fxSysProp[i] && m_aBoatNodes[8 + 2 * i]) {
                RwV3d zero = {0.0f, 0.0f, 0.0f};
                RwMatrixTag* ltm =
                    RwFrameGetLTM(m_aBoatNodes[8 + 2 * i]);
                At<CVector>(matrix, 0x30) = At<CVector>(ltm, 0x30);
                RwMatrixUpdate(matrix);
                char name[] = "boat_prop";
                m_fxSysProp[i] = g_fxMan.CreateFxSystem(
                    name, &zero, matrix, 0);
                if (m_fxSysProp[i]) {
                    m_fxSysProp[i]->Play();
                    m_fxSysProp[i]->SetLocalParticles(1);
                    FxCopyParentMatrix(m_fxSysProp[i]);
                }
            }
        }
        if (!m_fxSysProp[i])
            continue;
        if (m_nPhysicalFlags.bIsInWater) {
            if (m_fxSysProp[i]->GetPlayStatus() != 1)
                m_fxSysProp[i]->Play();
            // No null check on matrix/node here (quirk).
            RwMatrixTag* ltm =
                RwFrameGetLTM(m_aBoatNodes[8 + 2 * i]);
            At<CVector>(matrix, 0x30) = At<CVector>(ltm, 0x30);
            RwMatrixUpdate(matrix);
            FxSetMatrix(m_fxSysProp[i], matrix);
            m_fxSysProp[i]->SetConstTime(1, constTime);
        } else if (m_fxSysProp[i]->GetPlayStatus() != 0) {
            m_fxSysProp[i]->Stop();
        }
    }
    DoBoatSplashes(Magnitude(m_fxBuoyancyForce));
}

// 0x68D54C
void CBoat::Render() {
    DontUseSmallerRemovalRange =
        CTimer::m_snTimeInMilliseconds + 3000;
    if (!CCheat::m_aCheatsActive[0x22])
        CVehicle::Render();
    if (m_nModelIndex == 460)
        return;
    const uint16 indices[6] = {1, 1, 1, 2, 2, 3};
    std::memcpy(KeepWaterOutIndices, indices, sizeof(indices));
    for (auto& v : KeepWaterOutVertices)
        v.color = 0xFFFFFFFFu;
    // Vertex quads per model (TERAMATI immediates); v3 shares
    // v2's y/z, and (except 446/472/473/484) v1's x.
    struct Quad { float v[4][3]; };
    Quad quad;
    bool hasQuad = true;
    switch (m_nModelIndex) {
    case 430: quad = {{{-1.45f, 1.9f, 0.96f}, {1.45f, 1.9f, 0.96f},
                       {-1.45f, -3.75f, 0.96f}, {1.45f, -3.75f, 0.96f}}}; break;
    case 446: quad = {{{-1.222f, 2.004f, 1.409f}, {1.222f, 2.004f, 1.409f},
                       {-1.24f, -1.367f, 0.846f}, {1.24f, -1.367f, 0.846f}}}; break;
    case 452: quad = {{{-1.15f, 3.61f, 1.03f}, {1.15f, 3.61f, 1.03f},
                       {-1.15f, 0.06f, 1.03f}, {1.15f, 0.06f, 1.03f}}}; break;
    case 453: quad = {{{-1.66f, -4.48f, 0.83f}, {1.66f, -4.48f, 0.83f},
                       {-1.9f, 2.83f, 1.0f}, {1.9f, 2.83f, 1.0f}}}; break;
    case 454: quad = {{{-1.886f, -2.347f, 0.787f}, {1.886f, -2.347f, 0.787f},
                       {-1.886f, -4.67f, 0.842f}, {1.886f, -4.67f, 0.842f}}}; break;
    case 472: quad = {{{-0.663f, 3.565f, 0.382f}, {0.663f, 3.565f, 0.382f},
                       {-1.087f, 0.831f, 0.381f}, {1.087f, 0.831f, 0.381f}}}; break;
    case 473: quad = {{{-0.797f, 1.641f, 0.573f}, {0.797f, 1.641f, 0.573f},
                       {-0.865f, -1.444f, 0.509f}, {0.865f, -1.444f, 0.509f}}}; break;
    case 484: quad = {{{-1.246f, -1.373f, 0.787f}, {1.246f, -1.373f, 0.787f},
                       {-1.023f, -5.322f, 0.787f}, {1.023f, -5.322f, 0.787f}}}; break;
    case 595: quad = {{{-1.0f, 2.5f, 0.3f}, {1.0f, 2.5f, 0.3f},
                       {-1.0f, -5.4f, 0.3f}, {1.0f, -5.4f, 0.3f}}}; break;
    default: hasQuad = false; break;
    }
    if (!hasQuad)
        return;
    for (int32 i = 0; i < 4; ++i) {
        KeepWaterOutVertices[i].x = quad.v[i][0];
        KeepWaterOutVertices[i].y = quad.v[i][1];
        KeepWaterOutVertices[i].z = quad.v[i][2];
    }
    KeepWaterOutVertices[0].u = 0.0f;
    KeepWaterOutVertices[0].v = 0.0f;
    KeepWaterOutVertices[1].u = 1.0f;
    KeepWaterOutVertices[1].v = 0.0f;
    KeepWaterOutVertices[2].u = 0.0f;
    KeepWaterOutVertices[2].v = 1.0f;
    KeepWaterOutVertices[3].u = 1.0f;
    KeepWaterOutVertices[3].v = 1.0f;
    RwRenderStateSet(1, At<void*>(gpWaterTex, 0));
    RwRenderStateSet(12, reinterpret_cast<void*>(1));
    RwRenderStateSet(14, nullptr);
    RwRenderStateSet(10, reinterpret_cast<void*>(1));
    RwRenderStateSet(11, reinterpret_cast<void*>(2));
    auto drawQuad = [this]() {
        if (CCheat::m_aCheatsActive[0x22])
            return;
        RwMatrixTag matrix;
        m_pMat->UpdateRwMatrix(&matrix);
        if (RwIm3DTransform(
                reinterpret_cast<RxObjSpace3DVertex*>(
                    KeepWaterOutVertices),
                4, &matrix, 1)) {
            RwIm3DRenderIndexedPrimitive(
                static_cast<RwPrimitiveType>(3),
                KeepWaterOutIndices, 6);
            RwIm3DEnd();
        }
    };
    drawQuad();
    if (m_nModelIndex == 472) {
        // Second quad: only these fields are overwritten,
        // the rest stay from the first quad (quirk).
        KeepWaterOutVertices[0].x = -1.087f;
        KeepWaterOutVertices[0].y = 0.831f;
        KeepWaterOutVertices[0].z = 0.381f;
        KeepWaterOutVertices[0].u = 0.0f;
        KeepWaterOutVertices[0].v = 0.0f;
        KeepWaterOutVertices[1].x = 1.087f;
        KeepWaterOutVertices[1].y = 0.831f;
        KeepWaterOutVertices[1].z = 0.381f;
        KeepWaterOutVertices[1].u = 1.0f;
        KeepWaterOutVertices[1].v = 0.0f;
        KeepWaterOutVertices[2].x = -1.097f;
        KeepWaterOutVertices[2].y = -2.977f;
        KeepWaterOutVertices[2].z = 0.381f;
        KeepWaterOutVertices[2].u = 0.0f;
        KeepWaterOutVertices[2].v = 1.0f;
        KeepWaterOutVertices[3].x = 1.097f;
        KeepWaterOutVertices[3].y = -2.977f;
        KeepWaterOutVertices[3].z = 0.381f;
        KeepWaterOutVertices[3].u = 1.0f;
        KeepWaterOutVertices[3].v = 1.0f;
        drawQuad();
    }
    RwRenderStateSet(14, reinterpret_cast<void*>(1));
    RwRenderStateSet(10, reinterpret_cast<void*>(5));
    RwRenderStateSet(11, reinterpret_cast<void*>(6));
}

// 0x68DAC0
void CBoat::ProcessControlInputs(uint8 player) {
    nPadNum = player < 3 ? player : 3;
    m_fBrakePedal += (static_cast<float>(
                          CPad::GetPad(player)->GetBrake()) /
                          255.0f -
                      m_fBrakePedal) *
                     0.1f;
    if (m_fBrakePedal >= 1.0f) {
        m_fBrakePedal = 1.0f;
        m_fGasPedal = m_fBrakePedal * -0.3f;
    } else if (m_fBrakePedal < 0.05f) {
        // Covers <= 0 and (0, 0.05) alike (TERAMATI branches).
        m_fBrakePedal = 0.0f;
        m_fGasPedal = static_cast<float>(
                          CPad::GetPad(player)->GetAccelerate()) /
                      255.0f;
    } else {
        m_fGasPedal = m_fBrakePedal * -0.3f;
    }
    float steer = static_cast<float>(
        CPad::GetPad(player)->GetSteeringLeftRight());
    fSteer += CTimer::ms_fTimeStep *
              ((fSteer + steer * 0.0078125f) * 0.2f);
    // GetNewSteeringAmt() returns fSteer itself, so this
    // doubles it before clamping (quirk, TERAMATI).
    fSteer += GetNewSteeringAmt();
    if (fSteer > 1.0f)
        fSteer = 1.0f;
    if (fSteer < -1.0f)
        fSteer = -1.0f;
    m_fSteerAngle = fSteer * (pHandling->fSteeringLock *
                              3.1415927f / 180.0f);
}

// 0x68DC38
void CBoat::DebugCode() {
    if (FindPlayerVehicle(-1, false) != this)
        return;
    if (CPad::GetPad(nPadNum)->NewState.Start)
        return;
    CPad* pad = CPad::GetPad(0);
    if (!pad->NewState.DPadLeft)
        return;
    if (pad->OldState.DPadLeft)
        return;
    CVehicleModelInfo* modelInfo =
        reinterpret_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    uint8 handlingId = At<uint8>(modelInfo, 0x7A);
    pHandling = reinterpret_cast<tHandlingData*>(
        reinterpret_cast<char*>(&mod_HandlingManager) + 0x14 +
        handlingId * sizeof(tHandlingData));
    SetupModelNodes();
}

// 0x68DCE8
void CBoat::ProcessControl() {
    AudioService(&m_VehicleAudioEntity);
    // Wake counters prune (inlined PruneWakeTrail; if all 32
    // survive, m_nNumWakeCoords is left alone, quirk).
    for (int32 i = 0; i < 32; ++i) {
        if (m_fWakePtCounters[i] <= 0.0f) {
            m_nNumWakeCoords = static_cast<uint16>(i);
            break;
        }
        if (m_fWakePtCounters[i] <= CTimer::ms_fTimeStep) {
            m_fWakePtCounters[i] = 0.0f;
            m_nNumWakeCoords = static_cast<uint16>(i);
            break;
        }
        m_fWakePtCounters[i] -= CTimer::ms_fTimeStep;
    }
    ProcessDelayedExplosion();
    if (m_nPhysicalFlags.bRenderScorched &&
        m_fBuoyancyConstant > m_fMass * 0.008f * 100.0f / 125.0f)
        m_fBuoyancyConstant += m_fMass * -0.001f * 0.008f;
    // Talk timer (no Say call in this build, quirk): player
    // ped field chain +0x540 -> +0x0 -> +0x2C (names
    // BELUM TERBUKTI), mission in {2,3,4,5,21}.
    CPed* playerPed = FindPlayerPed(-1);
    void* talkChain = At<void*>(playerPed, 0x540);
    if (At<int32>(At<void*>(talkChain, 0), 0x2C) >= 1 &&
        m_nModelIndex == 430) {
        CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
        if (playerVehicle &&
            playerVehicle->GetVehicleAppearance() == APR_BOAT &&
            (AutoPilot.Mission == 2 || AutoPilot.Mission == 3 ||
             AutoPilot.Mission == 4 || AutoPilot.Mission == 5 ||
             AutoPilot.Mission == 21) &&
            CTimer::m_snTimeInMilliseconds > m_nNextTalkTimer) {
            m_nNextTalkTimer = CTimer::m_snTimeInMilliseconds +
                               (std::rand() & 0xFFF) + 4500;
        }
    }
    UpdateClumpAlpha();
    ProcessCarAlarm();
    switch (GetStatus()) {
    case 0:
        m_nBoatFlags.bLockedToXY = false;
        fLockedHeading = -9999.99f;
        if (pDriver)
            ProcessControlInputs(At<uint8>(pDriver, 0x720));
        if (m_nModelIndex == 430)
            DoFixedMachineGuns();
        DoDriveByShootings();
        break;
    case 2:
        m_nBoatFlags.bLockedToXY = false;
        fLockedHeading = -9999.99f;
        CCarAI::UpdateCarAI(this);
        CPhysical::ProcessControl();
        m_nBoatFlags.bBoatInWater = true;
        m_nBoatFlags.bBoatEngineInWater = true;
        m_nPhysicalFlags.bIsInWater = true;
        return;
    case 3:
        m_nBoatFlags.bLockedToXY = false;
        fLockedHeading = -9999.99f;
        CCarAI::UpdateCarAI(this);
        CCarCtrl::SteerAICarWithPhysics(this);
        break;
    case 4:
    case 5: {
        m_nBoatFlags.bBoatInWater = true;
        m_nBoatFlags.bBoatEngineInWater = true;
        m_fGasPedal = 0.5f;
        m_fBrakePedal = 0.0f;
        m_nPhysicalFlags.bIsInWater = true;
        m_nVehicleFlags.bLightsOn = false;
        m_fSteerAngle = 0.0f;
        CVector& pos = PosRef(this);
        CVector* centre = FindPlayerCentreOfWorld_NoSniperShift(0);
        float dx = pos.x - centre->x;
        float dy = pos.y - centre->y;
        float dz = pos.z - centre->z;
        if (std::sqrt(dx * dx + dy * dy + dz * dz) > 150.0f) {
            m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
            m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
            return;
        }
        break;
    }
    default:
        break;
    }
    int32 status = GetStatus();
    if (status == 0 || status == 3 || status == 8) {
        float rate = PlaneRocPropSpeed;
        float target;
        if (m_nModelIndex == 460) {
            if (m_fGasPedal > 0.0f)
                target = PlaneStdPropSpeed +
                         m_fGasPedal *
                             (PlaneMaxPropSpeed - PlaneStdPropSpeed);
            else if (m_fGasPedal < 0.0f)
                target = PlaneStdPropSpeed +
                         m_fGasPedal *
                             (PlaneStdPropSpeed - PlaneMinPropSpeed);
            else
                target = PlaneStdPropSpeed;
        } else {
            if (m_fGasPedal != 0.0f)
                rate *= 5.0f;
            if (m_fGasPedal > 0.0f)
                target = PlaneStdPropSpeed +
                         m_fGasPedal *
                             (PlaneMaxPropSpeed - PlaneStdPropSpeed);
            else if (m_fGasPedal < 0.0f)
                target = PlaneStdPropSpeed +
                         m_fGasPedal *
                             (PlaneStdPropSpeed - PlaneMinPropSpeed);
            else
                target = PlaneStdPropSpeed;
        }
        m_fEngineSpeed += CTimer::ms_fTimeStep * rate *
                          (target - m_fEngineSpeed);
    } else if (m_fEngineSpeed > 0.0f) {
        m_fEngineSpeed *= 0.95f;
    }
    float damage = m_fDamageImpulseMagnitude *
                   pHandling->fCollisionDamageMultiplier;
    if (damage > 25.0f && GetStatus() != 5 && m_nHealth >= 250.0f) {
        ReduceVehicleDamage(damage);
        float divisor;
        if (this == FindPlayerVehicle(-1, false)) {
            divisor = m_nVehicleFlags.bTakeLessDamage ? 6.0f : 2.0f;
        } else {
            if (damage > 60.0f && pDriver)
                pDriver->Say(0x44, 0, 1.0f, 0, 0, 0);
            divisor = m_nVehicleFlags.bTakeLessDamage ? 12.0f : 4.0f;
        }
        float oldHealth = m_nHealth;
        m_nHealth -= (damage - 25.0f) / divisor;
        if (oldHealth > 0.0f && m_nHealth <= 0.0f) {
            m_nHealth = 1.0f;
            pEntityThatSetUsOnFire = m_pDamageEntity;
        }
    }
    if (m_nHealth > 460.0f || GetStatus() == 5) {
        m_BlowUpTimer = 0.0f;
        if (m_fxSysEngFire) {
            m_fxSysEngFire->Kill();
            m_fxSysEngFire = nullptr;
        }
    } else {
        CVector& pos = PosRef(this);
        CMatrix* camMat = At<CMatrix*>(TheCameraStorage, 0x18);
        CVector& camPos = camMat
            ? *reinterpret_cast<CVector*>(&camMat->tx)
            : At<CVector>(TheCameraStorage, 0x8);
        if (std::fabs(pos.x - camPos.x) < 200.0f &&
            std::fabs(pos.y - camPos.y) < 200.0f) {
            CVector offset;
            if (m_nModelIndex == 453)
                offset = CVector(2.0f, -1.0f, 1.5f);
            else if (m_nModelIndex == 452)
                offset = CVector(0.4f, -2.4f, 1.8f);
            else
                offset = CVector(-1.5f, -0.5f, 2.2f);
            if (m_nHealth < 250.0f) {
                if (!m_fxSysEngFire && m_pRwObject) {
                    RwFrame* clumpFrame =
                        At<RwFrame*>(m_pRwObject, 0x8);
                    char name[] = "fire_car";
                    m_fxSysEngFire = g_fxMan.CreateFxSystem(
                        name,
                        reinterpret_cast<RwV3d*>(&offset),
                        reinterpret_cast<RwMatrixTag*>(
                            &At<char>(clumpFrame, 0x20)),
                        0);
                    if (m_fxSysEngFire) {
                        m_fxSysEngFire->Play();
                        EventVehicleOnFire event;
                        EventVehicleOnFireCtor(&event, this);
                        GetEventGlobalGroup()->Add(
                            reinterpret_cast<CEvent&>(event), false);
                        EventVehicleOnFireDtor(&event);
                    }
                }
                m_BlowUpTimer += static_cast<float>(
                    static_cast<uint32>(CTimer::ms_fTimeStep /
                                        50.0f * 1000.0f));
                if (m_BlowUpTimer > 5000.0f)
                    BlowUpCar(pEntityThatSetUsOnFire, 0);
            }
        }
    }
    bool applySpeed = m_fDamageImpulseMagnitude > 0.0f &&
                      m_vecDamageNormal.z > 0.1f;
    bool hasHitWall = m_nFlags.bHasHitWall;
    CPhysical::ProcessControl();
    ProcessBoatControl(pBoatHandling, fPrevVolume, hasHitWall,
                       applySpeed);
    if (m_nModelIndex == 460) {
        double speedSq = static_cast<double>(
            m_vecMoveSpeed.x * m_vecMoveSpeed.x +
            m_vecMoveSpeed.y * m_vecMoveSpeed.y +
            m_vecMoveSpeed.z * m_vecMoveSpeed.z);
        if (m_fEngineSpeed > PlaneMinPropSpeed || speedSq > 0.05)
            FlyingControl(FLIGHTMODEL_PLANE, -9999.99f, -9999.99f,
                          -9999.99f, -9999.99f);
    } else if (CCheat::m_aCheatsActive[0x2A]) {
        FlyingControl(FLIGHTMODEL_PLANE_GLIDER, -9999.99f,
                      -9999.99f, -9999.99f, -9999.99f);
    }
    if (m_nBoatFlags.bLockedToXY) {
        m_vecMoveSpeed.x = 0.0f;
        m_vecMoveSpeed.y = 0.0f;
        float heading = m_pMat
            ? std::atan2(-m_pMat->xy, m_pMat->yy)
            : m_transform.m_heading;
        if (fLockedHeading == -9999.99f) {
            fLockedHeading = heading;
        } else {
            CVector pos = PosRef(this);
            // No null check on m_pMat here (quirk).
            m_pMat->RotateZ(fLockedHeading - heading);
            PosRef(this) = pos;
        }
    }
}

// 0x68E508
void CBoat::PruneWakeTrail() {
    for (int32 i = 0; i < 32; ++i) {
        if (m_fWakePtCounters[i] <= 0.0f) {
            m_nNumWakeCoords = static_cast<uint16>(i);
            return;
        }
        if (m_fWakePtCounters[i] <= CTimer::ms_fTimeStep) {
            m_fWakePtCounters[i] = 0.0f;
            m_nNumWakeCoords = static_cast<uint16>(i);
            return;
        }
        m_fWakePtCounters[i] -= CTimer::ms_fTimeStep;
    }
}

// 0x68E558
void CBoat::Teleport(CVector pos, uint8 resetRotation) {
    CWorld::Remove(this);
    PosRef(this) = pos;
    if (resetRotation) {
        if (m_pMat) {
            CVector saved = PosRef(this);
            m_pMat->SetRotate(0.0f, 0.0f, 0.0f);
            PosRef(this) = CVector(saved.x + m_pMat->tx,
                                   saved.y + m_pMat->ty,
                                   saved.z + m_pMat->tz);
        } else {
            m_transform.m_heading = 0.0f;
        }
    }
    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    CWorld::Add(this);
}

// 0x68E624 (both sprintf into the same buffer, nothing is
// displayed in this build — quirk)
void CBoat::DisplayHandlingData() {
    char buffer[0x58];
    std::sprintf(buffer, "Thrust %3.2f",
                 static_cast<double>(
                     At<float>(pHandling, 0x7C) * pHandling->fMass));
    std::sprintf(buffer, "Rudder Angle  %3.2f",
                 static_cast<double>(pHandling->fSteeringLock));
}

// 0x68E6A8 (only field 4 does anything)
void CBoat::ModifyHandlingValue(const bool& increase) {
    if (nCurrentField == 4)
        pHandling->fSteeringLock += increase ? 1.0f : -1.0f;
}

// 0x68E6DC
void CBoat::BlowUpCar(CEntity* entity, uint8 a) {
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;
    m_vecMoveSpeed.z += 0.13f;
    SetStatus(5);
    m_nPhysicalFlags.bRenderScorched = true;
    SetClumpForAllAtomicsFlag(
        reinterpret_cast<RpClump*>(m_pRwObject), 0x4000);
    m_nHealth = 0.0f;
    DelayedExplosion = 0;
    CVector pos = PosRef(this);
    CamShake(TheCameraStorage, 0.4f, pos.x, pos.y, pos.z);
    KillPedsInVehicle();
    OverrideLights = 0;
    m_nVehicleFlags.bEngineOn = false;
    m_nVehicleFlags.bLightsOn = false;
    ChangeLawEnforcerState(0);
    CExplosion::AddExplosion(this, entity,
                             static_cast<eExplosionType>(6), pos,
                             0, 1, -1.0f, a);
    CDarkel::RegisterCarBlownUpByPlayer(this, 0);
    if (!m_aBoatNodes[1])
        return;
    RpAtomic* atomic = nullptr;
    RwFrameForAllObjects(m_aBoatNodes[1], GetBoatAtomicObjectCB,
                         &atomic);
    if (!atomic)
        return;
    // Original allocates 0x1F8 (CObject stand-in is 0x1C8;
    // dedupe when CObject is reversed).
    void* objectMem = CObject::operator new(0x1F8);
    if (!objectMem)
        return;
    CObject* object = reinterpret_cast<CObject*>(objectMem);
    ObjectCtor(object);
    object->SetModelIndexNoCreate(379);
    object->RefModelInfo(m_nModelIndex);
    RwMatrixTag* ltm = RwFrameGetLTM(m_aBoatNodes[1]);
    RwFrame* frame = RwFrameCreate();
    atomic = RpAtomicClone(atomic);
    // Frame modelling matrix (+0x20) = node LTM (TERAMATI).
    std::memcpy(&At<char>(frame, 0x20), ltm, 0x40);
    RpAtomicSetFrame(atomic, frame);
    CVisibilityPlugins::SetAtomicRenderCallback(atomic, nullptr);
    object->AttachToRwObject(
        reinterpret_cast<RwObject*>(atomic), true);
    object->m_fMass = 10.0f;
    object->m_fTurnMass = 25.0f;
    object->m_fAirResistance = 0.99f;
    object->m_fElasticity = 0.1f;
    object->m_fBuoyancyConstant = 0.1068f;
    object->m_nFlags.bDontCastShadowsOn = true;
    ++CObject::nNoTempObjects;
    At<uint8>(object, 0x1A0) = 3;
    object->SetIsStatic(false);
    At<uint32>(object, 0x1A4) &= ~1u;
    At<uint32>(object, 0x1B4) =
        CTimer::m_snTimeInMilliseconds + 20000;
    object->m_vecMoveSpeed.x = m_vecMoveSpeed.x;
    object->m_vecMoveSpeed.y = m_vecMoveSpeed.y;
    object->m_vecMoveSpeed.z = m_pMat->zz > 0.0f ? 0.3f : 0.0f;
    object->m_vecTurnSpeed.x = 0.5f;
    object->m_vecTurnSpeed.y = m_vecTurnSpeed.y * 2.0f;
    object->m_vecTurnSpeed.z = m_vecTurnSpeed.z * 2.0f;
    CVector dir = PosRef(object);
    dir.x -= pos.x;
    dir.y -= pos.y;
    dir.z -= pos.z;
    dir.Normalise();
    if (m_pMat->zz > 0.0f) {
        dir.x += m_pMat->xz;
        dir.y += m_pMat->yz;
        dir.z += m_pMat->zz;
    }
    CVector& objectPos = PosRef(object);
    objectPos.x += dir.x;
    objectPos.y += dir.y;
    objectPos.z += dir.z;
    CWorld::Add(object);
    atomic = nullptr;
    RwFrameForAllObjects(m_aBoatNodes[1], GetBoatAtomicObjectCB,
                         &atomic);
    if (atomic)
        At<uint8>(atomic, 0x2) = 0;
}

// 0x68EA80
void CBoat::AddWakePoint(CVector pos) {
    uint8 speed = static_cast<uint8>(
        static_cast<int32>(Magnitude(m_vecMoveSpeed) * 100.0f));
    if (m_fWakePtCounters[0] <= 0.0f) {
        m_vecWakeCoords[0] = CVector2D(pos.x, pos.y);
        m_fWakeBoatSpeed[0] = speed;
        m_nNumWakeCoords = 1;
        m_fWakePtCounters[0] = WAKE_LIFETIME;
        return;
    }
    CVector& boatPos = PosRef(this);
    float dx = boatPos.x - m_vecWakeCoords[0].x;
    float dy = boatPos.y - m_vecWakeCoords[0].y;
    if (dx * dx + dy * dy <= MIN_WAKE_INTERVAL * MIN_WAKE_INTERVAL)
        return;
    int32 cap;
    if (At<uint8>(this, 0x5A) <= 7)
        cap = m_nNumWakeCoords < 31 ? m_nNumWakeCoords : 31;
    else if (VehicleCreatedBy == 2)
        cap = m_nNumWakeCoords < 20 ? m_nNumWakeCoords : 20;
    else if (m_nNumWakeCoords > 14)
        cap = 15;
    else
        cap = m_nNumWakeCoords;
    for (int32 i = cap; i >= 1; --i) {
        m_vecWakeCoords[i] = m_vecWakeCoords[i - 1];
        m_fWakePtCounters[i] = m_fWakePtCounters[i - 1];
        m_fWakeBoatSpeed[i] = m_fWakeBoatSpeed[i - 1];
    }
    m_vecWakeCoords[0] = CVector2D(pos.x, pos.y);
    m_fWakeBoatSpeed[0] = speed;
    m_fWakePtCounters[0] = WAKE_LIFETIME;
    if (m_nNumWakeCoords <= 31)
        ++m_nNumWakeCoords;
}

// 0x68EBF4
void CBoat::FillBoatList() {
    for (auto& boat : apFrameWakeGeneratingBoats)
        boat = nullptr;
    CMatrix* camMat = At<CMatrix*>(TheCameraStorage, 0x18);
    CVector& camPos = camMat
        ? *reinterpret_cast<CVector*>(&camMat->tx)
        : At<CVector>(TheCameraStorage, 0x8);
    float frontX = At<float>(TheCameraStorage, 0x980);
    float frontY = At<float>(TheCameraStorage, 0x984);
    float frontMag = std::sqrt(frontX * frontX + frontY * frontY);
    if (frontMag > 0.0f) {
        frontX /= frontMag;
        frontY /= frontMag;
    }
    // Vehicle pool: objects +0x0, flags +0x8, size +0x10,
    // element stride 0xC68 (TERAMATI).
    void* pool = At<void*>(VehiclePoolPtr, 0);
    int32 poolSize = At<int32>(pool, 0x10);
    int32 count = 0;
    for (int32 i = poolSize - 1; i >= 0; --i) {
        int8 flag = At<int8>(At<char*>(pool, 0x8), i);
        if (flag < 0)
            continue;
        CBoat* boat = reinterpret_cast<CBoat*>(
            At<char*>(pool, 0) + i * 0xC68);
        if (!boat || boat->m_baseVehicleType != 5 ||
            boat->m_nNumWakeCoords == 0)
            continue;
        CVector& pos = PosRef(boat);
        float dx = pos.x - camPos.x;
        float dy = pos.y - camPos.y;
        float dot = frontX * dx + frontY * dy;
        if (dot > 100.0f || dot < -15.0f)
            continue;
        float distSq = dx * dx + dy * dy;
        if (distSq > 6400.0f)
            continue;
        if (count < 4) {
            apFrameWakeGeneratingBoats[count++] = boat;
            continue;
        }
        // Replace the farthest of the four (cap 999999.875);
        // a farther candidate still replaces it unless its
        // m_info byte is > 7 (quirk, TERAMATI).
        int32 farthest = -1;
        float farthestDist = 999999.875f;
        for (int32 j = 0; j < 4; ++j) {
            CVector& otherPos =
                PosRef(apFrameWakeGeneratingBoats[j]);
            float odx = otherPos.x - camPos.x;
            float ody = otherPos.y - camPos.y;
            float otherDist = odx * odx + ody * ody;
            if (otherDist < farthestDist) {
                farthestDist = otherDist;
                farthest = j;
            }
        }
        if (farthest < 0)
            continue;
        if (distSq >= farthestDist &&
            At<uint8>(boat, 0x5A) > 7)
            continue;
        apFrameWakeGeneratingBoats[farthest] = boat;
    }
}

// 0x68EE44
bool CBoat::IsSectorAffectedByWake(CVector2D pos, float radius,
                                   CBoat** boats) {
    if (!apFrameWakeGeneratingBoats[0])
        return false;
    int32 count = 0;
    for (int32 i = 0; i < 4 && apFrameWakeGeneratingBoats[i]; ++i) {
        CBoat* boat = apFrameWakeGeneratingBoats[i];
        for (int32 j = 0; j < boat->m_nNumWakeCoords; ++j) {
            float wakeRadius =
                fShapeTime * (WAKE_LIFETIME -
                              boat->m_fWakePtCounters[j]) +
                fShapeLength * static_cast<float>(j) + radius;
            if (std::fabs(boat->m_vecWakeCoords[j].x - pos.x) <
                    wakeRadius &&
                std::fabs(boat->m_vecWakeCoords[j].y - pos.y) <
                    wakeRadius) {
                boats[count++] = boat;
                break;
            }
        }
    }
    return count != 0;
}

// 0x68EF2C
float CBoat::IsVertexAffectedByWake(CVector pos, CBoat* boat,
                                    int16 index, bool reset) {
    if (reset) {
        nWakeSkipCounters[index] = 0;
        nWakeSkipCounterVertex[index] = 8;
    } else if (nWakeSkipCounters[index] > 0) {
        return 0.0f;
    }
    if (boat->m_nNumWakeCoords == 0)
        return 0.0f;
    for (int32 i = 0; i < boat->m_nNumWakeCoords; ++i) {
        float age = WAKE_LIFETIME - boat->m_fWakePtCounters[i];
        // Orig fmadd 0x68EFD4 (batch52).
        float wakeRadius = std::fma(
            fShapeLength, static_cast<float>(i),
            fShapeTime * age);
        float dx = boat->m_vecWakeCoords[i].x - pos.x;
        float dy = boat->m_vecWakeCoords[i].y - pos.y;
        float distSq = std::fma(dx, dx, dy * dy);
        float radiusSq = wakeRadius * wakeRadius;
        if (distSq < radiusSq) {
            nWakeSkipCounterVertex[index] = 0;
            // Orig fmadd + fminnm 0x68F070 (batch52).
            float value = std::fmin(
                std::fma(std::sqrt(distSq / radiusSq),
                         fRangeMult, fTimeMult * age),
                1.0f);
            return 1.0f - value;
        }
        float diff = distSq - radiusSq;
        if (diff > 20.0f) {
            if (nWakeSkipCounterVertex[index] > 3)
                nWakeSkipCounterVertex[index] = 3;
        } else if (diff > 10.0f) {
            if (nWakeSkipCounterVertex[index] > 2)
                nWakeSkipCounterVertex[index] = 2;
        }
    }
    return 0.0f;
}

// 0x68F088
void CBoat::CheckForSkippingCalculations() {
    for (int32 i = 0; i < 4; ++i) {
        int16 vertex = nWakeSkipCounterVertex[i];
        int16 counter = nWakeSkipCounters[i];
        if (vertex >= 1 && vertex <= 7)
            nWakeSkipCounters[i] =
                counter > vertex ? counter - 1 : vertex;
        else if (counter >= 1)
            nWakeSkipCounters[i] = counter - 1;
        nWakeSkipCounterVertex[i] = 8;
    }
}
