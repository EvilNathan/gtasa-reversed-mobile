// CPlane — see Plane.h for scope/status. Bodies from the
// arm64 disassembly of the locked target build; addresses
// in the header. gta-reversed PC Planes.cpp was the logic
// reference; where mobile differs (HID controls, constants,
// quirks) the disassembly wins and the difference is noted.
// Status: reversed, NOT verified on device.

#include "Plane.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// TheCamera object by original symbol (partial stand-in
// via BaseModelInfo.h; fields read by offset below).
extern char TheCameraStorage[] asm("TheCamera");

namespace {

// Raw-offset access for fields of stand-in / partial classes
// (CPed, CCamera, RwFrame/RpAtomic, pool, ...) whose layouts
// are not reversed yet; offsets TERAMATI at each use.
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

float Dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// rand() * 2^-31 (constant bits 0x30000000).
float RandFloat() {
    return static_cast<float>(std::rand()) * 4.656612873e-10f;
}

// Clamp idiom of the original (fcsel): NaN -> -1.
float ClampControl(float v) {
    return v > -1.0f ? (v >= 1.0f ? 1.0f : v) : -1.0f;
}

// RwFrame modelling matrix / translation (frame + 0x20 /
// + 0x50, TERAMATI; RwFrame layout BELUM TERBUKTI here).
RwMatrixTag* FrameModelling(RwFrame* frame) {
    return reinterpret_cast<RwMatrixTag*>(
        static_cast<char*>(static_cast<void*>(frame)) + 0x20);
}
CVector& FrameTranslation(RwFrame* frame) {
    return At<CVector>(frame, 0x50);
}

// Camera position placeable at +0x8/+0x18, forward vector
// at +0x980 (TERAMATI).
CVector& CameraPos() {
    CMatrix* mat = At<CMatrix*>(TheCameraStorage, 0x18);
    return mat ? *reinterpret_cast<CVector*>(&mat->tx)
               : At<CVector>(TheCameraStorage, 0x8);
}

} // namespace

// --- Externals with conflicting partial declarations in
// Automobile.h (see Plane.h note): asm labels carry the
// original mangled names. ---
void AudioTerminate(void* audio)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
void DestroyFxSystem(void* fxMan, FxSystem_c* system)
    asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c");
void FxGetCompositeMatrix(FxSystem_c* system, RwMatrixTag* matrix)
    asm("_ZN10FxSystem_c18GetCompositeMatrixEP11RwMatrixTag");
void FxSetMatrix(FxSystem_c* system, RwMatrixTag* matrix)
    asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag");
void FxCopyParentMatrix(FxSystem_c* system)
    asm("_ZN10FxSystem_c16CopyParentMatrixEv");
void DamageSetAeroplaneCompStatus(void* damage, int32 comp,
                                  uint32 status)
    asm("_ZN14CDamageManager22SetAeroplaneCompStatusEij");
uint32 DamageGetAeroplaneCompStatus(const void* damage, int32 comp)
    asm("_ZNK14CDamageManager22GetAeroplaneCompStatusEi");
bool DamageProgressAeroplaneDamage(void* damage, uint8 comp)
    asm("_ZN14CDamageManager23ProgressAeroplaneDamageEh");
bool HidIsReleased(int32 mapping)
    asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool HidIsPressed(int32 mapping, float* value)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
float WorldFindGroundZFor3DCoord(float x, float y, float z,
                                 bool* found, CEntity** entity)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
bool WorldGetIsLineOfSightClear(const CVector& start,
    const CVector& end, bool buildings, bool vehicles,
    bool peds, bool objects, bool dummies, bool seeThrough,
    bool cameraIgnore)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
CVehicle* WorldFindUnsuspectingTargetCar(CVector pos, CVector from)
    asm("_ZN6CWorld25FindUnsuspectingTargetCarE7CVectorS0_");
CPed* WorldFindUnsuspectingTargetPed(CVector pos, CVector from)
    asm("_ZN6CWorld25FindUnsuspectingTargetPedE7CVectorS0_");
void StoreShadowForVehicle(CVehicle* vehicle, int32 type)
    asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehicle12VEH_SHD_TYPE");
void CamShake(void* camera, float strength, float x, float y,
              float z)
    asm("_ZN7CCamera8CamShakeEffff");
void SetClumpForAllAtomicsFlag(void* clump, int32 flag)
    asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
float GeneralGetATanOfXY(float x, float y)
    asm("_ZN8CGeneral11GetATanOfXYEff");
bool GameLogicLaRiotsActiveHere()
    asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
uint8 TheScriptsIsPlayerOnAMission()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
void StreamingRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void StreamingSetModelIsDeletable(int32 model)
    asm("_ZN10CStreaming19SetModelIsDeletableEi");
void StreamingSetModelTxdIsDeletable(int32 model)
    asm("_ZN10CStreaming22SetModelTxdIsDeletableEi");
void ColSphereSet(void* sphere, float radius, const CVector& pos,
                  uint8 a, uint8 b, uint8 c)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
bool CollisionCheckCameraCollisionBuildings(int32 x, int32 y,
    void* box, void* sphereA, void* sphereB, void* sphereC)
    asm("_ZN10CCollision29CheckCameraCollisionBuildingsEiiP7CColBoxP10CColSphereS3_S3_");
