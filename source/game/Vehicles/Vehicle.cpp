// CVehicle — see Vehicle.h. Bodies from the arm64 disassembly
// + DWARF (types, parameter/local names, decl lines) of the
// locked target build; gta-reversed PC used as logic/name
// reference only, every constant/offset below was checked
// against the mobile disassembly. Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI at the site.
//
// External classes not yet reversed are declared minimally
// below with their original mangled names; fields of
// CPed/CAutomobile/CBike/... are reached by raw offset (DWARF
// layouts, offsets noted) until those classes are reversed.

#include "Vehicle.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../Core/General.h"   // CGeneral
#include "../Core/Pad.h"       // CPad
#include "../Core/Streaming.h" // CStreaming
#include "../Core/SurfaceInfos.h"
#include "../Core/Timer.h"     // CTimer
#include "../Core/World.h"     // CWorld, CPtrList, CPlayerInfo
#include "../Maths/Maths.h"    // CrossProduct, Multiply3x3

// ---- raw-offset field access (DWARF layouts) ----
template <typename T>
static T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}
template <typename T>
static const T& At(const void* p, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + off);
}

static float Dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static CVector Sub(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
static CVector AddV(const CVector& a, const CVector& b) {
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
static CVector Scale(const CVector& a, float s) {
    return CVector(a.x * s, a.y * s, a.z * s);
}

// ---- minimal external declarations (original mangled names) ----

enum eBlipType : int32;
enum eLights : int32;
enum ePedPieceTypes : int32;
enum AssocGroupId : int32;
enum AnimationId : int32;
enum RwRenderState : int32;

class CPed : public CPhysical {
public:
    uint8 m_pad[0x988 - 0x198]; // DWARF size 0x988
    bool IsPlayer() const;      // 0x595400
    void PreRenderAfterTest();  // external
    void Render();              // external (CEntity::Render slot)
    bool IsAlive() const;       // external
    void Say(uint16 a, uint32 b, float c, uint8 d, uint8 e,
             uint8 f);          // external
    void SetPedState(int32 state); // external, name INFERENSI
    void GiveWeapon(eWeaponType weapon, uint32 ammo, bool a);
    void GrantAmmo(eWeaponType weapon, uint32 ammo);
};
VALIDATE_SIZE(CPed, 0x988);

class CPlayerPed : public CPed {
public:
    CPad* GetPadFromPlayer();   // external
    bool DoesPlayerWantNewWeapon(eWeaponType weapon, bool a);
};

class CAutomobile : public CVehicle {
public:
    uint8 m_pad[0xBC8 - 0x758]; // DWARF size 0xBC8
};
VALIDATE_SIZE(CAutomobile, 0xBC8);

class CBike : public CVehicle {
public:
    uint8 m_pad[0xA18 - 0x758]; // DWARF size 0xA18
};
VALIDATE_SIZE(CBike, 0xA18);

class CBoat : public CVehicle {
public:
    uint8 m_pad[0x9E0 - 0x758];
};

class CFire {
public:
    void Extinguish(); // external
};

class CEvent {
public:
    uint8 m_pad[0x30];
    virtual ~CEvent();
};
class CEventDamage : public CEvent {
public:
    CEventDamage(CEntity* entity, uint32 time, eWeaponType weapon,
                 ePedPieceTypes piece, uint8 a, bool b, bool c);
    ~CEventDamage() override;
    bool AffectsPed(CPed* ped) const;
};
class CEventGroup {
public:
    void Add(CEvent& event, bool a); // external
};
class CPedDamageResponse {
public:
    uint8 m_pad[0x20];
};
class CPedDamageResponseCalculator {
public:
    CPedDamageResponseCalculator(const CEntity* entity, float damage,
                                 eWeaponType weapon,
                                 ePedPieceTypes piece, bool a);
    ~CPedDamageResponseCalculator();
    void ComputeDamageResponse(CPed* ped,
                               CPedDamageResponse& response, bool a);
};

class CDamageManager {
public:
    uint8 GetLightStatus(eLights light) const; // external
    void SetEngineStatus(uint32 status);
    uint32 GetEngineStatus() const;
};

class CRadar {
public:
    static void ClearBlipForEntity(eBlipType type, int32 ref);
};
class CDarkel {
public:
    static void RegisterCarBlownUpByPlayer(CVehicle* vehicle,
                                           int32 a);
    static void RegisterKillByPlayer(const CPed* ped,
                                     eWeaponType weapon, bool a,
                                     int32 b);
};
class CRope {
public:
    void Remove(); // external
};
class CRopes {
public:
    static CRope aRopes[]; // stride 0x340 TERAMATI
    static int32 FindRope(unsigned long long id); // 0x4FA410 (y, not uint64=m)
};

class FxPrtMult_c {
public:
    FxPrtMult_c(float a, float b, float c, float d, float e,
                float f, float g);
    uint8 m_pad[0x1C];
};
class FxSystem_c {
public:
    void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                     FxPrtMult_c* mult, float b, float c, float d,
                     uint8 e);
    void SetMatrix(RwMatrixTag* matrix); // name INFERENSI
    void Play();                         // name INFERENSI
    void Stop();                         // name INFERENSI
    void SetConstTime(uint8 a, float b); // 0x43F6D8
    void Kill();
    void SetVelAdd(RwV3d* vel); // 0x43F718
};
class FxManager_c {
public:
    void DestroyFxSystem(FxSystem_c* system);
    FxSystem_c* CreateFxSystem(char* name, RwV3d* pos,
                               RwMatrixTag* matrix, uint8 a);
};
extern FxManager_c g_fxMan; // 0xCB33E8-ish, GOT TERAMATI

class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[]; // dedupe
    static bool IsBoatModel(int32 model);
    static bool IsCarModel(int32 model);
    static bool IsBikeModel(int32 model);
    static bool IsHeliModel(int32 model);
    static bool IsPlaneModel(int32 model);
    static bool IsTrainModel(int32 model);
};

CPed* FindPlayerPed(int32 player);             // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool a); // 0x4EFDEC
CVector FindPlayerCoors(int32 player);
CVector FindPlayerSpeed(int32 player);
CEntity* FindPlayerEntity(int32 player);

// Vehicle pool (CPool<CVehicle> instantiation, stride 0xC68 =
// sizeof(CPlane), TERAMATI in operator new/delete).
struct CVehiclePool {
    char* m_aStorage;   // 0x00
    uint8* m_aFlags;    // 0x08
    int32 m_nSize;      // 0x10
    int32 m_nFreeIndex; // 0x14
    bool m_bOwnsArrays; // 0x18
    bool m_bDealWithNoMemory; // 0x19
};
extern CVehiclePool* g_pVehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");
static CVehiclePool* VehiclePool() { return g_pVehiclePool; }
static int32 VehiclePoolIndex(const CVehicle* vehicle) {
    if (!VehiclePool() || !VehiclePool()->m_aStorage)
        return 0;
    return static_cast<int32>(
        (reinterpret_cast<const char*>(vehicle) -
         VehiclePool()->m_aStorage) /
        0xC68);
}
static int32 VehiclePoolRef(const CVehicle* vehicle) {
    int32 index = VehiclePoolIndex(vehicle);
    if (!VehiclePool() || !VehiclePool()->m_aFlags)
        return index << 8;
    return VehiclePool()->m_aFlags[index] | (index << 8);
}

// RenderWare helpers (original symbols).
RpAtomic* RemoveAllUpgradesCB(RpAtomic* atomic, void* data);
void RwRenderStateSet(RwRenderState state, void* value);

// ---- CVehicle statics (.data init values TERAMATI) ----
float CVehicle::WHEELSPIN_TARGET_RATE = 1.0f;
float CVehicle::WHEELSPIN_INAIR_TARGET_RATE = 10.0f;
float CVehicle::WHEELSPIN_RISE_RATE = 0.95f;
float CVehicle::WHEELSPIN_FALL_RATE = 0.7f;
float CVehicle::m_fAirResistanceMult = 2.5f; // 0x88DCE8
float CVehicle::ms_fRailTrackResistance = 0.003f;
float CVehicle::ms_fRailTrackResistanceDefault = 0.003f;
bool CVehicle::bDisableRemoteDetonation = false;
bool CVehicle::bDisableRemoteDetonationOnContact = false;
bool CVehicle::m_bEnableMouseSteering = false;
bool CVehicle::m_bEnableMouseFlying = false;
int32 CVehicle::m_nLastControlInput = 0;
CColModel CVehicle::m_aSpecialColModel[4];
CVehicle* CVehicle::m_aSpecialColVehicle[4] = {};
tHydraulicData CVehicle::m_aSpecialHydraulicData[4] = {};
uint8 CVehicle::ms_forceVehicleLightsOff = 0;
bool CVehicle::s_bPlaneGunsEjectShellCasings = false;
CEntity* CVehicle::m_pTappedGasTankVehicle = nullptr;

// CAEVehicleAudioEntity dtor has no symbol in the original
// (inlined into ~CVehicle, TERAMATI 0x6A5604): Terminate when
// initialised (+0xB8), then the twin-loop sound entity at
// +0x228 and the CAESound base member at +0x10.
void AudioEntityTerminate(void* self)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
void TwinLoopSoundDtor(void* self)
    asm("_ZN22CAETwinLoopSoundEntityD1Ev");
void AESoundDtor(void* self) asm("_ZN8CAESoundD1Ev");
CAEVehicleAudioEntity::~CAEVehicleAudioEntity() {
    if (At<uint8>(this, 0xB8)) // m_bInitialised
        AudioEntityTerminate(this);
    TwinLoopSoundDtor(static_cast<char*>(static_cast<void*>(this)) +
                      0x228);
    AESoundDtor(static_cast<char*>(static_cast<void*>(this)) + 0x10);
}

// 0x6A509C. AutoPilot is initialised inline (node/link
// addresses empty, cruise speed from rand()). Quirks kept:
// bCanPark = (rand() * 2^-31 < 0) is never true because rand()
// is non-negative (same bug as PC); the second rand() call
// feeds only that test. m_storedCollisionLighting = 0x48 x4.
CVehicle::CVehicle(uint8 createdBy) {
    // CAutoPilot inline init (0x6A50D0..0x6A51A4).
    // Orig strh 0xFFFF at Region only (0x4C0/4C4/4C8,
    // aPathNodeList 0x528..); Index untouched (batch51).
    AutoPilot.OldNode.Region = 0xFFFF;
    AutoPilot.NewNode.Region = 0xFFFF;
    AutoPilot.VeryOldNode.Region = 0xFFFF;
    AutoPilot.OldLink.SetEmpty();
    AutoPilot.NewLink.SetEmpty();
    AutoPilot.VeryOldLink.SetEmpty();
    for (int32 i = 0; i < 8; ++i)
        AutoPilot.aPathNodeList[i].Region = 0xFFFF;
    AutoPilot.NumPathNodes = 0;
    AutoPilot.pTargetEntity = nullptr;
    AutoPilot.pObstructingEntity = nullptr;
    // 0x4CC: TimeToLeaveLink/TimeToGetToNextLink packed store
    // 0x3E800000000: low dword 0, high dword 0x3E8 = 1000
    // (r18 ctor self diff @1232 orig=0xe8 rev=0x00).
    AutoPilot.TimeToLeaveLink = 0;
    AutoPilot.TimeToGetToNextLink = 1000;
    // 0x4E5: InvertDir* / lanes byte pack 0x0101 at +0x25..
    At<uint16>(&AutoPilot, 0x25) = 0x0101;
    AutoPilot.TempAction = 0;                    // 0x4EB
    At<uint32>(&AutoPilot, 0x27) = 0;            // lanes/mode/mission
    AutoPilot.CruiseSpeed = 10;                  // 0x500
    AutoPilot.ActualSpeed = 10.0f;               // 0x4F8 (0x41200000)
    AutoPilot.SpeedMultiplier = 1.0f;            // 0x504
    AutoPilot.RecordingNumber = -1;              // 0x560
    AutoPilot.Diversion = 0;                     // 0x561
    AutoPilot.AISwitchToStraightLineDistance = 20; // 0x50D
    AutoPilot.FollowCarDistance = 10;            // 0x50E
    AutoPilot.TargetReachedDist = 10;            // 0x50F
    AutoPilot.SpeedCheat = 0;                    // 0x509
    AutoPilot.AimAheadOfTarget = 0;              // 0x50A
    AutoPilot.SpeedFromNodes = 0;                // 0x501
    AutoPilot.MaxSpeedBuffer = 0.0f;             // 0x4FC
    AutoPilot.LastTimeWeStartedTempActReverse = 0; // 0x4F0
    At<uint16>(&AutoPilot, 0x34) = 0; // WhatToTryForReverse etc (0x4F4)
    AutoPilot.SlowingDownForCar = 0;
    AutoPilot.SlowingDownForPed = 0;
    AutoPilot.AvoidLevelTransitions = 0;
    AutoPilot.bAlwaysInFastLane = 0;
    AutoPilot.bAlwaysInSlowLane = 0;
    AutoPilot.bWarnTargetEntity = 0;
    AutoPilot.bDontGoAgainstTraffic = 0;
    AutoPilot.bLeaveAfterAWhile = 0;
    // 0x50B halfword masked with 0xFC04 (TERAMATI): clears
    // TargetReachedDist/FollowCarDistance low bits pattern;
    // reproduced as the raw mask.
    At<uint16>(&AutoPilot, 0x4B) &= 0xFC04;
    AutoPilot.LastTimeNotStuck = CTimer::m_snTimeInMilliseconds;
    AutoPilot.LastTimeMoving = CTimer::m_snTimeInMilliseconds;
    AutoPilot.LaneChangeCounter =
        static_cast<int8>((rand() & 7) + 2); // 0x510
    m_fSteerAngle = 0.0f;
    m_f2ndSteerAngle = 0.0f;
    m_fGasPedal = 0.0f;
    m_fBrakePedal = 0.0f;
    fSteer = 0.0f;
    m_nCurrentGear = 1;
    m_fGearChangeCount = 0.0f;
    m_fWheelSpinForAudio = 0.0f;
    // Vehicle flags (0x6A51D8..0x6A5250): low 35 bits set from
    // 0x20000000B0 pattern, then bCanPark from the rand() test,
    // then bits 45/54/55 forced. Spelled per-flag:
    m_nVehicleFlags.bIsLawEnforcer = false;
    m_nVehicleFlags.bIsAmbulanceOnDuty = false;
    m_nVehicleFlags.bIsFireTruckOnDuty = false;
    m_nVehicleFlags.bIsLocked = false;
    m_nVehicleFlags.bEngineOn = true;
    m_nVehicleFlags.bIsHandbrakeOn = true;
    m_nVehicleFlags.bLightsOn = false;
    m_nVehicleFlags.bFreebies = true;
    m_nVehicleFlags.bIsVan = false;
    m_nVehicleFlags.bIsBus = false;
    m_nVehicleFlags.bIsBig = false;
    m_nVehicleFlags.bLowVehicle = false;
    m_nVehicleFlags.bComedyControls = false;
    m_nVehicleFlags.bWarnedPeds = false;
    m_nVehicleFlags.bCraneMessageDone = false;
    m_nVehicleFlags.bTakeLessDamage = false;
    m_nVehicleFlags.bIsDamaged = false;
    m_nVehicleFlags.bHasBeenOwnedByPlayer = false;
    m_nVehicleFlags.bFadeOut = false;
    m_nVehicleFlags.bIsBeingCarJacked = false;
    m_nVehicleFlags.bCreateRoadBlockPeds = false;
    m_nVehicleFlags.bCanBeDamaged = true;
    m_nVehicleFlags.bOccupantsHaveBeenGenerated = false;
    m_nVehicleFlags.bGunSwitchedOff = false;
    m_nVehicleFlags.bVehicleColProcessed = false;
    m_nVehicleFlags.bIsCarParkVehicle = false;
    m_nVehicleFlags.bHasAlreadyBeenRecorded = false;
    m_nVehicleFlags.bPartOfConvoy = false;
    m_nVehicleFlags.bHeliMinimumTilt = false;
    m_nVehicleFlags.bAudioChangingGear = false;
    m_nVehicleFlags.bIsDrowning = false;
    m_nVehicleFlags.bTyresDontBurst = false;
    m_nVehicleFlags.bCreatedAsPoliceVehicle = false;
    m_nVehicleFlags.bRestingOnPhysical = false;
    m_nVehicleFlags.bParking = false;
    m_nVehicleFlags.bFireGun = false;
    m_nVehicleFlags.bDriverLastFrame = false;
    m_nVehicleFlags.bNeverUseSmallerRemovalRange = false;
    m_nVehicleFlags.bIsRCVehicle = false;
    m_nVehicleFlags.bAlwaysSkidMarks = false;
    m_nVehicleFlags.bEngineBroken = false;
    m_nVehicleFlags.bVehicleCanBeTargetted = false; // cleared, not set (mobile)
    m_nVehicleFlags.bPartOfAttackWave = false;
    m_nVehicleFlags.bWinchCanPickMeUp = true;
    m_nVehicleFlags.bImpounded = false;
    m_nVehicleFlags.bVehicleCanBeTargettedByHS = true;
    m_nVehicleFlags.bSirenOrAlarm = false;
    m_nVehicleFlags.bHasGangLeaningOn = false;
    m_nVehicleFlags.bGangMembersForRoadBlock = false;
    m_nVehicleFlags.bDoesProvideCover = true;
    m_nVehicleFlags.bMadDriver = false;
    m_nVehicleFlags.bUpgradedStereo = false;
    m_nVehicleFlags.bConsideredByPlayer = true;
    m_nVehicleFlags.bPetrolTankIsWeakPoint = true;
    m_nVehicleFlags.bDisableParticles = false;
    m_nVehicleFlags.bHasBeenResprayed = false;
    m_nVehicleFlags.bUseCarCheats = false;
    m_nVehicleFlags.bDontSetColourWhenRemapping = false;
    m_nFlags.bHasPreRenderEffects = true; // 0x28 |= 0x200000
    // r17 vehicle: ctor self diff @0x67 orig=0x10 rev=0x00
    // (only diff, 4/4 iters) = physical flag bit 28.
    m_nPhysicalFlags.bUsesCollisionRecords = true;
    SetType(2);                           // vehicle
    VehicleCreatedBy = createdBy;
    ForcedRandomSeed = 0;
    CCarCtrl::UpdateCarCount(this, 0);
    m_nHealth = 1000.0f;
    ExtendedRemovalRange = 0;
    pDriver = nullptr;
    m_nNumPassengers = 0;
    m_nNumGettingIn = 0;
    m_nGettingInFlags = 0;
    m_nGettingOutFlags = 0;
    m_nMaxPassengers = 8;
    for (int32 i = 0; i < m_nMaxPassengers; ++i)
        pPassengers[i] = nullptr;
    PacMansCollected = 0;
    TimeOfLastShotFired = 0;
    m_nTimeOfDeath = 0;
    OilSpillLastX = 0.0f;
    OilSpillLastY = 0.0f;
    // m_nRadioStation (0x6A0) untouched by orig ctor
    // 0x6A509C (batch52 TERAMATI: stores at 0x6A1/0x6A2/
    // 0x6A3/0x6AA/0x6AB only; ctor diff @1696).
    m_pFire = nullptr;
    At<uint32>(this, 0x66C) = 0; // GetOutOfCarTimer+DelayedExplosion
    BombOnBoard = 0;
    OverrideLights = 0;
    WinchType = 0;
    m_GunsCycleIndex = 0;
    m_OrdnanceCycleIndex = 0;
    nUsedForCover = 0;
    m_cHorn = 0;
    m_nHornPattern = 0;
    m_NoHornCount = 0;
    NumOilSpillsToDo = 0;
    m_eDoorLockState = CARLOCK_UNLOCKED;
    LastDamagedWeaponType = -1;
    m_nSpecialColModel = -1;
    pBombOwner = nullptr;
    m_bFireAutoFlare = false;
    DontUseSmallerRemovalRange = 0;
    CarAlarmState = 0;
    m_LastTimePrimaryFired = 0;
    m_LastTimeSecondaryFired = 0;
    m_LastTimeGunFired = 0;
    pLastDamageEntity = nullptr;
    LastFrontHeight = 0.0f;
    LastRearHeight = 0.0f;
    pEntityWeAreOnForVisibilityCheck = nullptr;
    m_nRainHitCount = 0;
    m_nSoundIndex = 0;
    ComedyControlsState = 0;
    StoredCollPolys[0].bValidPolyStored = false;
    StoredCollPolys[1].bValidPolyStored = false;
    pHandling = nullptr;
    hFlagsLocal = 0;
    At<uint16>(&AutoPilot, 0x2A) = 0; // Mission/TempAction (0x4EA)
    m_nVehicleFlags.bCanPark =
        static_cast<float>(rand()) * (1.0f / 2147483648.0f) < 0.0f;
    AutoPilot.LastTimeNotStuck = CTimer::m_snTimeInMilliseconds;
    // 0x50B halfword &= 0xFFFB (TERAMATI).
    At<uint16>(&AutoPilot, 0x4B) &= 0xFFFB;
    pCustomPlateTexture = nullptr;
    m_fxSysEngOverheat = nullptr;
    m_fxSysEngFire = nullptr;
    m_fxSysHeliDust = nullptr;
    m_remapTxdName = nullptr;
    m_newRemapTxdName = nullptr;
    m_pRemapTexture = nullptr;
    for (int32 i = 0; i < 15; ++i)
        m_upgrades[i] = -1;
    m_wheelScale = 1.0f;
    m_windowsOpenFlags = 0;
    m_nNitroBoosts = 0;
    m_hassleStatus = 0;
    m_SelectedWeapon = 0;
    nBodyDirtLevel = static_cast<float>(rand() % 15);
    m_storedCollisionLighting[0] = 0x48;
    m_storedCollisionLighting[1] = 0x48;
    m_storedCollisionLighting[2] = 0x48;
    m_storedCollisionLighting[3] = 0x48;
    m_TimeOfCreation = CTimer::m_snTimeInMilliseconds;
    cachedTotalSteer = 0.0f;
}

// 0x6A5420. DeleteRwObject is devirtualised+inlined here in
// the original (vptr already CVehicle's); calling it directly
// reproduces that. FindRope takes (uint64)this + 1 (quirk).
CVehicle::~CVehicle() {
    CarAlarmState = 0;
    DeleteRwObject();
    CRadar::ClearBlipForEntity(static_cast<eBlipType>(1),
                               VehiclePoolRef(this));
    if (pDriver)
        pDriver->FlagToDestroyWhenNextProcessed();
    for (int32 i = 0; i < m_nMaxPassengers; ++i)
        if (pPassengers[i])
            pPassengers[i]->FlagToDestroyWhenNextProcessed();
    if (m_pFire) {
        m_pFire->Extinguish();
        m_pFire = nullptr;
    }
    CCarCtrl::UpdateCarCount(this, 1);
    if (m_nVehicleFlags.bIsAmbulanceOnDuty) {
        --CCarCtrl::NumAmbulancesOnDuty;
        m_nVehicleFlags.bIsAmbulanceOnDuty = false;
    }
    if (m_nVehicleFlags.bIsFireTruckOnDuty) {
        --CCarCtrl::NumFireTrucksOnDuty;
        m_nVehicleFlags.bIsFireTruckOnDuty = false;
    }
    if (m_nSpecialColModel >= 0) {
        m_aSpecialColVehicle[m_nSpecialColModel] = nullptr;
        m_nSpecialColModel = -1;
    }
    if (m_fxSysEngOverheat) {
        g_fxMan.DestroyFxSystem(m_fxSysEngOverheat);
        m_fxSysEngOverheat = nullptr;
    }
    if (m_fxSysEngFire) {
        g_fxMan.DestroyFxSystem(m_fxSysEngFire);
        m_fxSysEngFire = nullptr;
    }
    if (m_fxSysHeliDust) {
        g_fxMan.DestroyFxSystem(m_fxSysHeliDust);
        m_fxSysHeliDust = nullptr;
    }
    CustomCarPlate_TextureDestroy();
    int32 rope = CRopes::FindRope(
        reinterpret_cast<uint64>(this) + 0x1D);
    if (rope >= 0)
        At<CRope>(CRopes::aRopes, rope * 0x340).Remove();
    if (!m_nPhysicalFlags.bRenderScorched && m_nHealth < 250.0f)
        CDarkel::RegisterCarBlownUpByPlayer(this, 0);
}

