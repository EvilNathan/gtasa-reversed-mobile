#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CAudioEngine — Audio/AudioEngine.cpp (+ Initialise in
// Audio/AudioEngineInit_overlay.cpp, Save/Load in
// SaveLoad/savegame_overlay.cpp) in the original. All 87 ledger
// CAudioEngine symbols plus the 2 free functions from the same TU
// (IsPostLoading/SetPostLoadingTimer) are reimplemented in
// AudioEngine.cpp from the arm64 disassembly of the locked target
// build (0x49A900..0x49BBDC, 0x5586F4, 0x57B868, 0x57C634).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF AudioEngine.h:124, byte_size 0x2F50): the engine
// embeds the frontend/script/collision/pedless/door audio
// entities; those classes are not reversed yet, so they are
// opaque pads of the exact DWARF size with only the methods
// CAudioEngine calls declared (original mangled names). The
// track managers + hardware + sound manager are globals, also
// opaque pads of their nm sizes.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Physical.h defines a minimal CAudioEngine (ReportCollision
//   + ReportMissionAudioEvent) and extern AudioEngine; it cannot
//   be included together with this header. Signatures match.
// - CAEVehicleAudioEntity is another worker's class; only its
//   statics/method used here are declared, as asm-labelled
//   externals in AudioEngine.cpp, to avoid a class redefinition.
// - Core/Stats.cpp, Core/Camera.cpp, Animation/CutsceneMgr.cpp
//   and Objects/Object.cpp asm-declare CAudioEngine methods /
//   the AudioEngine global; the real declarations below
//   supersede them (same mangled names).

class CEntity;
class CPhysical;
class CPed;
class CObject;
class CVehicle;
struct tVehicleAudioSettings;
enum eWeaponType : int32; // values BELUM TERBUKTI (Physical.h)

using GxtChar = uint16; // INFERENSI width; return type only
using tAudioEvent = int32; // INFERENSI; mangling unaffected

// tBeatInfo (DWARF IOPAudioRPC.h:97, byte_size 0xAC).
struct tBeatInfoBeat {
    uint8 m_pad[0x8]; // 20 entries fill BeatWindow 0x00..0xA0
};
VALIDATE_SIZE(tBeatInfoBeat, 0x8);

struct tBeatInfo {
    tBeatInfoBeat BeatWindow[20]; // 0x00
    int32 bBeatInfoPresent;       // 0xA0
    int32 BeatTypeThisFrame;      // 0xA4
    int32 BeatNumber;             // 0xA8
};
VALIDATE_SIZE(tBeatInfo, 0xAC);
VALIDATE_OFFSET(tBeatInfo, bBeatInfoPresent, 0xA0);
VALIDATE_OFFSET(tBeatInfo, BeatNumber, 0xA8);

// --- Embedded entities (opaque, DWARF sizes) ---

class CAEFrontendAudioEntity { // 0xB8..0x300 in CAudioEngine
public:
    void AddAudioEvent(int32 event, float a, float b);
    uint8 IsLoadingTuneActive();
    uint8 IsRadioTuneSoundActive();
    void Reset();

private:
    uint8 m_pad[0x248];
};
VALIDATE_SIZE(CAEFrontendAudioEntity, 0x248);

class CAEScriptAudioEntity { // 0x300..0x5A8
public:
    void Service();
    void Reset();
    void PreloadMissionAudio(uint8 slot, int32 event);
    uint8 GetMissionAudioLoadingStatus(uint8 slot);
    void PlayLoadedMissionAudio(uint8 slot);
    uint8 IsMissionAudioSampleFinished(uint8 slot);
    tAudioEvent GetMissionAudioEvent(uint8 slot);
    CVector* GetMissionAudioPosition(uint8 slot);
    void ClearMissionAudio(uint8 slot);
    void SetMissionAudioPosition(uint8 slot, CVector& position);
    void AttachMissionAudioToPhysical(uint8 slot, CPhysical* physical);
    void ReportMissionAudioEvent(uint16 event, CVector& position);
    void ReportMissionAudioEvent(uint16 event, CPhysical* physical,
                                 float a, float b);

private:
    uint8 m_pad[0x2A8];
};
VALIDATE_SIZE(CAEScriptAudioEntity, 0x2A8);

