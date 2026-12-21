#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CAEVehicleAudioEntity — original Audio/AEVehicleAudioEntity.cpp
// (+ .h decl line 161, size 0x310). All 113 ledger symbols
// (112 unique addresses; C1/C2 alias at 0x4876F8) are
// reimplemented in AEVehicleAudioEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), main body 0x4876F8..0x496DD4 plus
// StaticInitialise 0x559450. Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// gta-reversed PC was used as a logic/name reference only.
//
// Base CAEAudioEntity (Audio/AEAudioEntity.h:64, size 0x90) is
// NOT reversed yet (its 2 ledger symbols UpdateParameters
// 0x46C204 and ~CAEAudioEntity 0x6F2FA4 belong to that class's
// batch); the layout-true declaration below is what this class
// needs. Vtable _ZTV14CAEAudioEntity @ 0x82F580 (size 0x18):
// one slot, UpdateParameters; the destructor is NOT virtual.
// CAEVehicleAudioEntity vtable @ 0x82F848 (size 0x18), same
// single slot overridden. There is no out-of-line
// ~CAEVehicleAudioEntity symbol in the original (dtor inlined),
// so it is defaulted here. The constructor (0x4876F8) only
// zeroes m_pGameEntity, ScratchSound.m_pPhysicalEntity,
// m_bInitialised and the skid twin-loop's physical-entity /
// in-use / sound-pointer fields, plus the two vtable pointers;
// everything else is left uninitialised (quirk, TERAMATI).
//
// DWARF Bool8/Int16/UInt32 etc. are spelled uint8/int16/uint32
// here (same ABI and mangling). AddAudioEvent's first parameter
// is DWARF tAudioEvent (= int32, cf. AudioEngine.h).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Vehicle.h defines an opaque CAEVehicleAudioEntity
//   (size 0x310, agrees) and Vehicle.cpp defines its destructor
//   out-of-line; Automobile.cpp asm-declares Initialise /
//   Terminate / Service / AddAudioEvent / GetVehicleTypeForAudio.
//   Replace all with this header.
// - Audio/AudioEngine.h forward-declares tVehicleAudioSettings
//   and AudioEngine.cpp asm-declares the statics below; two of
//   its asm labels have wrong length prefixes
//   (32s_pVehicleAudioSettingsForRadio /
//   24s_pPlayerAttachedForRadio; the real symbols are 31... /
//   25...). The declarations here supersede them.
// - Core/Physical.h defines a minimal CVehicle; this header
//   only forward-declares CVehicle/CPhysical/CPed/CPlayerPed/
//   cTransmission and the .cpp reaches their fields by raw
//   offset (names BELUM TERBUKTI unless noted).

class CEntity;
class CPhysical;
class CVehicle;
class CPed;
class CPlayerPed;
class cTransmission;
class CAEAudioEntity;

// CAESound (Audio/AESoundManager.h:86, size 0x80). Not reversed
// yet (37 ledger symbols); layout-true declaration with only
// the methods this class calls. No default-ctor symbol exists
// in the original, but the inlined default ctor is NOT trivial
// (TERAMATI disasm batch64): StartVehicleEngineSound 0x491964,
// PlayReverseSound 0x491A64 and PlaySkidSound 0x4898A8 all
// store xzr into the stack scratch's m_pPhysicalEntity (+0x10)
// unconditionally at entry, before any branch. Everything else
// (positions included) is left uninitialised. Modelling the
// ctor as trivial left that field as stack garbage in rev, and
// ~CAESound (0x483524: CleanUpOldReference on a non-null
// m_pPhysicalEntity) crashed on paths that never Initialise
// the scratch (StartVehicleEngineSound early-return /
// already-playing; device crash batch62+63).
class CAESound {
public:
    CAESound() : m_pPhysicalEntity(nullptr) {}
    CAESound(int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
             CVector position, float volume, float rollOff,
             float frequency, float doppler, uint8 frameDelay,
             uint16 environment, float frequencyVariance);
    CAESound(CAESound& other);
    ~CAESound();
    CAESound& operator=(CAESound& other);
    void Initialise(int16 bankSlot, int16 sound,
                    CAEAudioEntity* audioEntity, CVector position,
                    float volume, float rollOff, float frequency,
                    float doppler, uint8 frameDelay,
                    uint16 environment, float frequencyVariance,
                    int16 playTime);
    void SetPosition(CVector position);
    void StopSound();
    void StopSoundAndForget();
    void SetIndividualEnvironment(uint16 environment, uint16 a);
    void RegisterWithPhysicalEntity(CEntity* entity);

