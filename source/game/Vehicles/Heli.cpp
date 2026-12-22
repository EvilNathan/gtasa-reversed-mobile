// CHeli — see Heli.h for scope/status. Bodies from the
// arm64 disassembly of the locked target build; addresses
// in the header. gta-reversed PC Heli.cpp was the logic
// reference; where mobile differs (HID controls, constants,
// quirks) the disassembly wins and the difference is noted.
// Status: reversed, NOT verified on device.

#include "Heli.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {

// Raw-offset access for fields of stand-in / partial classes
// (CPed, CCamera, RwFrame/RpAtomic, task objects, ...) whose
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

// rand() * 2^-31 (constant bits 0x30000000 at 0x70C0E0).
float RandFloat() {
    return static_cast<float>(std::rand()) * 4.656612873e-10f;
}

// IEEE half -> float (the original fcvt at 0x69483C).
float HalfToFloat(uint16 h) {
    uint32 sign = (h & 0x8000u) << 16;
    uint32 exp = (h >> 10) & 0x1F;
    uint32 frac = h & 0x3FF;
    uint32 bits;
    if (exp == 0) {
        if (frac == 0) {
            bits = sign;
        } else {
            exp = 1;
            while (!(frac & 0x400)) {
                frac <<= 1;
                --exp;
            }
            frac &= 0x3FF;
            bits = sign | ((exp + 112) << 23) | (frac << 13);
        }
    } else if (exp == 31) {
        bits = sign | 0x7F800000u | (frac << 13);
    } else {
        bits = sign | ((exp + 112) << 23) | (frac << 13);
    }
    float out;
    std::memcpy(&out, &bits, sizeof(out));
    return out;
}

} // namespace

// --- Externals with conflicting partial declarations in
// Automobile.h (see Heli.h note): asm labels carry the
// original mangled names. ---
void AudioTerminate(void* audio)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
void AudioAddEvent(void* audio, int32 event, float volume)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
void DestroyFxSystem(void* fxMan, FxSystem_c* system)
    asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c");
void SayPedless(void* engine, int32 event, int16 phrase,
                CEntity* entity, uint32 a, float volume, uint8 b,
                uint8 c, uint8 d)
    asm("_ZN12CAudioEngine10SayPedlessEisP7CEntityjfhhh");
bool GetIsLineOfSightClear(const CVector& start, const CVector& end,
    bool buildings, bool vehicles, bool peds, bool objects,
    bool dummies, bool seeThrough, bool cameraIgnore)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
float FindGroundZFor3DCoord(float x, float y, float z, bool* a,
                            CEntity** entity)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
float FindGroundZForCoord(float x, float y)
    asm("_ZN6CWorld19FindGroundZForCoordEff");
bool GetWaterLevelNoWaves(float x, float y, float z, float* level,
                          float* a, float* b)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
bool NoPolice() asm("_ZN10CCullZones8NoPoliceEv");
bool HIDIsPressed(int32 mapping, float* value)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
void StoreShadowForVehicle(CVehicle* vehicle, int32 type)
    asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehicle12VEH_SHD_TYPE");
// Automobile.h CCoronas::RegisterCorona takes uint64 (=m);
// original id is unsigned long long (=y, 0x6C7174).
void RegisterCorona(unsigned long long id, CEntity* entity,
    uint8 r, uint8 g, uint8 b, uint8 a, const CVector& pos,
    float radius, float range, uint8 c, uint8 d, uint8 e,
    uint8 f, uint8 g2, float h, bool i, float j, bool k,
    float l, bool m, bool n)
    asm("_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVector"
        "ffhhhhhfbfbfbb");
void StoreShadowToBeRendered(uint8 type, RwTexture* tex,
    CVector* pos, float forwardX, float forwardY, float sideX,
    float sideY, int16 brightness, uint8 red, uint8 green,
    uint8 blue, float depth, bool onWater, float scale,
    void* realTimeShadow, bool isPlayer)
    asm("_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVector"
        "ffffshhhfbfP15CRealTimeShadowb");
int32 NumOfHelisRequired(void* wanted)
    asm("_ZN7CWanted18NumOfHelisRequiredEv");