void* PedGroupsGetPedsGroup(const CPed* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void EventDangerCtor(void* event, CEntity* entity, float range)
    asm("_ZN12CEventDangerC1EP7CEntityf");
void EventDangerDtor(void* event)
    asm("_ZN12CEventDangerD1Ev");
bool EventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
void PedGroupIntelligenceAddEvent(void* intelligence, void* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");

// Data externals by original symbol (layouts read by offset).
extern char VehiclePoolPtr[] asm("_ZN6CPools15ms_pVehiclePoolE");
extern char StreamingInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
extern char MobileSettingsArray[]
    asm("_ZN14MobileSettings8settingsE");
extern int16 WeatherRegion asm("_ZN8CWeather13WeatherRegionE");
extern int16 OldWeatherType asm("_ZN8CWeather14OldWeatherTypeE");
extern int16 NewWeatherType asm("_ZN8CWeather14NewWeatherTypeE");
extern uint8 CutsceneProcessing
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
extern uint8 CurrentZoneIsGangArea
    asm("_ZN9CPopCycle24m_bCurrentZoneIsGangAreaE");

// Vehicle pool iteration exactly as the original inlines it:
// objects stride 0xC68 (sizeof CPlane, the pool element),
// flags byte per slot, negative = free. Reverse order.
struct VehiclePool {
    char* objects;   // 0x00
    int8* flags;     // 0x08
    // 0x10 size (int32)
};
VehiclePool* GetVehiclePool() {
    return *reinterpret_cast<VehiclePool**>(VehiclePoolPtr);
}
CVehicle* PoolVehicle(VehiclePool* pool, int32 index) {
    return reinterpret_cast<CVehicle*>(
        pool->objects + index * 0xC68);
}

// Statics (.data init values TERAMATI; .bss ones zero).
int32 CPlane::GenPlane_Status = 0;
int32 CPlane::GenPlane_ModelIndex = 0;
uint32 CPlane::GenPlane_LastTimeGenerated = 0;
bool CPlane::GenPlane_Active = true;
float CPlane::ANDROM_COL_ANGLE_MULT = 0.00015f;
int16 CPlane::HARRIER_NOZZLE_ROTATE_LIMIT = 5000;
int16 CPlane::HARRIER_NOZZLE_SWITCH_LIMIT = 3000;
float CPlane::PLANE_MIN_PROP_SPEED = 0.05f;
float CPlane::PLANE_STD_PROP_SPEED = 0.18f;
float CPlane::PLANE_MAX_PROP_SPEED = 0.34f;
float CPlane::PLANE_ROC_PROP_SPEED = 0.01f;

float HARRIER_NOZZLE_ROTATERATE = 25.0f;
float PLANE_DAMAGE_WAVE_COUNTER_VAR = 0.75f;
float PLANE_DAMAGE_THRESHHOLD = 500.0f;
float PLANE_DAMAGE_SCALE_MASS = 10000.0f;
float PLANE_DAMAGE_DESTROY_THRESHHOLD = 5000.0f;

CPlane::CPlane(int32 modelIndex, uint8 createdBy)
    : CAutomobile(modelIndex, createdBy, 1) {
    m_vehicleType = 4;
    m_fYawControl = 0.0f;
    m_fPitchControl = 0.0f;
    m_fRollControl = 0.0f;
    m_fThrottleControl = 0.0f;
    m_fScriptThrottleControl = 1.0f;
    m_fPreviousRoll = 0.0f;
    m_nStallCounter = 0;
    m_TakeOffDirection = 0.0f;
    m_LowestFlightHeight = 15.0f;
    m_DesiredHeight = 25.0f;
    m_MinHeightAboveTerrain = 20.0f;
    m_FlightDirection = 0.0f;
    m_FlightDirectionAvoidingTerrain = 0.0f;
    m_OldTilt = 0.0f;
    m_OnGroundTimer = 0;
    m_fEngineSpeed = 0.0f;
    m_fPropellerAngle = 0.0f;
    m_fLGearAngle = 0.0f;
    if (modelIndex != 539)
        m_nPhysicalFlags.bFlyer = 1;
    m_nVehicleFlags.bIsBig = 1;
    m_nVehicleFlags.bNeverUseSmallerRemovalRange = 1;
    ExtendedRemovalRange = 255;

    // Door[2] setup per model; m_nDirn/m_nAxis values and
    // open angles TERAMATI (108/-135/-72 degrees in rad).
    auto setupDoor = [this](float openAngle, uint16 dirn,
                            uint8 axis) {
        Damage.SetDoorStatus(FRONT_LEFT_DOOR, 0);
        Door[2].m_fOpenAngle = openAngle;
        Door[2].m_fClosedAngle = 0.0f;
        Door[2].m_nDirn = dirn;
        Door[2].m_nAxis = axis;
    };
    // No null check on GetFirstObject (quirk); byte +2 is
    // the RwObject visibility flag (INFERENSI).
    auto hideNode = [this](int32 node) {
        At<uint8>(GetFirstObject(m_aCarNodes[node]), 0x2) = 0;
    };
    switch (modelIndex) {
    case 476:
    case 512:
    case 520:
        setupDoor(1.8849558f, 19, 1);
        break;
    case 513:
        setupDoor(1.8849558f, 19, 1);
        hideNode(7);
        hideNode(4);
        break;
    case 519:
        setupDoor(-2.3561945f, 18, 1);
        hideNode(5);
        break;
    case 539:
        if (BouncingPanels[0].m_nComponentIndex == -1)
            BouncingPanels[0].SetPanel(21, 1, -0.25f);
        break;
    case 553:
        setupDoor(-1.2566371f, 20, 2);
        break;
    default:
        break;
    }

    CVehicleModelInfo* modelInfo =
        static_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[modelIndex]);
    for (int32 i = 0; i < 4; ++i) {
        CVector vecA, vecB;
        modelInfo->GetWheelPosn(i, vecA, false);
        modelInfo->GetWheelPosn(i, vecB, true);
        m_aWheelSuspensionHeights[i] += vecB.z - vecA.z;
    }

    m_FiringRateMultiplier = 16;
    m_nDamageControlWaveCounter = 0;
    m_GunflashFxPtrs = nullptr;
    m_FireMissilePressedTime = 0;
    m_pLastMissileTarget = nullptr;
    // m_LastHSMissileLOSTime/m_bLastHSMissileLOS (0xC30) and
    // m_fireTime (0xC60) are NOT initialised (quirk).
    for (int32 i = 0; i < 4; ++i)
        m_fxSysNozzle[i] = nullptr;
    m_fxSysFire = nullptr;
    if (modelIndex == 520)
        m_nSuspensionHydraulics =
            static_cast<uint16>(HARRIER_NOZZLE_ROTATE_LIMIT);
    m_fxActive = false;
}

CPlane::~CPlane() {
    if (m_GunflashFxPtrs) {
        // GetPlaneNumGuns re-evaluated every iteration.
        for (int32 i = 0; i < GetPlaneNumGuns(); ++i) {
            if (m_GunflashFxPtrs[i]) {
                m_GunflashFxPtrs[i]->Kill();
                DestroyFxSystem(&g_fxMan, m_GunflashFxPtrs[i]);
            }
        }
        delete[] m_GunflashFxPtrs;
        m_GunflashFxPtrs = nullptr;
    }
    // Nozzle/fire systems are killed but not destroyed
    // (quirk, unlike the gunflash array above).
    for (int32 i = 0; i < 4; ++i) {
        if (m_fxSysNozzle[i]) {
            m_fxSysNozzle[i]->Kill();
            m_fxSysNozzle[i] = nullptr;
        }
    }
    if (m_fxSysFire) {
        m_fxSysFire->Kill();
        m_fxSysFire = nullptr;
    }
    // Terminate runs here and again in ~CAutomobile (quirk).
    AudioTerminate(&m_VehicleAudioEntity);
}

void CPlane::SetGearDown() {
    m_fLGearAngle = 0.0f;
    m_fAirResistance = pHandling->fDragCoeff * 0.5f / 1000.0f;
    for (int32 i = 0; i < 4; ++i)
        Damage.m_Wheel[i] = 0;
}

void CPlane::SetGearUp() {
    m_fLGearAngle = 1.0f;
    m_fAirResistance = pFlyingHandling->fGearUpResMult *
        (pHandling->fDragCoeff * 0.5f / 1000.0f);
    for (int32 i = 0; i < 4; ++i)
        Damage.m_Wheel[i] = 2;
}

void CPlane::Render() {
    DontUseSmallerRemovalRange =
        CTimer::m_snTimeInMilliseconds + 3000;
    CVehicle::Render();
}

void CPlane::IsAlreadyFlying() {
    // Void despite the name (quirk): backdates the timer.
    m_OnGroundTimer = CTimer::m_snTimeInMilliseconds - 20000;
}

void CPlane::Fix() {
    Damage.ResetDamageStatus();
    if (pHandling->mFlags & 0x100) {
        for (int32 door = 2; door < 6; ++door)
            Damage.SetDoorStatus(door, 4);
    }
    m_nVehicleFlags.bIsDamaged = 0;
}

void CPlane::SetupDamageAfterLoad() {
    // Only the flag; the base is not called (quirk).
    m_nVehicleFlags.bIsDamaged = 0;
}

void CPlane::OpenDoor(CPed* ped, int32 component, eDoors door,
                      float ratio, bool a) {
    CAutomobile::OpenDoor(ped, component, door, ratio, a & 1);
}

bool CPlane::SetUpWheelColModel(CColModel* /*colModel*/) {
    return false;
}

bool CPlane::BurstTyre(uint8 /*tyre*/, bool /*a*/) {
    return false;
}

void CPlane::ProcessControl() {
    if (m_info.nStatus == 0 &&
        (m_nModelIndex & ~1) == 512) {
        // Result discarded (quirk). Driver ped type at
        // +0x720 (TERAMATI).
        CPad::GetPad(pDriver && At<int32>(pDriver, 0x720) == 1
                         ? 1 : 0);
        if (HidIsReleased(102))
            m_fxActive = !m_fxActive;
    }
    if (m_fxActive &&
        !(m_nVehicleFlags.bEngineOn &&
          !m_nVehicleFlags.bIsDrowning && pDriver))
        m_fxActive = false;
    if (m_nModelIndex == 460) {
        for (int32 i = 0; i < 4; ++i)
            Damage.SetWheelStatus(i, 2);
    }
    CAutomobile::ProcessControl();
    // Stall counter handed to the audio entity (+0x90) as
    // uint16, then cleared (quirk).
    At<uint16>(&m_VehicleAudioEntity, 0x90) =
        static_cast<uint16>(m_nStallCounter);
    if (m_nStallCounter)
        m_nStallCounter = 0;
    ProcessWeapons();
    if (m_nModelIndex == 539) {
        for (int32 i = 0; i < 4; ++i)
            m_aWheelState[i] = static_cast<tWheelState>(0);
    }
    if (m_fxSysFire) {
        m_fireTime -= static_cast<int32>(static_cast<uint32>(
            CTimer::ms_fTimeStep / 50.0f * 1000.0f));
        RwMatrixTag matrix;
        FxGetCompositeMatrix(m_fxSysFire, &matrix);
        CVector pos(matrix.pos.x, matrix.pos.y, matrix.pos.z);
        CVector vel(m_vecMoveSpeed.x * -5.0f,
                    m_vecMoveSpeed.y * -5.0f,
                    m_vecMoveSpeed.z * -5.0f);
        FxPrtMult_c mult(0.0f, 0.0f, 0.0f, 0.2f, 1.0f, 1.0f,
                         0.1f);
        FxSystem_c* fireSystem = *reinterpret_cast<FxSystem_c**>(reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(&g_fx) + 0x40));
        fireSystem->AddParticle(
            reinterpret_cast<RwV3d*>(&pos),
            reinterpret_cast<RwV3d*>(&vel), 0.0f, &mult, -1.0f,
            1.2f, 0.6f, 0);
        fireSystem->AddParticle(
            reinterpret_cast<RwV3d*>(&pos),
            reinterpret_cast<RwV3d*>(&vel), 0.05f, &mult, -1.0f,
            1.2f, 0.6f, 0);
        if (m_fireTime < 1 || m_nVehicleFlags.bIsDrowning) {
            m_fxSysFire->Kill();
            m_fxSysFire = nullptr;
        }
    }
}