    int16 m_BankSlotID;          // 0x00
    int16 m_SoundID;             // 0x02
    uint8 m_pad04[0x4];
    CAEAudioEntity* m_pAudioEntity;   // 0x08
    CEntity* m_pPhysicalEntity;       // 0x10
    int32 m_AudioEvent;               // 0x18 (tAudioEvent)
    float m_ClientVariable;           // 0x1C
    float m_EmittedVolume;            // 0x20
    float m_RollOffFactor;            // 0x24
    float m_RelativeFrequency;        // 0x28
    float m_FrequencyVariance;        // 0x2C
    // Anonymous unions: original ScratchSound construction is
    // trivial and leaves positions uninitialised; repo CVector
    // NSDMI zeroed them (device A/B r8 fx_w5_ctor_fxsystem
    // @224 orig=c4 pattern rev=00).
    union { CVector m_Position; };          // 0x30
    union { CVector m_PositionLastFrame; }; // 0x3C
    uint32 m_FramePositionLastUpdated; // 0x48
    uint32 m_TimePositionUpdated;      // 0x4C
    uint32 m_TimeLastPositionUpdated;  // 0x50
    float m_fDistanceFromCamera;       // 0x54
    float m_fDistanceFromCameraLastFrame; // 0x58
    float m_Doppler;                   // 0x5C
    uint8 m_FrameDelay;                // 0x60
    uint8 m_pad61;
    uint16 m_Environment;              // 0x62
    int16 m_bCurrentlyInUse;           // 0x64 (Bool16)
    int16 m_bAudioHardwareAware;       // 0x66 (Bool16)
    int16 m_nPlayTime;                 // 0x68
    int16 m_bPhysicallyPlaying;        // 0x6A (Bool16)
    float m_ListenerVolume;            // 0x6C
    float m_RelativePlaybackFrequency; // 0x70
    int16 m_bRequestedStopped;         // 0x74 (Bool16)
    uint8 m_pad76[0x2];
    float m_fHeadroom;                 // 0x78
    int16 m_nLength;                   // 0x7C
    uint8 m_pad7E[0x2];
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAESound, 0x80);
VALIDATE_OFFSET(CAESound, m_pAudioEntity, 0x08);
VALIDATE_OFFSET(CAESound, m_Position, 0x30);
VALIDATE_OFFSET(CAESound, m_nLength, 0x7C);

// CAEAudioEntity (Audio/AEAudioEntity.h:64, size 0x90) — base,
// not reversed yet; declaration only (see header comment).
class CAEAudioEntity {
public:
    virtual void UpdateParameters(CAESound* sound, int16 playPosition);
    ~CAEAudioEntity();

    static int8* m_pAudioEventVolumes; // 0xC55B70

    CEntity* m_pGameEntity;  // 0x08
    CAESound ScratchSound;   // 0x10
};
VALIDATE_SIZE(CAEAudioEntity, 0x90);
VALIDATE_OFFSET(CAEAudioEntity, m_pGameEntity, 0x08);
VALIDATE_OFFSET(CAEAudioEntity, ScratchSound, 0x10);

// CAETwinLoopSoundEntity (Audio/AETwinLoopSoundManager.h:52,
// size 0xC8). Not reversed yet (15 ledger symbols);
// layout-true declaration with only the methods used here.
class CAETwinLoopSoundEntity : public CAEAudioEntity {
public:
    CAETwinLoopSoundEntity() = default;
    CAETwinLoopSoundEntity(int16 bankSlot, int16 firstSound,
                           int16 secondSound,
                           CAEAudioEntity* audioEntity,
                           uint16 minSwapTime, uint16 maxSwapTime,
                           int16 startPercentFirst,
                           int16 startPercentSecond);
    ~CAETwinLoopSoundEntity();
    void Initialise(int16 bankSlot, int16 firstSound,
                    int16 secondSound, CAEAudioEntity* audioEntity,
                    uint16 minSwapTime, uint16 maxSwapTime,
                    int16 startPercentFirst,
                    int16 startPercentSecond);
    void PlayTwinLoopSound(CVector position, float volume,
                           float frequency, float rollOff,
                           float doppler, uint16 environment);
    void UpdateTwinLoopSound(CVector position, float volume,
                             float frequency);
    void StopSoundAndForget();