float DistToLine(const CVector* start, const CVector* end,
                 const CVector* point)
    asm("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
void CamShake(void* camera, float strength, float x, float y,
              float z)
    asm("_ZN7CCamera8CamShakeEffff");
void SetClumpForAllAtomicsFlag(RpClump* clump, int32 flag)
    asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
void TaskManagerSetTask(void* taskManager, CTask* task, int32 type,
                        bool a)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
extern char WanderCopVtable[] asm("_ZTV21CTaskComplexWanderCop");
extern uint8 StreamingInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE"); // stride 0x14,
                                               // status at +0x10
extern uint16 WeatherOldType asm("_ZN8CWeather14OldWeatherTypeE");
extern uint16 WeatherNewType asm("_ZN8CWeather14NewWeatherTypeE");
extern float VehicleDistanceFromCamera
    asm("gVehicleDistanceFromCamera"); // 0xD289F8
extern float DNBalanceParam
    asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
extern uint8 MobileSettingsSettings[]
    asm("_ZN14MobileSettings8settingsE"); // half at +0x4E8
extern RwTexture* ShadowExplosionTex asm("gpShadowExplosionTex");
extern uint8 TempVertexBuffer[] asm("TempVertexBuffer"); // 0x24 stride
extern uint16 TempBufferRenderIndexList[]
    asm("TempBufferRenderIndexList");
extern int32 TempBufferIndicesStored
    asm("TempBufferIndicesStored");
extern int32 TempBufferVerticesStored
    asm("TempBufferVerticesStored");
extern char TheCameraStorage[] asm("TheCamera"); // 0xBBA8D0
void RpAtomicResyncInterpolatedSphere(void* atomic)
    asm("_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic");

// Statics (addresses in Heli.h).
CHeli* CHeli::pHelis[2];
HeliSearchLight CHeli::HeliSearchLights[4];
uint32 CHeli::NumberOfSearchLights;
uint32 CHeli::TestForNewRandomHelisTimer;
bool CHeli::bHeliControlsCheat;
bool CHeli::bPoliceHelisAllowed = true; // .data init 1

// 0x693764
CHeli::CHeli(int32 modelIndex, uint8 createdBy)
    : CAutomobile(modelIndex, createdBy, 1) {
    m_vehicleType = 3;
    m_fYawControl = 0.0f;
    m_fPitchControl = 0.0f;
    m_fRollControl = 0.0f;
    m_fThrottleControl = 0.0f;
    m_fEngineSpeed = 0.0f;
    m_fMainRotorAngle = 0.0f;
    m_fRearRotorAngle = 0.0f;
    m_LowestFlightHeight = 10.0f;
    m_DesiredHeight = 10.0f;
    m_MinHeightAboveTerrain = 10.0f;
    m_FlightDirection = 0.0f;
    m_LightBrightness = 0.0f;
    // Only bits 0..1 cleared; bit 2 (bWarnTarger) and the
    // padding byte survive from the base ctor (quirk).
    At<uint8>(this, 0xBC8) &= 0xFC;
    m_nPhysicalFlags.bFlyer = true;
    if (modelIndex == 425) {
        Damage.SetDoorStatus(FRONT_LEFT_DOOR, 0);
        Door[2].m_fOpenAngle = 0.9424779f; // bits 0x3F71463B
        Door[2].m_fClosedAngle = 0.0f;
        Door[2].m_nDirn = 0x13;
        Door[2].m_nAxis = 1;
    }
    m_nSwatOnBoard = 4;
    m_SwatRopeActive[0] = 0;
    m_SwatRopeActive[1] = 0;
    m_SwatRopeActive[2] = 0;
    m_SwatRopeActive[3] = 0;
    AutoPilot.TargetReachedDist = 10; // +0x4F TERAMATI
    m_FiringRateMultiplier = 0x10;
    m_LastSearchLightSample = CTimer::m_snTimeInMilliseconds;
    m_nNextTalkTimer = CTimer::m_snTimeInMilliseconds;
    m_LastTimeSearchLightWasTooFarAwayToShoot = 0;
    for (int32 i = 0; i < 6; ++i) {
        m_OldSearchLightX[i] = 0.0f;
        m_OldSearchLightY[i] = 0.0f;
    }
    m_GunflashFxPtrs = nullptr;
    m_bStopFlyingForAWhile = false;
    m_nVehicleFlags.bNeverUseSmallerRemovalRange = true;
    m_bSearchLightOn = 0;
    m_crashAndBurnTurnSpeed = 2.0f + RandFloat() * 6.0f;
}

// 0x6938A8 (D0 0x693954 adds operator delete)
CHeli::~CHeli() {
    if (m_GunflashFxPtrs) {
        // GetPlaneNumGuns re-called every iteration (quirk).
        for (int32 i = 0; i < GetPlaneNumGuns(); ++i) {
            if (m_GunflashFxPtrs[i]) {
                m_GunflashFxPtrs[i]->Kill();
                DestroyFxSystem(&g_fxMan, m_GunflashFxPtrs[i]);
            }
        }
        delete[] m_GunflashFxPtrs;
        m_GunflashFxPtrs = nullptr;
    }
    // CAutomobile::~CAutomobile terminates the audio entity
    // again (double Terminate in the original, quirk kept).
    AudioTerminate(&m_VehicleAudioEntity);
}

// 0x695584
void CHeli::Fix() {
    Damage.ResetDamageStatus();
    m_nVehicleFlags.bIsDamaged = false;
}

// 0x6955B4
void CHeli::SetupDamageAfterLoad() {
    m_nVehicleFlags.bIsDamaged = false;
}

// 0x6955C4
void CHeli::InitHelis() {
    pHelis[0] = nullptr;
    pHelis[1] = nullptr;
    // Only the first 0x6C bytes of the 4-entry array are
    // zeroed (quirk TERAMATI: 32 + 16 + 16 byte stores).
    std::memset(static_cast<void*>(HeliSearchLights), 0, 0x6C);
    NumberOfSearchLights = 0;
    bPoliceHelisAllowed = true;
}

// 0x696D44
void CHeli::SwitchPoliceHelis(bool allow) {
    bPoliceHelisAllowed = allow;
}

// 0x697D58
bool CHeli::SetUpWheelColModel(CColModel*) {
    return false;
}

// 0x697D60
bool CHeli::BurstTyre(uint8, bool) {
    return false;
}

// 0x6945EC
CVector CHeli::FindSwatPositionRelativeToHeli(int32 index) {
    // Tables at 0x761C80 / 0x761C70 (TERAMATI).
    static const float xTable[4] = {-1.2f, 1.2f, -1.2f, 1.2f};
    static const float yTable[4] = {-1.0f, -1.0f, 1.0f, 1.0f};
    if (static_cast<uint32>(index) > 3)
        return CVector(0.0f, 0.0f, 0.0f);
    return CVector(xTable[index], yTable[index], -0.5f);
}

// 0x695400
void CHeli::AddHeliSearchLight(const CVector& source,
    const CVector& target, float radius, float brightness,
    uint32 uniqueId, uint8 clipIfColliding,
    uint8 renderGroundLight) {
    // No bounds check against the 4 entries (quirk).
    HeliSearchLight& light = HeliSearchLights[NumberOfSearchLights++];
    light.vecSourcePosition = source;
    light.vecTargetPosition = target;
    light.radius = radius;
    light.brightness = brightness;
    light.UniqueID = uniqueId;
    light.ClipIfColliding = clipIfColliding;
    light.bRenderGroundLight = renderGroundLight;
    // Ellipse fields are left for SearchLightCone.
}

// 0x694284
bool CHeli::SendDownSwat() {
    CEntity* target = AutoPilot.pTargetEntity;
    // Target position dereferenced before any check (quirk:
    // crashes on a null target, as in the original).
    CVector targetPos = PosRef(target);
    if (m_nSwatOnBoard == 0)
        return false;
    if (m_nPhysicalFlags.bIsInWater)
        return false;
    // CStreaming::ms_aInfoForModel[283].m_status (283 = SWAT
    // model, INFERENSI); entry stride 0x14, status at +0x10.
    if (StreamingInfoForModel[283 * 0x14 + 0x10] != 1)
        return false;
    if ((std::rand() & 0x7F) != 0)
        return false;
    CVector pos = GetPosition();
    CVector delta(pos.x - targetPos.x, pos.y - targetPos.y,
                  pos.z - targetPos.z);
    if (Magnitude(delta) > 50.0f)
        return false;
    if (Magnitude(m_vecMoveSpeed) > 0.1f)
        return false;
    // m_pMat dereferenced without a null check (quirk).
    CMatrix matrix(*m_pMat);
    CVector spawnPos = pos;
    CVector offset = Multiply3x3(
        matrix, FindSwatPositionRelativeToHeli(m_nSwatOnBoard - 1));
    spawnPos.x += offset.x;
    spawnPos.y += offset.y;
    spawnPos.z += offset.z;
    float groundZ = FindGroundZFor3DCoord(spawnPos.x, spawnPos.y,
                                          spawnPos.z, nullptr,
                                          nullptr);
    if (std::fabs(targetPos.z - groundZ) >= 2.5f)
        return false;
    float waterLevel = 0.0f;
    bool inWater = GetWaterLevelNoWaves(spawnPos.x, spawnPos.y,
                                        spawnPos.z, &waterLevel,
                                        nullptr, nullptr);
    if (inWater && waterLevel >= groundZ)
        return false;
    uint64 ropeId = reinterpret_cast<uint64>(this) + m_nSwatOnBoard - 1;
    if (CRopes::RegisterRope(ropeId, 8, spawnPos, false, 0, false,
                             nullptr, 20000) < 0)
        return false;
    CPed* ped = CPopulation::AddPed(static_cast<ePedType>(6), 3,
                                    spawnPos, true);
    CTaskComplexSequence* sequence = new CTaskComplexSequence();
    sequence->AddTask(new CTaskComplexUseSwatRope(
        static_cast<int32>(
            static_cast<uint32>(reinterpret_cast<uint64>(this)) +
            m_nSwatOnBoard - 1),
        this));
    // CTaskComplexWanderCop ctor inlined: base wander ctor,
    // then vtable swap and cop fields zeroed (TERAMATI).
    void* wanderMem = CTask::operator new(0x70);
    int32 dir = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 8.0f);
    CTaskComplexWander* wander = new (wanderMem) CTaskComplexWander(
        4, static_cast<uint8>(dir), true,
        CTaskComplexWander::ms_fTargetRadius);
    *reinterpret_cast<void**>(wanderMem) = WanderCopVtable + 0x10;
    At<uint64>(wanderMem, 0x38) = 0;
    At<uint64>(wanderMem, 0x40) = 0;
    At<uint16>(wanderMem, 0x48) = 0;
    At<uint64>(wanderMem, 0x4C) = 0; // 8-byte store at +0x4C
    At<uint64>(wanderMem, 0x58) = 0;
    At<uint64>(wanderMem, 0x60) = 0;
    At<uint16>(wanderMem, 0x68) = 0;
    sequence->AddTask(wander);
    // ped intelligence at +0x538, its task manager at +8.
    TaskManagerSetTask(
        static_cast<char*>(At<void*>(ped, 0x538)) + 8, sequence,
        3, false);
    ped->m_nFlags.bUsesCollision = false;
    --m_nSwatOnBoard;
    m_SwatRopeActive[m_nSwatOnBoard] = 170;
    CAnimManager::BlendAnimation(
        reinterpret_cast<RpClump*>(ped->m_pRwObject),
        static_cast<AssocGroupId>(0),
        static_cast<AnimationId>(152), 4.0f);
    return true;
}