class CAECollisionAudioEntity { // 0x5A8..0x2D48
public:
    void Service();
    void Reset();
    void InitialisePostLoading();
    void ReportCollision(CEntity* entityA, CEntity* entityB,
                         uint8 surfaceA, uint8 surfaceB,
                         CVector& position, CVector* normal,
                         float volume, float factor, uint8 a, uint8 b);
    void ReportBulletHit(CEntity* entity, uint8 surface,
                         CVector& position, float volume);
    void ReportObjectDestruction(CEntity* entity);
    void ReportGlassCollisionEvent(int32 event, CVector& position,
                                  uint32 a);
    void ReportWaterSplash(CPhysical* physical, float volume,
                           uint8 a);
    void ReportWaterSplash(CVector position, float volume);

private:
    uint8 m_pad[0x27A0];
};
VALIDATE_SIZE(CAECollisionAudioEntity, 0x27A0);

class CAEGlobalWeaponAudioEntity { // heap, 0xC8 (new in InitialisePostLoading)
public:
    void AddAudioEvent(int32 event, eWeaponType weapon,
                       CPhysical* physical);
    void ServiceAmbientGunFire();

private:
    uint8 m_pad[0xC8];
};
VALIDATE_SIZE(CAEGlobalWeaponAudioEntity, 0xC8);

// Base of the global weapon entity; Initialise/Reset are called
// on it directly (TERAMATI 0x49ACC8 / 0x49AF54).
class CAEWeaponAudioEntity {
public:
    void Initialise();
    void Reset();
};

class CAEPedlessSpeechAudioEntity { // 0x2D50..0x2EB0
public:
    void Initialise();
    void AddSayEvent(int32 event, int16 a, CEntity* entity,
                     uint32 b, float volume, uint8 c, uint8 d,
                     uint8 e);

private:
    uint8 m_pad[0x160];
};
VALIDATE_SIZE(CAEPedlessSpeechAudioEntity, 0x160);

class CAEDoorAudioEntity { // 0x2EB0..0x2F50
public:
    void AddAudioEvent(int32 event, CPhysical* physical);

private:
    uint8 m_pad[0xA0];
};
VALIDATE_SIZE(CAEDoorAudioEntity, 0xA0);

// Static-only entities CAudioEngine pokes.
class CAEWeatherAudioEntity {
public:
    static void StaticReset();
};
class CAEPedSpeechAudioEntity {
public:
    static void StaticInitialise();
    static void Service();
    static void Reset();
};
class CAEPoliceScannerAudioEntity {
public:
    static void Service();
    static void Reset();
    static void DisableScanner(uint8 a, uint8 b);
    static void EnableScanner();
    static void StopScanner(uint8 a);
};

// --- Global managers (opaque, nm sizes) ---

class CAEAudioHardware { // AEAudioHardware 0xBA9640, size 0xD98
public:
    uint8 Initialise();
    void Terminate();
    void Service();
    int32 GetTrackPlayTime();
    void GetChannelPlayTimes(int16 channel, int16* times);
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot);
    void LoadSoundBank(uint16 bank, int16 slot);
    void LoadSound(uint16 bank, uint16 sound, int16 slot);
    void GetBeatInfo(tBeatInfo* info);
    float GetEffectsFaderScalingFactor();
    void SetMusicFaderScalingFactor(float factor);
    void SetEffectsFaderScalingFactor(float factor);
    void SetStreamFaderScalingFactor(float factor);
    void SetNonStreamFaderScalingFactor(float factor);
    void SetMusicMasterScalingFactor(float factor);
    void SetEffectsMasterScalingFactor(float factor);
    void DisableEffectsLoading();
    void EnableEffectsLoading();
    void PauseAllSounds();
    void ResumeAllSounds();

private:
    uint8 m_pad[0xD98];
};
VALIDATE_SIZE(CAEAudioHardware, 0xD98);
extern CAEAudioHardware AEAudioHardware; // 0xBA9640