void CPlane::ProcessControlInputs(uint8 player) {
    CPad* pad = CPad::GetPad(player);
    const float timeStep = CTimer::ms_fTimeStep;
    // m_pMat dereferenced without a null check (quirk).
    const float forwardSpeed =
        m_vecMoveSpeed.x * m_pMat->xy +
        m_vecMoveSpeed.y * m_pMat->yy +
        m_vecMoveSpeed.z * m_pMat->zy;
    const int32 inputType = CHID::GetInputType();

    float rollIn, pitchIn;
    if (inputType == 2) {
        // Several GetPad results are discarded (quirk).
        CPad::GetPad(player);
        rollIn = CPad::NewMouseControllerState.m_AmountMoved.x *
            0.12f;
        CPad::GetPad(player);
        pitchIn = CPad::NewMouseControllerState.m_AmountMoved.y *
            0.08f;
        if (HidIsPressed(90, nullptr))
            rollIn = -1.0f;
        if (HidIsPressed(91, nullptr))
            rollIn = 1.0f;
        if (HidIsPressed(92, nullptr))
            pitchIn = -1.0f;
        if (HidIsPressed(93, nullptr))
            pitchIn = 1.0f;
        // MobileSettings::settings[30]/[32].value (entry
        // stride 0x28, value at +0x10, TERAMATI).
        rollIn *= static_cast<float>(
                      At<int32>(MobileSettingsArray, 0x4E8)) /
                      100.0f * 0.5f + 0.5f;
        pitchIn *= static_cast<float>(
                       At<int32>(MobileSettingsArray, 0x510)) /
                       100.0f * 0.5f + 0.5f;
        if (m_nModelIndex == 513) {
            rollIn *= 0.75f;
            pitchIn *= 0.75f;
        }
    } else {
        rollIn = static_cast<float>(
                     pad->GetSteeringLeftRight()) * 0.0078125f;
        pitchIn = static_cast<float>(
                      pad->GetSteeringUpDown()) * 0.0078125f;
    }

    m_fPitchControl = ClampControl(
        m_fPitchControl +
        (pitchIn - m_fPitchControl) * (timeStep * 0.069f));
    m_fRollControl = ClampControl(
        m_fRollControl +
        (rollIn - m_fRollControl) * (timeStep * 0.069f));

    if (m_nModelIndex == 539) {
        float steer = static_cast<float>(
                          pad->GetSteeringLeftRight()) *
                      0.0078125f;
        m_fYawControl +=
            (steer - m_fYawControl) * (timeStep * 0.02f);
        steer = static_cast<float>(pad->GetSteeringLeftRight()) *
            0.0078125f;
        // Opposite sign to the smoothing above (quirk).
        m_fYawControl +=
            (m_fYawControl - steer) * 0.2f * timeStep;
    } else {
        const float steer =
            static_cast<float>(pad->GetSteeringLeftRight()) *
            0.0078125f;
        m_fYawControl +=
            (steer - m_fYawControl) * (timeStep * 0.069f);
    }
    m_fYawControl = ClampControl(m_fYawControl);
    float steerFactor = 1.0f - forwardSpeed;
    if (steerFactor < 0.1f)
        steerFactor = 0.1f;
    m_fSteerAngle = m_fYawControl *
        (pHandling->fSteeringLock * -0.017453292f) * steerFactor;
    if (m_nModelIndex == 539 && pad->GetHandBrake() != 0) {
        m_fSteerAngle *= 1.5f;
        m_fYawControl *= 1.5f;
    }

    float throttle;
    if (inputType == 2) {
        throttle = 0.0f;
        float value = 0.0f;
        if (HidIsPressed(8, &value))
            throttle = value;
        if (HidIsPressed(6, &value))
            throttle = -value;
        if (HidIsPressed(8, nullptr) &&
            HidIsPressed(6, nullptr))
            throttle = 0.0f;
    } else {
        throttle = static_cast<float>(pad->GetAccelerate() -
                                      pad->GetBrake()) / 255.0f;
    }
    m_fThrottleControl = throttle;

    // Landing gear toggle/animation. The IsReleased(102)
    // result is discarded on some paths (quirk); the branch
    // structure below mirrors the original exactly.
    bool groundFound = false;
    const CVector& pos = PosRef(this);
    const float groundZ = WorldFindGroundZFor3DCoord(
        pos.x, pos.y, pos.z, &groundFound, nullptr);
    bool wheelCheck;
    if (groundFound && pos.z - groundZ <= 30.0f) {
        if (pad->GetAccelerate() == 0 && m_fLGearAngle == 1.0f) {
            HidIsReleased(102);
            wheelCheck = true;
        } else {
            wheelCheck = HidIsReleased(102);
        }
    } else if (m_fLGearAngle != 0.0f) {
        wheelCheck = HidIsReleased(102);
    } else {
        HidIsReleased(102);
        wheelCheck = true;
    }
    bool gearAnimate = true;
    if (wheelCheck) {
        bool allRatiosOne = true;
        for (int32 i = 0; i < 4; ++i)
            if (m_aWheelRatios[i] != 1.0f)
                allRatiosOne = false;
        if (allRatiosOne &&
            pFlyingHandling->fGearUpResMult < 1.0f &&
            m_nModelIndex != 464) {
            // Instant toggle, no clamp/air-resistance update
            // on the down path (quirk).
            if (m_fLGearAngle == 0.0f) {
                m_fLGearAngle += timeStep * 0.02f;
                for (int32 i = 0; i < 4; ++i)
                    Damage.m_Wheel[i] = 2;
            } else if (m_fLGearAngle == 1.0f) {
                m_fLGearAngle = -1.0f + timeStep * 0.02f;
            } else {
                m_fLGearAngle = -m_fLGearAngle;
            }
            gearAnimate = false;
        }
    }
    if (gearAnimate) {
        if (m_fLGearAngle < 0.0f) {
            m_fLGearAngle += timeStep * 0.02f;
            if (m_fLGearAngle >= 0.0f)
                SetGearDown();
        } else if (m_fLGearAngle > 0.0f &&
                   m_fLGearAngle < 1.0f) {
            m_fLGearAngle += timeStep * 0.02f;
            if (m_fLGearAngle >= 1.0f)
                SetGearUp();
        }
    }

    if (m_nModelIndex == 520) {
        const int32 limit = HARRIER_NOZZLE_ROTATE_LIMIT;
        if (inputType == 2) {
            static int32 nKeyboardSuspensionDirection = 1;
            int32 cur = static_cast<int32>(
                static_cast<float>(m_nSuspensionHydraulics) +
                timeStep * HARRIER_NOZZLE_ROTATERATE *
                    static_cast<float>(
                        nKeyboardSuspensionDirection));
            if (cur < 0)
                cur = 0;
            if (cur > limit)
                cur = limit;
            m_nSuspensionHydraulics = static_cast<uint16>(cur);
            if (HidIsReleased(87))
                nKeyboardSuspensionDirection =
                    -nKeyboardSuspensionDirection;
        } else {
            if (forwardSpeed > 0.15f &&
                pad->GetAccelerate() != 0) {
                m_nOldSuspensionHydraulics =
                    m_nSuspensionHydraulics;
                // Reversed sign: snaps towards 0 (quirk,
                // TERAMATI).
                int32 cur = static_cast<int32>(
                    HARRIER_NOZZLE_ROTATERATE * timeStep -
                    static_cast<float>(m_nSuspensionHydraulics));
                if (cur < 0)
                    cur = 0;
                if (cur > limit)
                    cur = limit;
                m_nSuspensionHydraulics =
                    static_cast<uint16>(cur);
            }
            if (forwardSpeed < 0.88f && pad->GetBrake() != 0) {
                m_nOldSuspensionHydraulics =
                    m_nSuspensionHydraulics;
                int32 cur = static_cast<int32>(
                    HARRIER_NOZZLE_ROTATERATE * timeStep +
                    static_cast<float>(m_nSuspensionHydraulics));
                if (cur < 0)
                    cur = 0;
                m_nSuspensionHydraulics =
                    static_cast<uint16>(cur);
            }
        }
        if (m_nSuspensionHydraulics > limit)
            m_nSuspensionHydraulics =
                static_cast<uint16>(limit);
    }

    m_fGasPedal = 0.0f;
    m_nVehicleFlags.bIsHandbrakeOn = 0;
    float brake;
    if (forwardSpeed > 0.0f && pad->GetBrake() != 0) {
        brake = static_cast<float>(pad->GetBrake()) / 255.0f;
        if (forwardSpeed > 0.35f)
            brake *= 0.5f;
    } else if (Magnitude(m_vecMoveSpeed) < 0.1f &&
               pad->GetBrake() <= 9 &&
               pad->GetAccelerate() < 10) {
        brake = 0.5f;
    } else {
        brake = 0.0f;
    }
    m_fBrakePedal = brake;

    if (pad->DisablePlayerControls != 0) {
        m_fGasPedal = 1.0f;
        m_nVehicleFlags.bIsHandbrakeOn = 1;
        static_cast<CPlayerPed*>(FindPlayerPed(-1))
            ->KeepAreaAroundPlayerClear();
        const float speed = Magnitude(m_vecMoveSpeed);
        if (speed > 0.28f) {
            const float scale = 0.28f / speed;
            m_vecMoveSpeed.x *= scale;
            m_vecMoveSpeed.y *= scale;
            m_vecMoveSpeed.z *= scale;
        }
    }
}