// 0x694624
void CHeli::ProcessControlInputs(uint8 player) {
    CPad* pad = CPad::GetPad(player);
    if (CHID::GetInputType() == 2) {
        m_fThrottleControl = 0.0f;
        if (HIDIsPressed(86, nullptr))
            m_fThrottleControl = 1.0f;
        if (HIDIsPressed(87, nullptr))
            m_fThrottleControl = -1.0f;
        // Both keys re-polled (quirk).
        if (HIDIsPressed(86, nullptr) && HIDIsPressed(87, nullptr))
            m_fThrottleControl = 0.0f;
    } else {
        m_fThrottleControl =
            static_cast<float>(pad->GetAccelerate() -
                               pad->GetBrake()) /
            255.0f;
    }
    m_fRollControl = static_cast<float>(-pad->GetSteeringLeftRight()) *
                     0.0078125f;
    m_fPitchControl = static_cast<float>(pad->GetSteeringUpDown()) *
                      0.0078125f;
    if (CHID::GetInputType() == 2) {
        float value = 0.0f;
        if (HIDIsPressed(8, &value))
            m_fPitchControl = value;
        if (HIDIsPressed(6, &value))
            m_fPitchControl = -value;
        if (HIDIsPressed(8, nullptr) && HIDIsPressed(6, nullptr))
            m_fPitchControl = 0.0f;
        // Result ignored; IsPressed writes m_fRollControl
        // when pressed (INFERENSI from the pointer argument).
        HIDIsPressed(24, &m_fRollControl);
        m_fPitchControl = -m_fPitchControl;
        m_fRollControl = -m_fRollControl;
    }
    m_fPitchControl = std::fmax(std::fmin(m_fPitchControl, 1.0f),
                                -1.0f);
    m_fRollControl = std::fmax(std::fmin(m_fRollControl, 1.0f),
                               -1.0f);
    if (CHID::GetInputType() == 2) {
        float yaw = CPad::NewMouseControllerState.m_AmountMoved.x *
                    0.15f;
        if (HIDIsPressed(90, nullptr))
            yaw = -1.0f;
        if (HIDIsPressed(91, nullptr))
            yaw = 1.0f;
        // MobileSettings sensitivity half-float at +0x4E8.
        float sensitivity =
            HalfToFloat(At<uint16>(MobileSettingsSettings, 0x4E8));
        m_fYawControl = yaw * (sensitivity / 100.0f * 0.5f + 0.5f);
    } else {
        m_fYawControl = 0.0f;
        // Turret keys re-polled (quirk).
        if (pad->GetTurretLeft() && pad->GetTurretRight()) {
            m_fYawControl = 0.0f;
        } else if (pad->GetTurretLeft()) {
            m_fYawControl = -1.0f;
        } else if (pad->GetTurretRight()) {
            m_fYawControl = 1.0f;
        }
    }
    // Hover stabilisation; m_pMat dereferenced unchecked.
    if (pad->GetHorn(true) && m_pMat->zz > 0.0f) {
        m_fYawControl = 0.0f;
        CVector right(m_pMat->xx, m_pMat->yx, m_pMat->zx);
        CVector pitchAxis = CrossProduct(CVector(0.0f, 0.0f, 1.0f),
                                         right);
        pitchAxis.Normalise();
        // Flying-handling floats at +0x24 / +0x1C TERAMATI;
        // Vehicle.h names those slots fPitchStabilise /
        // fRollStabilise (naming BELUM TERBUKTI).
        float pitch = (m_vecMoveSpeed.x * pitchAxis.x +
                       m_vecMoveSpeed.y * pitchAxis.y +
                       m_vecMoveSpeed.z * pitchAxis.z) *
                      At<float>(pFlyingHandling, 0x24);
        m_fPitchControl = std::fmax(std::fmin(pitch, 2.0f), -2.0f);
        CVector forward(m_pMat->xy, m_pMat->yy, m_pMat->zy);
        CVector rollAxis = CrossProduct(forward,
                                        CVector(0.0f, 0.0f, 1.0f));
        rollAxis.Normalise();
        float roll = (m_vecMoveSpeed.x * rollAxis.x +
                      m_vecMoveSpeed.y * rollAxis.y +
                      m_vecMoveSpeed.z * rollAxis.z) *
                     At<float>(pFlyingHandling, 0x1C);
        m_fRollControl = std::fmax(std::fmin(roll, 2.0f), -2.0f);
    }
    m_fSteerAngle = 0.0f;
    m_fBrakePedal = 1.0f;
    m_fGasPedal = 0.0f;
    m_nVehicleFlags.bIsHandbrakeOn = false;
    if (At<uint16>(pad, 0x110) != 0) {
        static_cast<CPlayerPed*>(FindPlayerPed(-1))
            ->KeepAreaAroundPlayerClear();
        float speed = Magnitude(m_vecMoveSpeed);
        if (speed > 0.28f) {
            float scale = 0.28f / speed;
            m_vecMoveSpeed.x *= scale;
            m_vecMoveSpeed.y *= scale;
            m_vecMoveSpeed.z *= scale;
        }
    }
    if (m_nHealth < 250.0f) {
        m_fThrottleControl = -0.1f;
        m_fYawControl += 0.5f;
    }
}