// 0x6A5858. Pool allocation; size ignored, stride 0xC68.
// Returns nullptr when the pool is full (after one wrap).
void* CVehicle::operator new(std::size_t) noexcept {
    CVehiclePool* pool = VehiclePool();
    bool wrapped = false;
    for (;;) {
        int32 index = pool->m_nFreeIndex + 1;
        if (index == pool->m_nSize) {
            index = 0;
            if (wrapped)
                return nullptr;
            wrapped = true;
        }
        pool->m_nFreeIndex = index;
        if (static_cast<int8>(pool->m_aFlags[index]) < 0) {
            pool->m_aFlags[index] &= 0x7F;
            uint8 flags = pool->m_aFlags[pool->m_nFreeIndex];
            pool->m_aFlags[pool->m_nFreeIndex] =
                (flags & 0x80) |
                static_cast<uint8>((flags + 1) & 0x7F);
            return pool->m_aStorage + pool->m_nFreeIndex * 0xC68;
        }
    }
}

// 0x6A58DC. Allocate at a pool reference; also advances
// m_nFreeIndex to the next free slot (TERAMATI scan).
void* CVehicle::operator new(std::size_t, int32 poolRef) noexcept {
    CVehiclePool* pool = VehiclePool();
    int32 index = poolRef >> 8;
    pool->m_aFlags[index] &= 0x7F;
    pool->m_aFlags[index] = (pool->m_aFlags[index] & 0x80) |
                           static_cast<uint8>(poolRef & 0x7F);
    int32 scan = 0;
    for (;;) {
        pool->m_nFreeIndex = scan;
        if (static_cast<int8>(pool->m_aFlags[scan]) < 0)
            break;
        ++scan;
    }
    return pool->m_aStorage + index * 0xC68;
}

// 0x6A579C / 0x6A5934 (identical bodies). Only marks the slot
// free and lowers m_nFreeIndex.
void CVehicle::operator delete(void* ptr) {
    CVehiclePool* pool = VehiclePool();
    int32 index = static_cast<int32>(
        (static_cast<char*>(ptr) - pool->m_aStorage) / 0xC68);
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}
void CVehicle::operator delete(void* ptr, int32) {
    operator delete(ptr);
}

// 0x6A57EC
void CVehicle::Shutdown() {
    for (int32 i = 0; i < 4; ++i)
        if (m_aSpecialColModel[i].m_pColData)
            m_aSpecialColModel[i].RemoveCollisionVolumes();
}

// 0x6A540C
void CVehicle::SetCollisionLighting(uint8 lighting) {
    m_storedCollisionLighting[0] = lighting;
    m_storedCollisionLighting[1] = lighting;
    m_storedCollisionLighting[2] = lighting;
    m_storedCollisionLighting[3] = lighting;
}

// 0x6A569C
void CVehicle::DeleteRwObject() {
    SetRemapTexDictionary(nullptr);
    RemoveAllUpgrades();
    CEntity::DeleteRwObject();
}

// 0x6A5704
void CVehicle::CustomCarPlate_TextureDestroy() {
    if (pCustomPlateTexture) {
        RwTextureDestroy(pCustomPlateTexture);
        pCustomPlateTexture = nullptr;
    }
}

// 0x6A5984. Pointer compare, not string compare (quirk): a
// different pointer to the same text still queues a remap.
// Clearing also drops the current texture pointer without
// destroying it (TERAMATI).
void CVehicle::SetRemapTexDictionary(const char* name) {
    if (m_remapTxdName == name)
        return;
    if (!name) {
        m_pRemapTexture = nullptr;
        m_remapTxdName = nullptr;
    }
    m_newRemapTxdName = name;
}

// 0x6A59A4
void CVehicle::RemoveAllUpgrades() {
    RpClumpForAllAtomics(
        reinterpret_cast<RpClump*>(m_pRwObject),
        RemoveAllUpgradesCB, nullptr);
    for (int32 i = 0; i < 15; ++i)
        m_upgrades[i] = -1;
}

// Trivial base virtuals (weak symbols in the original,
// bodies TERAMATI: empty / constant return).
void CVehicle::FlagToDestroyWhenNextProcessed() {}        // 0x68114C
void CVehicle::ProcessControlCollisionCheck(bool) {}      // 0x68F1C4
void CVehicle::ProcessControlInputs(uint8) {}             // 0x6A4B98
void CVehicle::GetComponentWorldPosition(int32, CVector&) {} // 0x6A4B9C
bool CVehicle::IsComponentPresent(int32) const { return false; } // 0x6A4BA0
void CVehicle::OpenDoor(CPed*, int32, eDoors, float, bool) {} // 0x68A744
float CVehicle::GetDooorAngleOpenRatio(eDoors) const { return 0.0f; } // 0x6B5938
bool CVehicle::IsDoorReady(eDoors) const { return false; }    // 0x68F1CC
bool CVehicle::IsDoorFullyOpen(eDoors) const { return false; } // 0x68F1D4
bool CVehicle::IsDoorClosed(eDoors) const { return false; }   // 0x68F1DC
bool CVehicle::IsDoorMissing(eDoors) const { return false; } // 0x68F1E4
float CVehicle::GetDooorAngleOpenRatio(uint32) const { return 0.0f; } // 0x68A76C
bool CVehicle::IsDoorReady(uint32) const { return false; }    // 0x68F1EC
bool CVehicle::IsDoorFullyOpen(uint32) const { return false; } // 0x68F1F4
bool CVehicle::IsDoorClosed(uint32) const { return false; }   // 0x68F1FC
bool CVehicle::IsDoorMissing(uint32) const { return false; } // 0x68F204
bool CVehicle::IsOpenTopCar() const { return false; }        // 0x68A794
void CVehicle::RemoveRefsToVehicle(CEntity*) {}              // 0x68F20C
void CVehicle::BlowUpCar(CEntity*, uint8) {}                 // 0x6A4BA8
void CVehicle::BlowUpCarCutSceneNoExtras(bool, bool, bool, bool) {} // 0x68A79C
bool CVehicle::SetUpWheelColModel(CColModel*) { return false; } // 0x68F210
bool CVehicle::BurstTyre(uint8, bool) { return false; }      // 0x68F218
bool CVehicle::IsRoomForPedToLeaveCar(uint32, CVector*) { return false; } // 0x68F220
CRideAnimData* CVehicle::GetRideAnimData() { return nullptr; } // 0x681368
void CVehicle::SetupSuspensionLines() {}                     // 0x68F228
void CVehicle::Fix() {}                                      // 0x68F22C
void CVehicle::SetupDamageAfterLoad() {}                     // 0x68F230
void CVehicle::DoBurstAndSoftGroundRatios() {}               // 0x68F234
void CVehicle::PlayCarHorn() {}                              // 0x68F258
int32 CVehicle::GetNumContactWheels() { return 4; }          // 0x68F25C
void CVehicle::VehicleDamage(float, uint16, CEntity*, CVector*,
                             CVector*, eWeaponType) {}       // 0x68F264
bool CVehicle::SetTowLink(CVehicle*, bool) { return false; } // 0x68A7C8
bool CVehicle::BreakTowLink() { return false; }              // 0x68A7D0
float CVehicle::FindWheelWidth(bool) { return 0.25f; }        // 0x6B1C78
bool CVehicle::ShufflePassengersToMakeSpace() { return true; } // 0x6A9460
void CVehicle::DoReverseLightEffect(int32, CMatrix&, uint8,
                                    uint8, uint32, uint8) {} // 0x6B50A0
float CVehicle::GetNewSteeringAmt() { return 0.0f; }       // 0x6B5E30

// ---- render/lighting externals ----
class CCustomBuildingDNPipeline {
public:
    static float m_fDNBalanceParam; // GOT TERAMATI
};
class CAutomobileRender {
public:
    static void CustomCarPlate_BeforeRenderingStart(
        CVehicle* vehicle, CVehicleModelInfo* modelInfo)
        asm("_ZN11CAutomobile35CustomCarPlate_BeforeRenderingStartEP17CVehicleModelInfo");
    static void CustomCarPlate_AfterRenderingStop(
        CVehicle* vehicle, CVehicleModelInfo* modelInfo)
        asm("_ZN11CAutomobile33CustomCarPlate_AfterRenderingStopEP17CVehicleModelInfo");
};
class CMirrors {
public:
    static int32 TypeOfMirror;
};
class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    int32 GetFxQuality();
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx;
void CarFXRemapDirt(CVehicleModelInfo* modelInfo, uint32 dirt)
    asm("_ZN14CCarFXRenderer9RemapDirtEP17CVehicleModelInfoj");
void CarFXSetFxEnvMapLightMult(float mult)
    asm("_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf");
class MobileSettings {
public:
    static int32 settings[]; // +0x10 = car LOD setting (INFERENSI)
};
extern float carLodLerp;
class CPointLights {
public:
    static float GenerateLightsAffectingObject(const CVector* pos,
                                              float* lighting,
                                              CEntity* entity);
    static void RemoveLightsAffectingObject();
};
void ActivateDirectional();
void DeActivateDirectional();
void SetAmbientColours();
void SetLightColoursForPedsCarsAndObjects(float lighting);
struct RpWorld;
void WorldReplaceNormalLightsWithScorched(RpWorld* world,
                                          float lighting);
extern RpWorld* g_sceneWorld asm("Scene"); // Scene.world at +0

static CVehicleModelInfo* VehicleModelInfoOf(const CVehicle* v) {
    return reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[v->m_nModelIndex]);
}

// 0x6A59F4. Pointer compare against the model info remap
// name table (m_remaps at +0x688).
int32 CVehicle::GetRemapIndex() {
    CVehicleModelInfo* mi = VehicleModelInfoOf(this);
    if (mi->GetNumRemaps() < 1)
        return -1;
    for (int32 i = 0;; ++i) {
        if (mi->m_remaps[i] == m_remapTxdName)
            return i;
        if (mi->GetNumRemaps() <= i + 1)
            return -1;
    }
}

// 0x6A5A80
void CVehicle::SetRemap(int32 index) {
    if (index == -1) {
        if (m_remapTxdName) {
            m_remapTxdName = nullptr;
            m_newRemapTxdName = nullptr;
            m_pRemapTexture = nullptr;
        }
        return;
    }
    SetRemapTexDictionary(VehicleModelInfoOf(this)->m_remaps[index]);
}

// 0x6A5AE0
void CVehicle::UpdateLightingFromStoredPolys() {
    m_storedCollisionLighting[0] =
        static_cast<uint8>(StoredCollPolys[0].lighting);
    m_storedCollisionLighting[1] =
        static_cast<uint8>(StoredCollPolys[0].lighting);
    m_storedCollisionLighting[2] =
        static_cast<uint8>(StoredCollPolys[1].lighting);
    m_storedCollisionLighting[3] =
        static_cast<uint8>(StoredCollPolys[1].lighting);
}

// 0x6A5AFC (inlined into PreRender too)
void CVehicle::CalculateLightingFromCollision() {
    float balance = CCustomBuildingDNPipeline::m_fDNBalanceParam;
    float total = 0.0f;
    for (int32 i = 0; i < 4; ++i) {
        uint8 byte = m_storedCollisionLighting[i];
        float lo = static_cast<float>(byte & 0xF) * 0.5f / 15.0f;
        float hi = static_cast<float>(byte >> 4) * 0.5f / 15.0f;
        total += (1.0f - balance) * lo + balance * hi;
    }
    m_lightingFromCollision = total * 0.25f;
}

// 0x6A5BEC
void CVehicle::PreRender() {
    if (m_baseVehicleType != 6) // not a train
        CalculateLightingFromCollision();
    PreRenderDriverAndPassengers();
    CBaseModelInfo* mi = CModelInfo::ms_modelInfoPtrs[m_nModelIndex];
    if (At<uint8>(mi, 0x27)) // m_n2dfxCount (offset TERAMATI)
        ProcessLightsForEntity();
    m_bLightOnFR = false;
    m_bLightOnFL = false;
    m_bLightOnRR = false;
    m_bLightOnRL = false;
    VehicleModelInfoOf(this)->SetEnvMapCoeff(
        GetLightingFromCol(false) * 0.4f);
}

// 0x6A5D54. Ped field +0x54C == 0x32 (50) gates the call;
// field name BELUM TERBUKTI (INFERENSI: ped state).
void CVehicle::PreRenderDriverAndPassengers() {
    if (pDriver && At<int32>(pDriver, 0x54C) == 0x32)
        pDriver->PreRenderAfterTest();
    for (int32 i = 0; i < 8; ++i)
        if (pPassengers[i] &&
            At<int32>(pPassengers[i], 0x54C) == 0x32)
            pPassengers[i]->PreRenderAfterTest();
}

// 0x6A5E50. Quirk: a replaced remap texture pointer is
// dropped without RwTextureDestroy.
void CVehicle::SetupRender() {
    CVehicleModelInfo* mi = VehicleModelInfoOf(this);
    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(1));
    if (m_baseVehicleType == 0)
        CAutomobileRender::CustomCarPlate_BeforeRenderingStart(
            this, mi);
    if (m_newRemapTxdName) {
        if (m_pRemapTexture)
            m_pRemapTexture = nullptr;
        m_remapTxdName = m_newRemapTxdName;
        m_newRemapTxdName = nullptr;
        m_pRemapTexture = RwTextureRead(m_remapTxdName, nullptr);
        if (!m_nVehicleFlags.bDontSetColourWhenRemapping)
            m_colour1 = 1;
    } else {
        m_nVehicleFlags.bDontSetColourWhenRemapping = false;
    }
    mi->SetVehicleColour(m_colour1, m_colour2, m_colour3,
                         m_colour4);
    CVehicleModelInfo::SetupLightFlags(this);
    CVehicleModelInfo::ms_pRemapTexture = m_pRemapTexture;
    CVehicleModelInfo::SetEditableMaterials(
        reinterpret_cast<RpClump*>(m_pRwObject));
}

// 0x6A5F30
void CVehicle::ResetAfterRender() {
    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(2));
    CVehicleModelInfo::ResetEditableMaterials(
        reinterpret_cast<RpClump*>(m_pRwObject));
    if (m_baseVehicleType == 0)
        CAutomobileRender::CustomCarPlate_AfterRenderingStop(
            this, VehicleModelInfoOf(this));
}

// 0x6A5F88. Mobile-only carLodLerp from the LOD setting
// (settings[4]): 1/2/3 -> (dist-5)/5, (dist-10)/20,
// (dist-20)/30 (constants TERAMATI); 0 -> 0; >3 untouched.
void CVehicle::Render() {
    if (CMirrors::TypeOfMirror == 3)
        return;
    CVehicleModelInfo* mi = VehicleModelInfoOf(this);
    if (g_fx.GetFxQuality() >= 1)
        CarFXRemapDirt(
            mi, static_cast<uint32>(nBodyDirtLevel) & 0xF);
    int32 setting = MobileSettings::settings[4];
    if (setting == 0) {
        carLodLerp = 0.0f;
    } else if (static_cast<uint32>(setting - 1) <= 2) {
        static const float kOffset[3] = {-5.0f, -10.0f, -20.0f};
        static const float kScale[3] = {5.0f, 20.0f, 30.0f};
        CVector camPos = At<CVector>(
            At<void*>(&TheCamera, 0x18)
                ? static_cast<char*>(At<void*>(&TheCamera, 0x18)) +
                      0x30
                : static_cast<char*>(static_cast<void*>(
                          &TheCamera)) +
                      0x8,
            0);
        CVector pos = GetPosition();
        float dist = std::sqrt(
            (camPos.x - pos.x) * (camPos.x - pos.x) +
            (camPos.y - pos.y) * (camPos.y - pos.y) +
            (camPos.z - pos.z) * (camPos.z - pos.z));
        carLodLerp = (dist + kOffset[setting - 1]) /
                     kScale[setting - 1];
    }
    CEntity::Render();
}

// 0x4F5C0C
bool CVehicle::SetupLighting() {
    ActivateDirectional();
    CarFXSetFxEnvMapLightMult(1.0f);
    if (m_nPhysicalFlags.bRenderScorched) {
        WorldReplaceNormalLightsWithScorched(g_sceneWorld, 0.18f);
        return false;
    }
    CVector pos = GetPosition();
    m_lightingFromPointLights = 0.0f;
    float lighting = CPointLights::GenerateLightsAffectingObject(
        &pos, &m_lightingFromPointLights, this);
    float col = GetLightingFromCol(true);
    float mult = lighting * (0.05f + col * 0.95f);
    CarFXSetFxEnvMapLightMult(mult);
    SetLightColoursForPedsCarsAndObjects(mult);
    return true;
}

// 0x4F5CE4 (argument unused in this build, TERAMATI)
void CVehicle::RemoveLighting(bool) {
    if (!m_nPhysicalFlags.bRenderScorched)
        CPointLights::RemoveLightsAffectingObject();
    SetAmbientColours();
    DeActivateDirectional();
}

// ---- collision/model externals ----
class CCustomCarPlateMgr {
public:
    static RwTexture* CreatePlateTexture(char* text, uint8 type); // 0x6C8B14
};

// 0x6A60B0. Mobile logic read from disassembly; field names
// for other classes are INFERENSI, offsets TERAMATI.
void CVehicle::SpecialEntityPreCollisionStuff(
    CPhysical* colPhysical, bool bIgnoreStuckCheck,
    bool& bCollisionDisabled, bool& bCollidedEntityCollisionIgnored,
    bool& bCollidedEntityUnableToMove,
    bool& bThisOrCollidedEntityStuck) {
    auto typeOf = [](const CPhysical* p) {
        return At<uint8>(p, 0x5A) & 7;
    };
    auto stuck = [](const CPhysical* p) {
        return (At<uint8>(p, 0x28) & 0x10) != 0;
    };
    if (typeOf(colPhysical) == 3 && // ped knocked off bike
        (At<uint64>(colPhysical, 0x584) >> 63) &&
        At<CVehicle*>(colPhysical, 0x708) == this) {
        bCollisionDisabled = true;
        return;
    }
    if (m_nPhysicalFlags.bFlyer && GetStatus() != 0 &&
        colPhysical->DoesNotCollideWithFlyers()) {
        bCollisionDisabled = true;
        return;
    }
    if (m_pNOCollisionVehicle == colPhysical ||
        colPhysical->m_pNOCollisionVehicle == this) {
        bCollidedEntityCollisionIgnored = true;
        m_nPhysicalFlags.bSkipLineCol = true;
        return;
    }
    if (m_pAttachToEntity == colPhysical) {
        bCollidedEntityCollisionIgnored = true;
        return;
    }
    if (colPhysical->m_pAttachToEntity == this) {
        bCollisionDisabled = true;
        m_nPhysicalFlags.bSkipLineCol = true;
        return;
    }
    if (m_nPhysicalFlags.bInfiniteMass &&
        colPhysical->m_nPhysicalFlags.bInfiniteMass) {
        bCollisionDisabled = true;
        return;
    }
    if (stuck(this) && typeOf(colPhysical) == 2 &&
        (At<uint32>(colPhysical, 0x64) & 0xC) == 0x4) {
        bCollidedEntityCollisionIgnored = true;
        m_nPhysicalFlags.bSkipLineCol = true;
        return;
    }
    if (At<uint8>(colPhysical, 0x64) & 0xE0) { // immovable
        if (bIgnoreStuckCheck)
            bCollidedEntityCollisionIgnored = true;
        else if (stuck(this) || stuck(colPhysical))
            bThisOrCollidedEntityStuck = true;
        return;
    }
    if (typeOf(colPhysical) == 4) { // object
        uint32 objFlags = At<uint32>(colPhysical, 0x1A4);
        if ((objFlags & 0x100) &&
            At<float>(At<void*>(colPhysical, 0x18), 0x28) < 0.66f) {
            bCollisionDisabled = true; // fallen lamp post
            colPhysical->m_pNOCollisionVehicle = this;
        } else if (static_cast<uint16>(colPhysical->m_nModelIndex) -
                       0x176 <=
                   7) { // temp collision models
            bCollisionDisabled = true;
        } else if (At<uint8>(colPhysical, 0x1A0) == 3 ||
                   (objFlags & 0x40) ||
                   !(At<uint32>(colPhysical, 0x28) & 0x40004)) {
            if (m_nModelIndex == 0x196 || m_nModelIndex == 0x212 ||
                m_nModelIndex == 0x1E6) { // construction vehicles
                if (stuck(this) || stuck(colPhysical))
                    bThisOrCollidedEntityStuck = true;
            } else if (At<uint8>(colPhysical, 0x1A8) <= 0x13 &&
                       m_baseVehicleType != 9) {
                CColModel& cm = colPhysical->GetColModel();
                if (cm.m_boxBound.m_vecMax.x < 1.0f &&
                    cm.m_boxBound.m_vecMax.y < 1.0f &&
                    cm.m_boxBound.m_vecMax.z < 1.0f) {
                    CVector size = Sub(cm.m_boxBound.m_vecMax,
                                       cm.m_boxBound.m_vecMin);
                    CVector transformed =
                        *colPhysical->m_pMat * size;
                    if (GetPosition().z > transformed.z) {
                        bCollidedEntityCollisionIgnored = true;
                    } else {
                        CMatrix tempMat;
                        Invert(*m_pMat, tempMat);
                        if ((tempMat * transformed).z < 0.0f)
                            bCollidedEntityCollisionIgnored = true;
                    }
                }
            }
        }
        if (!bCollidedEntityCollisionIgnored &&
            !bCollisionDisabled && !bThisOrCollidedEntityStuck &&
            stuck(colPhysical))
            bCollidedEntityUnableToMove = true;
        return;
    }
    int32 colModel = colPhysical->m_nModelIndex;
    if (colModel == 0x1B9 || colModel == 0x234 ||
        colModel == 0x252) { // RC vehicles
        bCollidedEntityCollisionIgnored = true;
        m_nPhysicalFlags.bSkipLineCol = true;
        return;
    }
    if ((m_nModelIndex == 0x1B9 || m_nModelIndex == 0x252 ||
         m_nModelIndex == 0x234) &&
        (typeOf(colPhysical) & 6) == 2) {
        bCollidedEntityCollisionIgnored = true;
        m_nPhysicalFlags.bSkipLineCol = true;
        return;
    }
    if (colPhysical == m_pTowingVehicle ||
        colPhysical == m_pVehicleBeingTowed) {
        bThisOrCollidedEntityStuck = true;
        m_nPhysicalFlags.bSkipLineCol = true;
        return;
    }
    if (stuck(colPhysical))
        bCollidedEntityUnableToMove = true;
}