void CPlane::ProcessFlyingCarStuff() {
    const float timeStep = CTimer::ms_fTimeStep;
    if (timeStep <= 0.0f)
        return;
    m_nDamageControlWaveCounter += static_cast<uint32>(
        ((1.0f - PLANE_DAMAGE_WAVE_COUNTER_VAR) +
         1.5f * RandFloat()) *
        static_cast<float>(static_cast<uint32>(
            timeStep / 50.0f * 1000.0f)));

    float yaw = m_fYawControl;
    float pitch = m_fPitchControl;
    float roll = m_fRollControl;
    float throttle = m_fThrottleControl;

    if (m_nHealth < 250.0f && m_info.nStatus == 0) {
        DamageSetAeroplaneCompStatus(&Damage, 12, 2);
        DamageSetAeroplaneCompStatus(&Damage, 13, 2);
        if (m_pMat) {
            float mag = std::sqrt(m_pMat->xx * m_pMat->xx +
                                  m_pMat->yx * m_pMat->yx);
            if (m_pMat->zz < 0.0f)
                mag = -mag;
            const float angle = std::atan2(m_pMat->zx, mag);
            if (std::fabs(angle) < 2.3561945f)
                roll += 0.75f;
            yaw += 0.5f;
            if (std::fabs(angle) > 1.5707963f)
                pitch += 0.5f;
        } else {
            roll += 0.75f;
            yaw += 0.5f;
        }
    }

    const float speed = Magnitude(m_vecMoveSpeed);
    float speedFactor = speed * 3.0f;
    if (speedFactor > 1.0f)
        speedFactor = 1.0f;

    if (m_nModelIndex != 464) {
        for (int32 i = 0; i < 13; ++i) {
            const int32 comp = 12 + i;
            const uint32 status =
                DamageGetAeroplaneCompStatus(&Damage, comp);
            if (status < 1 || !m_aCarNodes[comp])
                continue;
            // Panel lookup; slot 3 is ChassisDoor's first
            // int16 (m_fOpenAngle bits) treated as a panel
            // (quirk).
            int32 panel = -1;
            for (int32 p = 0; p < 3; ++p)
                if (BouncingPanels[p].m_nComponentIndex == comp)
                    panel = p;
            if (At<int16>(&ChassisDoor, 0) == comp)
                panel = 3;

            const float statusF = static_cast<float>(status);
            float smokeScale = 0.0f;
            bool smoke = false;
            if (comp >= 12 && comp <= 15) {
                if (throttle > 0.0f) {
                    throttle +=
                        (std::sin(static_cast<float>(
                                      m_nDamageControlWaveCounter) *
                                  6.2831855f / 2500.0f) -
                         1.0f) *
                        (statusF * statusF * 0.2f * timeStep) *
                        (0.2f + 1.6f * RandFloat());
                }
            } else if (comp >= 16 && comp <= 20) {
                float* control = comp == 16 ? &m_fYawControl
                    : comp <= 18 ? &m_fPitchControl
                                 : &m_fRollControl;
                *control *= 1.0f - 0.2f * statusF;
                *control += timeStep *
                    (speedFactor * statusF * statusF) *
                    (-0.05f + 0.1f * RandFloat());
                if (panel >= 0 && panel < 3) {
                    BouncingPanels[panel]
                        .m_vecBounceTurnSpeed.y +=
                        timeStep *
                        (speedFactor * statusF * statusF) *
                        (-0.002f + 0.004f * RandFloat());
                    pitch += BouncingPanels[panel]
                                 .m_vecBounceAngle.y * -10.0f;
                    roll += BouncingPanels[panel]
                                .m_vecBounceAngle.y *
                            (comp == 19 ? 10.0f : -10.0f);
                }
                // Only yaw is re-read from the member
                // (quirk); pitch/roll locals keep the panel
                // additions above.
                yaw = m_fYawControl;
                smokeScale = comp == 16 ? statusF * 0.2f
                                        : statusF * 0.25f;
                smoke = smokeScale > 0.0f;
            } else {
                continue;
            }

            if (!smoke || m_nVehicleFlags.bIsDrowning)
                continue;
            if (speedFactor <= 0.3f && (std::rand() & 7) != 0)
                continue;
            const CVector& camPos = CameraPos();
            const CVector& pos = PosRef(this);
            const float dx = pos.x - camPos.x;
            const float dy = pos.y - camPos.y;
            const float dz = pos.z - camPos.z;
            if (dx * dx + dy * dy + dz * dz >= 6400.0f &&
                m_info.nStatus != 0)
                continue;
            // m_pMat dereferenced without a null check
            // (quirk).
            CVector particlePos =
                *m_pMat * FrameTranslation(m_aCarNodes[comp]);
            FxPrtMult_c mult(0.0f, 0.0f, 0.0f, 0.2f, 1.0f, 1.0f,
                             statusF);
            // Field at +0x18 overwritten with rand (quirk).
            At<float>(&mult, 0x18) = RandFloat();
            CVector vel(
                m_vecMoveSpeed.x * 12.5f *
                    (0.9f + 0.2f * RandFloat()),
                m_vecMoveSpeed.y * 12.5f *
                    (0.9f + 0.2f * RandFloat()),
                m_vecMoveSpeed.z * 12.5f *
                    (0.9f + 0.2f * RandFloat()));
            particlePos.x +=
                statusF - 2.0f * statusF * RandFloat();
            particlePos.y +=
                statusF - 2.0f * statusF * RandFloat();
            particlePos.z +=
                statusF - 2.0f * statusF * RandFloat();
            (*reinterpret_cast<FxSystem_c**>(
                reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(&g_fx) + 0x40)))
                ->AddParticle(
                reinterpret_cast<RwV3d*>(&particlePos),
                reinterpret_cast<RwV3d*>(&vel), 0.0f, &mult,
                -1.0f, 1.2f, 0.6f, 0);
        }
    }

    const int32 status = m_info.nStatus;
    if (status <= 8 && (0x109 & (1 << status)) != 0) {
        float target = PLANE_STD_PROP_SPEED;
        if (throttle > 0.0f)
            target += throttle *
                (PLANE_MAX_PROP_SPEED - PLANE_STD_PROP_SPEED);
        else if (throttle < 0.0f)
            target += throttle *
                (PLANE_STD_PROP_SPEED - PLANE_MIN_PROP_SPEED);
        if (status == 0 || status == 8) {
            const eFlightModel flightModel =
                m_nModelIndex == 464 ? FLIGHTMODEL_DODO
                                     : FLIGHTMODEL_PLANE_LOWPOWER;
            const float posZ = PosRef(this).z;
            // HeightAboveCeiling called three times (quirk).
            if (HeightAboveCeiling(posZ, flightModel) > 0.0f) {
                float scale =
                    HeightAboveCeiling(posZ, flightModel) / 50.0f;
                if (scale < 0.0f)
                    scale = 0.0f;
                target *= scale;
                throttle +=
                    HeightAboveCeiling(posZ, flightModel) /
                    -25.0f;
                if (throttle < -1.0f)
                    throttle = -1.0f;
            }
        }
        m_fEngineSpeed += (target - m_fEngineSpeed) *
            PLANE_ROC_PROP_SPEED * timeStep;
        if (m_nVehicleFlags.bIsDrowning) {
            m_nVehicleFlags.bEngineOn = 0;
            m_fEngineSpeed = 0.0f;
            throttle = 0.0f;
        }
        if (m_nModelIndex == 464) {
            if (m_nVehicleFlags.bEngineOn &&
                !m_nVehicleFlags.bIsDrowning)
                FlyingControl(FLIGHTMODEL_RCPLANE, yaw, pitch,
                              roll, throttle);
        } else if (m_nVehicleFlags.bEngineOn) {
            const double speedSq =
                static_cast<double>(m_vecMoveSpeed.x) *
                    m_vecMoveSpeed.x +
                static_cast<double>(m_vecMoveSpeed.y) *
                    m_vecMoveSpeed.y +
                static_cast<double>(m_vecMoveSpeed.z) *
                    m_vecMoveSpeed.z;
            if (!(m_fEngineSpeed <= PLANE_MIN_PROP_SPEED &&
                  speedSq <= 0.05)) {
                if (m_nModelIndex == 520 && status == 0 &&
                    m_nSuspensionHydraulics <
                        HARRIER_NOZZLE_SWITCH_LIMIT) {
                    // Hunter (425) flying handling (quirk).
                    tFlyingHandlingData* saved = pFlyingHandling;
                    pFlyingHandling =
                        mod_HandlingManager.GetFlyingPointer(
                            At<uint8>(CModelInfo::ms_modelInfoPtrs
                                          [425],
                                      0x7A));
                    if (throttle > 0.0f ||
                        (nNoOfContactWheels <= 3 &&
                         m_nPhysicalFlags.bForceFullWaterCheck))
                        FlyingControl(FLIGHTMODEL_HELI, yaw,
                                      pitch, -roll,
                                      throttle * 0.25f);
                    pFlyingHandling = saved;
                } else {
                    FlyingControl(FLIGHTMODEL_PLANE, yaw, pitch,
                                  roll, throttle);
                }
            }
        }
    } else {
        if (m_fEngineSpeed > timeStep * 0.001f) {
            m_nNoOfStaticFrames = 0;
            m_fEngineSpeed -= timeStep *
                (m_fEngineSpeed > PLANE_STD_PROP_SPEED ? 0.003f
                                                       : 0.001f);
        } else {
            m_fEngineSpeed = 0.0f;
            m_nVehicleFlags.bEngineOn = 0;
        }
    }
}