// 0x693978
void CHeli::ProcessControl() {
    CAutomobile::ProcessControl();
    if (!m_nVehicleFlags.bEngineOn && m_fxSysHeliDust) {
        m_fxSysHeliDust->Kill();
        m_fxSysHeliDust = nullptr;
        m_heliDustRatio = 0.0f;
    }
    // Driver field at +0x720 == 1 selects pad 1 (field name
    // BELUM TERBUKTI).
    int32 padIndex =
        (pDriver && At<int32>(pDriver, 0x720) == 1) ? 1 : 0;
    CPad* pad = CPad::GetPad(padIndex);
    if (m_info.nStatus == 0 && pad->HornJustDown())
        m_bSearchLightOn = m_bSearchLightOn ? 0 : 1;

    bool shootAtTarget = false; // w21 in the original
    if (!m_nPhysicalFlags.bRenderScorched &&
        !CCullZones::PlayerNoRain()) {
        CEntity* target = nullptr;
        bool wantShoot = false;
        bool wantLight = false;
        if (AutoPilot.Mission == 40) {
            // FindPlayerVehicle re-called up to 3x (quirk).
            CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
            bool flying = false;
            if (playerVehicle) {
                int32 type = FindPlayerVehicle(-1, false)->m_vehicleType;
                if (type == 3) {
                    flying = true;
                } else if (FindPlayerVehicle(-1, false)
                               ->m_vehicleType == 4) {
                    flying = true;
                }
            }
            if (!flying) {
                target = FindPlayerEntity(-1);
                wantShoot = true;
                wantLight = true;
            }
        }
        if (!target && !wantLight) {
            if (AutoPilot.Mission == 39 && AutoPilot.pTargetEntity &&
                m_nHeliFlags.bUseSearchLightOnTarget) {
                target = AutoPilot.pTargetEntity;
                wantLight = true;
            } else if (At<uint8>(this, 0x5A) <= 7 &&
                       m_nModelIndex == 497) {
                wantLight = m_bSearchLightOn != 0;
            }
        }
        bool notInWater = !m_nPhysicalFlags.bIsInWater;
        shootAtTarget = wantShoot && notInWater;
        m_bSearchLightOn = (wantLight && notInWater) ? 1 : 0;
        if (m_bSearchLightOn) {
            CVector targetPos;
            CVector* targetSpeed;
            if (target) {
                targetPos = PosRef(target);
                targetSpeed = &At<CVector>(target, 0x68);
            } else {
                CVector pos = GetPosition();
                CVector forward, up;
                if (m_pMat) {
                    forward = CVector(m_pMat->xy, m_pMat->yy,
                                      m_pMat->zy);
                    up = CVector(m_pMat->xz, m_pMat->yz, m_pMat->zz);
                } else {
                    float heading = m_transform.m_heading;
                    forward = CVector(-std::sin(heading),
                                      std::cos(heading), 0.0f);
                    up = CVector(0.0f, 0.0f, 1.0f);
                }
                targetPos = CVector(pos.x + forward.x * 10.0f -
                                        up.x * 30.0f,
                                    pos.y + forward.y * 10.0f -
                                        up.y * 30.0f,
                                    pos.z + forward.z * 10.0f -
                                        up.z * 30.0f);
                targetSpeed = &m_vecMoveSpeed;
            }
            uint32 now = CTimer::m_snTimeInMilliseconds;
            int32 diff = static_cast<int32>(
                now - m_LastSearchLightSample);
            if (diff > 1000) {
                float predictedX =
                    targetPos.x + targetSpeed->x * 50.0f * 2.0f;
                float predictedY =
                    targetPos.y + targetSpeed->y * 50.0f * 2.0f;
                while (diff > 1000) {
                    for (int32 i = 5; i > 0; --i) {
                        m_OldSearchLightX[i] = m_OldSearchLightX[i - 1];
                        m_OldSearchLightY[i] = m_OldSearchLightY[i - 1];
                    }
                    m_OldSearchLightX[0] = predictedX;
                    m_OldSearchLightY[0] = predictedY;
                    m_LastSearchLightSample += 1000;
                    diff -= 1000;
                }
            }
            float t = static_cast<float>(diff) / 1000.0f;
            m_SearchLightX = (1.0f - t) * m_OldSearchLightX[2] +
                             t * m_OldSearchLightX[1];
            m_SearchLightY = (1.0f - t) * m_OldSearchLightY[2] +
                             t * m_OldSearchLightY[1];
            m_SearchLightZ = targetPos.z;
            CVector pos = GetPosition();
            float dx = m_SearchLightX - pos.x;
            float dy = m_SearchLightY - pos.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            float brightness;
            if (dist > 60.0f)
                brightness = 0.0f;
            else if (dist < 40.0f)
                brightness = 1.0f;
            else
                brightness = 1.0f + (dist - 40.0f) / -20.0f;
            m_LightBrightness = brightness;
            float tdx = targetPos.x - m_SearchLightX;
            float tdy = targetPos.y - m_SearchLightY;
            if (brightness < 0.9f ||
                tdx * tdx + tdy * tdy > 49.0f) {
                m_LastTimeSearchLightWasTooFarAwayToShoot = now;
                m_LastTimeGunFired = now;
            } else if (now > m_nNextTalkTimer) {
                m_nNextTalkTimer =
                    now + (std::rand() & 0xFFF) + 4500;
            }
            if (shootAtTarget) {
                // Wanted level via player+0x540 pointer, +0x2C
                // (field names BELUM TERBUKTI). FindPlayerPed
                // is called again for the same value (quirk).
                int32 wantedLevel = At<int32>(
                    At<void*>(FindPlayerPed(-1), 0x540), 0x2C);
                static const int32 delayTable[4] = {10000, 5000,
                                                    3500, 2000};
                int32 delay = 999999;
                if (static_cast<uint32>(wantedLevel - 3) <= 3)
                    delay = delayTable[wantedLevel - 3];
                wantedLevel = At<int32>(
                    At<void*>(FindPlayerPed(-1), 0x540), 0x2C);
                if (wantedLevel != 0)
                    SayPedless(&AudioEngine, 52, 174, this, 0,
                               1.0f, 0, 0, 0);
                delay >>= (NoPolice() ? 1 : 0);
                if (target != FindPlayerPed(-1))
                    delay = 5000;
                if ((At<uint8>(FindPlayerWanted(-1), 0x1E) & 7) !=
                    0) {
                    uint32 timeNow =
                        CTimer::m_snTimeInMilliseconds;
                    m_LastTimeSearchLightWasTooFarAwayToShoot =
                        timeNow;
                    m_LastTimeGunFired = timeNow;
                } else {
                    // m_pMat dereferenced unchecked (quirk).
                    CVector gunPos = *m_pMat *
                                     CVector(0.0f, 3.5f, -1.0f);
                    uint32 lastTooFar =
                        m_LastTimeSearchLightWasTooFarAwayToShoot;
                    uint32 timeNow =
                        CTimer::m_snTimeInMilliseconds;
                    if (timeNow > lastTooFar + delay &&
                        CTimer::m_snPreviousTimeInMilliseconds <=
                            lastTooFar + delay &&
                        !GetIsLineOfSightClear(
                            gunPos, targetPos, true, false, false,
                            false, false, false, false)) {
                        timeNow = CTimer::m_snTimeInMilliseconds;
                        lastTooFar = timeNow;
                        m_LastTimeSearchLightWasTooFarAwayToShoot =
                            timeNow;
                        m_LastTimeGunFired = timeNow;
                    }
                    if (timeNow > lastTooFar + delay &&
                        timeNow > m_LastTimeGunFired) {
                        CVector jittered = targetPos;
                        jittered.x +=
                            static_cast<float>(
                                (std::rand() & 0xFF) - 128) *
                            0.02f;
                        jittered.y +=
                            static_cast<float>(
                                (std::rand() & 0xFF) - 128) *
                            0.02f;
                        CVector dir(targetPos.x - gunPos.x,
                                    targetPos.y - gunPos.y,
                                    targetPos.z - gunPos.z);
                        dir.Normalise();
                        CVector start(gunPos.x + dir.x * 3.0f,
                                      gunPos.y + dir.y * 3.0f,
                                      gunPos.z + dir.z * 3.0f);
                        CVector end(jittered.x + dir.x * 3.0f,
                                    jittered.y + dir.y * 3.0f,
                                    jittered.z + dir.z * 3.0f);
                        FireOneInstantHitRound(&start, &end, 20);
                        AudioEngine.ReportWeaponEvent(
                            145, static_cast<eWeaponType>(31), this);
                        m_LastTimeGunFired =
                            CTimer::m_snTimeInMilliseconds +
                            (RandFloat() < 0.15f ? 400 : 150);
                    }
                }
            }
        }
    } else {
        m_LightBrightness = 0.0f;
    }

    if (AutoPilot.Mission == 40 && m_nSwatOnBoard != 0) {
        SendDownSwat();
        g_InterestingEvents.Add(
            static_cast<CInterestingEvents::EType>(26), this);
    }
    for (int32 i = 0; i < 4; ++i) {
        if (m_SwatRopeActive[i] == 0)
            continue;
        --m_SwatRopeActive[i];
        // m_pMat dereferenced unchecked (quirk).
        CVector ropePos = *m_pMat * FindSwatPositionRelativeToHeli(i);
        CRopes::RegisterRope(
            reinterpret_cast<uint64>(this) + i, 8, ropePos, false,
            0, false, nullptr, 20000);
        if (m_SwatRopeActive[i] == 0) {
            // Tables at 0x761C60 / 0x761C50 (TERAMATI).
            static const float xTable[4] = {-0.06f, 0.06f, -0.06f,
                                            0.06f};
            static const float yTable[4] = {-0.05f, -0.05f, 0.05f,
                                            0.05f};
            CVector dir = Multiply3x3(
                *m_pMat,
                CVector(xTable[i], yTable[i], -0.025f));
            CRopes::SetSpeedOfTopNode(
                static_cast<uint32>(reinterpret_cast<uint64>(this)) + i,
                CVector(dir.x, dir.y, 0.0f));
        }
    }
    UpdateWinch();
    ProcessWeapons();
    // g_InterestingEvents flag byte at +0x14C bit 0 (name
    // BELUM TERBUKTI).
    if (At<uint8>(&g_InterestingEvents, 0x14C) & 1) {
        float chance = CTimer::ms_fTimeStep / 50.0f / 10.0f;
        if (shootAtTarget)
            chance += chance;
        if (RandFloat() < chance)
            g_InterestingEvents.Add(
                static_cast<CInterestingEvents::EType>(21), this);
    }
}