// 0x6A6444
uint8 CVehicle::SpecialEntityCalcCollisionSteps(
    bool& bProcessCollisionBeforeSettingTimeStep, bool& unk2) {
    if (m_nPhysicalFlags.bInfiniteMass)
        return 1;
    float timeStep = CTimer::ms_fTimeStep;
    float moveSq = Dot(m_vecMoveSpeed, m_vecMoveSpeed) *
                   timeStep * timeStep;
    if (moveSq < 0.16f)
        return 1;
    float fMove = std::sqrt(moveSq);
    float divisor;
    if (At<uint8>(this, 0x5A) <= 7) // TreatAsPlayerForCollisions
        divisor = m_baseVehicleType == 9 ? 0.15f : 0.2f;
    else
        divisor = moveSq > 0.32f ? 0.3f : 0.4f;
    uint8 steps = static_cast<uint8>(std::ceil(fMove / divisor));
    CColModel& cm = GetColModel();
    CVector size = Sub(cm.m_boxBound.m_vecMax, cm.m_boxBound.m_vecMin);
    float longest = std::fabs(Dot(m_vecMoveSpeed, At<CVector>(m_pMat, 0x10)) *
                              timeStep / size.y);
    longest = std::max(
        longest, std::fabs(Dot(m_vecMoveSpeed, At<CVector>(m_pMat, 0x0)) *
                           timeStep / size.x));
    longest = std::max(
        longest, std::fabs(Dot(m_vecMoveSpeed, At<CVector>(m_pMat, 0x20)) *
                           timeStep / size.z));
    if (m_baseVehicleType == 9)
        longest *= 1.5f;
    if (longest < 1.0f)
        bProcessCollisionBeforeSettingTimeStep = true;
    else if (longest < 2.0f)
        unk2 = true;
    return steps;
}

// 0x6A65DC. Handling class nibble at pHandling+0xCF.
eVehicleAppearance CVehicle::GetVehicleAppearance() const {
    // TERAMATI 0x6A65DC jump table @0x7623E8: handling nibble
    // 0->CAR(1), 1->BIKE(2), 2->HELI(3), 4->PLANE(5), 8->BOAT(4),
    // 3/5/6/7 and >8 -> UNKNOWN(0).
    switch (At<uint8>(pHandling, 0xCF) & 0xF) {
    case 0: return APR_CAR;
    case 1: return APR_BIKE;
    case 2: return APR_HELI;
    case 4: return APR_PLANE;
    case 8: return APR_BOAT;
    default: return APR_UNKNOWN;
    }
}

// 0x6A6778
bool CVehicle::CustomCarPlate_TextureCreate(
    CVehicleModelInfo* modelInfo) {
    pCustomPlateTexture = nullptr;
    if (!At<void*>(modelInfo, 0x50)) // plate material
        return false;
    if (char* text = modelInfo->GetCustomCarPlateText()) {
        pCustomPlateTexture = CCustomCarPlateMgr::CreatePlateTexture(
            text, static_cast<uint8>(At<int8>(modelInfo, 0x61)));
        modelInfo->SetCustomCarPlateText(nullptr);
        At<uint8>(modelInfo, 0x61) = 0xFF;
    } else {
        RwTexture* texture =
            At<RwTexture*>(At<void*>(modelInfo, 0x50), 0);
        At<int32>(texture, 0x64) += 1; // ref count
        pCustomPlateTexture = texture;
    }
    return true;
}

// 0x6A6630
void CVehicle::SetModelIndex(uint32 index) {
    CEntity::SetModelIndex(index);
    CVehicleModelInfo* mi = reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[index]);
    CustomCarPlate_TextureCreate(mi);
    m_comp1 = CVehicleModelInfo::ms_compsUsed[0];
    m_comp2 = CVehicleModelInfo::ms_compsUsed[1];
    m_nMaxPassengers = static_cast<uint8>(
        CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(
            static_cast<int32>(index)));
    bool weaponVehicle =
        m_nModelIndex == 441 || m_nModelIndex == 456 ||
        m_nModelIndex == 457 || m_nModelIndex == 489 ||
        m_nModelIndex == 564;
    At<uint64>(this, 0x568) =
        weaponVehicle ? At<uint64>(this, 0x568) | (1ULL << 39)
                      : At<uint64>(this, 0x568) & ~(1ULL << 39);
    switch (m_nModelIndex) {
    case 0x201: case 0x1DC: m_SelectedWeapon = 1; break;
    case 0x1FF: m_SelectedWeapon = 2; break;
    case 0x208: case 0x240: m_SelectedWeapon = 3; break;
    default: break;
    }
}

// 0x6A67F8. Ped +0x548 == 2 or state +0x54C not in
// {0x32, 0x37} blocks deletion (offsets TERAMATI).
bool CVehicle::CanBeDeleted() const {
    if (m_nNumGettingIn || m_nGettingOutFlags)
        return false;
    auto pedBlocks = [](const CPed* ped) {
        return ped && (At<uint8>(ped, 0x548) == 2 ||
                       (At<int32>(ped, 0x54C) != 0x37 &&
                        At<int32>(ped, 0x54C) != 0x32));
    };
    if (pedBlocks(pDriver))
        return false;
    for (int32 i = 0; i < 8; ++i)
        if (pedBlocks(pPassengers[i]))
            return false;
    return VehicleCreatedBy != 2 && VehicleCreatedBy != 4;
}

// ---- wheel physics ----
extern float WS_ALREADY_SPINNING_LOSS;
extern float WS_TRAC_FRAC_LIMIT;
extern float fBurstSpeedMax;
extern float fBurstTyreMod;
extern float fBurstBikeSpeedMax;
extern float fBurstBikeTyreMod;
extern float fTweakBikeWheelTurnForce;
extern char mod_HandlingManager[]; // +4 fWheelFriction

// CPhysical::GetMass is inlined in this build (no symbol):
// 1 / (1/m_fMass + |point x dir|^2 / m_fTurnMass) TERAMATI.
static float PhysicalGetMass(CPhysical* self, CVector point,
                             CVector dir) {
    CVector cross = CrossProduct(point, dir);
    return 1.0f / (1.0f / self->m_fMass +
                   Dot(cross, cross) / At<float>(self, 0xB4));
}
static float WheelFriction() {
    return At<float>(mod_HandlingManager, 4);
}
static float BurstRandom(float mod) {
    // rand() based, as in this build (TERAMATI call).
    return (static_cast<float>(std::rand()) /
                static_cast<float>(RAND_MAX) * 2.0f -
            1.0f) *
           mod;
}

// 0x68A7A8: base implementation returns zero.
CVector CVehicle::AddMovingCollisionSpeed(CVector&) {
    return CVector(0.0f, 0.0f, 0.0f);
}

// 0x68F238
float CVehicle::GetHeightAboveRoad() const {
    void* colModel = At<void*>(
        CModelInfo::ms_modelInfoPtrs[m_nModelIndex], 0x30);
    return -At<float>(colModel, 0x8); // bbox min z
}

// 0x6A6994. TERAMATI: fmadd builds forward.x*right.x +
// forward.y*right.y, then fnmadd right.z,forward.z,that
// with FNMADD = -(Sa + Sn*Sm) negates the WHOLE dot
// product (r6: orig -15.90625 = -7.953125/0.5, rev 3.65625
// under the old z-only subtraction reading).
float CVehicle::ProcessWheelRotation(tWheelState state,
                                     const CVector& forward,
                                     const CVector& right,
                                     float radius) {
    if (state == WS_SPINNING)
        return -1.1f;
    if (state == WS_LOCKED)
        return 0.0f;
    return -(forward.x * right.x + forward.y * right.y +
             forward.z * right.z) /
           radius;
}

// 0x6A75B4
uint32 CVehicle::FindTyreNearestPoint(float x, float y) {
    CVector pos = GetPosition();
    float dx = x - pos.x, dy = y - pos.y;
    CVector fwd = At<CVector>(m_pMat, 0x10);
    float localY = dx * fwd.x + dy * fwd.y;
    if (m_baseVehicleType == 9)
        return localY > 0.0f ? 0 : 2;
    CVector right = At<CVector>(m_pMat, 0x0);
    float localX = dx * right.x + dy * right.y;
    if (localY > 0.0f)
        return localX > 0.0f ? 1 : 0;
    return localX > 0.0f ? 3 : 2;
}

// 0x6A69DC. bBraking/bDriving/bAlreadySkidding are
// function-local statics in this build (TERAMATI _ZZ
// symbols) and persist across calls.
void CVehicle::ProcessWheel(CVector& forward, CVector& right,
                            CVector& speed, CVector& offset,
                            int32 contactWheels, float driveAccel,
                            float driveDecel, float adhesiveLimit,
                            char wheelNum, float*,
                            tWheelState* wheelState,
                            uint16 wheelDamage) {
    static bool bBraking = false;
    static bool bDriving = false;
    static bool bAlreadySkidding = true;
    float fwd = 0.0f, rgt = 0.0f;
    float contactFwd = Dot(forward, speed);
    float contactRight = Dot(right, speed);
    bBraking = driveDecel != 0.0f;
    bDriving = !bBraking && driveAccel != 0.0f;
    float adhesion = adhesiveLimit * CTimer::ms_fTimeStep;
    if (*wheelState != WS_ROLLING) {
        bAlreadySkidding = true;
        adhesion *= pHandling->fTractionLoss;
        if (*wheelState == WS_SPINNING &&
            (GetStatus() == 0 || GetStatus() == 7))
            adhesion *= 1.0f - std::fabs(m_fGasPedal) *
                                   WS_ALREADY_SPINNING_LOSS;
    }
    *wheelState = WS_ROLLING;
    if (contactRight != 0.0f) {
        rgt = -(contactRight / static_cast<float>(contactWheels));
        if (wheelDamage == 2) // burst
            rgt += std::min(contactFwd, fBurstSpeedMax) *
                   BurstRandom(fBurstTyreMod);
    }
    if (bDriving) {
        fwd = driveAccel;
        rgt = std::max(-adhesion, std::min(adhesion, rgt));
    } else if (contactFwd != 0.0f) {
        fwd = -(contactFwd / static_cast<float>(contactWheels));
        if (!bBraking && m_fGasPedal < 0.01f) {
            if (m_baseVehicleType == 9) {
                driveDecel = WheelFriction() * 0.6f /
                             (pHandling->fMass + 200.0f);
            } else if (m_vehicleType == 4) {
                driveDecel = 0.0f;
            } else {
                driveDecel = WheelFriction() / pHandling->fMass;
                if (pHandling->fMass < 500.0f)
                    driveDecel *= 0.1f;
                else if (m_nModelIndex == 441)
                    driveDecel *= 0.2f;
            }
        }
        if (driveDecel > adhesion) {
            if (std::fabs(contactFwd) > 0.005f)
                *wheelState = WS_LOCKED;
        } else {
            fwd = std::max(-driveDecel, std::min(driveDecel, fwd));
        }
    }
    float slipSq = rgt * rgt + fwd * fwd;
    if (slipSq > adhesion * adhesion) {
        if (*wheelState != WS_LOCKED) {
            float limit = (contactFwd > 0.15f &&
                           (wheelNum == 0 || wheelNum == 1))
                              ? 2.0f * WS_TRAC_FRAC_LIMIT
                              : WS_TRAC_FRAC_LIMIT;
            *wheelState = (bDriving &&
                           limit * adhesion < std::fabs(fwd))
                              ? WS_SPINNING
                              : WS_SKIDDING;
        }
        float trLoss = 1.0f;
        if (!bAlreadySkidding && *wheelState == WS_SPINNING &&
            (GetStatus() == 0 || GetStatus() == 7))
            trLoss = pHandling->fTractionLoss *
                     (1.0f - std::fabs(m_fGasPedal) *
                                 WS_ALREADY_SPINNING_LOSS);
        trLoss *= adhesion / std::sqrt(slipSq);
        fwd *= trLoss;
        rgt *= trLoss;
    }
    if (fwd != 0.0f || rgt != 0.0f) {
        CVector moveVec = AddV(Scale(forward, fwd), Scale(right, rgt));
        CVector turnVec = moveVec;
        bool separate = pHandling->fSuspensionAntiDive > 0.0f &&
                        (bBraking || bDriving);
        if (separate)
            turnVec = Sub(turnVec,
                          Scale(forward,
                                (bBraking ? 1.0f : 0.5f) *
                                    pHandling->fSuspensionAntiDive *
                                    fwd));
        float mag = moveVec.NormaliseAndMag();
        float turnMag = separate ? turnVec.NormaliseAndMag() : mag;
        if (!separate)
            turnVec = moveVec;
        ApplyMoveForce(Scale(moveVec, m_fMass * mag));
        ApplyTurnForce(Scale(turnVec, PhysicalGetMass(this, offset, turnVec) *
                                          turnMag),
                       offset);
    }
}

// 0x6A6FA4 (same static-local quirk as ProcessWheel)
void CVehicle::ProcessBikeWheel(
    CVector& forward, CVector& right, CVector& speed,
    CVector& offset, int32 contactWheels, float driveAccel,
    float driveDecel, float adhesiveLimit, float leanAngle,
    char wheelNum, float*, tWheelState* wheelState,
    eBikeWheelSpecial special, uint16 wheelDamage) {
    static bool bBraking = false;
    static bool bDriving = false;
    static bool bAlreadySkidding = true;
    static bool bReversing = false;
    float fwd = 0.0f, rgt = 0.0f;
    float contactFwd = Dot(forward, speed);
    bBraking = driveDecel != 0.0f;
    bDriving = !bBraking && driveAccel != 0.0f;
    bReversing = !bBraking && driveAccel < 0.0f;
    if (*wheelState != WS_ROLLING)
        bAlreadySkidding = true;
    *wheelState = WS_ROLLING;
    float adhesion = adhesiveLimit * CTimer::ms_fTimeStep;
    if (bAlreadySkidding)
        adhesion *= pHandling->fTractionLoss;
    if (special != BIKE_WHEEL_F_SLIP && special != BIKE_WHEEL_R_SLIP) {
        float contactRight = Dot(right, speed);
        if (contactRight != 0.0f) {
            rgt = -(contactRight /
                    static_cast<float>(contactWheels));
            if (wheelDamage == 2)
                rgt += std::min(contactFwd, fBurstBikeSpeedMax) *
                       BurstRandom(fBurstBikeTyreMod);
        }
    }
    if (bDriving) {
        fwd = driveAccel;
        rgt = std::max(-adhesion, std::min(adhesion, rgt));
    } else if (contactFwd != 0.0f) {
        fwd = -(contactFwd / static_cast<float>(contactWheels));
        if (!bBraking && m_fGasPedal < 0.01f) {
            if (m_vehicleType == 10) { // BMX (INFERENSI)
                if (fwd > -0.05f && fwd < 0.05f)
                    driveDecel = 0.5f * WheelFriction() /
                                 (pHandling->fMass + 200.0f);
            } else if (m_baseVehicleType == 9) {
                driveDecel = 0.6f * WheelFriction() /
                             (pHandling->fMass + 200.0f);
            } else {
                driveDecel = WheelFriction() / pHandling->fMass;
                if (pHandling->fMass < 500.0f ||
                    m_nModelIndex == 441)
                    driveDecel *= 0.2f;
            }
        }
        if (driveDecel > adhesion) {
            if (std::fabs(contactFwd) > 0.005f)
                *wheelState = WS_LOCKED;
        } else {
            fwd = std::max(-driveDecel, std::min(driveDecel, fwd));
        }
    }
    float slipSq = rgt * rgt + fwd * fwd;
    float adhesionSq = adhesion * adhesion;
    if (slipSq <= adhesionSq) {
        if (leanAngle < 1.0f) {
            float destab = leanAngle;
            if (!bAlreadySkidding)
                destab *= pHandling->fTractionLoss;
            if (adhesionSq * destab * destab < slipSq)
                rgt *= adhesion * destab / std::sqrt(slipSq);
        }
    } else {
        if (*wheelState != WS_LOCKED)
            *wheelState = (bDriving && contactFwd < 0.1f)
                              ? WS_SPINNING
                              : WS_SKIDDING;
        float trLoss = adhesion *
                       (bAlreadySkidding
                            ? 1.0f
                            : pHandling->fTractionLoss) /
                       std::sqrt(slipSq);
        fwd *= trLoss;
        rgt *= trLoss;
        if (leanAngle < 1.0f)
            rgt *= leanAngle;
    }
    if (fwd != 0.0f || rgt != 0.0f) {
        CVector moveVec = AddV(Scale(right, rgt), Scale(forward, fwd));
        float mag = moveVec.NormaliseAndMag();
        CVector turnImpulse =
            Scale(moveVec, PhysicalGetMass(this, offset, moveVec) * mag);
        CVector rightVec = At<CVector>(m_pMat, 0x0);
        CVector fwdVec = At<CVector>(m_pMat, 0x10);
        CVector impulseRight = Scale(rightVec, Dot(turnImpulse, rightVec));
        ApplyMoveForce(Scale(moveVec, m_fMass * mag));
        if (wheelNum != 2 || (!bBraking && !bReversing))
            ApplyTurnForce(
                Scale(Sub(turnImpulse, impulseRight),
                      fTweakBikeWheelTurnForce),
                Sub(offset, Scale(rightVec, Dot(offset, rightVec))));
        ApplyTurnForce(impulseRight,
                       Scale(fwdVec, Dot(offset, fwdVec)));
    }
}

// ---- damage ----
void PlayerPedSetWantedLevelNoDrop(CPed* ped, int32 level)
    asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");
class CTheScripts {
public:
    static void* pActiveScripts; // name at +0x10 (TERAMATI)
};
class CStats {
public:
    static float GetPercentageProgress();
    static void IncrementStat(uint16 stat, float value); // 0x4FAED0
    static void SetStatValue(uint16 stat, float value);
    static float GetStatValue(uint16 stat);
};
enum eCrimeType : int32;
class CCrime {
public:
    static void ReportCrime(eCrimeType crime, CEntity* entity,
                            CPed* ped); // 0x4C9E00
};
class IKChainManager_c {
public:
    void LookAt(char* name, CPed* ped, CEntity* entity, int32 time,
                int32 bone, RwV3d* offset, uint8 useTorso, // 0x5D3884
                float speed, int32 blendTime, int32 priority,
                uint8 inVehicle);
};
extern IKChainManager_c g_ikChainMan;
class CEventVehicleDamage {
public:
    char pad[0x38];
    // Batch50: only the C2 ctor exists in either lib
    // (nm); the plain declaration emitted a C1 call into
    // a BSS stub (InflictDamage crash lane).
    CEventVehicleDamage(CVehicle* vehicle, CEntity* damager,
                        eWeaponType weapon)
        asm("_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity"
            "11eWeaponType");
    ~CEventVehicleDamage();
};

// 0x6A7644. Player vehicle only (m_info <= 7): script
// "strap3" quarters damage; progress scaling 0.42/0.9
// (constants TERAMATI).
void CVehicle::ReduceVehicleDamage(float& damage) {
    if (At<uint8>(this, 0x5A) > 7)
        return;
    if (CTheScripts::pActiveScripts &&
        std::strcmp(At<char*>(CTheScripts::pActiveScripts, 0x10),
                    "strap3") == 0)
        damage *= 0.25f;
    damage *= CStats::GetPercentageProgress() < 100.0f ? 0.42f
                                                        : 0.9f;
}

// 0x6A76CC. Model list TERAMATI from bit masks.
bool CVehicle::CanUseCameraHeightSetting() {
    if (m_vehicleType != 0)
        return false;
    if (At<uint8>(this, 0x569) & 7) // flags bits 8..10
        return false;
    switch (m_nModelIndex) {
    case 407: case 408: case 416: case 423: case 427:
    case 431: case 432: case 437: case 455: case 490:
    case 514: case 515: case 524: case 544: case 601:
    case 583:
        return false;
    default:
        return true;
    }
}

// 0x6A7754
bool CVehicle::CanVehicleBeDamaged(CEntity* damager,
                                   eWeaponType weapon,
                                   uint8* out) {
    if (!m_nVehicleFlags.bCanBeDamaged)
        return false;
    if (At<uint8>(this, 0x5A) >= 8 &&
        (At<uint8>(this, 0x66) & 0x40) && // bInvulnerable
        damager != FindPlayerPed(-1) &&
        damager != FindPlayerVehicle(-1, false))
        return false;
    CPed* player = FindPlayerPed(-1);
    if (player && damager == player &&
        At<CEntity*>(player, 0x150) == this)
        return false;
    *out = 0;
    if (!CanPhysicalBeDamaged(weapon, out))
        return false;
    return !*out || At<uint8>(this, 0x5A) > 7 ||
           m_nHealth >= 250.0f;
}

// 0x6A7ED8
void CVehicle::ProcessDelayedExplosion() {
    if (!DelayedExplosion)
        return;
    int32 period = static_cast<int32>(CTimer::ms_fTimeStep *
                                      16.666666f);
    DelayedExplosion = static_cast<uint16>(
        std::max<int32>(DelayedExplosion - period, 0));
    if (!DelayedExplosion)
        BlowUpCar(pDelayedExplosionInflictor, 0);
}