class CAESoundManager { // AESoundManager 0xBAC900, size 0x9AE0
public:
    uint8 Initialise();
    void Terminate();
    void Service();
    void Reset();
    void PauseManually(uint8 pause);

private:
    uint8 m_pad[0x9AE0];
};
VALIDATE_SIZE(CAESoundManager, 0x9AE0);
extern CAESoundManager AESoundManager; // 0xBAC900

class CAERadioTrackManager { // AERadioTrackManager 0x884EB0, size 0x370
public:
    void Initialise(int32 channel);
    void Service(int32 trackPlayTime);
    void Reset();
    void ResetStatistics();
    uint8 IsRadioOn();
    uint8 IsVehicleRadioActive();
    void StartRadio(int8 station, int8 a, float b, uint8 c);
    void StartRadio(tVehicleAudioSettings* settings);
    void StopRadio(tVehicleAudioSettings* settings, uint8 a);
    void RetuneRadio(int8 station);
    void SetRadioAutoRetuneOnOff(uint8 on);
    void SetBassEnhanceOnOff(uint8 on);
    void SetBassSetting(int8 setting, float a);
    void InitialiseRadioStationID(int8 station);
    uint8 HasRadioRetuneJustStarted();
    GxtChar* GetRadioStationName(int8 station);
    void GetRadioStationNameKey(int8 station, char* key);
    int32* GetRadioStationListenTimes();
    void DisplayRadioStationName();
    int8 GetCurrentRadioStationID();

private:
    uint8 m_pad[0x370];
};
VALIDATE_SIZE(CAERadioTrackManager, 0x370);
extern CAERadioTrackManager AERadioTrackManager; // 0x884EB0

class CAECutsceneTrackManager { // AECutsceneTrackManager 0x868898, size 0x34
public:
    void Service(int32 trackPlayTime);
    uint8 IsCutsceneTrackActive();
    int8 GetCutsceneTrackStatus();
    void PreloadCutsceneTrack(int16 track, uint8 a);
    void PreloadBeatTrack(int16 track, uint8 a);
    void PlayPreloadedCutsceneTrack();
    void StopCutsceneTrack();
    void PauseTrack(uint8 pause);

private:
    uint8 m_pad[0x34];
};
VALIDATE_SIZE(CAECutsceneTrackManager, 0x34);
extern CAECutsceneTrackManager AECutsceneTrackManager; // 0x868898

class CAEAmbienceTrackManager { // AEAmbienceTrackManager 0x86797C, size 0x38
public:
    void Service(int32 trackPlayTime);
    void Reset();
    uint8 IsAmbienceTrackActive();
    uint8 IsAmbienceRadioActive();
    void StopAmbienceTrack();
    void StopSpecialMissionAmbienceTrack();

    uint8 m_bOverrideRadio; // 0x00 (DoesAmbienceTrackOverrideRadio reads it)
    uint8 m_pad[0x37];
};
VALIDATE_SIZE(CAEAmbienceTrackManager, 0x38);
VALIDATE_OFFSET(CAEAmbienceTrackManager, m_bOverrideRadio, 0x0);
extern CAEAmbienceTrackManager AEAmbienceTrackManager; // 0x86797C

class CAudioEngine {
public:
    uint8 m_bPlayingMissionCompleteTrack;  // 0x00
    uint8 m_bStoppingMissionCompleteTrack; // 0x01
    int8 m_nActiveRadioStationBeforeCutscene; // 0x02
    uint8 m_pad03;                         // 0x03
    int32 m_nAudioStreamClientHandle;      // 0x04
    tBeatInfo m_BeatInfo;                  // 0x08 (0xAC, pad to 0xB8)
    uint8 m_padB4[0x4];                    // 0xB4
    CAEFrontendAudioEntity m_FrontendAudioEntity;   // 0xB8
    CAEScriptAudioEntity m_ScriptAudioEntity;       // 0x300
    CAECollisionAudioEntity m_CollisionAudioEntity; // 0x5A8
    CAEGlobalWeaponAudioEntity* m_pGlobalWeaponAudioEntity; // 0x2D48
    CAEPedlessSpeechAudioEntity m_PedlessSpeechAudioEntity; // 0x2D50
    CAEDoorAudioEntity m_GlobalDoorAudioEntity;             // 0x2EB0