// 0x694A84
void CHeli::ProcessFlyingCarStuff() {
    // Rotor speed lives in m_aWheelAngularVelocity[1].
    float& rotorSpeed = m_aWheelAngularVelocity[1];
    int32 status = m_info.nStatus;
    bool decayPath = false;
    if (status == 0 || status == 3 || status == 8) {
        if (rotorSpeed < 0.22f && !m_nPhysicalFlags.bIsInWater) {
            rotorSpeed += (m_nModelIndex == 501 ||
                           m_nModelIndex == 465)
                              ? 0.003f
                              : 0.001f;
        }
        if (rotorSpeed > 0.15f) {
            bool rcModel = m_nPhysicalFlags.bForceFullWaterCheck &&
                           (m_nModelIndex == 447 ||
                            m_nModelIndex == 417);
            if (m_nVehicleFlags.bIsRCVehicle) {
                FlyingControl(FLIGHTMODEL_RCHELI, m_fYawControl,
                              m_fPitchControl, m_fRollControl,
                              m_fThrottleControl);
            } else {
                bool stopped =
                    (rcModel || nNoOfContactWheels > 3) &&
                    m_fThrottleControl <= 0.0f &&
                    std::fabs(m_vecMoveSpeed.x) <= 0.02f &&
                    std::fabs(m_vecMoveSpeed.y) <= 0.02f &&
                    std::fabs(m_vecMoveSpeed.z) <= 0.02f;
                if (!stopped)
                    FlyingControl(FLIGHTMODEL_HELI, m_fYawControl,
                                  m_fPitchControl, m_fRollControl,
                                  m_fThrottleControl);
            }
        }
    } else {
        decayPath = true;
        // pHandling->mFlags bit 25 (name BELUM TERBUKTI).
        if (!(At<uint8>(pHandling, 0xCF) & 2))
            return;
        m_nVehicleFlags.bEngineOn = false;
        float decay = CTimer::ms_fTimeStep * 0.00055f;
        if (rotorSpeed > decay) {
            rotorSpeed -= decay;
            m_nNoOfStaticFrames = 0;
        } else {
            rotorSpeed = 0.0f;
        }
        if (m_nModelIndex == 465 || m_nModelIndex == 501)
            return;
    }
    if (!decayPath && rotorSpeed > 0.015f && m_aCarNodes[12]) {
        CMatrix matrix;
        matrix.Attach(
            reinterpret_cast<RwMatrixTag*>(
                static_cast<char*>(
                    reinterpret_cast<void*>(m_aCarNodes[12])) +
                0x20),
            false);
        void* atomic = nullptr;
        RwFrameForAllObjects(m_aCarNodes[12],
                             GetCurrentAtomicObjectCB, &atomic);
        if (atomic) {
            if (At<uint8>(atomic, 0x78) & 2)
                RpAtomicResyncInterpolatedSphere(atomic);
            float radius = At<float>(atomic, 0x44);
            if (radius > 0.1f) {
                float damageMult;
                if (m_nModelIndex == 447 || m_nModelIndex == 469)
                    damageMult = 0.8f;
                else if (m_nModelIndex == 465 ||
                         m_nModelIndex == 501)
                    damageMult = 0.9f;
                else if (m_nModelIndex == 425)
                    damageMult = 0.5f;
                else
                    damageMult = 1.0f;
                if (m_info.nStatus == 0) {
                    CVector bladePos(matrix.tx, matrix.ty, matrix.tz);
                    DoBladeCollision(bladePos, GetMatrix(), -3,
                                     radius, damageMult);
                }
            }
        }
        if (m_info.nStatus == 3 || m_info.nStatus == 0) {
            if (rotorSpeed > 0.0075f)
                CWindModifiers::RegisterOne(
                    GetPosition(), 1,
                    std::fmin(rotorSpeed / 0.15f, 1.0f));
        } else if (m_info.nStatus == 2) {
            CWindModifiers::RegisterOne(GetPosition(), 1, 1.0f);
        }
    }
    if (m_nModelIndex == 465 || m_nModelIndex == 501)
        return;
    if (rotorSpeed >= 0.154f || rotorSpeed <= 0.0044f)
        return;
    if (!m_aCarNodes[12])
        return;
    {
        CVector camPos = PosRef(
            reinterpret_cast<CPlaceable*>(TheCameraStorage));
        CVector pos = GetPosition();
        float dx = camPos.x - pos.x;
        float dy = camPos.y - pos.y;
        float dz = camPos.z - pos.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq >= 400.0f)
            return;
        if (std::fabs(PropRotate - m_aWheelPitchAngles[1]) <=
            0.5235988f)
            return;
        CMatrix matrix;
        CMatrix unused; // second temp in the original (quirk)
        (void)unused;
        matrix.Attach(
            reinterpret_cast<RwMatrixTag*>(
                static_cast<char*>(
                    reinterpret_cast<void*>(m_aCarNodes[12])) +
                0x20),
            false);
        CVector dir = Multiply3x3(
            GetMatrix(), CVector(matrix.xx, matrix.yx, matrix.zx));
        float dist = std::fmax(std::sqrt(distSq), 0.01f);
        float dot = std::fabs((dx / dist) * dir.x +
                              (dy / dist) * dir.y +
                              (dz / dist) * dir.z);
        if (dot > 0.95f) {
            AudioAddEvent(&m_VehicleAudioEntity, 94, 0.0f);
            PropRotate = m_aWheelPitchAngles[1];
        }
    }
}

// 0x694F64
void CHeli::PreRender() {
    CVehicle::PreRender();
    CVehicleModelInfo* modelInfo = reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    if (m_bSearchLightOn && m_LightBrightness > 0.0f &&
        CClock::GetIsTimeInRange(19, 6)) {
        // AddHeliSearchLight inlined, no bounds check (quirk);
        // m_pMat dereferenced unchecked.
        CVector source = *m_pMat * CVector(0.0f, 3.5f, -0.3f);
        AddHeliSearchLight(
            source,
            CVector(m_SearchLightX, m_SearchLightY, m_SearchLightZ),
            20.0f, m_LightBrightness,
            static_cast<uint32>(reinterpret_cast<uint64>(this)) + 11, 1, 1);
    }
    GetColModel(); // result unused in the original
    if (m_nVehicleFlags.bVehicleColProcessed) {
        DoBurstAndSoftGroundRatios();
        for (int32 i = 0; i < 4; ++i) {
            float suspension = m_fSuspensionLength[i];
            float line = m_fLineLength[i];
            float ratio =
                (m_aWheelRatios[i] - (1.0f - suspension / line)) /
                (suspension / line);
            CVector wheelPos;
            modelInfo->GetWheelPosn(i, wheelPos, true);
            float height =
                wheelPos.z + pHandling->fSuspensionUpperLimit;
            if (ratio > 0.0f)
                height -= ratio * suspension;
            if (height > m_aWheelSuspensionHeights[i]) {
                m_aWheelSuspensionHeights[i] = height;
            } else if (!(m_nPhysicalFlags.bUsingSpecialColModel &&
                         (At<uint8>(this, 0x4BA) & 2))) {
                // hFlagsLocal byte 2 bit 1 (name BELUM TERBUKTI)
                m_aWheelSuspensionHeights[i] +=
                    (height - m_aWheelSuspensionHeights[i]) * 0.75f;
            } else {
                m_aWheelSuspensionHeights[i] = height;
            }
        }
    }
    UpdateWheelMatrix(4, 1);
    UpdateWheelMatrix(7, 1);
    UpdateWheelMatrix(2, 1);
    UpdateWheelMatrix(5, 1);
    if (m_nModelIndex != 465 && m_nModelIndex != 501)
        DoHeliDustEffect(1.0f, 1.0f);
    // Main-rotor speed factor 1.66 for models
    // {447, 469, 470, 479, 497} (bitmask TERAMATI).
    float rotorSpeed = m_aWheelAngularVelocity[1];
    int32 modelOffset = m_nModelIndex - 447;
    bool fastRotor = modelOffset >= 0 && modelOffset <= 50 &&
                     ((uint64(1) << modelOffset) &
                      0x0004000300400001ull) != 0;
    float mainSpeed = fastRotor ? rotorSpeed * 1.66f : rotorSpeed;
    m_fMainRotorAngle -= mainSpeed * CTimer::ms_fTimeStep;
    while (m_fMainRotorAngle < -6.2831855f)
        m_fMainRotorAngle += 6.2831855f;
    float rearFactor = m_nModelIndex == 417 ? 2.0f : 2.3f;
    m_fRearRotorAngle -=
        CTimer::ms_fTimeStep * (rotorSpeed * rearFactor);
    while (m_fRearRotorAngle > 6.2831855f)
        m_fRearRotorAngle -= 6.2831855f;
    CMatrix matrix;
    for (int32 i = 0; i < 4; ++i) {
        RwFrame* node = m_aCarNodes[12 + i];
        if (!node)
            continue;
        matrix.Attach(
            reinterpret_cast<RwMatrixTag*>(
                static_cast<char*>(reinterpret_cast<void*>(node)) +
                0x20),
            false);
        CVector translation(matrix.tx, matrix.ty, matrix.tz);
        if (i < 2)
            matrix.SetRotateZ(m_fMainRotorAngle);
        else
            matrix.SetRotateX(m_fRearRotorAngle);
        // Translation added back, not assigned (TERAMATI;
        // SetRotate zeroes it, so the result is the old t).
        matrix.tx += translation.x;
        matrix.ty += translation.y;
        matrix.tz += translation.z;
        matrix.UpdateRW();
    }
    StoreShadowForVehicle(this, 2);
}