void CPlane::PreRender() {
    const float timeStep = CTimer::ms_fTimeStep;
    CVehicleModelInfo* modelInfo =
        static_cast<CVehicleModelInfo*>(
            CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    CColModel& colModel = GetColModel();
    CVehicle::PreRender();
    if (m_nModelIndex == 539)
        DoHoverSuspensionRatios();

    if (m_nVehicleFlags.bVehicleColProcessed) {
        DoBurstAndSoftGroundRatios();
        for (int32 i = 0; i < 4; ++i) {
            const float suspLen = m_fSuspensionLength[i];
            const float lineLen = m_fLineLength[i];
            const float ratio = m_aWheelRatios[i];
            const float s12 =
                (ratio - (1.0f - suspLen / lineLen)) /
                (suspLen / lineLen);
            CVector wheelPos;
            modelInfo->GetWheelPosn(i, wheelPos, true);
            float z = wheelPos.z +
                pHandling->fSuspensionUpperLimit;
            if (s12 > 0.0f)
                z -= s12 * suspLen;
            if (z <= m_aWheelSuspensionHeights[i] &&
                !(m_nPhysicalFlags.bUsingSpecialColModel &&
                  (hFlagsLocal & 0x20000)))
                z = m_aWheelSuspensionHeights[i] +
                    (z - m_aWheelSuspensionHeights[i]) * 0.75f;
            m_aWheelSuspensionHeights[i] = z;
            if (m_nModelIndex == 592) {
                if (ratio < 1.0f) {
                    float dot = Dot(
                        m_aWheelColPoints[i].m_vecNormal,
                        CVector(m_pMat->xy, m_pMat->yy,
                                m_pMat->zy));
                    if (dot < -1.0f)
                        dot = -1.0f;
                    if (dot > 1.0f)
                        dot = 1.0f;
                    m_aWheelPitchAngles[i] = -std::asin(dot);
                } else {
                    m_aWheelPitchAngles[i] *= 0.95f;
                }
            }
        }
    }

    UpdateWheelMatrix(4, 1);
    UpdateWheelMatrix(7, 1);
    UpdateWheelMatrix(2, 1);
    UpdateWheelMatrix(5, m_nModelIndex == 520 ? 4 : 0);

    m_fPropellerAngle += m_fEngineSpeed * timeStep;
    while (m_fPropellerAngle > 6.2831855f)
        m_fPropellerAngle -= 6.2831855f;

    CMatrix matrix;
    if (m_info.nStatus <= 3) {
        // Control surfaces: attach to the node modelling
        // matrix, rotate about the axis from the original
        // component position, write back via quaternion.
        auto rotateNode = [this, &matrix, modelInfo, &colModel](
                              int32 node, int32 positionIndex,
                              const CVector& fallbackAxis,
                              float angle, bool negateAxisX,
                              float gearScale) {
            if (!m_aCarNodes[node])
                return;
            matrix.Attach(FrameModelling(m_aCarNodes[node]),
                          false);
            matrix.UpdateRW();
            CVector axis =
                modelInfo->m_pStructure
                    ->m_positions[positionIndex];
            axis.x -= matrix.tx;
            axis.y -= matrix.ty;
            axis.z -= matrix.tz;
            if (axis.x == 0.0f && axis.y == 0.0f &&
                axis.z == 0.0f)
                axis = fallbackAxis;
            if (negateAxisX)
                axis.x = -axis.x;
            axis.Normalise();
            CQuaternion quat;
            RwV3d rwAxis{axis.x, axis.y, axis.z};
            quat.Set(&rwAxis, angle);
            quat.Get(matrix.m_pRwMat);
            if (gearScale > 1.0f) {
                matrix.Update();
                if (axis.x == 1.0f || axis.x == -1.0f) {
                    matrix.yy *= gearScale;
                } else {
                    CVector compPos;
                    if (modelInfo->GetOriginalCompPosition(
                            compPos, node)) {
                        // ColModel float at +0x10 (bounding
                        // sphere radius, INFERENSI).
                        compPos.y += (1.0f - gearScale) *
                            (At<float>(&colModel, 0x10) * 0.03f);
                        matrix.SetTranslateOnly(compPos.x,
                                                compPos.y,
                                                compPos.z);
                    }
                }
                matrix.UpdateRW();
            }
        };

        const float yawAngle = m_fYawControl * 0.6981317f;
        rotateNode(16, 11, CVector(0.0f, 0.0f, 1.0f), yawAngle,
                   false, 1.0f);
        if (m_nModelIndex == 539 && m_aCarNodes[24]) {
            matrix.Attach(FrameModelling(m_aCarNodes[24]),
                          false);
            matrix.UpdateRW();
            CQuaternion quat;
            RwV3d axis{0.0f, 0.0f, 1.0f};
            // Same quaternion as the rudder (quirk): axis
            // recomputed from node 16 in the original; the
            // fallback axis is used here when node 16 is
            // absent (BELUM TERBUKTI).
            quat.Set(&axis, yawAngle);
            quat.Get(matrix.m_pRwMat);
        }

        float gearScale = 1.0f;
        float gearLift = 0.0f;
        if (pFlyingHandling->fGearDownLiftMult > 1.0f &&
            std::fabs(m_fLGearAngle) < 1.0f &&
            (m_aCarNodes[21] || m_aCarNodes[22])) {
            gearScale =
                1.0f + (1.0f - std::fabs(m_fLGearAngle)) * 0.5f;
            gearLift =
                (1.0f - std::fabs(m_fLGearAngle)) * 0.3f;
        }
        rotateNode(20, 9, CVector(1.0f, 0.0f, 0.0f),
                   m_fRollControl * -0.5235988f + gearLift,
                   false, gearScale);
        rotateNode(19, 9, CVector(1.0f, 0.0f, 0.0f),
                   gearLift + 0.5235988f * m_fRollControl, true,
                   gearScale);
        rotateNode(18, 10, CVector(1.0f, 0.0f, 0.0f),
                   m_fPitchControl * -0.4363323f, false, 1.0f);
        rotateNode(17, 10, CVector(1.0f, 0.0f, 0.0f),
                   m_fPitchControl * 0.4363323f, true, 1.0f);
    }

    // Propellers: alternating angle sign/scale and atomic
    // alpha 255/0 (quirk).
    const float propAngles[4] = {2.0f * m_fPropellerAngle,
                                 -m_fPropellerAngle,
                                 -2.0f * m_fPropellerAngle,
                                 m_fPropellerAngle};
    for (int32 i = 0; i < 4; ++i) {
        RwFrame* node = m_aCarNodes[12 + i];
        if (!node)
            continue;
        SetComponentRotation(node, 1, propAngles[i], true);
        RpAtomic* atomic = nullptr;
        RwFrameForAllObjects(node, GetCurrentAtomicObjectCB,
                             &atomic);
        if (atomic)
            At<uint8>(atomic, 0x2) =
                (i % 2 == 0) ? 255 : 0;
    }

    // Gear doors per model (axis, angles; all scaled by
    // |gear angle|).
    {
        int32 axis1 = 1, axis2 = -1;
        float angle21 = -1.4835298f, angle22 = 1.4835298f;
        float angle23 = 0.0f, angle24 = 0.0f;
        switch (m_nModelIndex) {
        case 519:
        case 577:
            axis2 = 0;
            angle23 = 2.268928f;
            break;
        case 520:
            axis1 = 0;
            axis2 = 0;
            angle21 = -1.5707963f;
            angle22 = -1.3962634f;
            angle23 = 2.268928f;
            angle24 = 2.268928f;
            break;
        case 553:
            axis1 = 0;
            axis2 = -1;
            angle21 = 1.308997f;
            angle22 = 1.308997f;
            break;
        case 592:
            axis1 = 0;
            axis2 = 0;
            angle21 = 2.268928f;
            angle22 = 2.268928f;
            angle23 = -2.268928f;
            break;
        default:
            break;
        }
        const float gear = std::fabs(m_fLGearAngle);
        if (m_aCarNodes[21])
            SetComponentRotation(m_aCarNodes[21], axis1,
                                 angle21 * gear, true);
        if (m_aCarNodes[22])
            SetComponentRotation(m_aCarNodes[22], axis1,
                                 angle22 * gear, true);
        if (axis2 >= 0 && m_aCarNodes[23])
            SetComponentRotation(m_aCarNodes[23], axis2,
                                 angle23 * gear, true);
        if (angle24 != 0.0f && m_aCarNodes[24])
            SetComponentRotation(m_aCarNodes[24], axis2,
                                 angle24 * gear, true);
    }

    if (m_nModelIndex == 520) {
        const float nozzleAngle =
            static_cast<float>(m_nSuspensionHydraulics) *
            1.5707963f /
            static_cast<float>(HARRIER_NOZZLE_ROTATE_LIMIT);
        if (m_aCarNodes[6])
            SetComponentRotation(m_aCarNodes[6], 0, nozzleAngle,
                                 true);
        if (m_aCarNodes[3])
            SetComponentRotation(m_aCarNodes[3], 0, nozzleAngle,
                                 true);
        if (!m_nVehicleFlags.bEngineOn) {
            for (int32 i = 0; i < 4; ++i) {
                if (m_fxSysNozzle[i]) {
                    m_fxSysNozzle[i]->Kill();
                    m_fxSysNozzle[i] = nullptr;
                }
            }
            if (m_fxSysHeliDust) {
                m_fxSysHeliDust->Kill();
                m_fxSysHeliDust = nullptr;
                m_heliDustRatio = 0.0f;
            }
        } else {
            const float thrust =
                m_fThrottleControl * 0.5f + 0.5f;
            if (m_nSuspensionHydraulics <
                HARRIER_NOZZLE_SWITCH_LIMIT) {
                if (m_fxSysHeliDust) {
                    m_fxSysHeliDust->Kill();
                    m_fxSysHeliDust = nullptr;
                    m_heliDustRatio = 0.0f;
                }
            } else {
                DoHeliDustEffect(thrust, 2.0f);
            }
            static const CVector offsets[4] = {
                {0.7f, -0.45f, 0.05f},
                {-0.82f, -0.45f, 0.05f},
                {0.63f, -0.45f, 0.07f},
                {-0.75f, -0.45f, 0.07f},
            };
            const int32 nozzleNodes[4] = {6, 6, 3, 3};
            for (int32 i = 0; i < 4; ++i) {
                if (!m_fxSysNozzle[i] && m_pRwObject) {
                    RwFrame* frame = At<RwFrame*>(m_pRwObject,
                                                  0x8);
                    CVector zero(0.0f, 0.0f, 0.0f);
                    m_fxSysNozzle[i] = g_fxMan.CreateFxSystem(
                        const_cast<char*>("jetthrust"),
                        reinterpret_cast<RwV3d*>(&zero),
                        FrameModelling(frame), 0);
                    if (m_fxSysNozzle[i]) {
                        m_fxSysNozzle[i]->Play();
                        m_fxSysNozzle[i]->SetLocalParticles(1);
                        FxCopyParentMatrix(m_fxSysNozzle[i]);
                    }
                }
                if (m_fxSysNozzle[i] &&
                    m_aCarNodes[nozzleNodes[i]]) {
                    CMatrix nodeMatrix;
                    nodeMatrix.Attach(
                        FrameModelling(
                            m_aCarNodes[nozzleNodes[i]]),
                        false);
                    nodeMatrix.Update();
                    CMatrix world = *m_pMat * nodeMatrix;
                    FxSetMatrix(m_fxSysNozzle[i],
                                reinterpret_cast<RwMatrixTag*>(
                                    &world));
                    CVector offset = offsets[i];
                    m_fxSysNozzle[i]->SetOffsetPos(
                        reinterpret_cast<RwV3d*>(&offset));
                    m_fxSysNozzle[i]->SetConstTime(1, thrust);
                }
            }
        }
    }

    if (m_nModelIndex == 539 && m_aCarNodes[23]) {
        // Hover skirt matrix; colData offsets are raw
        // (meaning BELUM TERBUKTI).
        char* colData =
            reinterpret_cast<char*>(colModel.m_pColData);
        CVector wheelPos;
        modelInfo->GetWheelPosn(0, wheelPos, false);
        matrix.Attach(FrameModelling(m_aCarNodes[23]), false);
        matrix.Update();
        auto clamp = [](float v, float limit) {
            return v < -limit ? -limit
                              : (v > limit ? limit : v);
        };
        matrix.yz = clamp(
            2.0f * Dot(m_vecMoveSpeed,
                       CVector(m_pMat->xy, m_pMat->yy,
                               m_pMat->zy)),
            0.3f);
        matrix.xz = clamp(
            2.0f * Dot(m_vecMoveSpeed,
                       CVector(m_pMat->xx, m_pMat->yx,
                               m_pMat->zx)),
            0.3f);
        const float decay = std::pow(0.9f, timeStep);
        const float h0 = m_aWheelSuspensionHeights[0];
        const float h1 = m_aWheelSuspensionHeights[1];
        const float h2 = m_aWheelSuspensionHeights[2];
        const float h3 = m_aWheelSuspensionHeights[3];
        matrix.zy = decay * matrix.zy + (1.0f - decay) *
            clamp(((h0 - h1) + (h2 - h3)) * 0.5f /
                      (At<float>(colData, 0x18) + 4.0f -
                       At<float>(colData, 0x24)),
                  0.1f);
        matrix.zx = decay * matrix.zx + (1.0f - decay) *
            clamp(((h2 - h0) + (h3 - h1)) * 0.5f /
                      (At<float>(colData, 0x60) -
                       At<float>(colData, 0x20)),
                  0.1f);
        const float avgHeight = (h0 + h1 + h2 + h3) * 0.25f;
        float zzTarget = 1.0f + (wheelPos.z - avgHeight) /
            (modelInfo->m_wheelScale * -0.5f);
        if (zzTarget > 1.3f)
            zzTarget = 1.3f;
        matrix.zz = decay * matrix.zz +
            (1.0f - decay) * zzTarget;
        matrix.UpdateRW();
    }

    if (m_nModelIndex == 592 && m_aCarNodes[24]) {
        SetComponentRotation(
            m_aCarNodes[24], 0,
            static_cast<float>(m_nSuspensionHydraulics) *
                ANDROM_COL_ANGLE_MULT,
            true);
    }

    for (int32 i = 0; i < 3; ++i) {
        const int32 comp = BouncingPanels[i].m_nComponentIndex;
        if (comp >= 0)
            BouncingPanels[i].ProcessPanel(
                this, m_aCarNodes[comp], m_vecOldMoveSpeed,
                m_vecOldTurnSpeed, 0.03f, 0.98f);
    }
    m_vecOldMoveSpeed = CVector(
        m_vecMoveSpeed.x + m_vecMoveFriction.x,
        m_vecMoveSpeed.y + m_vecMoveFriction.y,
        m_vecMoveSpeed.z + m_vecMoveFriction.z);
    m_vecOldTurnSpeed = CVector(
        m_vecTurnSpeed.x + m_vecTurnFriction.x,
        m_vecTurnSpeed.y + m_vecTurnFriction.y,
        m_vecTurnSpeed.z + m_vecTurnFriction.z);

    StoreShadowForVehicle(
        this, m_nModelIndex == 539 ? 0
              : (m_nModelIndex == 577 || m_nModelIndex == 592)
                  ? 5
                  : 3);

    if (!m_nVehicleFlags.bIsDrowning &&
        m_nModelIndex != 464 && m_nModelIndex != 539) {
        float alphaF = std::fabs(
            Dot(m_vecMoveSpeed,
                CVector(m_pMat->xz, m_pMat->yz, m_pMat->zz)) *
            pFlyingHandling->fAttackLiftMult * 6400.0f) - 32.0f;
        if (alphaF < 0.0f)
            alphaF = 0.0f;
        const uint8 alpha = static_cast<uint8>(
            static_cast<int32>(alphaF));
        CVector local =
            modelInfo->m_pStructure->m_positions[12];
        CVector local2 = local;
        local2.x -= 0.1f;
        CVector p1 = *m_pMat * local;
        CVector p2 = *m_pMat * local2;
        CMotionBlurStreaks::RegisterStreak(
            reinterpret_cast<uint64>(this), 255, 255, 255,
            alpha, p1, p2);
        local.x = -local.x;
        local2.x = -local2.x;
        p1 = *m_pMat * local;
        p2 = *m_pMat * local2;
        // Second streak id is this+1 (quirk).
        CMotionBlurStreaks::RegisterStreak(
            reinterpret_cast<uint64>(this) + 1, 255, 255, 255,
            alpha, p1, p2);
    }

    if (m_fxActive &&
        (m_nModelIndex == 512 || m_nModelIndex == 513)) {
        FxPrtMult_c mult = m_nModelIndex == 513
            ? FxPrtMult_c(1.0f, 0.0f, 0.0f, 0.4f, 1.0f, 1.0f,
                          0.3f)
            : FxPrtMult_c(1.0f, 1.0f, 1.0f, 0.4f, 1.0f, 1.0f,
                          0.2f);
        CVector local = m_nModelIndex == 513
            ? CVector(0.0f, -5.0f, 0.0f)
            : CVector(0.0f, -0.5f, -0.5f);
        CVector pos = *m_pMat * local;
        CVector vel(m_vecMoveSpeed.x * 10.0f,
                    m_vecMoveSpeed.y * 10.0f,
                    m_vecMoveSpeed.z * 10.0f -
                        (m_nModelIndex == 512 ? 3.0f : 0.0f));
        (*reinterpret_cast<FxSystem_c**>(
                reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(&g_fx) + 0x40)))
                ->AddParticle(
            reinterpret_cast<RwV3d*>(&pos),
            reinterpret_cast<RwV3d*>(&vel), 0.0f, &mult, -1.0f,
            1.2f, 0.6f, 0);
    }

    if (m_nModelIndex == 460 &&
        m_nPhysicalFlags.bIsInWater)
        DoBoatSplashes(GunElevation);
}