    int16 m_BankSlotID;      // 0x90
    int16 m_FirstSoundID;    // 0x92
    int16 m_SecondSoundID;   // 0x94
    uint8 m_pad96[0x2];
    CAEAudioEntity* m_pAudioEntity; // 0x98
    int16 m_bCurrentlyInUse;        // 0xA0 (Bool16)
    int16 m_nFirstLength;           // 0xA2
    int16 m_nSecondLength;          // 0xA4
    uint16 m_MinSwapTime;           // 0xA6
    uint16 m_MaxSwapTime;           // 0xA8
    uint8 m_padAA[0x2];
    uint32 m_SwapTime;              // 0xAC
    uint8 m_bPlayingFirst;          // 0xB0 (Bool8)
    uint8 m_padB1;
    int16 m_StartPercentFirst;      // 0xB2
    int16 m_StartPercentSecond;     // 0xB4
    uint8 m_padB6[0x2];
    CAESound* m_pFirstSoundPtr;     // 0xB8
    CAESound* m_pSecondSoundPtr;    // 0xC0
};
VALIDATE_SIZE(CAETwinLoopSoundEntity, 0xC8);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_BankSlotID, 0x90);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_pFirstSoundPtr, 0xB8);

// tVehicleAudioSettings (AEVehicleAudioEntity.h:84, size 0x24).
struct tVehicleAudioSettings {
    int8 VehicleAudioType;        // 0x00
    uint8 m_pad01;
    int16 PlayerBank;             // 0x02
    int16 DummyBank;              // 0x04
    int8 BassSetting;             // 0x06
    uint8 m_pad07;
    float BassFactor;             // 0x08
    float EnginePitch;            // 0x0C
    int8 HornType;                // 0x10
    uint8 m_pad11[0x3];
    float HornPitch;              // 0x14
    int8 DoorType;                // 0x18
    int8 EngineUpgrade;           // 0x19
    int8 RadioStation;            // 0x1A
    int8 RadioType;               // 0x1B
    int8 VehicleAudioTypeForName; // 0x1C
    uint8 m_pad1D[0x3];
    float EngineVolumeOffset;     // 0x20
};
VALIDATE_SIZE(tVehicleAudioSettings, 0x24);
VALIDATE_OFFSET(tVehicleAudioSettings, PlayerBank, 0x02);
VALIDATE_OFFSET(tVehicleAudioSettings, EngineVolumeOffset, 0x20);

// tDummyEngineSlot (AEVehicleAudioEntity.h:111, size 0x04).
struct tDummyEngineSlot {
    int16 BankId;        // 0x00
    int16 NumberOfUsers; // 0x02
};
VALIDATE_SIZE(tDummyEngineSlot, 0x04);

// tEngineSound (AEVehicleAudioEntity.h:103, size 0x10).
struct tEngineSound {
    int16 EngineSoundType; // 0x00
    uint8 m_pad02[0x6];
    CAESound* SoundPtr;    // 0x08
};
VALIDATE_SIZE(tEngineSound, 0x10);
VALIDATE_OFFSET(tEngineSound, SoundPtr, 0x08);

// cVehicleParams (AEVehicleAudioEntity.h:122, size 0x60).
// pWheelState points at tWheelState (DWARF enum, 4 bytes:
// WS_ROLLING=0 WS_SPINNING=1 WS_SKIDDING=2 WS_LOCKED=3).
struct cVehicleParams {
    int32 nSpecificVehicleType;    // 0x00
    int32 nBaseVehicleType;        // 0x04
    uint8 bDistanceCalculated;     // 0x08 (Bool8)
    uint8 m_pad09[0x3];
    float fDistSqr;                // 0x0C
    CVehicle* pVehicle;            // 0x10
    cTransmission* pTransmission;  // 0x18
    uint32 nModelIndexMinusOffset; // 0x20
    float fSpeed;                  // 0x24
    int16 ThisAccel;               // 0x28
    int16 ThisBrake;               // 0x2A
    float fAbsSpeed;               // 0x2C
    float fZOverSpeed;             // 0x30
    float fSpeedRatio;             // 0x34
    float* p_fGasPedalAudioRevs;   // 0x38
    float fPrevSpeed;              // 0x40
    uint8 RealGear;                // 0x44
    uint8 bHandbrakeOn;            // 0x45 (Bool8)
    uint8 m_pad46[0x2];
    float fRealRevsRatio;          // 0x48
    float fWheelSpin;              // 0x4C
    int16 NumGears;                // 0x50
    uint8 NumDriveWheelsOnGround;          // 0x52
    uint8 NumDriveWheelsOnGroundLastFrame; // 0x53
    uint8 m_pad54[0x4];
    int32* pWheelState;            // 0x58 (tWheelState*)
};
VALIDATE_SIZE(cVehicleParams, 0x60);
VALIDATE_OFFSET(cVehicleParams, pVehicle, 0x10);
VALIDATE_OFFSET(cVehicleParams, pWheelState, 0x58);