// 0x69545C
void CHeli::Render() {
    VehicleDistanceFromCamera *= 0.6f; // constant at 0x73AB54
    CVehicleModelInfo* modelInfo = reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    DontUseSmallerRemovalRange =
        CTimer::m_snTimeInMilliseconds + 3000;
    modelInfo->SetVehicleColour(m_colour1, m_colour2, m_colour3,
                                m_colour4);
    // Rotor nodes 12/14 opaque, 13/15 transparent (TERAMATI
    // order 12, 14, 13, 15).
    static const int32 nodes[4] = {12, 14, 13, 15};
    static const int32 alphas[4] = {255, 255, 0, 0};
    for (int32 i = 0; i < 4; ++i) {
        void* atomic = nullptr;
        if (m_aCarNodes[nodes[i]])
            RwFrameForAllObjects(m_aCarNodes[nodes[i]],
                                 GetCurrentAtomicObjectCB, &atomic);
        if (atomic)
            SetComponentAtomicAlpha(
                reinterpret_cast<RpAtomic*>(atomic), alphas[i]);
    }
    CEntity::Render();
}

// 0x695608
void CHeli::UpdateHelis() {
    NumberOfSearchLights = 0;
    int32 required = NumOfHelisRequired(FindPlayerWanted(-1));
    int32 count = 0;
    bool newsHeliExists = false;
    for (int32 i = 0; i < 2; ++i) {
        if (!pHelis[i])
            continue;
        ++count;
        if (pHelis[i]->m_nModelIndex == 497 &&
            !pHelis[i]->m_nPhysicalFlags.bRenderScorched &&
            !pHelis[i]->m_nVehicleFlags.bIsDrowning)
            newsHeliExists = true;
    }
    bool blocked = CCullZones::PlayerNoRain() ||
                   CGame::currArea != 0 || !bPoliceHelisAllowed ||
                   WeatherOldType == 19 || WeatherNewType == 19;
    for (int32 i = 0; i < 2; ++i) {
        if (pHelis[i] && pHelis[i]->m_nModelIndex == 488)
            newsHeliExists = false;
    }
    int32 requiredEffective = blocked ? 0 : required;
    bool useNews = newsHeliExists &&
                   CWanted::bUseNewsHeliInAdditionToPolice;
    // Streaming status of model 488 (police) / 497 (news);
    // note useNews selects the police model (TERAMATI).
    int32 streamModel = useNews ? 488 : 497;
    if (StreamingInfoForModel[streamModel * 0x14 + 0x10] == 1 &&
        CTimer::m_snTimeInMilliseconds > TestForNewRandomHelisTimer) {
        TestForNewRandomHelisTimer =
            CTimer::m_snTimeInMilliseconds + 15000;
        if (count < requiredEffective) {
            CHeli* heli = GenerateHeli(FindPlayerPed(-1), useNews);
            if (!pHelis[0]) {
                pHelis[0] = heli;
                // RegisterReference on a null heli when
                // GenerateHeli failed (quirk kept).
                heli->RegisterReference(
                    reinterpret_cast<CEntity**>(&pHelis[0]));
            } else if (!pHelis[1]) {
                pHelis[1] = heli;
                heli->RegisterReference(
                    reinterpret_cast<CEntity**>(&pHelis[1]));
            }
            // Both slots full: generated heli is leaked
            // (quirk; count < required prevents it normally).
        }
    }
    for (int32 i = 0; i < 2; ++i) {
        CHeli* heli = pHelis[i];
        if (!heli)
            continue;
        if (heli->m_nPhysicalFlags.bRenderScorched ||
            heli->m_nVehicleFlags.bIsDrowning) {
            heli->AutoPilot.Mission = 42;
            pHelis[i] = nullptr;
        } else if (heli->AutoPilot.Mission == 42) {
            CVector playerPos = FindPlayerCoors(-1);
            CVector pos = heli->GetPosition();
            float dx = playerPos.x - pos.x;
            float dy = playerPos.y - pos.y;
            float dz = playerPos.z - pos.z;
            if (std::sqrt(dx * dx + dy * dy + dz * dz) > 170.0f) {
                CWorld::Remove(heli);
                if (pHelis[i])
                    delete pHelis[i];
                pHelis[i] = nullptr;
            }
        }
    }
    if (pHelis[0] && pHelis[0]->AutoPilot.Mission != 42) {
        --requiredEffective;
        if (requiredEffective < 0) {
            pHelis[0]->AutoPilot.Mission = 42;
            pHelis[0]->m_MinHeightAboveTerrain = 100.0f;
            pHelis[0]->m_LowestFlightHeight = 100.0f;
        }
    }
    if (pHelis[1] && pHelis[1]->AutoPilot.Mission != 42 &&
        requiredEffective <= 0) {
        pHelis[1]->AutoPilot.Mission = 42;
        pHelis[1]->m_MinHeightAboveTerrain = 100.0f;
        pHelis[1]->m_LowestFlightHeight = 100.0f;
    }
}

// 0x6959CC
CHeli* CHeli::GenerateHeli(CPed* ped, bool police) {
    void* mem = CVehicle::operator new(sizeof(CHeli));
    CHeli* heli = new (mem) CHeli(police ? 488 : 497, 4);
    CVector pedPos = PosRef(ped);
    float angle = static_cast<float>(std::rand() & 0xFF) *
                  0.024531250819563866f;
    float x = pedPos.x + std::cos(angle) * 250.0f;
    float y = pedPos.y + std::sin(angle) * 250.0f;
    if (y > 3000.0f || x < -3000.0f || x > 3000.0f ||
        y < -3000.0f) {
        angle += 3.1415927f;
        pedPos = PosRef(ped);
        x = pedPos.x + std::cos(angle) * 250.0f;
        y = pedPos.y + std::sin(angle) * 250.0f;
    }
    float z;
    float dx = x + 2322.0f;
    float dy = y + 1653.0f;
    if (std::sqrt(dx * dx + dy * dy) < 350.0f) {
        pedPos = PosRef(ped);
        z = std::fmax(pedPos.z + 200.0f, 560.0f);
    } else {
        z = pedPos.z + 50.0f;
    }
    float groundZ = FindGroundZForCoord(x, y);
    z = std::fmax(z, groundZ + 20.0f);
    // m_pMat dereferenced unchecked (quirk).
    heli->m_pMat->SetTranslate(x, y, z);
    heli->m_info.nStatus = 3;
    heli->m_nVehicleFlags.bIsLocked = true; // bit 3 TERAMATI
    if (police) {
        heli->AutoPilot.Mission = 41;
        heli->AutoPilot.pTargetEntity = FindPlayerPed(-1);
        heli->AutoPilot.CruiseSpeed = 35;
    } else {
        heli->AutoPilot.Mission = 40;
        heli->AutoPilot.CruiseSpeed = 70;
    }
    heli->m_LowestFlightHeight = 20.0f;
    heli->m_MinHeightAboveTerrain = 12.0f;
    // Overwrites the FindPlayerPed target above (quirk).
    heli->AutoPilot.pTargetEntity = ped;
    if (police) {
        heli->m_LowestFlightHeight = 30.0f;
        heli->m_MinHeightAboveTerrain = 27.0f;
    }
    angle += 3.1415927f;
    heli->m_aWheelAngularVelocity[1] = 0.165f; // bits 0x3E28F5C3
    CMatrix* matrix = heli->m_pMat;
    float sinAngle = std::sin(angle);
    float cosAngle = std::cos(angle);
    matrix->xx = sinAngle;
    matrix->yx = -cosAngle;
    matrix->zx = 0.0f;
    matrix->xy = cosAngle;
    matrix->yy = sinAngle;
    matrix->zy = 0.0f;
    matrix->xz = 0.0f;
    matrix->yz = 0.0f;
    matrix->zz = 1.0f;
    CWorld::Add(heli);
    heli->SetUpDriver(-1, false, false);
    return heli;
}