void CPlane::VehicleDamage(float impulse, uint16 piece,
                           CEntity* entity, CVector* pos,
                           CVector* normal,
                           eWeaponType weapon) {
    if (m_nModelIndex == 539) {
        CAutomobile::VehicleDamage(impulse, piece, entity, pos,
                                   normal, weapon);
        return;
    }
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;
    float threshold = PLANE_DAMAGE_THRESHHOLD;
    float destroyThreshold = PLANE_DAMAGE_DESTROY_THRESHHOLD;
    if (m_info.nStatus >= 1 &&
        m_nPhysicalFlags.bOnlyDamagedByPlayer &&
        m_pDamageEntity != FindPlayerPed(-1) &&
        m_pDamageEntity != FindPlayerVehicle(-1, false))
        return;

    bool weaponDamage;
    float particleScale;
    if (impulse == 0.0f) {
        impulse = m_fDamageImpulseMagnitude;
        if (impulse <= 0.0f)
            return;
        if (m_nPhysicalFlags.bNotDamagedByCollisions)
            return;
        const float massScale =
            m_fMass / PLANE_DAMAGE_SCALE_MASS;
        destroyThreshold *= massScale;
        threshold *= massScale > 1.0f ? massScale : 1.0f;
        pos = &m_vecDamagePos;
        if (m_pDamageEntity && m_pDamageEntity->m_info.nType == 3)
            return;
        weaponDamage = false;
        particleScale = 1.0f;
    } else {
        uint8 out = 0;
        if (!CanVehicleBeDamaged(entity, weapon, &out))
            return;
        // Weapons 19, 20, 21, 51 only (mask TERAMATI).
        if (weapon > 51 ||
            ((1ULL << weapon) & 0x8000000000380000ULL) == 0)
            return;
        particleScale = 0.333f;
        // Impulse zeroed: weapon hits do no health damage,
        // only component progress below (quirk, TERAMATI).
        impulse = 0.0f;
        weaponDamage = true;
    }

    const float healthOld = m_nHealth;
    const float damageBase =
        impulse * pHandling->fCollisionDamageMultiplier;
    float damage;
    if (this == FindPlayerVehicle(-1, false)) {
        damage = damageBase /
            (m_nVehicleFlags.bTakeLessDamage ? 6.0f : 2.0f);
    } else if (m_nVehicleFlags.bTakeLessDamage) {
        damage = damageBase / 12.0f;
    } else if (m_pDamageEntity &&
               m_pDamageEntity == FindPlayerVehicle(-1, false)) {
        damage = damageBase / 1.5f;
    } else {
        damage = damageBase * 0.25f;
    }
    m_nHealth -= damage;
    if (m_nHealth <= 0.0f && healthOld > 0.0f)
        m_nHealth = 1.0f;
    if (impulse > destroyThreshold ||
        (healthOld > 0.0f && m_nHealth <= 1.0f)) {
        BlowUpCar(nullptr, 0);
        return;
    }
    if (!weaponDamage && impulse <= threshold)
        return;
    if (m_info.nStatus == 5)
        return;
    if (m_fMass <= 1000.0f)
        return;

    const CVector& entityPos = PosRef(this);
    CVector localPos = Multiply3x3(
        CVector(pos->x - entityPos.x, pos->y - entityPos.y,
                pos->z - entityPos.z),
        *m_pMat);
    int32 comp = -1;
    float bestDist = 1000.0f;
    for (int32 i = 0; i < 13; ++i) {
        RwFrame* node = m_aCarNodes[12 + i];
        if (!node)
            continue;
        const CVector& nodePos = FrameTranslation(node);
        const float dx = localPos.x - nodePos.x;
        const float dy = localPos.y - nodePos.y;
        const float dz = localPos.z - nodePos.z;
        const float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq < bestDist * bestDist) {
            bestDist = std::sqrt(distSq);
            comp = 12 + i;
        }
    }
    if (comp < 0)
        return;
    if (comp == 16 && (std::rand() & 1)) {
        if (m_aCarNodes[17] && (std::rand() & 1))
            comp = 17;
        else
            comp = m_aCarNodes[18] ? 18 : 16;
    }

    if (DamageProgressAeroplaneDamage(
            &Damage, static_cast<uint8>(comp))) {
        const uint32 compStatus =
            DamageGetAeroplaneCompStatus(&Damage, comp);
        if (comp >= 16 && comp <= 22 && compStatus == 1) {
            // Free panel slot; slot 3 is ChassisDoor treated
            // as a panel (quirk).
            for (int32 p = 0; p < 4; ++p) {
                CBouncingPanel* panel =
                    p < 3 ? &BouncingPanels[p]
                          : reinterpret_cast<CBouncingPanel*>(
                                &ChassisDoor);
                if (panel->m_nComponentIndex == comp)
                    break;
                if (panel->m_nComponentIndex == -1) {
                    panel->SetPanel(static_cast<int16>(comp), 0,
                                    -0.02f);
                    break;
                }
            }
        } else if (compStatus == 2) {
            SetComponentVisibility(m_aCarNodes[comp], 2);
        }
    }

    dmgDrawCarCollidingParticles(*pos, particleScale * impulse,
                                 weapon);
    if (m_fxSysFire) {
        m_fxSysFire->Kill();
        m_fxSysFire = nullptr;
    }
    if (m_pRwObject) {
        RwFrame* frame = At<RwFrame*>(m_pRwObject, 0x8);
        CVector nodePos = FrameTranslation(m_aCarNodes[comp]);
        m_fxSysFire = g_fxMan.CreateFxSystem(
            const_cast<char*>("fire_med"),
            reinterpret_cast<RwV3d*>(&nodePos),
            FrameModelling(frame), 0);
        if (m_fxSysFire) {
            m_fxSysFire->Play();
            CVector vel(m_vecMoveSpeed.x * -5.0f,
                        m_vecMoveSpeed.y * -5.0f,
                        m_vecMoveSpeed.z * -5.0f);
            m_fxSysFire->SetVelAdd(
                reinterpret_cast<RwV3d*>(&vel));
            m_fxSysFire->SetLocalParticles(1);
        }
        m_fireTime = 2000 + static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 2000.0f);
    }
}