class CAEVehicleAudioEntity : public CAEAudioEntity {
public:
    CAEVehicleAudioEntity(); // 0x4876F8
    ~CAEVehicleAudioEntity() = default; // inlined in original

    void AddAudioEvent(int32, float);
    void AddAudioEvent(int32, CEntity *);
    virtual void UpdateParameters(CAESound *, int16);
    static void StaticInitialise();
    static void StaticService();
    static tVehicleAudioSettings * StaticGetPlayerVehicleAudioSettingsForRadio();
    static void DisableHelicoptors();
    static void EnableHelicoptors();
    void Initialise(CEntity *);
    void Terminate();
    void Service();
    int16 GetVehicleTypeForAudio();
    uint8 GetAudioGear() { return m_AudioGear; }
    int16 GetPlayerEngineBank() { return m_PlayerEngineBank; }
    uint32 GetTimeACStopped() { return m_TimeACStopped; }
    int16 GetACPlayPositionWhenStopped() { return m_ACPlayPositionWhenStopped; }
    int16 GetACPlayPercentWhenStopped() { return m_ACPlayPercentWhenStopped; }
    void PlayerAboutToExitVehicleAsDriver();
    void DisableHelicoptor();
    void EnableHelicoptor();
    void TurnOnRadioForVehicle();
    void TurnOffRadioForVehicle();
    void ProcessVehicle(CPhysical *);
    void ProcessDummyVehicleEngine(cVehicleParams &);
    void ProcessPlayerVehicleEngine(cVehicleParams &);
    void ProcessDummyStateTransition(int16, float, cVehicleParams &);
    void ProcessVehicleSkidding(cVehicleParams &);
    void ProcessVehicleRoadNoise(cVehicleParams &);
    void ProcessVehicleFlatTyre(cVehicleParams &);
    void ProcessReverseGear(cVehicleParams &);
    void CancelVehicleEngineSound(int16);
    void UpdateVehicleEngineSound(int16, float, float);
    void StartVehicleEngineSound(int16, float, float);
    float GetVolumeForDummyIdle(float, float);
    float GetFrequencyForDummyIdle(float, float);
    float GetVolumeForDummyRev(float, float);
    float GetFrequencyForDummyRev(float, float);
    void PlaySkidSound(int16, float, float);
    void PlayRoadNoiseSound(int16, float, float);
    void PlayFlatTyreSound(int16, float, float);
    void PlayReverseSound(int16, float, float);
    void UpdateGasPedalAudio(CVehicle *, int32);
    int16 RequestNewPlayerCarEngineSound(int16, float, float);
    void JustGotInVehicleAsDriver();
    void JustGotOutOfVehicleAsDriver();
    void JustWreckedVehicle();
    uint8 CopHeli();
    void GetAccelAndBrake(cVehicleParams &);
    uint8 JustFinishedAccelerationLoop();
    tVehicleAudioSettings GetVehicleAudioSettings(int16);
    float GetFreqForPlayerEngineSound(cVehicleParams &, int16);
    float GetFreqForIdle(float);
    float GetVolForPlayerEngineSound(cVehicleParams &, int16);
    float GetVehicleDriveWheelSkidValue(CVehicle *, int32, float, cTransmission *, float);
    float GetVehicleNonDriveWheelSkidValue(CVehicle *, int32, cTransmission *, float);
    uint8 IsAccInhibitedBackwards(cVehicleParams &);
    uint8 IsAccInhibited(cVehicleParams &);
    uint8 IsAccInhibitedForLowSpeed(cVehicleParams &);
    uint8 IsAccInhibitedForTime();
    void InhibitAccForTime(uint32);
    uint8 IsCrzInhibitedForTime();
    void InhibitCrzForTime(uint32);
    void ProcessRainOnVehicle(cVehicleParams &);
    void ProcessNitro(cVehicleParams &);
    void ProcessAircraft(cVehicleParams &);
    CVector GetAircraftNearPosition();
    void PlayAircraftSound(int16, int16, int16, float, float);
    void ProcessPlayerJet(cVehicleParams &);
    void ProcessPlayerProp(cVehicleParams &);
    void ProcessPlayerHeli(cVehicleParams &);
    void ProcessPlayerSeaPlane(cVehicleParams &);
    void ProcessDummyJet(cVehicleParams &);
    void ProcessDummyProp(cVehicleParams &);
    void ProcessAIProp(cVehicleParams &);
    void ProcessDummyHeli(cVehicleParams &);
    void ProcessAIHeli(cVehicleParams &);
    void ProcessDummySeaPlane(cVehicleParams &);
    void ProcessGenericJet(uint8, cVehicleParams &, float, float, float, float, float);
    void ProcessPlayerBicycle(cVehicleParams &);
    void ProcessDummyBicycle(cVehicleParams &);
    void PlayBicycleSound(int16, int16, int16, float, float);
    float GetBaseVolumeForBicycleTyre(float);
    float GetFlyingMetalVolume(CPhysical *);
    void ProcessVehicleSirenAlarmHorn(cVehicleParams &);
    void GetHornState(uint8 *, cVehicleParams &);
    void GetSirenState(uint8 *, uint8 *, cVehicleParams &);
    void PlayHornOrSiren(uint8, uint8, uint8, cVehicleParams &);
    void ProcessBoatEngine(cVehicleParams &);
    void UpdateBoatSound(int16, int16, int16, float, float);
    void StopGenericEngineSound(int16);
    void ProcessBoatMovingOverWater(cVehicleParams &);
    void ProcessDummyTrainEngine(cVehicleParams &);
    void ProcessPlayerTrainEngine(cVehicleParams &);
    void UpdateTrainSound(int16, int16, int16, float, float);
    void ProcessTrainTrackSound(cVehicleParams &);
    void ProcessPlayerTrainBrakes(cVehicleParams &);
    void PlayTrainBrakeSound(int16, float, float);
    void ProcessSpecialVehicle(cVehicleParams &);
    void ProcessDummyRCPlane(cVehicleParams &);
    void ProcessPlayerRCPlane(cVehicleParams &);
    void ProcessDummyRCHeli(cVehicleParams &);
    void ProcessPlayerRCHeli(cVehicleParams &);
    void ProcessDummyRCCar(cVehicleParams &);
    void ProcessPlayerRCCar(cVehicleParams &);
    void ProcessDummyHovercraft(cVehicleParams &);
    void ProcessPlayerHovercraft(cVehicleParams &);
    void ProcessDummyGolfCart(cVehicleParams &);
    void ProcessPlayerGolfCart(cVehicleParams &);
    void ProcessPlayerCombine(cVehicleParams &);
    void ProcessEngineDamage(cVehicleParams &);
    void UpdateGenericVehicleSound(int16, int16, int16, int16, float, float, float);
    void ProcessMovingParts(cVehicleParams &);
    // All four are static in the original (TERAMATI
    // disasm: bank/slot arrives in w0, no this --
    // RequestBankSlot 0x488C94 mov w19,w0; DemandBankSlot
    // 0x489154; StoppedUsingBankSlot 0x4890E0;
    // DoesBankSlotContainThisBank 0x48911C). Declaring
    // them as members shifted every argument by one
    // register at rev call sites (batch44
    // ba_vehicle_request_bank orig bank=low32(this)).
    static int16 RequestBankSlot(int16);
    static void StoppedUsingBankSlot(int16);
    static uint8 DoesBankSlotContainThisBank(int16, int16);
    static int16 DemandBankSlot(int16);