// 0x695D64
void CHeli::RenderAllHeliSearchLights() {
    // Loop counter compared as uint8 (quirk); the
    // clipIfColliding / bool / trailing float arguments of
    // SearchLightCone are not set by the original caller
    // (garbage registers/stack, TERAMATI) and are unused in
    // the callee, so plain values are passed here.
    for (uint32 i = 0;
         NumberOfSearchLights > static_cast<uint8>(i); ++i) {
        HeliSearchLight& light = HeliSearchLights[i & 0xFF];
        SearchLightCone(static_cast<int32>(light.UniqueID),
                        light.vecSourcePosition,
                        light.vecTargetPosition, light.radius,
                        light.brightness, light.ClipIfColliding,
                        light.bRenderGroundLight,
                        &light.vecEllipseCentre,
                        &light.vecEllipseForward,
                        &light.vecEllipseSide, false, 0.05f, 0.0f,
                        0.0f, 0.0f);
    }
}

// 0x6968A8
void CHeli::Pre_SearchLightCone() {
    // RwRenderStateSet(state, value) pairs TERAMATI; state
    // names BELUM TERBUKTI.
    RwRenderStateSet(8, nullptr);
    RwRenderStateSet(6, reinterpret_cast<void*>(1));
    RwRenderStateSet(10, reinterpret_cast<void*>(2));
    RwRenderStateSet(11, reinterpret_cast<void*>(2));
    RwRenderStateSet(12, reinterpret_cast<void*>(1));
    RwRenderStateSet(1, nullptr);
    RwRenderStateSet(14, nullptr);
    RwRenderStateSet(7, reinterpret_cast<void*>(2));
    RwRenderStateSet(29, reinterpret_cast<void*>(7));
    RwRenderStateSet(30, nullptr);
}

// 0x69692C
void CHeli::Post_SearchLightCone() {
    RwRenderStateSet(8, reinterpret_cast<void*>(1));
    RwRenderStateSet(6, reinterpret_cast<void*>(1));
    RwRenderStateSet(10, reinterpret_cast<void*>(5));
    RwRenderStateSet(11, reinterpret_cast<void*>(6));
    RwRenderStateSet(12, nullptr);
    RwRenderStateSet(20, reinterpret_cast<void*>(2));
    RwRenderStateSet(29, reinterpret_cast<void*>(5));
    RwRenderStateSet(30, reinterpret_cast<void*>(2));
}

// 0x695E04
// clipIfColliding, the bool and the last three floats are
// unused in the original body (TERAMATI).
void CHeli::SearchLightCone(int32 uniqueId, CVector source,
    CVector target, float radius, float brightness, uint8,
    uint8 renderGroundLight, CVector* ellipseCentre,
    CVector* ellipseForward, CVector* ellipseSide, bool,
    float startRadius, float, float, float) {
    CVector dir(target.x - source.x, target.y - source.y,
                target.z - source.z);
    dir.Normalise();
    CVector end(target.x + dir.x * 3.0f, target.y + dir.y * 3.0f,
                target.z + dir.z * 3.0f);
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    if (CWorld::ProcessLineOfSight(source, end, colPoint, hitEntity,
                                   true, false, false, false,
                                   false, false, false, false)) {
        end = colPoint.m_vecPosition;
    }
    CVector camPos = PosRef(
        reinterpret_cast<CPlaceable*>(TheCameraStorage));
    CVector camDir(camPos.x - source.x, camPos.y - source.y,
                   camPos.z - source.z);
    camDir.Normalise();
    float dot = std::fmax(dir.x * camDir.x + dir.y * camDir.y +
                              dir.z * camDir.z,
                          0.0f);
    float pow6 = dot * dot * dot * dot * dot * dot;
    CVector coronaPos(source.x + camDir.x * 15.0f,
                      source.y + camDir.y * 15.0f,
                      source.z + camDir.z * 15.0f);
    RegisterCorona(
        static_cast<unsigned long long>(uniqueId), nullptr, 200,
        200, 255,
        static_cast<uint8>(static_cast<int32>(pow6 * 255.0f)),
        coronaPos, pow6 * 20.0f, 100.0f, 0, 0, 1, 0, 0, 0.0f,
        false, 1.5f, false, 15.0f, false, false);

    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
    // TERAMATI (batch64 run, _ap fail): the batch64
    // argument swap here was wrong. With the swap
    // (axisA = z x dir) ellipseSide.x came out
    // +0.7466 (aux byte 0x3f) against orig -0.7466
    // (0xbf), ellipseForward identical -- exactly
    // the axisA sign flip with axisB unchanged that
    // host geometry predicts for axisA = dir x z,
    // axisB = axisA x dir. So the original
    // CrossProduct (0x538EC4) is the standard a x b
    // (fnmsub = product - stored product, as
    // Maths.cpp notes) and both calls keep the
    // original argument order.
    CVector axisA = CrossProduct(dir, CVector(0.0f, 0.0f, 1.0f));
    axisA.Normalise();
    CVector axisB = CrossProduct(axisA, dir);
    axisB.Normalise();
    CVector farCentre(source.x + dir.x * 100.0f,
                      source.y + dir.y * 100.0f,
                      source.z + dir.z * 100.0f);
    CVector ellipsePoints[4];
    float alphaScale[82];
    float alphaDot[82];
    float maxAlphaDot = 0.0f;
    for (int32 i = 0; i <= 40; ++i) {
        float angle = static_cast<float>(i) * 0.15707964f;
        float sinAngle = std::sin(angle);
        float cosAngle = std::cos(angle);
        CVector offset(axisA.x * sinAngle + axisB.x * cosAngle,
                       axisA.y * sinAngle + axisB.y * cosAngle,
                       axisA.z * sinAngle + axisB.z * cosAngle);
        CVector small(source.x + offset.x * startRadius,
                      source.y + offset.y * startRadius,
                      source.z + offset.z * startRadius);
        CVector large(farCentre.x + offset.x * radius,
                      farCentre.y + offset.y * radius,
                      farCentre.z + offset.z * radius);
        // Clip interpolation toward the large ring at
        // the end.z plane. TERAMATI (batch64, orig
        // disasm 0x695E04): t reads the z components
        // (small.z/large.z, the .s[1] lanes of the
        // packed y/z pairs), not small.y/large.y as
        // previously reversed; with radius/startRadius
        // 0 the clipped point is exactly end and the
        // ellipse vectors are zero (batch63 _ao aux
        // @512 orig byte 00 vs rev f6).
        float t = (small.z - end.z) / (small.z - large.z);
        CVector clipped(small.x + (large.x - small.x) * t,
                        small.y + (large.y - small.y) * t,
                        small.z + (large.z - small.z) * t);
        if (i == 0 || i == 10 || i == 20 || i == 30)
            ellipsePoints[i / 10] = clipped;
        CVector edge(clipped.x - small.x, clipped.y - small.y,
                     clipped.z - small.z);
        float edgeLength = Magnitude(edge);
        CVector farPoint = clipped;
        if (edgeLength > 100.0f) {
            edge.Normalise();
            farPoint = CVector(small.x + edge.x * 100.0f,
                               small.y + edge.y * 100.0f,
                               small.z + edge.z * 100.0f);
        }
        int32 vertex = TempBufferVerticesStored;
        uint8* vertexPtr = TempVertexBuffer + vertex * 0x24;
        std::memcpy(vertexPtr, &small, sizeof(CVector));
        std::memcpy(vertexPtr + 0x24, &farPoint, sizeof(CVector));
        CVector edgeDir(small.x - source.x, small.y - source.y,
                        small.z - source.z);
        edgeDir.Normalise();
        float camDot = edgeDir.x * camDir.x +
                       edgeDir.y * camDir.y +
                       edgeDir.z * camDir.z;
        float alpha = std::fabs(camDot);
        alpha *= alpha;
        alphaScale[vertex] = DNBalanceParam * 0.15f + 0.1f;
        alphaScale[vertex + 1] = 0.0f;
        alphaDot[vertex] = alpha;
        alphaDot[vertex + 1] = alpha;
        if (i != 40) {
            int32 index = TempBufferIndicesStored;
            TempBufferRenderIndexList[index] =
                static_cast<uint16>(vertex);
            TempBufferRenderIndexList[index + 1] =
                static_cast<uint16>(vertex + 3);
            TempBufferRenderIndexList[index + 2] =
                static_cast<uint16>(vertex + 1);
            TempBufferIndicesStored = index + 3;
            // Second triangle gated on camDir.z * edgeDir.z
            // (TERAMATI component product, not the dot).
            if (camDir.z * edgeDir.z > 0.0f) {
                TempBufferRenderIndexList[index + 3] =
                    static_cast<uint16>(vertex);
                TempBufferRenderIndexList[index + 4] =
                    static_cast<uint16>(vertex + 2);
                TempBufferRenderIndexList[index + 5] =
                    static_cast<uint16>(vertex + 3);
                TempBufferIndicesStored = index + 6;
            }
        }
        TempBufferVerticesStored = vertex + 2;
        maxAlphaDot = std::fmax(maxAlphaDot, alpha);
    }
    for (int32 i = 0; i < TempBufferVerticesStored; ++i) {
        float value = alphaScale[i] * alphaDot[i] / maxAlphaDot;
        uint32 colour =
            static_cast<uint32>(static_cast<int32>(value * 200.0f)) |
            (static_cast<uint32>(
                 static_cast<int32>(value * 200.0f))
             << 8) |
            (static_cast<uint32>(
                 static_cast<int32>(value * 255.0f))
             << 16);
        At<uint32>(TempVertexBuffer + i * 0x24, 0x18) = colour;
    }
    if (TempBufferIndicesStored > 0) {
        if (RwIm3DTransform(
                reinterpret_cast<RxObjSpace3DVertex*>(
                    TempVertexBuffer),
                static_cast<uint32>(TempBufferVerticesStored),
                nullptr, 0x18)) {
            RwIm3DRenderIndexedPrimitive(
                static_cast<RwPrimitiveType>(3),
                TempBufferRenderIndexList,
                TempBufferIndicesStored);
            RwIm3DEnd();
        }
    }
    *ellipseCentre = end;
    ellipseForward->x = ellipsePoints[2].x - end.x;
    ellipseForward->y = ellipsePoints[2].y - end.y;
    ellipseForward->z = ellipsePoints[2].z - end.z;
    ellipseSide->x = ellipsePoints[3].x - end.x;
    ellipseSide->y = ellipsePoints[3].y - end.y;
    ellipseSide->z = ellipsePoints[3].z - end.z;
    if (!renderGroundLight)
        return;
    float forwardX = ellipseForward->x * 1.2f;
    float forwardY = ellipseForward->y * 1.2f;
    float sideX = ellipseSide->x * 1.2f;
    float sideY = ellipseSide->y * 1.2f;
    if (std::sqrt(forwardX * forwardX + forwardY * forwardY) >=
            100.0f ||
        std::sqrt(sideX * sideX + sideY * sideY) >= 100.0f)
        return;
    float camDx = end.x - camPos.x;
    float camDy = end.y - camPos.y;
    float camDist = std::sqrt(camDx * camDx + camDy * camDy);
    if (camDist > 25.0f)
        return;
    float intensity =
        (camDist * -0.04f * brightness + brightness) * 0.5f;
    CVector shadowPos = end;
    shadowPos.z += 5.0f;
    StoreShadowToBeRendered(
        2, ShadowExplosionTex, &shadowPos, forwardX, forwardY,
        sideX, sideY,
        static_cast<int16>(static_cast<int32>(intensity * 128.0f)),
        static_cast<uint8>(static_cast<int32>(intensity * 200.0f)),
        static_cast<uint8>(static_cast<int32>(intensity * 200.0f)),
        static_cast<uint8>(static_cast<int32>(intensity * 255.0f)),
        15.0f, true, 1.0f, nullptr, false);
}