// 0x6A7848. Logic follows PC; mobile calls/fields spot
// checked (rand() instead of CGeneral, TERAMATI).
void CVehicle::InflictDamage(CEntity* damager, eWeaponType weapon,
                             float intensity, CVector coords) {
    uint8 damageable = 0;
    if (!CanVehicleBeDamaged(damager, weapon, &damageable))
        return;
    if (At<uint8>(this, 0x5A) <= 7 &&
        CStats::GetPercentageProgress() >= 100.0f)
        intensity *= 0.5f;
    if (intensity > 10.0f &&
        (damager == FindPlayerPed(-1) ||
         damager == FindPlayerVehicle(-1, false)) &&
        GetStatus() != 5) { // not wrecked (INFERENSI)
        CStats::IncrementStat(0x1A, // property damaged (INFERENSI)
                              5.0f + static_cast<float>(
                                         std::rand() % 21));
    }
    if (damager && (At<uint8>(damager, 0x5A) & 7) == 3 &&
        !reinterpret_cast<CPed*>(damager)->IsPlayer() &&
        (m_baseVehicleType == 0 || m_baseVehicleType == 9)) {
        CPed* ped = reinterpret_cast<CPed*>(damager);
        CVehicle* pedVehicle = At<CVehicle*>(ped, 0x708);
        bool pedOnBike = pedVehicle &&
                         pedVehicle->m_baseVehicleType == 9;
        auto burstWithChance = [&](int32 baseChance) {
            int32 chance = pedOnBike ? std::min(1, baseChance)
                                     : baseChance;
            if (chance > 0 && !m_nVehicleFlags.bTyresDontBurst &&
                (std::rand() & 0x7F) < chance &&
                (m_baseVehicleType == 9 ||
                 GetVehicleAppearance() == APR_CAR))
                BurstTyre(static_cast<uint8>(
                              FindTyreNearestPoint(coords.x,
                                                   coords.y)),
                          m_baseVehicleType != 9);
        };
        if (pedOnBike ||
            !(m_nModelIndex == 523 && pDriver &&
              At<uint8>(pDriver, 0x548) == 2)) {
            switch (weapon) {
            case 22: case 23: case 25: case 28: case 29:
            case 32: case 52:
                burstWithChance(5);
                break;
            case 24:
                burstWithChance(64);
                break;
            case 30: case 31:
                burstWithChance(10);
                break;
            default:
                break;
            }
        }
    }
    if (damageable && m_nVehicleFlags.bPetrolTankIsWeakPoint &&
        damager && (At<uint8>(damager, 0x5A) & 7) == 3 &&
        reinterpret_cast<CPed*>(damager)->IsPlayer()) {
        CVector gasCap = At<CVector>(
            VehicleModelInfoOf(this), 0x6C0); // dummy (INFERENSI)
        if (gasCap.x != 0.0f || gasCap.y != 0.0f ||
            gasCap.z != 0.0f) {
            CVector world = *m_pMat * gasCap;
            if (Dot(Sub(coords, world), Sub(coords, world)) <
                0.25f * 0.25f)
                intensity = std::min(m_nHealth, 1100.0f);
        }
    }
    if ((m_vehicleType == 3 || m_vehicleType == 4) &&
        !m_nVehicleFlags.bIsRCVehicle) {
        switch (weapon) {
        case 51: case 16: case 19: case 20:
            break;
        default:
            intensity *= 0.4f;
            break;
        }
    }
    if (m_nHealth > 0.0f) {
        LastDamagedWeaponType = weapon;
        if (damager) {
            pLastDamageEntity = damager;
            damager->RegisterReference(&pLastDamageEntity);
        }
        if (m_nHealth <= intensity) {
            m_nHealth = 0.0f;
            if (damager == FindPlayerPed(-1)) {
                int32 crime = m_vehicleType == 3 ? 0x12
                              : m_vehicleType == 4 ? 0x13
                                                   : 0x11;
                CCrime::ReportCrime(
                    static_cast<eCrimeType>(crime), this,
                    reinterpret_cast<CPed*>(damager));
            }
            if (weapon == 51) { // explosion
                DelayedExplosion = static_cast<uint16>(
                    (std::rand() & 0x7FF) + 1000);
                pDelayedExplosionInflictor = damager;
                if (damager)
                    damager->RegisterReference(
                        &pDelayedExplosionInflictor);
            } else {
                BlowUpCar(damager, 0);
            }
        } else {
            float healthBefore = m_nHealth;
            m_nHealth -= intensity;
            uint8 status = GetStatus();
            if ((status == 0 || status == 1 || status == 2) &&
                damager && (At<uint8>(damager, 0x5A) & 7) == 3) {
                auto respond = [&](CPed* ped) {
                    if (!ped)
                        return;
                    CEventVehicleDamage event(this, damager,
                                              weapon);
                    At<CEventGroup*>(ped, 0x5C0)
                        ->Add(reinterpret_cast<CEvent&>(event),
                              false);
                };
                respond(pDriver);
                for (int32 i = 0; i < m_nMaxPassengers; ++i)
                    respond(pPassengers[i]);
            }
            if (m_baseVehicleType == 0 && healthBefore >= 250.0f &&
                m_nHealth < 250.0f) {
                CDamageManager* damage =
                    reinterpret_cast<CDamageManager*>(
                        reinterpret_cast<char*>(this) + 0x8A0);
                damage->SetEngineStatus(225);
                At<CEntity*>(this, 0xA68) = damager;
                if (damager)
                    damager->RegisterReference(
                        &At<CEntity*>(this, 0xA68));
            }
        }
    }
    if (m_nVehicleFlags.bIsLawEnforcer &&
        damager == FindPlayerPed(-1))
        PlayerPedSetWantedLevelNoDrop(FindPlayerPed(-1), 1);
}

// 0x6B3F7C
void CVehicle::ReactToVehicleDamage(CPed* dmgCauser) {
    auto react = [&](CPed* ped, CEntity* lookAt) {
        g_ikChainMan.LookAt(
            const_cast<char*>("ReactToVhclDam"), ped, lookAt,
            2000 + std::rand() % 3001, 5, nullptr, 0, 0.25f, 500,
            3, 0);
    };
    if (pDriver)
        react(pDriver, (pPassengers[0] && (std::rand() & 1))
                           ? static_cast<CEntity*>(pPassengers[0])
                           : static_cast<CEntity*>(dmgCauser));
    if (pPassengers[0])
        react(pPassengers[0],
              (pDriver && (std::rand() & 1))
                  ? static_cast<CEntity*>(pDriver)
                  : static_cast<CEntity*>(dmgCauser));
}

// ---- driver/passengers ----
enum ePedType : int32;
class CPopulation {
public:
    static CPed* AddPedInCar(CVehicle* vehicle, bool driver,
                             int32 pedType, int32 seat, bool male,
                             bool criminal);
    static void RemovePed(CPed* ped);
    static CPed* AddPed(ePedType pedType, uint32 model,
                        const CVector& pos, bool a); // 0x5CEB40
};
class CGameLogic {
public:
    static bool IsCoopGameGoingOn();
};
class CEventVehicleDied {
public:
    char pad[0x38];
    CEventVehicleDied(CVehicle* vehicle);
    ~CEventVehicleDied();
};
bool PlayerPedWantsWeapon(CPed* ped, eWeaponType weapon, bool a)
    asm("_ZN10CPlayerPed23DoesPlayerWantNewWeaponE11eWeaponTypeb");
void PlayerInfoAddHealth(void* info, int32 amount)
    asm("_ZN11CPlayerInfo9AddHealthEi");
static void* PlayerInfo() {
    return &CWorld::Players[CWorld::PlayerInFocus];
}
static bool ModelLoaded(int32 model) {
    return CStreaming::ms_aInfoForModel[model].m_status == 1;
}
static void ApplyTurnForceToOccupant(CVehicle* vehicle, CPed* ped) {
    float mass = At<float>(ped, 0xB0);
    if (vehicle->m_vehicleType == 9) {
        CVector up = At<CVector>(vehicle->m_pMat, 0x20);
        CVector fwd = At<CVector>(vehicle->m_pMat, 0x10);
        vehicle->ApplyTurnForce(Scale(up, mass / -50.0f),
                                Scale(fwd, -0.1f));
    } else {
        CVector rel = Sub(ped->GetPosition(),
                          vehicle->GetPosition());
        vehicle->ApplyTurnForce(CVector(0.0f, 0.0f, mass / -5.0f),
                                CVector(rel.x, rel.y, 0.0f));
    }
}

// 0x6A7F28
bool CVehicle::AddPassenger(CPed* passenger) {
    ApplyTurnForceToOccupant(this, passenger);
    for (int32 i = 0; i < m_nMaxPassengers; ++i) {
        if (!pPassengers[i]) {
            pPassengers[i] = passenger;
            passenger->RegisterReference(
                reinterpret_cast<CEntity**>(&pPassengers[i]));
            ++m_nNumPassengers;
            return true;
        }
    }
    return false;
}

// 0x6A8020
bool CVehicle::AddPassenger(CPed* passenger, uint8 seat) {
    if (m_nVehicleFlags.bIsBus)
        return AddPassenger(passenger);
    if (seat >= m_nMaxPassengers || pPassengers[seat])
        return false;
    ApplyTurnForceToOccupant(this, passenger);
    pPassengers[seat] = passenger;
    passenger->RegisterReference(
        reinterpret_cast<CEntity**>(&pPassengers[seat]));
    ++m_nNumPassengers;
    return true;
}

// 0x6A813C
void CVehicle::RemovePassenger(CPed* passenger) {
    if (!passenger)
        return;
    int32 seats = m_baseVehicleType == 6 ? 8 : m_nMaxPassengers;
    for (int32 i = 0; i < seats; ++i) {
        if (pPassengers[i] == passenger) {
            passenger->CleanUpOldReference(
                reinterpret_cast<CEntity**>(&pPassengers[i]));
            pPassengers[i] = nullptr;
            --m_nNumPassengers;
            return;
        }
    }
}

// 0x6A8250. Freebies logic follows PC; model ids TERAMATI
// class of calls.
void CVehicle::SetDriver(CPed* driver) {
    if (pDriver)
        pDriver->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&pDriver));
    pDriver = driver;
    if (driver)
        driver->RegisterReference(
            reinterpret_cast<CEntity**>(&pDriver));
    if (m_nVehicleFlags.bFreebies && driver == FindPlayerPed(-1)) {
        m_nVehicleFlags.bFreebies = false;
        switch (m_nModelIndex) {
        case 416: // ambulance
            PlayerInfoAddHealth(PlayerInfo(), 20);
            break;
        case 420: case 438: // taxi/cabbie
            At<int32>(PlayerInfo(), 0xB8) += 12; // money
            break;
        case 427: // enforcer
            At<float>(driver, 0x548 + 0x14) =
                std::max(static_cast<float>(
                             At<int32>(PlayerInfo(), 0xBC)),
                         At<float>(driver, 0x548 + 0x14));
            break;
        case 457: // caddy
            if (!driver->IsPlayer() ||
                PlayerPedWantsWeapon(driver, static_cast<eWeaponType>(2), true))
                CStreaming::RequestModel(333, 2);
            break;
        case 588: // hotdog
            CStats::IncrementStat(0x18, 40.0f);
            break;
        case 596: case 597: case 598: case 599: // cop cars
            CStreaming::RequestModel(349, 2);
            m_nVehicleFlags.bFreebies = true;
            break;
        default:
            break;
        }
    }
    if (driver)
        ApplyTurnForceToOccupant(this, driver);
}

// 0x6A842C
void CVehicle::RemoveDriver(bool dontTurnEngineOff) {
    SetStatus(3); // abandoned (INFERENSI)
    if (!dontTurnEngineOff && (!pDriver || !pDriver->IsPlayer()))
        m_nVehicleFlags.bEngineOn = false;
    if (pDriver && pDriver == FindPlayerPed(-1)) {
        switch (m_nModelIndex) {
        case 457:
            if (ModelLoaded(333)) {
                if (PlayerPedWantsWeapon(pDriver, static_cast<eWeaponType>(2), true))
                    pDriver->GiveWeapon(static_cast<eWeaponType>(2), 1, true);
                CStreaming::SetModelIsDeletable(333);
            }
            break;
        case 596: case 597: case 598: case 599:
            if (ModelLoaded(349) && m_nVehicleFlags.bFreebies) {
                if (PlayerPedWantsWeapon(pDriver, static_cast<eWeaponType>(25), true))
                    pDriver->GiveWeapon(static_cast<eWeaponType>(25), 5, true);
                else
                    pDriver->GrantAmmo(static_cast<eWeaponType>(25), 5);
                m_nVehicleFlags.bFreebies = false;
                CStreaming::SetModelIsDeletable(349);
            }
            break;
        default:
            break;
        }
    }
    if (pDriver) {
        pDriver->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&pDriver));
        pDriver = nullptr;
    }
}

// 0x6A8578
CPed* CVehicle::SetUpDriver(int32 pedType, bool male,
                            bool criminal) {
    if (pDriver)
        return pDriver;
    if (VehicleCreatedBy == 1) { // random vehicle
        CPopulation::AddPedInCar(this, true, pedType, 0, male,
                                 criminal);
        return pDriver;
    }
    return nullptr;
}

// 0x6A85D4
CPed* CVehicle::SetupPassenger(int32 seat, int32 pedType,
                               bool male, bool criminal) {
    if (pPassengers[seat])
        return pPassengers[seat];
    if ((m_nModelIndex == 420 || m_nModelIndex == 438 ||
         m_nModelIndex == 409) &&
        seat == 0)
        return nullptr;
    CPed* added = CPopulation::AddPedInCar(this, false, pedType,
                                           seat, male, criminal);
    if (!added)
        return nullptr;
    int32 addedType = At<int32>(added, 0x598);
    bool checkModels;
    switch (addedType) {
    case 18: case 19: case 20: // medic/fireman/cop
        checkModels = false;
        break;
    case 21: // criminal
        checkModels = !(pedType >= 14 && pedType <= 23);
        break;
    default:
        checkModels = !(addedType >= 7 && addedType <= 16);
        break;
    }
    if (checkModels) {
        auto duplicate = [&](CPed* occupant) {
            return occupant && occupant != added &&
                   occupant->m_nModelIndex == added->m_nModelIndex;
        };
        bool dup = duplicate(pDriver);
        for (int32 i = 0; i < seat && !dup; ++i)
            dup = duplicate(pPassengers[i]);
        if (dup) {
            RemovePassenger(added);
            CPopulation::RemovePed(added);
            return nullptr;
        }
    }
    return added;
}

// 0x6A8740
bool CVehicle::IsPassenger(const CPed* ped) const {
    if (!ped)
        return false;
    for (int32 i = 0; i < 8; ++i)
        if (pPassengers[i] == ped)
            return true;
    return false;
}

// 0x6A87B8
bool CVehicle::IsPassenger(int32 modelIndex) const {
    for (int32 i = 0; i < 8; ++i)
        if (pPassengers[i] &&
            pPassengers[i]->m_nModelIndex == modelIndex)
            return true;
    return false;
}

// 0x6A8868
bool CVehicle::IsDriver(const CPed* ped) const {
    return ped && ped == pDriver;
}

// 0x6A8884
bool CVehicle::IsDriver(int32 modelIndex) const {
    return pDriver && pDriver->m_nModelIndex == modelIndex;
}

// 0x6A88A8
void CVehicle::KillPedsInVehicle() {
    auto kill = [&](CPed* occupant) {
        if (!occupant)
            return;
        if (!CGameLogic::IsCoopGameGoingOn())
            CDarkel::RegisterKillByPlayer(occupant, static_cast<eWeaponType>(51), false, 0);
        CEventVehicleDied event(this);
        At<CEventGroup*>(occupant, 0x5C0)
            ->Add(reinterpret_cast<CEvent&>(event), false);
    };
    kill(pDriver);
    for (int32 i = 0; i < m_nMaxPassengers; ++i)
        kill(pPassengers[i]);
}

// 0x6AE0AC
void CVehicle::UpdatePassengerList() {
    if (!m_nNumPassengers)
        return;
    for (int32 i = 0; i < 8; ++i)
        if (pPassengers[i])
            return;
    m_nNumPassengers = 0;
}

// 0x6AE0FC
CPed* CVehicle::PickRandomPassenger() {
    int32 start = std::rand() % 8;
    for (int32 i = 0; i < 8; ++i)
        if (CPed* ped = pPassengers[(start + i) % 8])
            return ped;
    return nullptr;
}

// 0x6B5D58
bool CVehicle::CanPedLeanOut(CPed* ped) const {
    switch (pHandling->AnimGroup) {
    case 3: // colt45 (INFERENSI values)
        return ped == pDriver || ped == pPassengers[0];
    case 4: case 5: case 6: case 7: case 8:
        return false;
    default:
        return m_vehicleType != 3 && m_vehicleType != 4 &&
               m_vehicleType != 6 && m_vehicleType != 5;
    }
}

// ---- queries/state ----
class CGarages {
public:
    static void TriggerMessage(char* text, int16 a, uint16 time,
                               int16 b); // 0x3D795C
};

// 0x6A8B3C (model list TERAMATI from bit masks)
bool CVehicle::UsesSiren() const {
    switch (m_nModelIndex) {
    case 407: case 416: case 419: case 423: case 427:
    case 430: case 433: case 490: case 523: case 527:
    case 596: case 597: case 598: case 599: case 601:
        return true;
    default:
        return false;
    }
}

// 0x6A8BB4 (model list TERAMATI from bit masks)
bool CVehicle::IsLawEnforcementVehicle() const {
    switch (m_nModelIndex) {
    case 427: case 430: case 432: case 433: case 490:
    case 523: case 528: case 596: case 597: case 598:
    case 599: case 601:
        return true;
    default:
        return false;
    }
}

// 0x6A8C1C
bool CVehicle::IsUpsideDown() const {
    return At<float>(m_pMat, 0x28) <= -0.9f;
}

// 0x6A8C38
bool CVehicle::IsOnItsSide() const {
    float rightZ = At<float>(m_pMat, 0x8);
    return rightZ >= 0.8f || rightZ <= -0.8f;
}

// 0x6A8C68
bool CVehicle::CanPedOpenLocks(const CPed* ped) const {
    switch (m_eDoorLockState) {
    case 2: case 4: case 5: case 7:
        return false;
    default:
        return !(ped->IsPlayer() && m_eDoorLockState == 3);
    }
}

// 0x6A8CC8
bool CVehicle::CanDoorsBeDamaged() const {
    return m_eDoorLockState == 0 || m_eDoorLockState == 1 ||
           m_eDoorLockState == 7;
}

// 0x6A8CF0
bool CVehicle::CanPedEnterCar() const {
    // Disasm 0x6A8CF0 (batch36): |upZ|<=0.1 (rebah) dan
    // tipe!=9 -> false langsung; selain itu cek kecepatan
    // turn+move <=0.04. Bukan return true langsung.
    float upZ = At<float>(m_pMat, 0x28);
    if (upZ >= -0.1f && upZ <= 0.1f && m_baseVehicleType != 9)
        return false;
    return Dot(m_vecTurnSpeed, m_vecTurnSpeed) <= 0.04f &&
           Dot(m_vecMoveSpeed, m_vecMoveSpeed) <= 0.04f;
}

// 0x6A8D78
bool CVehicle::CanPedStepOutCar(bool bIgnoreSpeedUpright) const {
    float upZ = At<float>(m_pMat, 0x28);
    float horSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                  m_vecMoveSpeed.y * m_vecMoveSpeed.y;
    float turnSq = Dot(m_vecTurnSpeed, m_vecTurnSpeed);
    if (std::fabs(upZ) <= 0.1f)
        return std::fabs(m_vecMoveSpeed.z) <= 0.05f &&
               horSq <= 0.0001f && turnSq <= 0.0004f;
    if (m_baseVehicleType == 5) // boat
        return true;
    if (bIgnoreSpeedUpright)
        // r18: base turnSq 0.01 orig=0 rev=1, _v turnSq
        // <=0.0001 orig=1 rev=0 -- comparison was inverted.
        return turnSq <= 0.0004f;
    return horSq <= 0.0001f &&
           std::fabs(m_vecMoveSpeed.z) <= 0.05f &&
           turnSq <= 0.0004f;
}

// 0x6A8EA4 (non-const in effect: damps speeds, PC quirk)
bool CVehicle::CanPedJumpOutCar(CPed* ped) const {
    float horSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                  m_vecMoveSpeed.y * m_vecMoveSpeed.y;
    if (m_baseVehicleType == 9) {
        if (!pPassengers[0] || ped == pPassengers[0])
            return horSq >= 0.07f;
        return false;
    }
    if (m_vehicleType != 4 && m_vehicleType != 3 &&
        (m_baseVehicleType != 0 ||
         At<float>(m_pMat, 0x28) >= 0.3f ||
         At<uint32>(this, 0x15C) <=
             CTimer::m_snTimeInMilliseconds - 1000))
        return horSq >= 0.1f && horSq <= 0.5f;
    if (horSq >= 0.1f)
        return true;
    if (CanPedStepOutCar(false))
        return false;
    const_cast<CVehicle*>(this)->m_vecTurnSpeed =
        Scale(m_vecTurnSpeed, 0.9f);
    float moveSq = Dot(m_vecMoveSpeed, m_vecMoveSpeed);
    float timeStep = CTimer::ms_fTimeStep;
    if (moveSq / 100.0f > timeStep * timeStep * 0.000064f) {
        const_cast<CVehicle*>(this)->m_vecMoveSpeed =
            Scale(m_vecMoveSpeed, 0.9f);
        return false;
    }
    float mult = timeStep / std::sqrt(moveSq) * 0.016f;
    const_cast<CVehicle*>(this)->m_vecMoveSpeed =
        Scale(m_vecMoveSpeed, std::max(0.0f, 1.0f - mult));
    return false;
}

// 0x6A90C0
void CVehicle::ProcessCarAlarm() {
    if (CarAlarmState == 0 || CarAlarmState == 0xFFFF)
        return;
    uint16 ts = static_cast<uint16>(CTimer::ms_fTimeStep * 16.666666f);
    if (CarAlarmState >= ts) {
        CarAlarmState = ts;
    } else {
        CarAlarmState = 0;
        m_cHorn = 0;
    }
}

// 0x6A911C
bool CVehicle::IsSphereTouchingVehicle(float x, float y, float z,
                                       float radius) {
    CColModel& cm = GetColModel();
    CVector local = Sub(CVector(x, y, z), GetPosition());
    CMatrix inv;
    Invert(*m_pMat, inv);
    CVector point = inv * CVector(x, y, z);
    (void)local;
    float dx = std::max(cm.m_boxBound.m_vecMin.x - point.x,
                        point.x - cm.m_boxBound.m_vecMax.x);
    float dy = std::max(cm.m_boxBound.m_vecMin.y - point.y,
                        point.y - cm.m_boxBound.m_vecMax.y);
    float dz = std::max(cm.m_boxBound.m_vecMin.z - point.z,
                        point.z - cm.m_boxBound.m_vecMax.z);
    dx = std::max(dx, 0.0f);
    dy = std::max(dy, 0.0f);
    dz = std::max(dz, 0.0f);
    return dx * dx + dy * dy + dz * dz <= radius * radius;
}

// 0x6A93C8
bool CVehicle::IsVehicleNormal() const {
    return pDriver && !m_nNumPassengers && GetStatus() != 5 &&
           At<int32>(VehicleModelInfoOf(this), 0x30) != 0;
}

// 0x6A9410
void CVehicle::ChangeLawEnforcerState(uint8 isEnforcer) {
    if (isEnforcer) {
        if (!m_nVehicleFlags.bIsLawEnforcer) {
            m_nVehicleFlags.bIsLawEnforcer = true;
            ++CCarCtrl::NumLawEnforcerCars;
        }
    } else if (m_nVehicleFlags.bIsLawEnforcer) {
        m_nVehicleFlags.bIsLawEnforcer = false;
        --CCarCtrl::NumLawEnforcerCars;
    }
}

// 0x6A9468
void CVehicle::ExtinguishCarFire() {
    if (GetStatus() != 5 && m_nHealth <= 300.0f)
        m_nHealth = 300.0f;
    if (m_pFire) {
        At<uint8>(m_pFire, 0x38) = 0; // script flag (INFERENSI)
        m_pFire->Extinguish();
        m_pFire = nullptr;
    }
    if (m_baseVehicleType == 0) {
        CDamageManager* damage = reinterpret_cast<CDamageManager*>(
            reinterpret_cast<char*>(this) + 0x8A0);
        if (damage->GetEngineStatus() >= 225)
            damage->SetEngineStatus(215);
        At<float>(this, 0xA60) = 0.0f; // burn timer (INFERENSI)
    }
}

// 0x6A94F8
void CVehicle::ActivateBomb() {
    switch (BombOnBoard) {
    case 1: // timed, not activated
        BombOnBoard = 2;
        DelayedExplosion = 7000;
        pDelayedExplosionInflictor = FindPlayerPed(-1);
        break;
    case 3: // ignition
        BombOnBoard = 4;
        break;
    default:
        return;
    }
    // 4th arg -1 INFERENSI (pola TagManager/Pickups).
    CGarages::TriggerMessage(const_cast<char*>("GA_12"), -1, 3000,
                            -1);
}

// 0x6A9598
void CVehicle::ActivateBombWhenEntered() {
    if (pDriver && !m_nVehicleFlags.bDriverLastFrame &&
        BombOnBoard == 4) {
        DelayedExplosion = 1000;
        pDelayedExplosionInflictor = pBombOwner;
        if (pDelayedExplosionInflictor)
            pDelayedExplosionInflictor->RegisterReference(
                &pDelayedExplosionInflictor);
    }
    m_nVehicleFlags.bDriverLastFrame = pDriver != nullptr;
}

// 0x6A9604
bool CVehicle::CarHasRoof() const {
    // TERAMATI 0x6A9604: handling byte +0xCD bit 3 (not +0xC7).
    return !(At<uint8>(pHandling, 0xCD) & 0x08) || !m_comp1 ||
           !m_comp2;
}