    ~CAudioEngine(); // 0x49BB2C (ctor inlined in original, no symbol)
    uint8 Initialise();          // 0x5586F4
    void Service();              // 0x49A900
    void ServiceLoadingTune(float factor); // 0x49AB14
    uint8 IsLoadingTuneActive(); // 0x49AB6C
    void InitialisePostLoading(); // 0x49AC38
    void Reset();                // 0x49AE1C
    void ResetSoundEffects();    // 0x49B0C0
    void ResetStatistics();      // 0x49B164
    void Restart();              // 0x49B170
    void Shutdown();             // 0x49B180

    void SetMusicMasterVolume(int8 volume);   // 0x49B2F4
    void SetEffectsMasterVolume(int8 volume); // 0x49B314
    void SetMusicFaderScalingFactor(float factor);   // 0x49AAF0
    void SetEffectsFaderScalingFactor(float factor); // 0x49AAFC
    void SetStreamFaderScalingFactor(float factor);  // 0x49B334
    void SetNonStreamFaderScalingFactor(float factor); // 0x49AB08
    void DisableEffectsLoading(); // 0x49B340
    void EnableEffectsLoading();  // 0x49B34C

    void ReportFrontendAudioEvent(int32 event, float a, float b); // 0x49AADC
    void ReportCollision(CEntity* entityA, CEntity* entityB,
                         uint8 surfaceA, uint8 surfaceB,
                         CVector& position, CVector* normal,
                         float volume, float factor,
                         uint8 a, uint8 b); // 0x49B358
    void ReportBulletHit(CEntity* entity, uint8 surface,
                         CVector& position, float volume); // 0x49B368
    void ReportObjectDestruction(CEntity* entity); // 0x49B370
    void ReportGlassCollisionEvent(int32 event, CVector& position); // 0x49B378
    void ReportWaterSplash(CPhysical* physical, float volume,
                           uint8 a); // 0x49B384
    void ReportWaterSplash(CVector position, float volume); // 0x49B38C
    void ReportWeaponEvent(int32 event, eWeaponType weapon,
                           CPhysical* physical); // 0x49B394
    void ReportDoorMovement(CPhysical* physical); // 0x49B39C

    void StartRadio(int8 station, int8 a); // 0x49B3B4
    void StartRadio(tVehicleAudioSettings* settings); // 0x49B418
    void StopRadio(tVehicleAudioSettings* settings, uint8 a); // 0x49B46C
    void RetuneRadio(int8 station);        // 0x49B478
    void SetRadioAutoRetuneOnOff(uint8 on); // 0x49B4C0
    void SetBassEnhanceOnOff(uint8 on);    // 0x49B4CC
    void SetRadioBassSetting(int8 setting); // 0x49B4D8
    void InitialiseRadioStationID(int8 station); // 0x49B4E8
    uint8 IsRadioOn();                     // 0x49B024
    uint8 HasRadioRetuneJustStarted();     // 0x49B4F4
    uint8 IsRadioRetuneInProgress();       // 0x49B500
    GxtChar* GetRadioStationName(int8 station); // 0x49B508
    void GetRadioStationNameKey(int8 station, char* key); // 0x49B514
    int32* GetRadioStationListenTimes();   // 0x49B520
    void DisplayRadioStationName();        // 0x49B52C
    int8 GetCurrentRadioStationID();       // 0x49B538
    uint8 IsVehicleRadioActive();          // 0x49AAE4
    void PlayRadioAnnouncement(uint32 announcement); // 0x49B544 (empty)

    void PreloadCutsceneTrack(int16 track, uint8 a); // 0x49B548
    void PlayPreloadedCutsceneTrack();     // 0x49B6C4
    void StopCutsceneTrack(uint8 restartRadio); // 0x49B6D0
    uint8 IsCutsceneTrackActive();         // 0x49B7D4
    int8 GetCutsceneTrackStatus();         // 0x49B7E0
    void PreloadBeatTrack(int16 track);    // 0x49B7EC
    int8 GetBeatTrackStatus();             // 0x49B40C
    void PlayPreloadedBeatTrack(uint8 missionComplete); // 0x49B964
    void StopBeatTrack();                  // 0x49B994
    tBeatInfo* GetBeatInfo();              // 0x49B99C
    void PauseBeatTrack(uint8 pause);      // 0x49BA04
    bool IsBeatInfoPresent();              // 0x49B9CC