// 0x696698
bool CHeli::TestSniperCollision(CVector* start, CVector* end) {
    CVector delta(end->x - start->x, end->y - start->y,
                  end->z - start->z);
    if (delta.z >= Magnitude(delta) * 0.5f)
        return false;
    bool result = false;
    for (int32 i = 0; i < 2; ++i) {
        CHeli* heli = pHelis[i];
        if (!heli || heli->m_nPhysicalFlags.bNotDamagedByBullets)
            continue;
        // m_pMat dereferenced unchecked (quirk).
        CVector point = *heli->m_pMat *
                        CVector(-0.43f, 1.49f, 0.75f);
        if (DistToLine(start, end, &point) >= 0.8f)
            continue;
        heli->ZRotSpeed =
            -0.05f + ((std::rand() & 1) ? 0.1f : 0.0f);
        heli->BlowUpCar(FindPlayerPed(-1), 0);
        heli->m_nSwatOnBoard = 0;
        result = true;
    }
    return result;
}

// 0x696998
void CHeli::BlowUpCar(CEntity* entity, uint8) {
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;
    if (At<uint8>(this, 0x5A) >= 8 && AutoPilot.Mission != 58 &&
        m_nModelIndex != 465 && m_nModelIndex != 501) {
        AutoPilot.Mission = 58;
        m_nHealth = 0.0f;
        return;
    }
    if (entity == FindPlayerPed(-1) ||
        entity == FindPlayerVehicle(-1, false)) {
        uint8* player = CWorld::Players +
                        CWorld::PlayerInFocus * 0x1D8;
        At<int32>(player, 0x17C) += 20;
        At<float>(player, 0x184) += 10.0f;
        CStats::IncrementStat(
            125, static_cast<float>(4000 + std::rand() % 6000));
    }
    if (m_nModelIndex == 488)
        CWanted::bUseNewsHeliInAdditionToPolice = 0;
    if (At<uint8>(this, 0x5A) <= 7) {
        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
        m_nFlags.bUsesCollision = false;
        m_nFlags.bIsVisible = false;
    }
    m_info.nStatus = 5;
    m_nPhysicalFlags.bRenderScorched = true;
    m_nTimeOfDeath = CTimer::m_snTimeInMilliseconds;
    SetClumpForAllAtomicsFlag(
        reinterpret_cast<RpClump*>(m_pRwObject), 0x4000);
    Damage.FuckCarCompletely(false);
    if (m_nModelIndex != 465 && m_nModelIndex != 501) {
        SetBumperDamage(FRONT_BUMPER, false);
        SetBumperDamage(REAR_BUMPER, false);
        for (int32 i = 0; i < 6; ++i)
            SetDoorDamage(static_cast<eDoors>(i), false);
        SpawnFlyingComponent(5, 1);
        void* atomic = nullptr;
        if (m_aCarNodes[5])
            RwFrameForAllObjects(m_aCarNodes[5],
                                 GetCurrentAtomicObjectCB, &atomic);
        if (atomic)
            At<uint8>(atomic, 0x2) = 0;
    }
    m_nHealth = 0.0f;
    DelayedExplosion = 0;
    BombOnBoard = 0;
    CVector pos = GetPosition();
    CamShake(TheCameraStorage, 0.4f, pos.x, pos.y, pos.z);
    KillPedsInVehicle();
    OverrideLights = 0;
    // Vehicle-flag bits cleared by the exact mask TERAMATI
    // in the disassembly (ambulance/fire-truck bits are
    // handled separately below).
    At<uint64>(this, 0x568) &= 0xFFFF7FFFFFAB8003ull;
    m_nAutomobileFlags.bTaxiLight = false;
    if (m_nVehicleFlags.bIsAmbulanceOnDuty) {
        m_nVehicleFlags.bIsAmbulanceOnDuty = false;
        --CCarCtrl::NumAmbulancesOnDuty;
    }
    if (m_nVehicleFlags.bIsFireTruckOnDuty) {
        m_nVehicleFlags.bIsFireTruckOnDuty = false;
        --CCarCtrl::NumFireTrucksOnDuty;
    }
    ChangeLawEnforcerState(0);
    gFireManager.StartFire(this, entity, 0.8f, 1, 7000, 0);
    CDarkel::RegisterCarBlownUpByPlayer(this, 0);
    int32 explosionType =
        (m_nModelIndex == 465 || m_nModelIndex == 501) ? 12 : 7;
    CExplosion::AddExplosion(this, entity,
                             static_cast<eExplosionType>(
                                 explosionType),
                             GetPosition(), 0, 1, -1.0f, 0);
}