void CPlane::BlowUpCar(CEntity* entity, uint8 /*a*/) {
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;
    if (m_info.nStatus >= 1 && AutoPilot.Mission != 57 &&
        m_nModelIndex != 464) {
        // Delayed blow-up via autopilot mission (quirk).
        AutoPilot.Mission = 57;
        m_nHealth = 0.0f;
        return;
    }
    if (entity == FindPlayerPed(-1) ||
        entity == FindPlayerVehicle(-1, false)) {
        // CWorld::Players[PlayerInFocus] fields +0x17C/+0x184
        // (stride 0x1D8, TERAMATI).
        char* player = reinterpret_cast<char*>(CWorld::Players) +
            CWorld::PlayerInFocus * 0x1D8;
        At<int32>(player, 0x17C) += 20;
        At<float>(player, 0x184) += 10.0f;
        CStats::IncrementStat(
            125, static_cast<float>(4000 + std::rand() % 6000));
    }
    if (m_info.nStatus == 0) {
        // Occupant field +0x58C |= 2 (TERAMATI).
        if (pDriver)
            At<uint64>(pDriver, 0x58C) |= 2;
        for (int32 i = 0; i < 8; ++i)
            if (pPassengers[i])
                At<uint64>(pPassengers[i], 0x58C) |= 2;
        m_nFlags.bUsesCollision = 0;
        m_nFlags.bIsVisible = 0;
        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    }
    m_info.nStatus = 5;
    m_nPhysicalFlags.bRenderScorched = 1;
    m_nTimeOfDeath = CTimer::m_snTimeInMilliseconds;
    SetClumpForAllAtomicsFlag(m_pRwObject, 0x4000);
    Damage.FuckCarCompletely(false);
    if (m_nModelIndex != 464) {
        SetBumperDamage(static_cast<ePanels>(5), false);
        SetBumperDamage(static_cast<ePanels>(6), false);
        for (int32 door = 0; door < 6; ++door)
            SetDoorDamage(static_cast<eDoors>(door), false);
        SpawnFlyingComponent(5, 1);
        if (m_aCarNodes[5]) {
            RpAtomic* atomic = nullptr;
            RwFrameForAllObjects(m_aCarNodes[5],
                                 GetCurrentAtomicObjectCB,
                                 &atomic);
            if (atomic)
                At<uint8>(atomic, 0x2) = 0;
        }
    }
    m_nHealth = 0.0f;
    BombOnBoard = 0;
    DelayedExplosion = 0;
    const CVector& pos = PosRef(this);
    CamShake(TheCameraStorage, 0.4f, pos.x, pos.y, pos.z);
    KillPedsInVehicle();
    m_nVehicleFlags.bEngineOn = 0;
    m_nVehicleFlags.bLightsOn = 0;
    m_nVehicleFlags.bSirenOrAlarm = 0;
    OverrideLights = 0;
    m_nAutomobileFlags.bTaxiLight = 0;
    m_fxActive = false;
    if (m_nVehicleFlags.bIsAmbulanceOnDuty) {
        m_nVehicleFlags.bIsAmbulanceOnDuty = 0;
        --CCarCtrl::NumAmbulancesOnDuty;
    }
    if (m_nVehicleFlags.bIsFireTruckOnDuty) {
        m_nVehicleFlags.bIsFireTruckOnDuty = 0;
        --CCarCtrl::NumFireTrucksOnDuty;
    }
    ChangeLawEnforcerState(0);
    gFireManager.StartFire(this, entity, 0.8f, 1, 7000, 0);
    CDarkel::RegisterCarBlownUpByPlayer(this, 0);
    CExplosion::AddExplosion(
        this, entity,
        static_cast<eExplosionType>(m_nModelIndex == 464 ? 12
                                                          : 7),
        pos, 0, 1, -1.0f, 0);
}

void CPlane::FindPlaneCreationCoors(CVector* start, CVector* end,
                                    float* angle, float* height,
                                    bool big) {
    const float baseHeight = big ? 200.0f : 25.0f;
    const float dist = big ? 340.0f : 140.0f;
    int32 extra = 0;
    bool found = false;
    // Uninitialised in the original (quirk): only its
    // address is passed to CheckCameraCollisionBuildings.
    alignas(16) char colBox[0x40];
    alignas(16) char colSphere[0x40];
    while (true) {
        const float ang = static_cast<float>(std::rand() % 360) *
            3.1415927f / 180.0f;
        *start = FindPlayerCoors(-1);
        *height = baseHeight +
            static_cast<float>(std::rand() & 15) +
            static_cast<float>(extra);
        start->x += dist * std::cos(ang);
        start->y += dist * std::sin(ang);
        start->z += *height;
        *end = FindPlayerCoors(-1);
        const CVector& camDir =
            At<CVector>(TheCameraStorage, 0x980);
        const float camDist =
            static_cast<float>(20 + (std::rand() & 31));
        end->x += camDir.x * camDist;
        end->y += camDir.y * camDist;
        end->z += camDir.z * camDist;
        end->z += *height;
        *angle = GeneralGetATanOfXY(end->x - start->x,
                                    end->y - start->y);
        CVector beyond(end->x + (end->x - start->x),
                       end->y + (end->y - start->y),
                       end->z + (end->z - start->z));
        if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
            CWorld::ClearScanCodes();
            CWorld::ms_nCurrentScanCode = 1;
        } else {
            ++CWorld::ms_nCurrentScanCode;
        }
        ColSphereSet(colSphere, 15.0f, *start, 0, 0, 255);
        if (WorldGetIsLineOfSightClear(*start, beyond, true,
                                       false, false, false,
                                       false, false, false) &&
            !CollisionCheckCameraCollisionBuildings(
                static_cast<int32>(start->x),
                static_cast<int32>(start->y), colBox, colSphere,
                colSphere, colSphere))
            found = true;
        extra += 10;
        if (extra > 499 || found)
            break;
    }
    *height += 20.0f;
    end->z += 20.0f;
}

int32 CPlane::CountPlanesAndHelis() {
    VehiclePool* pool = GetVehiclePool();
    const int32 size = At<int32>(pool, 0x10);
    int32 count = 0;
    for (int32 i = size - 1; i >= 0; --i) {
        if (pool->flags[i] < 0)
            continue;
        const int32 type = PoolVehicle(pool, i)->m_vehicleType;
        if (static_cast<uint32>(type - 3) <= 2)
            ++count;
    }
    return count;
}

bool CPlane::AreWeInNoPlaneZone() {
    const CVector& pos = CameraPos();
    const float dx = pos.x + 1073.0f;
    const float dy = pos.y + 675.0f;
    const float dz = pos.z - 50.0f;
    if (std::sqrt(dx * dx + dy * dy + dz * dz) < 200.0f)
        return true;
    if (pos.x > -2743.0f && pos.x < -2626.0f &&
        pos.y > 1300.0f && pos.y < 2200.0f)
        return true;
    if (pos.x > -1668.0f && pos.x < -1122.0f &&
        pos.y > 541.0f && pos.y < 1118.0f)
        return true;
    return false;
}

bool CPlane::AreWeInNoBigPlaneZone() {
    const CVector& pos = CameraPos();
    float dx = pos.x - 1522.0f;
    float dy = pos.y + 1237.0f;
    if (std::sqrt(dx * dx + dy * dy) < 800.0f)
        return true;
    dx = pos.x + 1836.0f;
    dy = pos.y - 659.0f;
    return std::sqrt(dx * dx + dy * dy) < 800.0f;
}

void CPlane::InitPlaneGenerationAndRemoval() {
    GenPlane_Status = PGEN_NOPLANE;
    GenPlane_LastTimeGenerated = 0;
    GenPlane_Active = true;
}

void CPlane::SwitchAmbientPlanes(bool active) {
    if (GenPlane_Active && !active) {
        VehiclePool* pool = GetVehiclePool();
        const int32 size = At<int32>(pool, 0x10);
        for (int32 i = size - 1; i >= 0; --i) {
            if (pool->flags[i] < 0)
                continue;
            CVehicle* vehicle = PoolVehicle(pool, i);
            if (static_cast<uint32>(vehicle->m_vehicleType - 3) > 1)
                continue;
            if (vehicle->VehicleCreatedBy != 1)
                continue;
            CWorld::Remove(vehicle);
            delete vehicle;
        }
    }
    GenPlane_Active = active;
}