    static CPlayerPed* s_pPlayerDriver;            // 0xBB6428
    static CPlayerPed* s_pPlayerAttachedForRadio;  // 0xBB6430
    static tDummyEngineSlot s_DummyEngineSlots[10]; // 0xBB63F0
    static tVehicleAudioSettings* s_pVehicleAudioSettingsForRadio; // 0xBB6418
    static int16 s_NextDummyEngineSlot;            // 0xBB6420
    static uint8 s_HelicoptorsDisabled;            // 0xBB6422 (Bool8)

    int16 m_nStallCounter;                 // 0x90
    uint8 m_pad92[0x2];
    tVehicleAudioSettings m_VehicleAudioSetting; // 0x94
    uint8 m_bInitialised;                  // 0xB8 (Bool8)
    uint8 m_bPlayerDriven;                 // 0xB9
    uint8 m_bPlayerOnlyAttached;           // 0xBA
    uint8 m_bPlayerDriverAboutToExit;      // 0xBB
    uint8 m_bWreckedVehicle;               // 0xBC
    int8 m_State;                          // 0xBD
    uint8 m_AudioGear;                     // 0xBE
    uint8 m_padBF;
    float m_CrzCount;                      // 0xC0
    uint8 m_bSingleGear;                   // 0xC4 (Bool8)
    uint8 m_padC5;
    int16 m_nRainHitCount;                 // 0xC6
    int16 m_nStalledCount;                 // 0xC8
    uint8 m_padCA[0x2];
    uint32 m_nSwapStalledTime;             // 0xCC
    uint8 m_bSilentStalled;                // 0xD0 (Bool8)
    uint8 m_bHelicoptorDisabled;           // 0xD1
    uint8 m_bHornOn;                       // 0xD2
    uint8 m_bSirenOn;                      // 0xD3
    uint8 m_bFastSirenOn;                  // 0xD4
    uint8 m_padD5[0x3];
    float m_HornVolume;                    // 0xD8
    uint8 m_bUsesSiren;                    // 0xDC (Bool8)
    uint8 m_padDD[0x3];
    uint32 m_TimeSplashLastTriggered;      // 0xE0
    uint32 m_TimeBeforeAllowAccelerate;    // 0xE4
    uint32 m_TimeBeforeAllowCruise;        // 0xE8
    float m_fEventVolume;                  // 0xEC
    int16 m_DummyEngineBank;               // 0xF0
    int16 m_PlayerEngineBank;              // 0xF2
    int16 m_DummySlot;                     // 0xF4
    uint8 m_padF6[0x2];
    tEngineSound m_EngineSounds[12];       // 0xF8
    uint32 m_TimeLastServiced;             // 0x1B8
    int16 m_ACPlayPositionThisFrame;       // 0x1BC
    int16 m_ACPlayPositionLastFrame;       // 0x1BE
    int16 m_FramesAgoACLooped;             // 0x1C0
    int16 m_ACPlayPercentWhenStopped;      // 0x1C2
    uint32 m_TimeACStopped;                // 0x1C4
    int16 m_ACPlayPositionWhenStopped;     // 0x1C8
    int16 m_SurfaceSoundID;                // 0x1CA
    uint8 m_pad1CC[0x4];
    CAESound* m_SurfaceSoundPtr;           // 0x1D0
    int16 m_RoadNoiseSoundID;              // 0x1D8
    uint8 m_pad1DA[0x6];
    CAESound* m_RoadNoiseSoundPtr;         // 0x1E0
    int16 m_FlatTyreSoundID;               // 0x1E8
    uint8 m_pad1EA[0x6];
    CAESound* m_FlatTyreSoundPtr;          // 0x1F0
    int16 m_ReverseSoundID;                // 0x1F8
    uint8 m_pad1FA[0x6];
    CAESound* m_ReverseSoundPtr;           // 0x200
    int16 m_HornSoundID;                   // 0x208
    uint8 m_pad20A[0x6];
    CAESound* m_HornSoundPtr;              // 0x210
    CAESound* m_SirenSoundPtr;             // 0x218
    CAESound* m_FastSirenSoundPtr;         // 0x220
    CAETwinLoopSoundEntity m_SkidSound;    // 0x228
    float m_CurrentRotorFrequency;         // 0x2F0
    float m_CurrentDummyEngineVolume;      // 0x2F4
    float m_CurrentDummyEngineFrequency;   // 0x2F8
    float m_fMovingPartSmoothedSpeed;      // 0x2FC
    float m_fFadeIn;                       // 0x300
    float m_fFadeOut;                      // 0x304
    uint8 m_bNitroOnLastFrame;             // 0x308 (Bool8)
    uint8 m_pad309[0x3];
    float m_CurrentNitroRatio;             // 0x30C
};
VALIDATE_SIZE(CAEVehicleAudioEntity, 0x310);
VALIDATE_OFFSET(CAEVehicleAudioEntity, m_nStallCounter, 0x90);
VALIDATE_OFFSET(CAEVehicleAudioEntity, m_VehicleAudioSetting, 0x94);
VALIDATE_OFFSET(CAEVehicleAudioEntity, m_bInitialised, 0xB8);
VALIDATE_OFFSET(CAEVehicleAudioEntity, m_EngineSounds, 0xF8);
VALIDATE_OFFSET(CAEVehicleAudioEntity, m_SurfaceSoundPtr, 0x1D0);
VALIDATE_OFFSET(CAEVehicleAudioEntity, m_SkidSound, 0x228);
VALIDATE_OFFSET(CAEVehicleAudioEntity, m_CurrentNitroRatio, 0x30C);
#pragma GCC diagnostic pop