    uint8 IsAmbienceTrackActive();         // 0x49B030
    void StopAmbienceTrack(uint8 wait);    // 0x49B03C
    uint8 DoesAmbienceTrackOverrideRadio(); // 0x49BA10
    uint8 IsAmbienceRadioActive();         // 0x49BA20

    void PreloadMissionAudio(uint8 slot, int32 event); // 0x49BA2C
    uint8 GetMissionAudioLoadingStatus(uint8 slot);    // 0x49BA34
    void PlayLoadedMissionAudio(uint8 slot);           // 0x49BA3C
    uint8 IsMissionAudioSampleFinished(uint8 slot);    // 0x49BA44
    tAudioEvent GetMissionAudioEvent(uint8 slot);      // 0x49BA4C
    CVector* GetMissionAudioPosition(uint8 slot);      // 0x49BA54
    void ClearMissionAudio(uint8 slot);                // 0x49BA5C
    void SetMissionAudioPosition(uint8 slot, CVector& position); // 0x49BA64
    void AttachMissionAudioToPed(uint8 slot, CPed* ped);         // 0x49BA6C
    void AttachMissionAudioToObject(uint8 slot, CObject* object); // 0x49BA74
    void AttachMissionAudioToPhysical(uint8 slot, CPhysical* physical); // 0x49BA7C
    void ReportMissionAudioEvent(uint16 event, CVector& position); // 0x49BA84
    void ReportMissionAudioEvent(uint16 event, CObject* object);   // 0x49BA8C
    void ReportMissionAudioEvent(uint16 event, CPed* ped);         // 0x49BA9C
    void ReportMissionAudioEvent(uint16 event, CVehicle* vehicle); // 0x49BAAC
    void ReportMissionAudioEvent(uint16 event, CPhysical* physical,
                                 float a, float b); // 0x49BABC

    void SayPedless(int32 event, int16 a, CEntity* entity, uint32 b,
                    float volume, uint8 c, uint8 d, uint8 e); // 0x49BAC4
    void DisablePoliceScanner(uint8 a, uint8 b); // 0x49BAD0
    void EnablePoliceScanner();                  // 0x49BADC
    void StopPoliceScanner(uint8 a);             // 0x49BAE0
    void StartLoadingTune();                     // 0x49BAE8
    void PauseAllSounds();                       // 0x49BB14
    void ResumeAllSounds();                      // 0x49BB20

    void Save(); // 0x57B868 (uses the global, ignores this)
    void Load(); // 0x57C634 (uses the global, ignores this)
};

VALIDATE_SIZE(CAudioEngine, 0x2F50);
VALIDATE_OFFSET(CAudioEngine, m_bPlayingMissionCompleteTrack, 0x0);
VALIDATE_OFFSET(CAudioEngine, m_bStoppingMissionCompleteTrack, 0x1);
VALIDATE_OFFSET(CAudioEngine, m_nActiveRadioStationBeforeCutscene, 0x2);
VALIDATE_OFFSET(CAudioEngine, m_nAudioStreamClientHandle, 0x4);
VALIDATE_OFFSET(CAudioEngine, m_BeatInfo, 0x8);
VALIDATE_OFFSET(CAudioEngine, m_FrontendAudioEntity, 0xB8);
VALIDATE_OFFSET(CAudioEngine, m_ScriptAudioEntity, 0x300);
VALIDATE_OFFSET(CAudioEngine, m_CollisionAudioEntity, 0x5A8);
VALIDATE_OFFSET(CAudioEngine, m_pGlobalWeaponAudioEntity, 0x2D48);
VALIDATE_OFFSET(CAudioEngine, m_PedlessSpeechAudioEntity, 0x2D50);
VALIDATE_OFFSET(CAudioEngine, m_GlobalDoorAudioEntity, 0x2EB0);

extern CAudioEngine AudioEngine; // 0xBB65F8

// Free functions from Audio/AudioEngine.cpp (same TU).
bool IsPostLoading();            // 0x49AB74
void SetPostLoadingTimer(int32 ms); // 0x49ABF8