namespace {

// Wanted level: player ped +0x540 pointer, +0x2C int
// (TERAMATI).
int32 WantedLevel() {
    CPed* ped = FindPlayerPed(-1);
    return At<int32>(At<void*>(ped, 0x540), 0x2C);
}

bool PlayerVehicleAppearanceIs(int32 appearance) {
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    return vehicle &&
        static_cast<int32>(vehicle->GetVehicleAppearance()) ==
            appearance;
}

// Rotation matrix from heading angle, as generation writes
// it (right=(sin,-cos,0), forward=(cos,sin,0), up=(0,0,1)).
void SetHeadingMatrix(CVehicle* vehicle, float angle) {
    CMatrix* mat = vehicle->m_pMat;
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    mat->xx = s;
    mat->yx = -c;
    mat->zx = 0.0f;
    mat->xy = c;
    mat->yy = s;
    mat->zy = 0.0f;
    mat->xz = 0.0f;
    mat->yz = 0.0f;
    mat->zz = 1.0f;
}

void SetEngineAndRemovalFlags(CVehicle* vehicle) {
    vehicle->m_nVehicleFlags.bNeverUseSmallerRemovalRange = 1;
    vehicle->m_nVehicleFlags.bEngineOn =
        vehicle->m_nVehicleFlags.bEngineBroken ? 0 : 1;
}

} // namespace

void CPlane::DoPlaneGenerationAndRemoval() {
    if ((CTimer::m_FrameCounter & 31) != 30)
        return;
    if (!GenPlane_Active)
        return;
    const int32 count = CountPlanesAndHelis();

    if (GenPlane_Status == PGEN_NOPLANE) {
        if (count <= 4 && CGame::currArea == 0 &&
            !AreWeInNoPlaneZone() && !CutsceneProcessing) {
            const int32 wanted = WantedLevel();
            CVehicle* playerVehicle =
                FindPlayerVehicle(-1, false);
            if (wanted >= 4 && playerVehicle &&
                (playerVehicle->m_vehicleType == 4 ||
                 playerVehicle->m_vehicleType == 3) &&
                playerVehicle->m_nModelIndex != 577 &&
                playerVehicle->m_nModelIndex != 592 &&
                CTimer::m_snTimeInMilliseconds >
                    GenPlane_LastTimeGenerated + 60000) {
                VehiclePool* pool = GetVehiclePool();
                const int32 size = At<int32>(pool, 0x10);
                int32 mission59 = 0;
                for (int32 i = size - 1; i >= 0; --i) {
                    if (pool->flags[i] < 0)
                        continue;
                    if (PoolVehicle(pool, i)->AutoPilot.Mission ==
                        59)
                        ++mission59;
                }
                if (mission59 < 1 ||
                    (mission59 == 1 && wanted >= 5)) {
                    GenPlane_Status = PGEN_PLANEPENDING;
                    GenPlane_ModelIndex = 520;
                }
            }
        }
        // Falls through even after setting pending above
        // when count == 0; later branches can overwrite the
        // model (quirk).
        if (count > 0)
            return;
        if (GenPlane_Status == PGEN_NOPLANE &&
            (WeatherRegion | 4) == 4 &&
            OldWeatherType != 19 && NewWeatherType != 19 &&
            !PlayerVehicleAppearanceIs(3) &&
            !PlayerVehicleAppearanceIs(5) &&
            CTimer::m_snTimeInMilliseconds >
                GenPlane_LastTimeGenerated + 120000) {
            static const int32 models[8] = {512, 511, 511, 476,
                                            476, 476, 476, 512};
            GenPlane_ModelIndex =
                models[(std::rand() & 7) ^ 4];
            GenPlane_Status = PGEN_PLANEPENDING;
        }
        if (GenPlane_Status == PGEN_NOPLANE &&
            CurrentZoneIsGangArea &&
            !TheScriptsIsPlayerOnAMission() &&
            CTimer::m_snTimeInMilliseconds >
                GenPlane_LastTimeGenerated + 350000) {
            GenPlane_Status = PGEN_PLANEPENDING;
            GenPlane_ModelIndex = 497;
            return;
        }
        if (GenPlane_Status != PGEN_NOPLANE)
            return;
        if (GameLogicLaRiotsActiveHere()) {
            GenPlane_Status = PGEN_PLANEPENDING;
            GenPlane_ModelIndex = 497;
            return;
        }
        if ((WeatherRegion | 4) == 4 || CurrentZoneIsGangArea ||
            OldWeatherType == 19 || NewWeatherType == 19 ||
            CTimer::m_snTimeInMilliseconds <=
                GenPlane_LastTimeGenerated + 200000 ||
            AreWeInNoBigPlaneZone() ||
            PlayerVehicleAppearanceIs(3) ||
            PlayerVehicleAppearanceIs(5))
            return;
        GenPlane_ModelIndex = (std::rand() & 1) ? 592 : 577;
        GenPlane_Status = PGEN_PLANEPENDING;
        return;
    }
    if (GenPlane_Status != PGEN_PLANEPENDING)
        return;

    const int32 model = GenPlane_ModelIndex;
    // Streaming info entry stride 0x14, load state at +0x10
    // (TERAMATI).
    if (At<uint8>(StreamingInfoForModel, model * 0x14 + 0x10) !=
        1) {
        StreamingRequestModel(model, 8);
        return;
    }

    if (model == 497) {
        CVector start, end;
        float angle, height;
        FindPlaneCreationCoors(&start, &end, &angle, &height,
                               false);
        CHeli* heli = new (CVehicle::operator new(sizeof(CHeli)))
            CHeli(model, 1);
        // m_pMat dereferenced without a null check (quirk).
        heli->m_pMat->tx = start.x;
        heli->m_pMat->ty = start.y;
        heli->m_pMat->tz = start.z;
        SetHeadingMatrix(heli, angle);
        CCarCtrl::JoinCarWithRoadSystem(heli);
        heli->m_info.nStatus = 3;
        CWorld::Add(heli);
        heli->m_FlightDirection = angle;
        heli->AutoPilot.Mission = 38;
        heli->ExtendedRemovalRange = 255;
        heli->AutoPilot.CruiseSpeed = 50;
        SetEngineAndRemovalFlags(heli);
        heli->m_vecMoveSpeed = CVector(
            std::cos(angle) * 0.6666667f,
            std::sin(angle) * 0.6666667f, 0.0f);
        heli->m_LowestFlightHeight = height;
        heli->m_MinHeightAboveTerrain = height;

        if (std::rand() % 2 == 0) {
            CVehicle* target = WorldFindUnsuspectingTargetCar(
                PosRef(heli), FindPlayerCoors(-1));
            if (target) {
                heli->AutoPilot.Mission = 39;
                heli->AutoPilot.pTargetEntity = target;
                target->RegisterReference(
                    &heli->AutoPilot.pTargetEntity);
                heli->m_nHeliFlags.bUseSearchLightOnTarget = 1;
                At<uint16>(&heli->AutoPilot, 0x4B) |= 0xA0;
            }
        } else {
            CPed* target = WorldFindUnsuspectingTargetPed(
                PosRef(heli), FindPlayerCoors(-1));
            if (target) {
                heli->AutoPilot.Mission = 39;
                heli->AutoPilot.pTargetEntity = target;
                target->RegisterReference(
                    &heli->AutoPilot.pTargetEntity);
                heli->m_nHeliFlags.bUseSearchLightOnTarget = 1;
                At<uint16>(&heli->AutoPilot, 0x4B) |= 0xA0;
                alignas(16) char event[0x40];
                void* group = PedGroupsGetPedsGroup(target);
                if (group && At<uint8>(group, 0x498) != 1) {
                    EventDangerCtor(event, heli, 200.0f);
                    At<uint16>(event, 0xE) = 0x5E1;
                    PedGroupIntelligenceAddEvent(
                        static_cast<char*>(group) + 0x60, event);
                    EventDangerDtor(event);
                } else if (!target->IsPlayer() &&
                           At<uint8>(target, 0x548) != 2 &&
                           At<int32>(target, 0x720) != 6) {
                    EventDangerCtor(event, heli, 200.0f);
                    At<uint16>(event, 0xE) = 0x38F;
                    EventGroupAdd(
                        static_cast<char*>(At<void*>(target,
                                                     0x538)) +
                            0xC8,
                        event, false);
                    EventDangerDtor(event);
                }
            }
        }
        GenPlane_Status = PGEN_NOPLANE;
        GenPlane_LastTimeGenerated =
            CTimer::m_snTimeInMilliseconds;
        return;
    }

    CVector start, end;
    float angle, height;
    FindPlaneCreationCoors(&start, &end, &angle, &height,
                           model == 577 || model == 592);
    CPlane* plane = new (CVehicle::operator new(sizeof(CPlane)))
        CPlane(model, 1);
    PosRef(plane) = start;
    plane->m_TakeOffDirection = angle;
    // m_pMat dereferenced without a null check (quirk).
    SetHeadingMatrix(plane, angle);
    CCarCtrl::JoinCarWithRoadSystem(plane);
    plane->m_info.nStatus = 3;
    CWorld::Add(plane);
    plane->m_FlightDirection = angle;
    plane->m_FlightDirectionAvoidingTerrain = angle;
    plane->AutoPilot.Mission = 36;
    SetEngineAndRemovalFlags(plane);
    plane->m_vecMoveSpeed = CVector(
        std::cos(angle) * 0.6666667f,
        std::sin(angle) * 0.6666667f, 0.0f);
    plane->m_LowestFlightHeight = height;
    plane->m_MinHeightAboveTerrain = height;
    if (model == 520 || model == 592 || model == 577) {
        plane->ExtendedRemovalRange = 360;
        if (model == 592 || model == 577)
            plane->m_nFlags.bUsesCollision = 0;
        if (model == 520) {
            plane->AutoPilot.Mission = 59;
            plane->m_nSuspensionHydraulics = 0;
        }
    } else {
        plane->ExtendedRemovalRange = 150;
    }
    plane->SetGearUp();
    StreamingSetModelIsDeletable(model);
    StreamingSetModelTxdIsDeletable(model);
    GenPlane_Status = PGEN_NOPLANE;
    GenPlane_LastTimeGenerated = CTimer::m_snTimeInMilliseconds;
}