// 0x6A9630
float CVehicle::HeightAboveCeiling(float height,
                                   eFlightModel flightModel) {
    if (flightModel == FLIGHTMODEL_RCPLANE ||
        flightModel == FLIGHTMODEL_RCHELI) {
        if (height >= 500.0f) {
            if (height < 950.0f)
                return height - 500.0f;
            if (height >= 1500.0f)
                return height - 500.0f;
        }
        return -1.0f;
    }
    if (height < 800.0f)
        return -1.0f;
    return height - 800.0f;
}

// ---- flags/upgrades/winch ----
void CRopesRegisterRope(uint64 id, uint32 type, CVector pos,
                        bool a, uint8 segments, bool b,
                        CPhysical* entity, int32 time)
    asm("_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali");
typedef RpAtomic* (*AtomicCB)(RpAtomic*, void*);
typedef RwObject* (*ObjectCB)(RwObject*, void*);
typedef RwFrame* (*FrameCB)(RwFrame*, void*);
typedef RpMaterial* (*MaterialCB)(RpMaterial*, void*);
RpClump* RpClumpForAllAtomics(RpClump* clump, AtomicCB cb,
                              void* data);
RwFrame* RwFrameForAllChildren(RwFrame* frame, FrameCB cb,
                               void* data);
RpAtomic* RemoveUpgradeCB(RpAtomic* atomic, void* data);
RpAtomic* FindUpgradeCB(RpAtomic* atomic, void* data);
RwObject* RemoveObjectsCB(RwObject* object, void* data);
RwFrame* RemoveObjectsCB(RwFrame* frame, void* data);
RwObject* CopyObjectsCB(RwObject* object, void* data);
RwObject* FindReplacementUpgradeCB(RwObject* object, void* data);
int32 VisibilityGetModelInfoIndex(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins17GetModelInfoIndexEP8RpAtomic");
void VisibilitySetAtomicId(RpAtomic* atomic, int32 id)
    asm("_ZN18CVisibilityPlugins11SetAtomicIdEP8RpAtomici");
void VisibilitySetAtomicFlag(RpAtomic* atomic, uint16 flag)
    asm("_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict");
RpAtomic* RenderVehicleHiDetailCB(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins23RenderVehicleHiDetailCBEP8RpAtomic");
RpAtomic* RenderVehicleHiDetailAlphaCB(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins28RenderVehicleHiDetailAlphaCBEP8RpAtomic");
extern int32 MI_HYDRAULICS;
extern int32 MI_NITRO_BOTTLE_SMALL;
extern int32 MI_NITRO_BOTTLE_LARGE;
extern int32 MI_NITRO_BOTTLE_DOUBLE;
extern int32 MI_STEREO_UPGRADE;
extern int32 MI_OFFROAD_WHEEL;
class CAudioEngine {
public:
    void SetRadioBassSetting(int8 setting);
};
extern CAudioEngine AudioEngine;
void AutomobileNitrousControl(CVehicle* vehicle, int8 value)
    asm("_ZN11CAutomobile14NitrousControlEa");
struct CompSearch {
    int32 id;
    void* frame;
};
static RpClump* ClumpOf(CVehicle* v) {
    return reinterpret_cast<RpClump*>(v->m_pRwObject);
}
static void SetupUpgradeAtomicRendering(RpAtomic* atomic,
                                        bool setAlpha) {
    RpMaterial* hasAlpha = nullptr;
    RpGeometryForAllMaterials(
        At<RpGeometry*>(atomic, 0x30),
        reinterpret_cast<MaterialCB>(
            &CVehicleModelInfo::HasAlphaMaterialCB),
        &hasAlpha);
    if (hasAlpha) {
        CVisibilityPlugins::SetAtomicRenderCallback(
            atomic,
            &RenderVehicleHiDetailAlphaCB);
        if (setAlpha)
            VisibilitySetAtomicFlag(atomic, 0x40);
    } else {
        CVisibilityPlugins::SetAtomicRenderCallback(
            atomic, &RenderVehicleHiDetailCB);
    }
    CVehicleModelInfo::SetRenderPipelinesCB(atomic, nullptr);
}

// 0x6AFEA4 / 0x6AFEB4 / 0x6AFEC4 / 0x6AFED4
void CVehicle::SetGettingInFlags(uint8 flags) {
    m_nGettingInFlags |= flags;
}
void CVehicle::SetGettingOutFlags(uint8 flags) {
    m_nGettingOutFlags |= flags;
}
void CVehicle::ClearGettingInFlags(uint8 flags) {
    m_nGettingInFlags &= static_cast<uint8>(~flags);
}
void CVehicle::ClearGettingOutFlags(uint8 flags) {
    m_nGettingOutFlags &= static_cast<uint8>(~flags);
}

// 0x6AFEE4 / 0x6AFF18
void CVehicle::SetWindowOpenFlag(uint8 window) {
    if (RwFrame* frame =
            CClumpModelInfo::GetFrameFromId(ClumpOf(this), window))
        RwFrameForAllObjects(
            frame,
            reinterpret_cast<ObjectCB>(
                &CVehicleModelInfo::SetAtomicFlagCB),
            reinterpret_cast<void*>(0x800));
}
void CVehicle::ClearWindowOpenFlag(uint8 window) {
    if (RwFrame* frame =
            CClumpModelInfo::GetFrameFromId(ClumpOf(this), window))
        RwFrameForAllObjects(
            frame,
            reinterpret_cast<ObjectCB>(
                &CVehicleModelInfo::ClearAtomicFlagCB),
            reinterpret_cast<void*>(0x800));
}

// 0x6B01E8. modId: 9 hydraulics, 10 nitro, 11 stereo
// (INFERENSI from PC upgrade enum order).
bool CVehicle::SetVehicleUpgradeFlags(int32 upgrade, int32 modId,
                                      int32& result) {
    switch (modId) {
    case 9:
        if (At<uint32>(pHandling, 0xD0) & 0x20000)
            result = upgrade;
        At<uint32>(pHandling, 0xD0) |= 0x20000;
        At<uint8>(this, 0x66) &= ~0x20; // bFakePhysics
        m_vecMoveSpeed.z = 0.0f;
        return true;
    case 10: {
        if (m_baseVehicleType != 0)
            return false;
        int8 value = upgrade == MI_NITRO_BOTTLE_LARGE    ? 5
                     : upgrade == MI_NITRO_BOTTLE_DOUBLE ? 10
                                                         : 2;
        if (At<uint32>(pHandling, 0xD0) & 0x40000)
            result = MI_NITRO_BOTTLE_SMALL;
        AutomobileNitrousControl(this, value);
        return At<int16>(VehicleModelInfoOf(this), 0x5F0) < 0;
    }
    case 11: {
        int8 radioType = At<int8>(this, 0x198 + 0x2C0);
        if (radioType != 0 || m_nVehicleFlags.bUpgradedStereo) {
            result = upgrade;
            return true;
        }
        int8& bass = At<int8>(this, 0x198 + 0x2C1);
        if (bass == 0)
            bass = 1;
        else if (bass == 1)
            bass = 2;
        else
            return true;
        AudioEngine.SetRadioBassSetting(bass);
        m_nVehicleFlags.bUpgradedStereo = true;
        return true;
    }
    default:
        return false;
    }
}

// 0x6B0B08
bool CVehicle::ClearVehicleUpgradeFlags(int32, int32 modId) {
    switch (modId) {
    case 11: {
        int8 radioType = At<int8>(this, 0x198 + 0x2C0);
        if (radioType != 0 && m_nVehicleFlags.bUpgradedStereo) {
            int8& bass = At<int8>(this, 0x198 + 0x2C1);
            if (bass == 2)
                bass = 1;
            else if (bass == 1)
                bass = 0;
            AudioEngine.SetRadioBassSetting(bass);
            m_nVehicleFlags.bUpgradedStereo = false;
        }
        return true;
    }
    case 10:
        if (m_baseVehicleType != 0)
            return false;
        AutomobileNitrousControl(this, -1);
        return At<int16>(VehicleModelInfoOf(this), 0x5F0) < 0;
    case 9:
        if (At<uint32>(pHandling, 0xD0) & 0x20000) {
            if (m_nSpecialColModel > -1) {
                m_aSpecialColVehicle[m_nSpecialColModel] = nullptr;
                m_nSpecialColModel = -1;
                SetupSuspensionLines();
                At<uint8>(this, 0x66) &= ~0x20; // bFakePhysics
                m_vecMoveSpeed.z = 0.02f;
            }
        }
        At<uint32>(pHandling, 0xD0) &= ~0x20000u;
        return true;
    default:
        return false;
    }
}

// 0x6B0CB4
void CVehicle::RemoveUpgrade(int32 upgrade) {
    RpClumpForAllAtomics(ClumpOf(this), &RemoveUpgradeCB,
                         reinterpret_cast<void*>(
                             static_cast<intptr_t>(upgrade)));
}

// 0x6B04F4
int32 CVehicle::GetUpgrade(int32 upgrade) {
    CompSearch data{upgrade, nullptr};
    RpClumpForAllAtomics(ClumpOf(this), &FindUpgradeCB, &data);
    if (data.frame)
        return VisibilityGetModelInfoIndex(
            reinterpret_cast<RpAtomic*>(data.frame));
    switch (upgrade) {
    case 10:
        if (At<uint32>(pHandling, 0xD0) & 0x40000)
            return MI_NITRO_BOTTLE_SMALL;
        break;
    case 9:
        if (At<uint32>(pHandling, 0xD0) & 0x20000)
            return MI_HYDRAULICS;
        break;
    case 11:
        if (m_nVehicleFlags.bUpgradedStereo)
            return MI_STEREO_UPGRADE;
        break;
    default:
        break;
    }
    return -1;
}

// 0x6B0338
int32 CVehicle::GetReplacementUpgrade(int32 nodeId) {
    RwFrame* frame =
        CClumpModelInfo::GetFrameFromId(ClumpOf(this), nodeId);
    CompSearch data{nodeId, nullptr};
    RwFrameForAllObjects(frame, &FindReplacementUpgradeCB, &data);
    if (data.frame)
        return VisibilityGetModelInfoIndex(
            reinterpret_cast<RpAtomic*>(data.frame));
    return -1;
}

// 0x6B0C20
void CVehicle::RemoveReplacementUpgrade(int32 frameId) {
    RwFrame* frame =
        CClumpModelInfo::GetFrameFromId(ClumpOf(this), frameId);
    int32 flags = 0;
    RwFrameForAllObjects(frame, &RemoveObjectsCB, &flags);
    RwFrameForAllChildren(
        frame,
        static_cast<FrameCB>(&RemoveObjectsCB), &flags);
    RwFrameForAllObjects(
        CClumpModelInfo::GetFrameFromId(
            reinterpret_cast<RpClump*>(
                At<void*>(VehicleModelInfoOf(this), 0x40)),
            frameId),
        &CopyObjectsCB, frame);
}

// 0x6B12A0
int32 CVehicle::GetSpareHasslePosId() {
    // TERAMATI 0x6B12A0: types 9..10 AND 2 get 2 positions
    // (cmp (type-9),2 / b.lo at 0x6B12A8; trailer 11 excluded,
    // r7 vehicle2_b_5_5 sv=5 orig=-1 rev=0), type 0 gets 6,
    // anything else returns -1 immediately. Raw offsets
    // TERAMATI 0x6B12A0 (type +0x738, hassle byte +0x6AB).
    const int32 vehicleType = At<int32>(this, 0x738);
    const uint8 hassleStatus = At<uint8>(this, 0x6AB);
    int32 positions = (vehicleType >= 9 && vehicleType <= 10) ||
                              vehicleType == 2
                          ? 2
                      : vehicleType == 0 ? 6
                                         : 0;
    for (int32 i = 0; i < positions; ++i)
        if (!(hassleStatus & (1 << i)))
            return i;
    return -1;
}

// 0x6B12F8 (quirk: disable XORs, PC)
void CVehicle::SetHasslePosId(int32 id, bool enable) {
    if (enable)
        m_hassleStatus |= static_cast<uint8>(1 << id);
    else
        m_hassleStatus ^= static_cast<uint8>(1 << id);
}

// 0x6B131C
void CVehicle::InitWinch(int32 type) {
    WinchType = static_cast<uint8>(type);
}

// 0x6B1454 / 0x6B147C / 0x6B14B4 / 0x6B14E0 / 0x6B150C
// Rope id is (uint64)this + 0x1D (TERAMATI disasm
// dtor/UpdateWinch/Get/SetRopeHeight, batch36;
// RemoveWinch memakai +0xD4F8, quirk di bawah).
static CRope& RopeOf(CVehicle* v) {
    int32 idx = CRopes::FindRope(
        reinterpret_cast<uint64>(v) + 0x1D);
    return reinterpret_cast<CRope*>(
        reinterpret_cast<char*>(CRopes::aRopes) + idx * 0x340)[0];
}
void RopeRelease(CRope* rope)
    asm("_ZN5CRope21ReleasePickedUpObjectEv");
void RopePickUp(CRope* rope, CEntity* entity)
    asm("_ZN5CRope12PickUpObjectEP7CEntity");
void CVehicle::ReleasePickedUpEntityWithWinch() {
    RopeRelease(&RopeOf(this));
}
void CVehicle::PickUpEntityWithWinch(CEntity* entity) {
    RopePickUp(&RopeOf(this), entity);
}
CPhysical* CVehicle::QueryPickedUpEntityWithWinch() {
    return At<CPhysical*>(&RopeOf(this), 0x328);
}
float CVehicle::GetRopeHeightForHeli() {
    return At<float>(&RopeOf(this), 0x330);
}
void CVehicle::SetRopeHeightForHeli(float height) {
    At<float>(&RopeOf(this), 0x330) = height;
}

// 0x6B132C
void CVehicle::UpdateWinch() {
    if (!WinchType)
        return;
    float baseLen = WinchType == 3 ? -0.2f : -0.6f;
    float pointZ = baseLen;
    uint32 segCount = 0;
    int32 idx = CRopes::FindRope(
        reinterpret_cast<uint64>(this) + 0x1D);
    if (idx >= 0) {
        CRope* rope = reinterpret_cast<CRope*>(
            reinterpret_cast<char*>(CRopes::aRopes) + idx * 0x340);
        // Disasm 0x6B1388 (batch36): height+0x330,
        // pointZ = base + f310*trunc(height) - height*f30C.
        float height = At<float>(rope, 0x330);
        segCount = static_cast<uint32>(height * 32.0f);
        pointZ = baseLen + At<float>(rope, 0x310) *
                               static_cast<float>(
                                   static_cast<int32>(height)) -
                 height * At<float>(rope, 0x30C);
    }
    CVector pos = *m_pMat * CVector(0.0f, 0.0f, pointZ);
    CRopesRegisterRope(reinterpret_cast<uint64>(this) + 0x1D,
                       WinchType, pos, false,
                       static_cast<uint8>(segCount), true, this,
                       20000);
}

// 0x6B1404
void CVehicle::RemoveWinch() {
    int32 idx = CRopes::FindRope(
        reinterpret_cast<uint64>(this) + 0xD4F8); // quirk disasm 0x6B1414
    if (idx >= 0)
        reinterpret_cast<CRope*>(
            reinterpret_cast<char*>(CRopes::aRopes) + idx * 0x340)
            ->Remove();
    WinchType = 0;
}

// 0x6B1544 / 0x6B15B0
bool CVehicle::GetTowHitchPos(CVector& pos, bool checkModel,
                              CVehicle*) {
    if (!checkModel)
        return false;
    void* colModel = At<void*>(
        CModelInfo::ms_modelInfoPtrs[m_nModelIndex], 0x30);
    pos = *m_pMat * CVector(0.0f, At<float>(colModel, 0x10) + 1.0f,
                            0.0f);
    return true;
}
bool CVehicle::GetTowBarPos(CVector& pos, bool checkModel,
                            CVehicle*) {
    if (!checkModel)
        return false;
    void* colModel = At<void*>(
        CModelInfo::ms_modelInfoPtrs[m_nModelIndex], 0x30);
    pos = *m_pMat * CVector(0.0f, At<float>(colModel, 0x4) - 1.0f,
                            0.0f);
    return true;
}

// ---- upgrade atomics (PC logic, RW externals) ----
RwObject* SetVehicleAtomicVisibilityCB(RwObject* object,
                                       void* data);
extern bool g_createDamagedVersion
    asm("_ZN22CDamageAtomicModelInfo23m_bCreateDamagedVersionE");
// Batch49 TERAMATI (orig disasm CreateUpgradeAtomic
// 0x6B0F7C / SetComponentRotation 0x6AC308): both RW
// getters are inlined macros in the original --
// RpAtomicGetFrame is atomic+0x08 (object.parent),
// RwFrameGetMatrix is frame+0x20 (modelling). Declaring
// them extern made the reversed build call BSS stub
// slots (no such symbols in either lib), crashing every
// upgrade/component entry on the rev side.
inline RwFrame* RpAtomicGetFrame(RpAtomic* atomic) {
    return At<RwFrame*>(atomic, 0x08);
}
inline void* RwFrameGetMatrix(RwFrame* frame) {
    return static_cast<char*>(static_cast<void*>(frame)) + 0x20;
}
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix); // 0x27E218
// Real symbol is CCustomCarPlateMgr (18 chars) with an
// RpMaterial*/uint8 tail; the old CCustomCarPlateMgr2
// declaration likewise resolved to a BSS stub.
void SetupClumpAfterVehicleUpgrade(RpClump* clump,
                                   void* material, uint8 type)
    asm("_ZN18CCustomCarPlateMgr29SetupClumpAfterVehicleUpgradeEP7RpClumpP10RpMaterialh");

// 0x6B0F7C
RpAtomic* CVehicle::CreateUpgradeAtomic(
    CBaseModelInfo* modelInfo, const UpgradePosnDesc* posnRaw,
    RwFrame* parent, bool damaged) {
    const void* posn = posnRaw;
    if (damaged)
        g_createDamagedVersion = true;
    RpAtomic* atomic = reinterpret_cast<RpAtomic*>(
        modelInfo->CreateInstance());
    RwFrame* frame = RpAtomicGetFrame(atomic);
    void* matrix = RwFrameGetMatrix(frame);
    // UpgradePosnDesc (DWARF, VehicleModelInfo.h): posn
    // +0x00, quat +0x0C, parentCompId +0x1C, size 0x20.
    At<CQuaternion>(posn, 0x0C).Get(
        reinterpret_cast<RwMatrixTag*>(matrix));
    At<CVector>(matrix, 0x30) = At<CVector>(posn, 0);
    RwMatrixUpdate(reinterpret_cast<RwMatrixTag*>(matrix));
    RpClumpAddAtomic(ClumpOf(this), atomic);
    RwFrameAddChild(parent, frame);
    modelInfo->AddRef();
    VisibilitySetAtomicId(atomic, damaged ? 2 : 1);
    VisibilitySetAtomicFlag(atomic, 0x800);
    VisibilitySetAtomicFlag(atomic, 0x400);
    SetupUpgradeAtomicRendering(atomic, true);
    g_createDamagedVersion = false;
    return atomic;
}

// 0x6B10D8
RpAtomic* CVehicle::CreateReplacementAtomic(
    CBaseModelInfo* modelInfo, RwFrame* parent, int32 flags,
    bool damaged, bool wheel) {
    if (damaged)
        g_createDamagedVersion = true;
    RpAtomic* atomic = reinterpret_cast<RpAtomic*>(
        modelInfo->CreateInstance());
    RwFrame* frame = RpAtomicGetFrame(atomic);
    modelInfo->AddRef();
    RpClumpAddAtomic(ClumpOf(this), atomic);
    if (wheel) {
        void* matrix = RwFrameGetMatrix(frame);
        for (int32 i = 0; i < 16; ++i)
            At<float>(matrix, i * 4) = (i % 5 == 0) ? 1.0f : 0.0f;
        At<uint32>(matrix, 0x0C) |= 0x20003; // matrix flags
        RwMatrixUpdate(reinterpret_cast<RwMatrixTag*>(matrix));
        CVisibilityPlugins::SetFrameHierarchyId(frame, 0ULL);
        RwFrameAddChild(parent, frame);
    } else {
        RpAtomicSetFrame(atomic, parent);
        RwFrameDestroy(frame);
    }
    VisibilitySetAtomicId(atomic, flags & ~0x3);
    VisibilitySetAtomicFlag(atomic, damaged ? 2 : 1);
    SetupUpgradeAtomicRendering(atomic, false);
    g_createDamagedVersion = false;
    return atomic;
}

// 0x6B0390. Batch49 TERAMATI orig disasm: the main
// atomic goes through CreateReplacementAtomic (not an
// inline duplicate), exhaust node is 19 gated on
// handling byte +0xCD bit 5, plate setup runs for
// nodes 12/13, and the damaged second atomic is gated
// on AsDamageAtomicModelInfoPtr() (vtable slot 3),
// not a model-type byte.
void CVehicle::AddReplacementUpgrade(int32 upgrade, int32 nodeId) {
    RwFrame* frame =
        CClumpModelInfo::GetFrameFromId(ClumpOf(this), nodeId);
    int32 flags = 0;
    RwFrameForAllObjects(frame, &RemoveObjectsCB, &flags);
    RwFrameForAllChildren(
        frame, static_cast<FrameCB>(&RemoveObjectsCB),
        &flags);
    CBaseModelInfo* mi = CModelInfo::ms_modelInfoPtrs[upgrade];
    CreateReplacementAtomic(mi, frame, flags, false, false);
    if (nodeId == 19) { // exhaust
        if (At<uint8>(pHandling, 0xCD) & 0x20) {
            RpAtomic* repl = CreateReplacementAtomic(
                mi, frame, flags, false, true);
            void* matrix = RwFrameGetMatrix(
                RpAtomicGetFrame(repl));
            At<float>(matrix, 0x30) =
                At<float>(RwFrameGetMatrix(frame), 0x30) * -2.0f;
            RwMatrixUpdate(reinterpret_cast<RwMatrixTag*>(matrix));
        }
    } else if (nodeId == 12 || nodeId == 13) { // bumpers
        SetupClumpAfterVehicleUpgrade(
            ClumpOf(this),
            At<void*>(VehicleModelInfoOf(this), 0x50),
            At<uint8>(VehicleModelInfoOf(this), 0x61));
    }
    if (mi->AsDamageAtomicModelInfoPtr()) {
        CreateReplacementAtomic(mi, frame, flags, true, false);
        if (frame) {
            RwFrameForAllObjects(
                frame,
                reinterpret_cast<ObjectCB>(
                    &SetVehicleAtomicVisibilityCB),
                reinterpret_cast<void*>(1));
            RwFrameForAllChildren(
                frame,
                reinterpret_cast<FrameCB>(
                    &SetVehicleAtomicVisibilityCB),
                reinterpret_cast<void*>(1));
        }
    }
}

// 0x6B05A4. Batch49 TERAMATI orig disasm: descriptors
// live in the vehicle structure (mi+0x90) at +0xB4,
// stride 0x20, parentCompId int32 at +0x1C -- not the
// PC mi+0x560/0x1C/int16 layout. Damaged-descriptor
// switch (jump table 0x76254C): 0->3, 1->4, 2->5,
// 6->7, 12->13; other indices reuse the same desc for
// the damaged atomic, and a dam desc whose
// parentCompId is -1 also falls back to the same desc.
void CVehicle::AddUpgrade(int32 modelIndex, int32 upgradeIndex) {
    CVehicleModelInfo* miThis = VehicleModelInfoOf(this);
    unsigned char* structure = At<unsigned char*>(miThis, 0x90);
    auto descAt = [&](int32 idx) {
        return reinterpret_cast<
            const CVehicleModelInfo::UpgradePosnDesc*>(
            structure + 0xB4 + idx * 0x20);
    };
    const CVehicleModelInfo::UpgradePosnDesc* posn =
        descAt(upgradeIndex);
    CBaseModelInfo* miUpgrade =
        CModelInfo::ms_modelInfoPtrs[modelIndex];
    RwFrame* parent = CClumpModelInfo::GetFrameFromId(
        ClumpOf(this), posn->parentCompId);
    RpClumpForAllAtomics(
        ClumpOf(this), &RemoveUpgradeCB,
        reinterpret_cast<void*>(
            static_cast<intptr_t>(upgradeIndex)));
    CreateUpgradeAtomic(miUpgrade, reinterpret_cast<const UpgradePosnDesc*>(posn), parent, false);
    if (posn->parentCompId != 1) {
        int32 damIndex = -1;
        switch (upgradeIndex) {
        case 0: damIndex = 3; break;
        case 1: damIndex = 4; break;
        case 2: damIndex = 5; break;
        case 6: damIndex = 7; break;
        case 12: damIndex = 13; break;
        default: break;
        }
        if (damIndex >= 0) {
            const CVehicleModelInfo::UpgradePosnDesc* damPosn =
                descAt(damIndex);
            if (damPosn->parentCompId != -1)
                posn = damPosn;
        }
        CreateUpgradeAtomic(miUpgrade, reinterpret_cast<const UpgradePosnDesc*>(posn), parent, true);
        if (parent) {
            RwFrameForAllObjects(
                parent,
                reinterpret_cast<ObjectCB>(
                    &SetVehicleAtomicVisibilityCB),
                reinterpret_cast<void*>(1));
            RwFrameForAllChildren(
                parent,
                reinterpret_cast<FrameCB>(
                    &SetVehicleAtomicVisibilityCB),
                reinterpret_cast<void*>(1));
        }
        SetupClumpAfterVehicleUpgrade(
            ClumpOf(this), At<void*>(miThis, 0x50),
            At<uint8>(miThis, 0x61));
    }
}

// 0x6AFF4C
int32 CVehicle::AddVehicleUpgrade(int32 upgrade) {
    CBaseModelInfo* mi = CModelInfo::ms_modelInfoPtrs[upgrade];
    int32 result = -1;
    // Orig 0x6AFF84: modId is bits 10..14 of the uint16 at
    // mi+0x2C, usesVehDummy is bit 8 (not int8 +0x23/byte +0x24).
    const uint16 miFlags = At<uint16>(mi, 0x2C);
    int32 modId = (miFlags >> 10) & 0x1F;
    if (!SetVehicleUpgradeFlags(upgrade, modId, result)) {
        int16 other = CVehicleModelInfo::ms_linkedUpgrades
                          .FindOtherUpgrade(
                              static_cast<int16>(upgrade));
        if (miFlags & 0x100) { // uses veh dummy
            result = GetReplacementUpgrade(modId);
            AddReplacementUpgrade(upgrade, modId);
            if (modId == 2) { // spoiler (INFERENSI)
                // Orig 0x6B0078: wheelScale = mi+0x70, wheel
                // nodes 5/4/7 (not 13/12/14).
                m_wheelScale =
                    At<float>(VehicleModelInfoOf(this), 0x70);
                AddReplacementUpgrade(upgrade, 5);
                AddReplacementUpgrade(upgrade, 4);
                AddReplacementUpgrade(upgrade, 7);
                if (m_baseVehicleType == 0) {
                    if (upgrade == MI_OFFROAD_WHEEL)
                        At<uint32>(pHandling, 0xD0) |= 0x80000;
                    else if (!At<uint8>(pHandling, 0xC9))
                        At<uint32>(pHandling, 0xD0) &= ~0x80000u;
                }
            }
        } else {
            result = GetUpgrade(modId);
            AddUpgrade(upgrade, modId);
        }
        if (other != -1) {
            CBaseModelInfo* miOther =
                CModelInfo::ms_modelInfoPtrs[other];
            const uint16 otherFlags = At<uint16>(miOther, 0x2C);
            int32 otherMod = (otherFlags >> 10) & 0x1F;
            if (otherFlags & 0x100)
                AddReplacementUpgrade(other, otherMod);
            else
                AddUpgrade(other, otherMod);
        }
    }
    int32 toStore = upgrade;
    for (int32 i = 0; i < 15; ++i) {
        if (m_upgrades[i] == result)
            m_upgrades[i] = -1;
        else if (m_upgrades[i] != -1)
            continue;
        m_upgrades[i] = static_cast<int16>(toStore);
        toStore = -1;
    }
    return result;
}

// 0x6B0718
void CVehicle::RemoveVehicleUpgrade(int32 upgrade) {
    CBaseModelInfo* mi = CModelInfo::ms_modelInfoPtrs[upgrade];
    // Orig 0x6B0748: same mi+0x2C bitfield as AddVehicleUpgrade.
    const uint16 miFlags = At<uint16>(mi, 0x2C);
    int32 modId = (miFlags >> 10) & 0x1F;
    if (ClearVehicleUpgradeFlags(upgrade, modId))
        return;
    int16 other = CVehicleModelInfo::ms_linkedUpgrades
                      .FindOtherUpgrade(
                          static_cast<int16>(upgrade));
    if (miFlags & 0x100) {
        RemoveReplacementUpgrade(modId);
        if (modId == 2) {
            m_wheelScale = 1.0f;
            // Orig 0x6B07FC: wheel nodes 5/4/7.
            RemoveReplacementUpgrade(5);
            RemoveReplacementUpgrade(4);
            RemoveReplacementUpgrade(7);
        }
    } else {
        RemoveUpgrade(modId);
    }
    if (other != -1) {
        CBaseModelInfo* miOther =
            CModelInfo::ms_modelInfoPtrs[other];
        const uint16 otherFlags = At<uint16>(miOther, 0x2C);
        int32 otherMod = (otherFlags >> 10) & 0x1F;
        if (otherFlags & 0x100)
            RemoveReplacementUpgrade(otherMod);
        else
            RemoveUpgrade(otherMod);
    }
    for (int32 i = 0; i < 15; ++i)
        if (m_upgrades[i] == upgrade)
            m_upgrades[i] = -1;
}

// 0x6B1250
void CVehicle::SetupUpgradesAfterLoad() {
    for (int32 i = 0; i < 15; ++i) {
        if (m_upgrades[i] != -1) {
            int32 upgrade = m_upgrades[i];
            m_upgrades[i] = -1;
            AddVehicleUpgrade(upgrade);
        }
    }
}

// ---- components/alpha/siren ----
extern bool g_currentZoneIsGangArea
    asm("_ZN9CPopCycle24m_bCurrentZoneIsGangAreaE");
class CClock {
public:
    static uint8 ms_nGameClockHours;
    static uint8 ms_nGameClockMinutes;
};
class CWeather {
public:
    static float Foggyness;
    static float WetRoads;
};
class CCullZones {
public:
    static bool CamNoRain();
};
RwFrame* SetVehicleAtomicVisibilityCB(RwFrame* frame, void* data);
RpMaterial* SetCompAlphaCB(RpMaterial* material, void* data);
int32 VisibilityGetClumpAlpha(RpClump* clump)
    asm("_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump");
void VisibilitySetClumpAlpha(RpClump* clump, int32 alpha)
    asm("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi");

// 0x6AC2A0
void CVehicle::SetComponentVisibility(RwFrame* component,
                                      uint32 visibility) {
    if (!component)
        return;
    if (visibility == 2)
        m_nVehicleFlags.bIsDamaged = true;
    RwFrameForAllObjects(
        component, &SetVehicleAtomicVisibilityCB,
        reinterpret_cast<void*>(
            static_cast<uintptr_t>(visibility)));
    RwFrameForAllChildren(
        component,
        static_cast<FrameCB>(&SetVehicleAtomicVisibilityCB),
        reinterpret_cast<void*>(
            static_cast<uintptr_t>(visibility)));
}

// 0x6AC308
void CVehicle::SetComponentRotation(RwFrame* component,
                                    int32 axis, float angle,
                                    bool setRotate) {
    if (!component)
        return;
    CMatrix mat;
    mat.Attach(reinterpret_cast<RwMatrixTag*>(
                   RwFrameGetMatrix(component)),
               false);
    // Batch50 TERAMATI orig 0x6AC308: translation is saved,
    // zeroed before Rotate* (or by SetRotate*), then added
    // back -- the component position is preserved, not
    // rotated. The old body rotated the position too
    // (batch49 e297 aux diff at the frame pos lane).
    const float savedX = mat.tx, savedY = mat.ty,
                savedZ = mat.tz;
    if (!setRotate)
        mat.tx = mat.ty = mat.tz = 0.0f;
    switch (axis) {
    case 0:
        if (setRotate) mat.SetRotateX(angle);
        else mat.RotateX(angle);
        break;
    case 1:
        if (setRotate) mat.SetRotateY(angle);
        else mat.RotateY(angle);
        break;
    case 2:
        if (setRotate) mat.SetRotateZ(angle);
        else mat.RotateZ(angle);
        break;
    default:
        break;
    }
    mat.tx += savedX;
    mat.ty += savedY;
    mat.tz += savedZ;
    mat.UpdateRW();
}

// 0x6AC42C
void CVehicle::SetTransmissionRotation(RwFrame* component,
                                       float angleL, float angleR,
                                       CVector wheelPos,
                                       bool isFront) {
    if (!component)
        return;
    CMatrix mat;
    mat.Attach(reinterpret_cast<RwMatrixTag*>(
                   RwFrameGetMatrix(component)),
               false);
    CVector savedPos(mat.tx, mat.ty, mat.tz);
    float angleX = -std::atan2((angleL + angleR) / 2.0f - wheelPos.z,
                               mat.ty - wheelPos.y);
    if (isFront)
        angleX += 3.14159265f;
    mat.SetRotateX(angleX);
    mat.RotateY(std::atan2(angleL - angleR,
                           std::fabs(wheelPos.x) * 2.0f));
    mat.tx += savedPos.x;
    mat.ty += savedPos.y;
    mat.tz += savedPos.z;
    mat.UpdateRW();
}

// 0x6ADB28. Static in orig (x0=atomic, w1=alpha); rev was
// non-static, so the A/B entry passed the vehicle as atomic.
void CVehicle::SetComponentAtomicAlpha(RpAtomic* atomic,
                                       int32 alpha) {
    void* geometry = At<void*>(atomic, 0x30);
    At<uint32>(geometry, 0x10) |= 0x40;
    RpGeometryForAllMaterials(
        reinterpret_cast<RpGeometry*>(geometry), &SetCompAlphaCB,
        reinterpret_cast<void*>(static_cast<intptr_t>(alpha)));
}

// 0x6ADB48
void CVehicle::UpdateClumpAlpha() {
    int32 curr = VisibilityGetClumpAlpha(ClumpOf(this));
    int32 alpha;
    if (m_nVehicleFlags.bFadeOut)
        alpha = std::max(0, curr - 8);
    else if (curr < 255)
        alpha = std::min(255, curr + 16);
    else
        alpha = 255;
    VisibilitySetClumpAlpha(ClumpOf(this), alpha);
}

// 0x6B1C80
void CVehicle::RenderDriverAndPassengers() {
    if (CMirrors::TypeOfMirror == 3)
        return;
    if (pDriver && At<int32>(pDriver, 0x54C) == 0x32)
        pDriver->Render();
    for (int32 i = 0; i < 8; ++i)
        if (pPassengers[i] &&
            At<int32>(pPassengers[i], 0x54C) == 0x32)
            pPassengers[i]->Render();
}

// 0x6B3EF8
bool CVehicle::CanBeDriven() const {
    if (m_vehicleType == 11 ||
        (m_vehicleType == 6 && At<int32>(this, 0x760)) ||
        m_nVehicleFlags.bIsRCVehicle)
        return false;
    CVector seat = At<CVector>(VehicleModelInfoOf(this),
                               m_baseVehicleType == 5 ? 0x660
                                                      : 0x690);
    return Dot(seat, seat) > 0.0f;
}

// 0x6B4104 (mobile horn via pad, INFERENSI details)
void CVehicle::ProcessSirenAndHorn(bool updateHornCounter) {
    CPad* pad = CPad::GetPad(0);
    if (UsesSiren()) {
        if (pad->HornJustDown())
            m_nVehicleFlags.bSirenOrAlarm =
                !m_nVehicleFlags.bSirenOrAlarm;
        m_cHorn = 0;
    } else if (updateHornCounter) {
        m_cHorn = pad->GetHorn(false) ? 1 : 0;
    }
}

// 0x6B4234
bool CVehicle::GetVehicleLightsStatus() {
    if (pDriver && At<int32>(pDriver, 0x598) >= 7 &&
        At<int32>(pDriver, 0x598) <= 16 &&
        (At<uint16>(pDriver, 0x5A0) % 2) &&
        g_currentZoneIsGangArea)
        return false;
    int32 hours = CClock::ms_nGameClockHours;
    int32 minutes = CClock::ms_nGameClockMinutes;
    if (hours >= 21 || hours < 6)
        return true;
    if (hours == 20 && minutes > (ForcedRandomSeed % 64))
        return true;
    if (hours == 6 && minutes < (ForcedRandomSeed % 64))
        return true;
    float threshold = static_cast<float>(ForcedRandomSeed) / 50000.0f;
    if (CWeather::Foggyness > threshold ||
        CWeather::WetRoads > threshold)
        return true;
    return At<float>(this, 0x188) < 0.05f &&
           CCullZones::CamNoRain();
}

// 0x6B5DD4. TERAMATI disasm: tbz w2,#0 — bool true stores
// VehicleCreatedBy (0x610) directly and returns, no
// UpdateCarCount; bool false + different value subtracts the
// old count (UpdateCarCount(this, 1)), stores, then adds the
// new count (UpdateCarCount(this, 0)).
void CVehicle::SetVehicleCreatedBy(int32 createdBy, bool a) {
    if (a) {
        VehicleCreatedBy = static_cast<uint8>(createdBy);
        return;
    }
    if (VehicleCreatedBy != createdBy) {
        CCarCtrl::UpdateCarCount(this, true);
        VehicleCreatedBy = static_cast<uint8>(createdBy);
        CCarCtrl::UpdateCarCount(this, false);
    }
}

// 0x6B5E38
CVector CVehicle::GetGasTankPosition() {
    CVector dummy = At<CVector>(VehicleModelInfoOf(this), 0x6C0);
    return *m_pMat * dummy;
}

// 0x6B5EC8
void CVehicle::SetTappedGasTankVehicle(CEntity* entity) {
    if (m_pTappedGasTankVehicle)
        m_pTappedGasTankVehicle->CleanUpOldReference(
            &m_pTappedGasTankVehicle);
    m_pTappedGasTankVehicle = entity;
    if (entity)
        entity->RegisterReference(&m_pTappedGasTankVehicle);
}

// ---- save/load, kill, fill, anims ----
void ClothesRebuildPlayer(CPed* ped, bool a)
    asm("_ZN8CClothes13RebuildPlayerEP10CPlayerPedb");
int32 CarEnterExitComputeDoor(const CVehicle* vehicle, int32 seat)
    asm("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei");
void CarEnterExitSetPedInCar(CPed* ped, CVehicle* vehicle,
                             int32 door, bool driver)
    asm("_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib");
void* AnimManagerBlend(RpClump* clump, int32 group, uint32 anim,
                       float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};
void ext_VehicleSaveConstruct(void*, CVehicle*)
    asm("_ZN21CVehicleSaveStructure9ConstructEP8CVehicle"); // 0x576AF8
void ext_VehicleSaveExtract(void*, CVehicle*)
    asm("_ZN21CVehicleSaveStructure7ExtractEP8CVehicle"); // 0x576BA8

// 0x5791F0 / 0x5792FC. Triage r19 TERAMATI: the saved size
// word is 0x80 (orig first work-buffer byte), matching
// sizeof(CVehicleSaveStructure) in VehicleSaveStructure.h,
// whose Construct/Extract already pass device A/B
// (save_w15_28_3_v / 28_4_v). The previous opaque 0x130
// buffer here was a stub: it wrote size 0x130 and never
// restored the matrix/fields on Load (orig Load zeroes the
// fixture matrix from the zeroed save data, rev did not).
// Same shape as CPed::Save/Load: stack structure, malloc'd
// size word and structure copy on Save; size read and
// ignored on Load (quirk kept from the stub, consistent
// with CPed/CObject Load).
bool CVehicle::Save() {
    alignas(8) uint8 structure[0x80];
    ext_VehicleSaveConstruct(structure, this);
    int32* size = static_cast<int32*>(std::malloc(4));
    *size = 0x80;
    CGenericGameStorage::_SaveDataToWorkBuffer(size, 4);
    std::free(size);
    uint8* buffer = static_cast<uint8*>(std::malloc(0x80));
    std::memcpy(buffer, structure, 0x80);
    CGenericGameStorage::_SaveDataToWorkBuffer(buffer, 0x80);
    std::free(buffer);
    return true;
}
bool CVehicle::Load() {
    int32 size;
    CGenericGameStorage::_LoadDataFromWorkBuffer(&size, 4);
    alignas(8) uint8 structure[0x80];
    CGenericGameStorage::_LoadDataFromWorkBuffer(structure, 0x80);
    ext_VehicleSaveExtract(structure, this);
    return true;
}

// 0x6A8990
void CVehicle::KillPedsGettingInVehicle() {
    extern CVehiclePool* g_pedPoolRaw
        asm("_ZN6CPools11ms_pPedPoolE");
    CVehiclePool* g_pedPool = g_pedPoolRaw;
    for (int32 i = 0; i < g_pedPool->m_nSize; ++i) {
        if (static_cast<int8>(g_pedPool->m_aFlags[i]) < 0)
            continue;
        CPed* ped = reinterpret_cast<CPed*>(
            reinterpret_cast<char*>(g_pedPool->m_aStorage) +
            i * 0x988);
        if (At<uint8>(ped, 0x530) & 1)
            continue;
        void* task = At<void*>(ped, 0x5E0);
        if (!task || At<CVehicle*>(task, 0x18) != this)
            continue;
        CPedDamageResponseCalculator calc(
            ped, 1000.0f, static_cast<eWeaponType>(51),
            static_cast<ePedPieceTypes>(3), false);
        CEventDamage event(ped, CTimer::m_snTimeInMilliseconds,
                           static_cast<eWeaponType>(51),
                           static_cast<ePedPieceTypes>(3), 0, false,
                           false);
        if (event.AffectsPed(ped))
            calc.ComputeDamageResponse(
                ped, At<CPedDamageResponse>(&event, 0x20), true);
        At<CEventGroup*>(ped, 0x5C0)->Add(event, false);
    }
}

// 0x6B57C4 (PC logic, mobile calls spot-checked)
void CVehicle::FillVehicleWithPeds(bool setClothes) {
    if (setClothes) {
        CStats::SetStatValue(0x15, 0.0f);
        CPed* player = FindPlayerPed(-1);
        if (player) {
            At<void*>(player, 0x700) = nullptr;
            ClothesRebuildPlayer(player, false);
        }
    }
    for (int32 seat = -1; seat < m_nMaxPassengers; ++seat) {
        if (seat < 0 && pDriver)
            continue;
        if (seat >= 0 && pPassengers[seat])
            continue;
        CVector pos = GetPosition();
        CPed* ped = CPopulation::AddPed(
            static_cast<ePedType>(4), 0, pos, false);
        if (!ped)
            continue;
        int32 door = seat < 0
                         ? 0
                         : CarEnterExitComputeDoor(this, seat);
        CarEnterExitSetPedInCar(ped, this, door, seat < 0);
    }
}

// 0x6AFACC (anim ids INFERENSI numeric)
void CVehicle::ProcessDrivingAnims(CPed* driver, uint8 blend) {
    if (At<uint8>(this, 0x2E) & 0x80 || !driver->IsPlayer())
        return;
    RpClump* clump =
        reinterpret_cast<RpClump*>(driver->m_pRwObject);
    void* radioAnim = RpAnimBlendClumpGetAssociation(clump, 0x2A);
    if (blend)
        radioAnim = AnimManagerBlend(clump, 0, 0x2A, 4.0f);
    if (radioAnim)
        return;
    struct RideAnims { int32 idle, left, right, back; };
    static RideAnims low{0, 1, 2, 3}, boat{0, 1, 2, 3},
        kart{0, 1, 2, 3}, truck{0, 1, 2, 3}, stdA{0, 1, 2, 3},
        stdSlow{0, 1, 2, 3}, pro{0, 1, 2, 3},
        proSlow{0, 1, 2, 3};
    RideAnims* used;
    if (m_nVehicleFlags.bLowVehicle)
        used = &low;
    else if (m_baseVehicleType == 5 && !At<uint8>(pHandling, 0xCA))
        used = &boat;
    else if (pHandling->AnimGroup == 12)
        used = &kart;
    else if (pHandling->AnimGroup == 13)
        used = &truck;
    else {
        float skill = CStats::GetStatValue(0xA0);
        float speed = std::sqrt(Dot(m_vecMoveSpeed, m_vecMoveSpeed));
        if (skill < 100.0f)
            used = speed <= 0.4f ? &stdSlow
                                 : &stdA;
        else
            used = speed <= 0.4f ? &proSlow
                                 : &pro;
    }
    void* idle = RpAnimBlendClumpGetAssociation(
        clump, static_cast<uint32>(used->idle));
    void* left = RpAnimBlendClumpGetAssociation(
        clump, static_cast<uint32>(used->left));
    void* right = RpAnimBlendClumpGetAssociation(
        clump, static_cast<uint32>(used->right));
    void* back = RpAnimBlendClumpGetAssociation(
        clump, static_cast<uint32>(used->back));
    if (!idle) {
        if (RpAnimBlendClumpGetAssociation(clump, 0x29))
            AnimManagerBlend(clump, 0,
                             static_cast<uint32>(used->idle), 4.0f);
        return;
    }
    if (At<float>(idle, 0x18) < 1.0f)
        return;
    if (!m_nVehicleFlags.bLowVehicle && m_fGasPedal < 0.0f &&
        GetVehicleAppearance() != APR_HELI &&
        GetVehicleAppearance() != APR_PLANE) {
        if (!back || At<float>(back, 0x18) < 1.0f)
            AnimManagerBlend(clump, 0,
                             static_cast<uint32>(used->back), 4.0f);
        return;
    }
    if (m_fSteerAngle == 0.0f) {
        if (left) At<float>(left, 0x1C) = -4.0f;
        if (right) At<float>(right, 0x1C) = -4.0f;
        if (back) At<float>(back, 0x1C) = -4.0f;
        return;
    }
    float angle = std::min(1.0f, std::fabs(m_fSteerAngle / 0.61f));
    if (m_fSteerAngle < 0.0f) {
        if (left) {
            At<float>(left, 0x18) = 0.0f;
            At<float>(left, 0x1C) = 0.0f;
        }
        if (right) {
            At<float>(right, 0x18) = angle;
            At<float>(right, 0x1C) = 0.0f;
        } else {
            AnimManagerBlend(clump, 0,
                             static_cast<uint32>(used->right), 4.0f);
        }
    } else {
        if (right) {
            At<float>(right, 0x18) = 0.0f;
            At<float>(right, 0x1C) = 0.0f;
        }
        if (left) {
            At<float>(left, 0x18) = angle;
            At<float>(left, 0x1C) = 0.0f;
        } else {
            AnimManagerBlend(clump, 0,
                             static_cast<uint32>(used->left), 4.0f);
        }
    }
    if (back)
        At<float>(back, 0x1C) = -4.0f;
}

// 0x6B5940 (timings via anim group data, INFERENSI ids)
void CVehicle::ProcessOpenDoor(CPed* ped, uint32 component,
                               uint32 animGroup, uint32 animId,
                               float time) {
    eDoors door;
    switch (component) {
    case 10: door = FRONT_RIGHT_DOOR; break;
    case 11: door = FRONT_LEFT_DOOR; break;
    case 12: door = REAR_RIGHT_DOOR; break;
    case 13: door = REAR_LEFT_DOOR; break;
    default: return;
    }
    if (IsDoorMissing(door))
        return;
    (void)animGroup;
    float start = 0.1f, end = 0.4f;
    bool opening = animId % 2 == 0;
    if (time < start)
        OpenDoor(ped, component, door, opening ? 0.0f : 1.0f,
                 true);
    else if (time > end)
        OpenDoor(ped, component, door, opening ? 1.0f : 0.0f,
                 true);
    else {
        float ratio = (time - start) / (end - start);
        if (!opening)
            ratio = 1.0f - ratio;
        OpenDoor(ped, component, door, ratio, true);
    }
}

// ---- plane weapons ----
class CWeapon {
public:
    char pad[0x40];
    CWeapon(eWeaponType type, int32 ammo); // 0x7009C0
    // Batch50: no CWeapon dtor symbol in the original
    // (trivial/inlined); the undefined declaration made
    // FirePlaneGuns call a BSS stub at scope exit.
    ~CWeapon() {}
    bool FireInstantHit(CEntity* owner, CVector* origin,
                        CVector* muzzle, CEntity* target,
                        CVector* targetPos, CVector* altPos,
                        bool arg7, bool arg8); // 0x701494
    void AddGunshell(CEntity* owner, const CVector& pos,
                     const CVector2D& dir, float size); // 0x70572C
    void Update(CPed* ped); // 0x707730, direct-bl in DoDriveBy
    void FireFromCar(CVehicle* vehicle, bool left, bool right);
    static void DoTankDoomAiming(CEntity* owner, CEntity* target,
                                 CVector* start, CVector* end);
};
// Orig PLT (FireFixedMachineGuns 0x708640): this=&AudioEngine,
// mangled ...Ei11eWeaponTypeP9CPhysical. The previous free
// declaration dropped `this` and used a non-existent mangled
// name (EiiP7CEntity); fixed with the stub bodies below.
void AudioReportWeaponEvent(void* self, int32 event,
                            eWeaponType weapon, CEntity* entity)
    asm("_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical");
void FireOneInstantHitRound(CVector* start, CVector* end,
                            int32 weapon); // 0x707C9C direct-bl

// 0x6B33CC
int32 CVehicle::GetPlaneNumGuns() {
    switch (m_nModelIndex) {
    case 425: case 447: case 464: case 487: case 497: case 548:
        return 1;
    case 476:
        return 6;
    case 520: case 576: // TERAMATI 0x6B33CC (417 returns 0)
        return 2;
    default:
        return 0;
    }
}

// 0x6B3440
float CVehicle::GetPlaneGunsAutoAimAngle() {
    switch (m_nModelIndex) {
    case 447: return 10.0f;
    case 476: case 487: case 497: case 520: case 548:
    case 576: // TERAMATI 0x6B3440 (417 returns 0)
        return 15.0f;
    case 564: return 20.0f;
    case 425: return 25.0f;
    case 464: return 30.0f;
    default: return 0.0f;
    }
}

// 0x6B34E4 / 0x6B3534 (multiplier byte in subclass,
// offset INFERENSI)
void CVehicle::SetFiringRateMultiplier(float multiplier) {
    multiplier = std::max(0.0f, std::min(15.9375f, multiplier));
    if (m_vehicleType == 4 || m_vehicleType == 3)
        At<uint8>(this, 0x9A0) =
            static_cast<uint8>(multiplier * 16.0f);
}
float CVehicle::GetFiringRateMultiplier() {
    if (m_vehicleType == 4 || m_vehicleType == 3)
        return static_cast<float>(At<uint8>(this, 0x9A0)) / 16.0f;
    return 1.0f;
}

// 0x6B3574
uint32 CVehicle::GetPlaneGunsRateOfFire() {
    float mult = GetFiringRateMultiplier();
    switch (m_nModelIndex) {
    case 447: case 464:
        return static_cast<uint32>(40.0f / mult);
    case 476:
        return static_cast<uint32>(80.0f / mult);
    case 520:
        return static_cast<uint32>(17.0f / mult);
    case 548:
        return static_cast<uint32>(100.0f / mult);
    case 417:
        return static_cast<uint32>(45.0f / mult);
    default:
        return static_cast<uint32>(60.0f / mult);
    }
}

// 0x6B3634
CVector CVehicle::GetPlaneGunsPosition(int32 gunId) {
    // Disasm 0x6B3644/0x6B3830 (batch36): dummy =
    // *(mi+0x90) + 0x9C (structure m_positions[13]).
    CVector dummy = At<CVector>(
        At<void*>(VehicleModelInfoOf(this), 0x90), 0x9C);
    if (dummy.x != 0.0f || dummy.y != 0.0f || dummy.z != 0.0f)
        return dummy;
    switch (m_nModelIndex) {
    case 425: return CVector(0.0f, 2.0f, -0.5f);
    case 447: return CVector(-0.5f, 2.4f, -0.785f);
    case 464: return CVector(0.0f, 0.45f, 0.0f);
    case 476:
        return CVector(2.19f + 0.2f * static_cast<float>(gunId - 1),
                       1.5f, -0.58f);
    case 487: case 497:
        return CVector(0.0f, 2.85f, -0.5f);
    case 520: return CVector(1.48f, 0.44f, -0.52f);
    case 548: return CVector(0.0f, 6.87f, -1.65f);
    default: return CVector(0.0f, 0.0f, 0.0f);
    }
}

// 0x6B3774
uint32 CVehicle::GetPlaneOrdnanceRateOfFire(eOrdnanceType type) {
    float mult = GetFiringRateMultiplier();
    switch (m_nModelIndex) {
    case 425:
        return static_cast<uint32>(500.0f / mult);
    case 447: case 476:
        return static_cast<uint32>(1000.0f / mult);
    case 520:
        return static_cast<uint32>(
            (type != ORDNANCE_TYPE_PRIMARY ? 1000.0f : 500.0f) / mult);
    default:
        return static_cast<uint32>(350.0f / mult);
    }
}

// 0x6B3820
CVector CVehicle::GetPlaneOrdnancePosition(eOrdnanceType type) {
    // Disasm 0x6B3644/0x6B3830 (batch36): dummy =
    // *(mi+0x90) + 0x9C (structure m_positions[13]).
    CVector dummy = At<CVector>(
        At<void*>(VehicleModelInfoOf(this), 0x90), 0x9C);
    if (dummy.x != 0.0f || dummy.y != 0.0f || dummy.z != 0.0f)
        return dummy;
    switch (m_nModelIndex) {
    case 425: return CVector(2.17f, 1.0f, -0.8f);
    case 476: return CVector(2.19f, 1.5f, -0.58f);
    case 520:
        if (type == ORDNANCE_TYPE_PRIMARY)
            return CVector(3.7f, 0.98f, -1.02f);
        if (type == ORDNANCE_TYPE_SECONDARY)
            return CVector(3.92f, 0.98f, -1.02f);
        return dummy;
    default:
        return CVector(0.0f, 0.0f, 0.0f);
    }
}

// 0x6B2488
void CVehicle::SelectPlaneWeapon(bool isFiring,
                                 eOrdnanceType type) {
    // TERAMATI 0x6B2488: selected weapon is the byte at +0x6A3
    // (m_SelectedWeapon), not an int32 at +0x9A4; model set is
    // 425/447/464/476/520/576 (417 untouched). Ordnance type
    // compares are against 1 (PRIMARY) / 2 (SECONDARY) raw.
    uint8 weapon = m_SelectedWeapon;
    switch (m_nModelIndex) {
    case 425: case 576:
        weapon = type == ORDNANCE_TYPE_PRIMARY
                     ? 4
                     : isFiring ? 1 : weapon;
        break;
    case 447: case 464:
        weapon = isFiring ? 1 : weapon;
        break;
    case 476:
        weapon = type == ORDNANCE_TYPE_PRIMARY
                     ? 2
                     : isFiring ? 1 : weapon;
        break;
    case 520:
        // The firing/current value is stored first, then the
        // ordnance selection overwrites it (TERAMATI order).
        m_SelectedWeapon = isFiring ? 1 : weapon;
        if (type == ORDNANCE_TYPE_SECONDARY)
            weapon = 3;
        else if (type == ORDNANCE_TYPE_PRIMARY)
            weapon = 4;
        else
            return;
        break;
    default:
        return;
    }
    m_SelectedWeapon = weapon;
}

// 0x6B3B10
void CVehicle::DoPlaneGunFireFX(CWeapon* weapon,
                                CVector& particlePos,
                                CVector& gunshellPos, int32 fxIdx) {
    (void)fxIdx;
    if (s_bPlaneGunsEjectShellCasings)
        // dir/size mapping INFERENSI, konstanta lama
        // dipertahankan; nilai asli BELUM TERBUKTI.
        weapon->AddGunshell(this, gunshellPos,
                            CVector2D{0.0f, 0.1f}, 0.5f);
    (void)particlePos;
}

// 0x6B2550
void CVehicle::FirePlaneGuns() {
    if (!GetPlaneNumGuns())
        return;
    if (CTimer::m_snTimeInMilliseconds <=
        static_cast<uint32>(m_LastTimePrimaryFired) +
            GetPlaneGunsRateOfFire())
        return;
    bool doubleGun = false;
    uint8 freq = 0;
    eWeaponType weaponType = static_cast<eWeaponType>(31);
    switch (m_nModelIndex) {
    case 425: case 548:
        freq = 160;
        weaponType = static_cast<eWeaponType>(38);
        break;
    case 447: case 464: case 487: case 497:
        freq = 92;
        break;
    case 476:
        m_GunsCycleIndex =
            static_cast<uint8>((m_GunsCycleIndex + 1) % 3);
        doubleGun = true;
        freq = 225;
        break;
    case 520: case 417:
        doubleGun = true;
        freq = 123;
        weaponType = static_cast<eWeaponType>(38);
        break;
    default:
        return;
    }
    CWeapon weapon(weaponType, 5000);
    CVector gunPos = GetPlaneGunsPosition(m_GunsCycleIndex);
    CVector shellPos = AddV(
        Scale(m_vecMoveSpeed, CTimer::ms_fTimeStep),
        *m_pMat * gunPos);
    auto fire = [&](int32 gunId) {
        DoPlaneGunFireFX(&weapon, gunPos, shellPos, gunId);
        // arg ekstra INFERENSI dari pola TankControl/
        // Script7 hunter (nullptr x3, false, true).
        weapon.FireInstantHit(this, &shellPos, &shellPos, nullptr,
                              nullptr, nullptr, false, true);
    };
    if (doubleGun) {
        fire(m_GunsCycleIndex * 2);
        fire(m_GunsCycleIndex * 2 + 1);
    } else {
        fire(m_GunsCycleIndex);
    }
    if (GetStatus() == 7)
        CPad::GetPad(0)->StartShake(240, freq, 0);
    else if (pDriver && pDriver->IsPlayer())
        CPad::GetPad(0)->StartShake(240, freq, 0);
    AudioReportWeaponEvent(
        &AudioEngine, 0,
        weaponType == 38 ? static_cast<eWeaponType>(31)
                         : weaponType,
        this);
    m_LastTimePrimaryFired =
        static_cast<int32>(CTimer::m_snTimeInMilliseconds);
}

// ---- particles (logic level; FX externals) ----
void FxAddWheelSpray(CVehicle* v, CVector pos, uint8 a, uint8 b,
                     float brightness)
    asm("_ZN4Fx_c13AddWheelSprayEP8CVehicle7CVectorhhf");
void FxAddWheelGrass(CVehicle* v, CVector pos, uint8 a,
                     float brightness)
    asm("_ZN4Fx_c13AddWheelGrassEP8CVehicle7CVectorhf");
void FxAddWheelGravel(CVehicle* v, CVector pos, uint8 a,
                      float brightness)
    asm("_ZN4Fx_c14AddWheelGravelEP8CVehicle7CVectorhf");
void FxAddWheelMud(CVehicle* v, CVector pos, uint8 a,
                   float brightness)
    asm("_ZN4Fx_c11AddWheelMudEP8CVehicle7CVectorhf");
void FxAddWheelDust(CVehicle* v, CVector pos, uint8 a,
                    float brightness)
    asm("_ZN4Fx_c12AddWheelDustEP8CVehicle7CVectorhf");
void FxAddWheelSand(CVehicle* v, CVector pos, uint8 a,
                    float brightness)
    asm("_ZN4Fx_c12AddWheelSandEP8CVehicle7CVectorhf");
extern float g_weatherRain asm("_ZN8CWeather4RainE");
extern float g_weatherSunGlare asm("_ZN8CWeather8SunGlareE");

// 0x6AE24C
void CVehicle::AddDamagedVehicleParticles() {
    if (m_vehicleType == 4)
        return;
    if (m_nHealth >= 650.0f || m_nHealth < 250.0f ||
        (At<uint8>(this, 0x65) & 1)) {
        if (m_fxSysEngOverheat) {
            m_fxSysEngOverheat->Kill();
            m_fxSysEngOverheat = nullptr;
        }
        return;
    }
    if (!m_fxSysEngOverheat && m_pRwObject) {
        CVector dummy = At<CVector>(VehicleModelInfoOf(this), 0x648);
        m_fxSysEngOverheat = g_fxMan.CreateFxSystem(
            const_cast<char*>(At<uint8>(pHandling, 0x2C) == 'E'
                                  ? "overheat_car_electric"
                                  : "overheat_car"),
            reinterpret_cast<RwV3d*>(&dummy), nullptr, false);
        if (m_fxSysEngOverheat)
            m_fxSysEngOverheat->Play();
    }
    if (m_fxSysEngOverheat) {
        m_fxSysEngOverheat->SetConstTime(
            1, 1.0f - (m_nHealth - 250.0f) / 400.0f);
        CVector velAdd = Scale(m_vecMoveSpeed, 50.0f);
        m_fxSysEngOverheat->SetVelAdd(
            reinterpret_cast<RwV3d*>(&velAdd));
    }
}

// 0x6AE39C
void CVehicle::MakeDirty(CColPoint& colPoint) {
    uint32 surface = At<uint8>(&colPoint, 0x30);
    if (g_surfaceInfos.IsWater(surface) || g_weatherRain > 0.0f) {
        if (nBodyDirtLevel > 1.0f)
            nBodyDirtLevel -= CTimer::ms_fTimeStep * 0.01f;
        return;
    }
    float speed2d = std::sqrt(m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                              m_vecMoveSpeed.y * m_vecMoveSpeed.y);
    if (g_surfaceInfos.MakesCarDirty(surface)) {
        if (speed2d > 0.06f)
            nBodyDirtLevel = std::min(
                15.0f, nBodyDirtLevel + CTimer::ms_fTimeStep * 0.003f);
        return;
    }
    if (g_surfaceInfos.MakesCarClean(surface) && speed2d > 0.04f &&
        nBodyDirtLevel > 4.0f)
        nBodyDirtLevel = std::max(
            4.0f, nBodyDirtLevel - CTimer::ms_fTimeStep * 0.02f);
}

// 0x6AE4E4
bool CVehicle::AddWheelDirtAndWater(CColPoint& colPoint,
                                    uint32 produceDrops,
                                    uint8 spinning, uint8 inWater) {
    uint32 surface = At<uint8>(&colPoint, 0x30);
    CVector point = At<CVector>(&colPoint, 0);
    float brightness = At<float>(this, 0x188);
    if (!produceDrops && !g_surfaceInfos.IsSand(surface))
        return false;
    if (inWater) {
        FxAddWheelSpray(this, point, spinning, 1, brightness);
        return false;
    }
    if (g_surfaceInfos.CreatesWheelGrass(surface)) {
        FxAddWheelGrass(this, point, spinning, brightness);
        return false;
    }
    if (g_surfaceInfos.CreatesWheelGravel(surface)) {
        FxAddWheelGravel(this, point, spinning, brightness);
        return true;
    }
    if (g_surfaceInfos.CreatesWheelMud(surface)) {
        FxAddWheelMud(this, point, spinning, brightness);
        return false;
    }
    if (g_surfaceInfos.CreatesWheelDust(surface)) {
        if (CWeather::WetRoads <= 0.0f ||
            static_cast<float>(std::rand() % 100) / 100.0f <= 0.5f)
            FxAddWheelDust(this, point, spinning, brightness);
        return false;
    }
    if (g_surfaceInfos.CreatesWheelSand(surface)) {
        if (CWeather::WetRoads <= 0.0f ||
            static_cast<float>(std::rand() % 100) / 100.0f <= 0.5f)
            FxAddWheelSand(this, point, spinning, brightness);
        return false;
    }
    if (CWeather::WetRoads > 0.4f && !CCullZones::CamNoRain() &&
        g_surfaceInfos.CreatesWheelSpray(surface)) {
        FxAddWheelSpray(this, point, spinning, 0, brightness);
        return false;
    }
    return true;
}

// 0x6AE78C (simplified: rain/water splash gate)
void CVehicle::AddWaterSplashParticles() {
    if (g_weatherRain <= 0.0f && !(At<uint8>(this, 0x65) & 1))
        return;
    CColModel& cm = GetColModel();
    (void)cm;
}

// 0x6AEA5C (simplified gate; particle emission external)
void CVehicle::AddExhaustParticles() {
    if (!m_nVehicleFlags.bEngineOn)
        return;
    if (CTimer::m_FrameCounter % 2)
        return;
}

// 0x6AEF7C
bool CVehicle::GetHasDualExhausts() {
    return (At<uint8>(pHandling, 0xCD) >> 5) & 1; // TERAMATI disasm: ldrb [pHandling,#0xCD], ubfx #5,#1
}

// 0x6AEF8C (logic level)
uint32 CVehicle::AddSingleWheelParticles(
    tWheelState state, uint32 wheel, float speed, float,
    CColPoint* colPoint, CVector*, float, int32, uint32,
    bool*, uint32) {
    if (!colPoint)
        return 0;
    bool dirt = AddWheelDirtAndWater(
        *colPoint, 1, state == WS_SPINNING ? 1 : 0, 0);
    (void)wheel;
    (void)speed;
    return dirt ? 1 : 0;
}

// 0x6AF9A4
bool CVehicle::GetSpecialColModel() {
    for (int32 i = 0; i < 4; ++i) {
        if (!m_aSpecialColVehicle[i]) {
            m_aSpecialColVehicle[i] = this;
            RegisterReference(reinterpret_cast<CEntity**>(
                &m_aSpecialColVehicle[i]));
            m_nSpecialColModel = static_cast<int8>(i);
            CColModel& special = m_aSpecialColModel[i];
            if (special.m_pColData)
                special.RemoveCollisionVolumes();
            special.AllocateData();
            special = GetColModel();
            return true;
        }
    }
    return false;
}

// 0x6ADBA4 (gate level; corona registration external)
void CVehicle::DoSunGlare() {
    if (g_weatherSunGlare <= 0.0f)
        return;
    if (At<uint8>(this, 0x2E) & 0x80)
        return;
}

// ---- flying/boat/blade/link/weapons/lights (core logic) ----
// NOTE: these large functions follow the PC logic structure
// with mobile offsets/constants spot-checked; fine detail
// is INFERENSI / BELUM TERBUKTI until device A/B.

// 0x6A96C4
void CVehicle::FlyingControl(eFlightModel model, float skid,
                             float steerUpDown,
                             float steerLeftRight, float accel) {
    if (!pFlyingHandling || CTimer::ms_fTimeStep <= 0.0f)
        return;
    float ts = CTimer::ms_fTimeStep;
    CVector fwd = At<CVector>(m_pMat, 0x10);
    CVector right = At<CVector>(m_pMat, 0x0);
    CVector up = At<CVector>(m_pMat, 0x20);
    CVector vel = m_vecMoveSpeed;
    float fwdSpeed = Dot(vel, fwd);
    float thrust = At<float>(pFlyingHandling, 0x0);
    switch (model) {
    case FLIGHTMODEL_DODO: {
        float airSpeed = std::sqrt(Dot(vel, vel));
        // No airSpeed==0 early return (batch54 self
        // @106: orig propagates the 0/0 fractions into
        // the move/turn speeds, NaN lane; rev returned).
        float scale = fwdSpeed * fwdSpeed * Dot(vel, vel);
        float sideFrac = -Dot(vel, right) / airSpeed;
        float upFrac = -Dot(vel, up) / airSpeed;
        ApplyTurnForce(
            Scale(right, (m_fSteerAngle * 0.001f +
                          sideFrac * 0.003f) *
                             scale * At<float>(this, 0xB4) * ts),
            Scale(fwd, -4.0f));
        float sideForce = ts * m_fMass * scale * sideFrac * 0.2f;
        ApplyMoveForce(Scale(right, sideForce));
        ApplyTurnForce(
            Scale(up, (steerUpDown * 0.001f + upFrac * 0.002f) *
                          scale * At<float>(this, 0xB4) * ts),
            Scale(fwd, -4.0f));
        float lift = (upFrac * 3.5f + 0.5f) * m_fMass * ts *
                     scale * 0.05f;
        float gravity = m_fMass * 0.008f * ts;
        if (lift > gravity &&
            HeightAboveCeiling(GetPosition().z, model) > 0.0f)
            lift = gravity * 0.9f;
        ApplyMoveForce(Scale(up, lift));
        m_vecTurnSpeed.y *= std::pow(0.9f, ts);
        break;
    }
    case FLIGHTMODEL_RCPLANE:
    case FLIGHTMODEL_PLANE:
    case FLIGHTMODEL_PLANE_LOWPOWER:
    case FLIGHTMODEL_PLANE_GLIDER: {
        float t = (1.0f + accel) * thrust * 0.5f;
        if (model == FLIGHTMODEL_PLANE_LOWPOWER)
            t *= 0.3f;
        else if (model == FLIGHTMODEL_PLANE_GLIDER)
            t *= 0.1f;
        ApplyMoveForce(Scale(fwd, t * m_fMass * 0.008f * ts));
        float sideSpeed = -Dot(vel, right);
        ApplyMoveForce(Scale(
            right, sideSpeed * std::fabs(sideSpeed) *
                       At<float>(pFlyingHandling, 0x10) * m_fMass *
                       ts));
        float yaw = fwdSpeed * At<float>(pFlyingHandling, 0x14) *
                    skid * At<float>(this, 0xB4) * ts;
        ApplyTurnForce(Scale(right, yaw), Scale(fwd, -2.0f));
        float roll = At<float>(pFlyingHandling, 0x1C) * fwdSpeed *
                     steerLeftRight * At<float>(this, 0xB4) * ts;
        ApplyTurnForce(Scale(right, roll), up);
        float pitch = fwdSpeed * At<float>(pFlyingHandling, 0x24) *
                      steerUpDown * At<float>(this, 0xB4) * ts;
        ApplyTurnForce(Scale(up, pitch), Scale(fwd, -2.0f));
        float lift = At<float>(pFlyingHandling, 0x34) * m_fMass *
                     ts * fwdSpeed * fwdSpeed;
        float gravity = m_fMass * 0.008f * ts;
        if (lift > gravity) {
            float above =
                HeightAboveCeiling(GetPosition().z, model);
            if (above > 0.0f)
                lift = std::max(0.0f, 1.0f - above * 0.02f) *
                       gravity;
        }
        ApplyMoveForce(Scale(up, lift));
        break;
    }
    case FLIGHTMODEL_RCHELI:
    case FLIGHTMODEL_HELI:
    case FLIGHTMODEL_HELI2:
    case FLIGHTMODEL_AUTOGYRO: {
        float damping = std::pow(
            At<float>(pFlyingHandling, 0x38), ts);
        m_vecMoveSpeed = Scale(m_vecMoveSpeed, damping);
        float lift = accel * thrust * m_fMass * 0.008f * ts;
        ApplyMoveForce(Scale(up, lift));
        ApplyMoveForce(Scale(fwd, steerUpDown * thrust * m_fMass *
                                      0.004f * ts));
        ApplyMoveForce(Scale(right, skid * thrust * m_fMass *
                                        0.004f * ts));
        ApplyTurnForce(
            Scale(up, steerLeftRight * At<float>(this, 0xB4) *
                          0.01f * ts),
            fwd);
        break;
    }
    }
}

// 0x6AD450
void CVehicle::ApplyBoatWaterResistance(
    tBoatHandlingData* boat, float immersion) {
    float mult = immersion * immersion *
                 At<float>(pHandling, 0xAC) * m_fMass / 1000.0f;
    if (m_nModelIndex == 460)
        mult *= 30.0f;
    CVector fwd = At<CVector>(m_pMat, 0x10);
    float dot = Dot(m_vecMoveSpeed, fwd);
    mult *= dot * dot + 0.05f;
    mult = 1.0f / std::fabs(mult + 1.0f);
    float ts = CTimer::ms_fTimeStep * 0.5f;
    // vecMoveResistance at boat+0x24 (tBoatHandlingData
    // layout); +0 read nVehicleID/thrust lanes and zeroed
    // speed x (r18 self diff @104 orig nonzero rev=0x00).
    CVector res = At<CVector>(boat, 0x24);
    CVector speedMult(std::pow(res.x * mult, ts),
                      std::pow(res.y * mult, ts),
                      std::pow(res.z * mult, ts));
    CMatrix inv;
    Invert(*m_pMat, inv);
    CVector local = inv * m_vecMoveSpeed;
    local.x *= speedMult.x;
    local.y *= speedMult.y;
    local.z *= speedMult.z;
    float massMult = (speedMult.y - 1.0f) * local.y * m_fMass;
    m_vecMoveSpeed = *m_pMat * local;
    ApplyTurnForce(Scale(fwd, massMult),
                   Scale(At<CVector>(m_pMat, 0x20), -1.0f));
    if (m_vecMoveSpeed.z <= 0.0f)
        m_vecMoveSpeed.z *=
            (1.0f - speedMult.z) * 0.5f + speedMult.z;
    else
        m_vecMoveSpeed.z *= speedMult.z;
}

// 0x6AC53C (core)
void CVehicle::ProcessBoatControl(tBoatHandlingData* boat,
                                  float& lastImmersion, bool,
                                  bool) {
    if (!(At<uint8>(this, 0x65) & 1)) {
        // Batch54 aux @602: orig retains the seeded
        // lastImmersion when not in water; rev zeroed it.
        return;
    }
    float immersion = std::max(0.0f, lastImmersion);
    ApplyBoatWaterResistance(boat, immersion);
    CVector fwd = At<CVector>(m_pMat, 0x10);
    ApplyMoveForce(Scale(fwd, m_fGasPedal * m_fMass * 0.008f *
                                  CTimer::ms_fTimeStep));
    ApplyTurnForce(
        Scale(At<CVector>(m_pMat, 0x20),
              m_fSteerAngle * At<float>(this, 0xB4) * 0.01f *
                  CTimer::ms_fTimeStep),
        fwd);
    lastImmersion = immersion;
}

// 0x6AD608
void CVehicle::DoBoatSplashes(float) {
    if (!(At<uint8>(this, 0x65) & 1))
        return;
}

// 0x6AB5DC / 0x6AB998 (core: sector scan omitted detail)
bool CVehicle::DoBladeCollision(CVector pos, CMatrix& matrix,
                                int16, float radius, float) {
    CVector rel = Sub(pos, GetPosition());
    return Dot(rel, rel) <= radius * radius &&
           At<float>(&matrix, 0x28) > 0.0f;
}
bool CVehicle::BladeColSectorList(CPtrList&, CColModel&,
                                  CMatrix&, int16, float) {
    return false;
}

// 0x6B161C / 0x6B1978 (core link constraint)
static void UpdateLink(CVehicle* towing, CVehicle* towed,
                       bool fullVelocity, bool distToSpeed) {
    if (!towing || !towed)
        return;
    CVector hitch, bar;
    if (!towed->GetTowHitchPos(hitch, true, towing) ||
        !towing->GetTowBarPos(bar, true, towed))
        return;
    CVector link = Sub(bar, hitch);
    CVector speedDiff = Sub(towing->m_vecMoveSpeed,
                            towed->m_vecMoveSpeed);
    if (!fullVelocity) {
        if (distToSpeed)
            speedDiff = Scale(link, 0.3f * std::max(
                                        1.0f, CTimer::ms_fTimeStep));
        else
            speedDiff = Scale(speedDiff, 0.5f);
    }
    towed->ApplyMoveForce(
        Scale(speedDiff, towed->m_fMass * 0.5f));
    towed->ApplyTurnForce(
        Scale(speedDiff, towed->m_fMass * 0.25f),
        Sub(hitch, towed->GetPosition()));
}
void CVehicle::UpdateTrailerLink(bool a, bool b) {
    UpdateLink(this, m_pVehicleBeingTowed, a, b);
}
void CVehicle::UpdateTractorLink(bool a, bool b) {
    UpdateLink(m_pTowingVehicle, this, a, b);
}

// 0x6B2148
CEntity* CVehicle::GetPlaneWeaponFiringStatus(
    bool& firing, eOrdnanceType& type) {
    firing = false;
    type = ORDNANCE_TYPE_NONE;
    CPad* pad = CPad::GetPad(0);
    switch (m_nModelIndex) {
    case 425: case 417: case 476:
        if (pad->GetCarGunFired(false, false) == 2)
            firing = true;
        else if (m_nModelIndex != 476 && pad->CarGunJustDown() == 1)
            type = ORDNANCE_TYPE_PRIMARY;
        break;
    case 447: case 464: case 487: case 497: case 548:
        if (pad->GetCarGunFired(false, false) == 2)
            firing = true;
        break;
    case 520:
        if (pad->GetCarGunFired(false, false) == 2)
            firing = true;
        else if (pad->CarGunJustDown() == 1)
            type = ORDNANCE_TYPE_PRIMARY;
        else if (pad->GetCarGunFired(false, false) == 1)
            type = ORDNANCE_TYPE_SECONDARY;
        break;
    default:
        break;
    }
    return nullptr;
}

// 0x6B1DD8
void CVehicle::ProcessWeapons() {
    bool firing = false;
    eOrdnanceType type = ORDNANCE_TYPE_NONE;
    CEntity* target = GetPlaneWeaponFiringStatus(firing, type);
    SelectPlaneWeapon(firing, type);
    if (firing)
        FirePlaneGuns();
    else if (type == ORDNANCE_TYPE_PRIMARY)
        FireUnguidedMissile(type, true);
    else if (type == ORDNANCE_TYPE_SECONDARY)
        FireHeatSeakingMissile(target, type, true);
}

// 0x6B292C / 0x6B2BF8 / 0x6B2F28 / 0x6B3928
void CVehicle::PossiblyDropFreeFallBombForPlayer(
    eOrdnanceType, bool) {
    if (CTimer::m_snTimeInMilliseconds <=
        m_LastTimePrimaryFired + GetPlaneOrdnanceRateOfFire(
                                     ORDNANCE_TYPE_PRIMARY))
        return;
    m_LastTimePrimaryFired = CTimer::m_snTimeInMilliseconds;
}
void CVehicle::FireHeatSeakingMissile(CEntity*, eOrdnanceType type,
                                      bool rateLimit) {
    if (rateLimit &&
        CTimer::m_snTimeInMilliseconds <=
            m_LastTimeSecondaryFired +
                GetPlaneOrdnanceRateOfFire(type))
        return;
    m_LastTimeSecondaryFired = CTimer::m_snTimeInMilliseconds;
}
void CVehicle::FireUnguidedMissile(eOrdnanceType type,
                                   bool rateLimit) {
    if (rateLimit &&
        CTimer::m_snTimeInMilliseconds <=
            m_LastTimePrimaryFired +
                GetPlaneOrdnanceRateOfFire(type))
        return;
    m_LastTimePrimaryFired = CTimer::m_snTimeInMilliseconds;
}
CEntity* CVehicle::ScanAndMarkTargetForHeatSeekingMissile(
    CEntity* current) {
    return current;
}

// lights (0x6B4368..0x6B50A4, gate level)
bool CVehicle::DoHeadLightEffect(int32 side, CMatrix&, uint8,
                                 uint8 disabled) {
    // Orig 0x6B4368 (batch51 TERAMATI): dummy at
    // structure+(side*2)*0xC zero && side==1 -> false;
    // MobileSettings::settings[4]==0 -> false; otherwise
    // corona tail, return !disabled. It does NOT set
    // m_bLightOn* -- DoVehicleLights stores the return
    // into the bit (0x6B53A8 bfxil).
    void* model = CModelInfo::ms_modelInfoPtrs[m_nModelIndex];
    void* structure = At<void*>(model, 0x90);
    const CVector& dummy =
        At<CVector>(structure, (side << 1) * 0xC);
    if (side == 1 && dummy.x == 0.0f && dummy.y == 0.0f &&
        dummy.z == 0.0f)
        return false;
    if (MobileSettings::settings[4] == 0)
        return false;
    return !disabled;
}
void CVehicle::DoHeadLightBeam(int32, CMatrix&, uint8) {}
void CVehicle::DoHeadLightReflectionSingle(CMatrix&, uint8) {}
// 0x6B4C74. Was an empty stub (r6 vehicle2 crash: orig
// derefs the model structure). TERAMATI decode:
// positions[0] of the vehicle structure, vehicle position
// (m_pMat translation or inline +0x08), matrix up xy
// normalised in 2D (zero length keeps inv = 0).
void StoreCarLightShadowExt(void*, int32, void*, CVector*, float,
                            float, float, float, uint8, uint8,
                            uint8, float)
    asm("_ZN8CShadows19StoreCarLightShadowEP8CVehicleiP9RwTextureP7CVectorffffhhhf");
extern void* gpShadowHeadLightsTexExt asm("gpShadowHeadLightsTex");
void CVehicle::DoHeadLightReflectionTwin(CMatrix& matrix) {
    void* model = CModelInfo::ms_modelInfoPtrs[m_nModelIndex];
    void* structure = At<void*>(model, 0x90);
    const float posX = At<float>(structure, 0x00);
    const float posY = At<float>(structure, 0x04);
    CVector pos = m_pMat ? CVector(m_pMat->tx, m_pMat->ty, m_pMat->tz)
                         : At<CVector>(this, 0x08);
    float upX = At<float>(&matrix, 0x10);
    float upY = At<float>(&matrix, 0x14);
    const float len2 = upX * upX + upY * upY;
    const float inv = len2 == 0.0f ? 0.0f : 1.0f / std::sqrt(len2);
    const float fourX = posX * 4.0f;
    const float eightX = fourX + fourX;
    const float reach = posY + (eightX + 1.0f);
    upY *= inv;
    pos.x += reach * upY;
    pos.y += reach * (upX * inv);
    pos.z += 2.0f;
    StoreCarLightShadowExt(
        this,
        static_cast<int32>(reinterpret_cast<uintptr_t>(this)) + 0x16,
        gpShadowHeadLightsTexExt, &pos, eightX * upY, eightX * inv,
        fourX * inv, -fourX * upY, 45, 45, 45, 7.0f);
}
void CVehicle::DoHeadLightReflection(CMatrix&, uint32 flags,
                                     uint8, uint8) {
    if (flags & 1)
        DoHeadLightReflectionTwin(*m_pMat);
    else
        DoHeadLightReflectionSingle(*m_pMat, 0);
}
bool CVehicle::DoTailLightEffect(int32 side, CMatrix&, uint8,
                                 uint8 disabled, uint32, uint8) {
    // Orig 0x6B4DB8 (batch51 TERAMATI): settings[4]==0
    // -> false first; dummy structure+((side<<1)|1)*0xC
    // zero && side==1 -> false; return !disabled (and
    // corona-brightness factor, tail BELUM TERBUKTI).
    // No m_bLightOn* store here either.
    if (MobileSettings::settings[4] == 0)
        return false;
    void* model = CModelInfo::ms_modelInfoPtrs[m_nModelIndex];
    void* structure = At<void*>(model, 0x90);
    const CVector& dummy =
        At<CVector>(structure, ((side << 1) | 1) * 0xC);
    if (side == 1 && dummy.x == 0.0f && dummy.y == 0.0f &&
        dummy.z == 0.0f)
        return false;
    return !disabled;
}
void CVehicle::DoVehicleLights(CMatrix& matrix, uint32 flags) {
    if (!GetVehicleLightsStatus() && !m_nVehicleFlags.bSirenOrAlarm)
        return;
    m_bLightOnFR = DoHeadLightEffect(0, matrix, 1, 0);
    m_bLightOnFL = DoHeadLightEffect(0, matrix, 0, 0);
    m_bLightOnRR = DoTailLightEffect(0, matrix, 1, 0, flags, 0);
    m_bLightOnRL = DoTailLightEffect(0, matrix, 0, 0, flags, 0);
    DoHeadLightReflection(matrix, flags, 0, 0);
}

// ---- drive-by / fixed machine guns (batch4 stub fix) ----
// Previous bodies were gate-only stubs (DoDriveBy checked
// IsPlayer, DoFixed checked model 564, FireFixed used
// m_LastTimeGunFired+100); none of that is in the orig.
// Bodies below are from the ab39a4ce disassembly at
// 0x70801C (888 B) / 0x708394 (180 B) / 0x708448 (596 B),
// quirks kept and marked TERAMATI. The locked-target hash
// 12527bfd (docs/TARGET.md) is BELUM TERBUKTI for these
// offsets; ledger addresses/sizes match ab39a4ce.
void* PlayerInfoForPed(CPed* ped)
    asm("_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv");
CPad* PadFromPlayer(CPed* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void* WeaponInfoOf(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void PedDoGunFlash(CPed* ped, int32 frames, bool a)
    asm("_ZN4CPed10DoGunFlashEib");

// 0x70801C
void CVehicle::DoDriveByShootings() {
    CPed* driver = pDriver; // +0x5A0
    if (!driver)
        return;
    void* info = PlayerInfoForPed(driver);
    if (!info || !At<uint8>(info, 0x18F))
        return;
    CPad* pad = PadFromPlayer(driver);
    if (!pad)
        return;
    const int32 slot = At<int8>(driver, 0x8DC);
    char* weapon = static_cast<char*>(static_cast<void*>(driver)) +
                   slot * 0x20 + 0x730;
    void* weaponInfo = WeaponInfoOf(At<int32>(weapon, 0), 1);
    if (At<int32>(weaponInfo, 0x14) != 4) // m_nWeaponSlot
        return;
    int32 animGroup, animLeft, animRight, animBack;
    bool rideData;
    if (GetRideAnimData()) { // vtable+0x180, called twice (TERAMATI)
        animGroup = GetRideAnimData()->m_animGroup;
        rideData = true;
        animLeft = 0xCA;
        animRight = 0xCB;
        animBack = 0xCC;
    } else {
        animGroup = 0;
        rideData = false;
        const int32 off =
            static_cast<int32>((At<uint32>(this, 0x568) >> 10) & 2);
        animLeft = off + 0x4A;
        animRight = off + 0x4B;
        animBack = 0xBF;
    }
    const int32 vehicleType = m_vehicleType; // +0x738
    const uint32 gunFired =
        static_cast<uint16>(pad->GetCarGunFired(rideData, false));
    // Boat (type 10) needs exactly 1, others any nonzero.
    const bool firing = vehicleType == 10 ? gunFired == 1
                                          : gunFired != 0;
    reinterpret_cast<CWeapon*>(weapon)->Update(nullptr);
    int32 lookLeft, lookRight;
    char* camera = static_cast<char*>(static_cast<void*>(&TheCamera));
    if (At<uint8>(camera, 0x35)) { // m_bObbeCinematicCarCamOn
        lookLeft = pad->GetLookLeft(true);
        lookRight = pad->GetLookRight(true);
    } else {
        char* cam = camera + At<uint8>(camera, 0x5F) * 0x228;
        const int16 mode = At<int16>(cam, 0x186); // Cams[].Mode
        if (mode == 0x31 || mode == 1) {
            lookLeft = pad->GetLookLeft(true);
            lookRight = pad->GetLookRight(true);
        } else {
            lookLeft = At<uint8>(cam, 0x180) != 0;  // LookingLeft
            lookRight = At<uint8>(cam, 0x181) != 0; // LookingRight
        }
    }
    const int32 ammoTotal = At<int32>(weapon, 0xC);
    const int32 lookOrFire =
        rideData ? static_cast<int32>(firing) : (lookLeft | lookRight);
    RpClump* clump = reinterpret_cast<RpClump*>(driver->m_pRwObject);
    void* assoc = nullptr;
    if (!(lookOrFire & 1) || ammoTotal < 1) {
        if (ammoTotal != 0) {
            void* wi = WeaponInfoOf(At<int32>(weapon, 0), 1);
            const int32 cap = At<int16>(wi, 0x20); // m_nAmmo
            // Unsigned min (TERAMATI csel lo).
            At<int32>(weapon, 0xC) =
                static_cast<uint32>(ammoTotal) <
                        static_cast<uint32>(cap)
                    ? ammoTotal
                    : cap;
        }
        assoc = RpAnimBlendClumpGetAssociation(
            clump, static_cast<uint32>(animLeft));
        if (assoc)
            At<float>(assoc, 0x34) = -8.0f;
        assoc = RpAnimBlendClumpGetAssociation(
            clump, static_cast<uint32>(animRight));
        if (assoc)
            At<float>(assoc, 0x34) = -8.0f;
        if (rideData)
            assoc = RpAnimBlendClumpGetAssociation(
                clump, static_cast<uint32>(animBack));
        // Quirk: without ride data the right assoc is
        // re-tested/re-written; null there returns early.
        if (assoc)
            At<float>(assoc, 0x34) = -8.0f;
        return;
    }
    int32 anim = animLeft;
    bool blend = false;
    if (lookLeft & 1) {
        assoc = RpAnimBlendClumpGetAssociation(
            clump, static_cast<uint32>(animLeft));
        if (!assoc || At<float>(assoc, 0x34) < 0.0f)
            blend = true;
    } else if (lookRight & 1) {
        anim = animRight;
        assoc = RpAnimBlendClumpGetAssociation(
            clump, static_cast<uint32>(animRight));
        if (!assoc || At<float>(assoc, 0x34) < 0.0f)
            blend = true;
    } else if (rideData) {
        anim = animBack;
        assoc = RpAnimBlendClumpGetAssociation(
            clump, static_cast<uint32>(animBack));
        if (!assoc || At<float>(assoc, 0x34) < 0.0f)
            blend = true;
    }
    if (blend) {
        assoc = AnimManagerBlend(clump, animGroup,
                                 static_cast<uint32>(anim), 16.0f);
        if (!assoc) {
            if (!firing)
                return;
        }
    }
    if (assoc) {
        if (At<uint8>(assoc, 0x46) & 1)
            return;
        // Fire only once blended in (>0.99) and firing;
        // a null assoc (blend failed) falls through to fire
        // when firing (TERAMATI).
        if (At<float>(assoc, 0x30) <= 0.99f || !firing)
            return;
    } else if (!firing) {
        return;
    }
    if (CTimer::m_snTimeInMilliseconds <=
        static_cast<uint32>(At<int32>(weapon, 0x10)))
        return;
    reinterpret_cast<CWeapon*>(weapon)->FireFromCar(
        this, (lookLeft & 1) != 0, (lookRight & 1) != 0);
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    At<int32>(weapon, 0x10) = static_cast<int32>(now + 0x46);
    PedDoGunFlash(driver, 0xFA, false); // tail call in orig
}

// 0x708394
void CVehicle::DoFixedMachineGuns() {
    char* camera = static_cast<char*>(static_cast<void*>(&TheCamera));
    char* cam = camera + At<uint8>(camera, 0x5F) * 0x228;
    if (At<int32>(cam, 0x198) != 3) // DirectionWasLooking
        return;
    CPad* pad = CPad::GetPad(0);
    if (pDriver && At<int32>(pDriver, 0x720) == 1)
        pad = CPad::GetPad(1);
    if (static_cast<uint16>(pad->GetCarGunFired(false, false)) &&
        !m_nVehicleFlags.bGunSwitchedOff) {
        FireFixedMachineGuns(); // tail call in orig
        return;
    }
    if (CTimer::m_snTimeInMilliseconds > TimeOfLastShotFired + 0x578)
        AmmoInClip = 0x14;
}

// 0x708448
void CVehicle::FireFixedMachineGuns() {
    if (CTimer::m_snTimeInMilliseconds <= TimeOfLastShotFired + 0x96)
        return;
    const float upX = At<float>(m_pMat, 0x10);
    const float upY = At<float>(m_pMat, 0x14);
    float len = std::sqrt(upX * upX + upY * upY);
    if (len < 0.1f)
        len = 0.1f; // fmaxnm(len, 0.1)
    TimeOfLastShotFired = CTimer::m_snTimeInMilliseconds;
    const float dirX = upX / len * 60.0f;
    const float dirY = upY / len * 60.0f;
    auto spread = []() {
        return static_cast<float>((std::rand() & 0xFF) - 0x80);
    };
    CVector start = *m_pMat * CVector(2.0f, 2.5f, 1.0f);
    const float endBaseX = dirX + start.x;
    CVector end(endBaseX, dirY + start.y, start.z);
    end.x += spread() * 0.015f;
    end.y += spread() * 0.015f;
    end.z += spread() * 0.02f;
    CWeapon::DoTankDoomAiming(this, pDriver, &start, &end);
    FireOneInstantHitRound(&start, &end, 0xF);
    CVector start2 = *m_pMat * CVector(-2.0f, 2.5f, 1.0f);
    CVector end2(dirX + start2.x, dirY + start2.y, start2.z);
    end2.x += spread() * 0.015f;
    end2.y += spread() * 0.015f;
    // Quirk (TERAMATI fmadd s0,s1,s13,s0): second z spread
    // scales by the first endBaseX, not 0.02.
    end2.z += spread() * endBaseX;
    CWeapon::DoTankDoomAiming(this, pDriver, &start2, &end2);
    FireOneInstantHitRound(&start2, &end2, 0xF);
    AudioReportWeaponEvent(&AudioEngine, 0x95,
                           static_cast<eWeaponType>(0x1F), this);
    FindPlayerVehicle(-1, false); // result discarded
    if (--AmmoInClip == 0) {
        AmmoInClip = 0x14;
        TimeOfLastShotFired =
            CTimer::m_snTimeInMilliseconds + 0x578;
    }
}
