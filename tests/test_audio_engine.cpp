// Host tests for CAudioEngine. No device, no game process.
// Manager/entity/hardware externals are recording stubs here.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Audio/AudioEngine.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// --- Stub state ---
struct Stub {
    int frontendEvents[16];
    int frontendEventCount = 0;
    int trackPlayTime = 0;
    int radioOn = 0;
    int vehicleRadioActive = 0;
    int ambienceActive = 0;
    int cutsceneActive = 0;
    int cutsceneStatus = 0;
    int currentStation = 7;
    int startRadioSettingsCalls = 0;
    int startRadioStationCalls = 0;
    int8 lastStartStation = -99;
    int stopRadioCalls = 0;
    int retuneCalls = 0;
    int preloadCutsceneCalls = 0;
    int preloadBeatCalls = 0;
    int playPreloadedCalls = 0;
    int stopCutsceneCalls = 0;
    int sleepCalls = 0;
    int32 lastSleepMs = 0;
    float effectsFader = 0.0f;
    float musicMaster = -1.0f;
    float nonStreamFader = -1.0f;
    int hardwareInitialise = 1;
    int soundManagerInitialise = 1;
    int bankLoadedFailuresLeft = 0;
    int loadSoundBankCalls = 0;
    uint16 lastLoadSoundBank = 0;
    int16 lastLoadSoundSlot = 0;
    uint16 loadSoundSounds[4] = {};
    int loadSoundCalls = 0;
    int weaponInitialiseCalls = 0;
    int weaponResetCalls = 0;
    int physicalCtorCalls = 0;
    int physicalDeletingDtorCalls = 0;
    int soundDtorCalls = 0;
    int twinLoopDtorCalls = 0;
    int doorEvent = -1;
    uint32 glassExtra = 999;
    int pauseManuallyCalls = 0;
    uint8 lastPauseManually = 99;
    uint32 timeMs = 1000;
    int randomValue = 2;
    int beatInfoPresent = 0;
    std::vector<uint8> saveBuffer;
    std::size_t loadPos = 0;
};
static Stub g;

// --- Globals the engine touches ---
CAEAudioHardware AEAudioHardware;
CAESoundManager AESoundManager;
CAERadioTrackManager AERadioTrackManager;
CAECutsceneTrackManager AECutsceneTrackManager;
CAEAmbienceTrackManager AEAmbienceTrackManager;
CAudioEngine AudioEngine;

uint8 g_mUserPause asm("_ZN6CTimer11m_UserPauseE");
uint8 g_mCodePause asm("_ZN6CTimer11m_CodePauseE");
uint8 g_cutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE");
uint8 g_theCamera[0x100] asm("TheCamera");
uint8 g_isPostLoading asm("isPostLoading");
int32 g_postLoadingTimer asm("PostLoadingTimer");
char* g_pAudioEventVolumes asm("_ZN14CAEAudioEntity20m_pAudioEventVolumesE");
float g_sfLogLookup[128] asm("_ZN15CAEAudioUtility13m_sfLogLookupE");
int16 g_dummyEngineSlots[20]
    asm("_ZN21CAEVehicleAudioEntity18s_DummyEngineSlotsE");
void* g_pVehicleAudioSettingsForRadio
    asm("_ZN21CAEVehicleAudioEntity31s_pVehicleAudioSettingsForRadioE");
void* g_pPlayerAttachedForRadio
    asm("_ZN21CAEVehicleAudioEntity25s_pPlayerAttachedForRadioE");
void* g_pPlayerDriver asm("_ZN21CAEVehicleAudioEntity15s_pPlayerDriverE");
uint16 g_nextDummyEngineSlot
    asm("_ZN21CAEVehicleAudioEntity21s_NextDummyEngineSlotE");
uint8 g_helicoptorsDisabled
    asm("_ZN21CAEVehicleAudioEntity21s_HelicoptorsDisabledE");
int32 g_scannerNextDialogueTime
    asm("_ZN27CAEPoliceScannerAudioEntity28s_NextNewScannerDialogueTimeE");
uint8 g_scannerDisabled
    asm("_ZN27CAEPoliceScannerAudioEntity18s_bScannerDisabledE");
uint16 g_scannerPlaybackState
    asm("_ZN27CAEPoliceScannerAudioEntity23s_nScannerPlaybackStateE");
void* g_scannerControlling
    asm("_ZN27CAEPoliceScannerAudioEntity16s_pPSControllingE");
void* g_scannerCurrentSlots
    asm("_ZN27CAEPoliceScannerAudioEntity15s_pCurrentSlotsE");
float g_scannerVolumeOffset
    asm("_ZN27CAEPoliceScannerAudioEntity15s_fVolumeOffsetE");
uint8 g_useDataFence asm("UseDataFence");
uint16 g_dataFence asm("DataFence");
int32 g_currentSaveFenceCount asm("currentSaveFenceCount");
void* g_vtableCAEAudioEntity[4] asm("_ZTV14CAEAudioEntity");
void* g_vtableCAEScriptAudioEntity[4] asm("_ZTV20CAEScriptAudioEntity");
void* g_vtableCAEFrontendAudioEntity[4] asm("_ZTV22CAEFrontendAudioEntity");
void* g_vtableCAEGlobalWeaponAudioEntity[4]
    asm("_ZTV26CAEGlobalWeaponAudioEntity");

static tVehicleAudioSettings* g_fakeSettings =
    reinterpret_cast<tVehicleAudioSettings*>(0x1234);
tVehicleAudioSettings* StaticGetPlayerVehicleAudioSettingsForRadio()
    asm("_ZN21CAEVehicleAudioEntity43StaticGetPlayerVehicleAudioSettingsForRadioEv");
tVehicleAudioSettings* StaticGetPlayerVehicleAudioSettingsForRadio() {
    return g_fakeSettings;
}

CPed* FindPlayerPed(int32) { return nullptr; }
void OS_ThreadSleep(int32 ms) {
    ++g.sleepCalls;
    g.lastSleepMs = ms;
}
uint32 OS_TimeMS() { return g.timeMs; }

extern "C" void CAESound_Dtor(void*) asm("_ZN8CAESoundD2Ev");
extern "C" void CAESound_Dtor(void*) { ++g.soundDtorCalls; }
extern "C" void CAETwinLoopSoundEntity_Dtor(void*)
    asm("_ZN23CAETwinLoopSoundEntityD2Ev");
extern "C" void CAETwinLoopSoundEntity_Dtor(void*) {
    ++g.twinLoopDtorCalls;
}
static void PhysicalDeletingDtor(void* p) {
    ++g.physicalDeletingDtorCalls;
    std::free(p);
}
static void* g_physicalVtable[4] = {nullptr,
                                    reinterpret_cast<void*>(
                                        &PhysicalDeletingDtor),
                                    nullptr, nullptr};
extern "C" void CPhysical_Ctor(void*) asm("_ZN9CPhysicalC2Ev");
extern "C" void CPhysical_Ctor(void* p) {
    ++g.physicalCtorCalls;
    *static_cast<void***>(p) = g_physicalVtable;
}

// --- Class stubs (definitions for the declared externals) ---
class CLoadingScreen {
public:
    static void Pause();
    static void Continue();
};
void CLoadingScreen::Pause() {}
void CLoadingScreen::Continue() {}
class CFileMgr {
public:
    static uint64 OpenFile(const char*, const char*);
    static int32 ReadBytes(uint64, char*, int32)
        asm("_ZN8CFileMgr9ReadBytesEyPci");
    static void CloseFile(uint64) asm("_ZN8CFileMgr9CloseFileEy");
};
uint64 CFileMgr::OpenFile(const char*, const char*) { return 1; }
int32 CFileMgr::ReadBytes(uint64, char*, int32 size) { return size; }
void CFileMgr::CloseFile(uint64) {}
class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32, int32);
};
int32 CAEAudioUtility::GetRandomNumberInRange(int32, int32) {
    return g.randomValue;
}
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};
void CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g.saveBuffer.insert(g.saveBuffer.end(), p, p + size);
}
void CGenericGameStorage::_LoadDataFromWorkBuffer(void* data, int32 size) {
    std::memcpy(data, g.saveBuffer.data() + g.loadPos, size);
    g.loadPos += size;
}

void CAEFrontendAudioEntity::AddAudioEvent(int32 event, float, float) {
    if (g.frontendEventCount < 16)
        g.frontendEvents[g.frontendEventCount] = event;
    ++g.frontendEventCount;
}
uint8 CAEFrontendAudioEntity::IsLoadingTuneActive() { return 1; }
uint8 CAEFrontendAudioEntity::IsRadioTuneSoundActive() { return 0; }
void CAEFrontendAudioEntity::Reset() {}

void CAEScriptAudioEntity::Service() {}
void CAEScriptAudioEntity::Reset() {}
void CAEScriptAudioEntity::PreloadMissionAudio(uint8, int32) {}
uint8 CAEScriptAudioEntity::GetMissionAudioLoadingStatus(uint8) {
    return 3;
}
void CAEScriptAudioEntity::PlayLoadedMissionAudio(uint8) {}
uint8 CAEScriptAudioEntity::IsMissionAudioSampleFinished(uint8) {
    return 1;
}
tAudioEvent CAEScriptAudioEntity::GetMissionAudioEvent(uint8) { return 42; }
CVector* CAEScriptAudioEntity::GetMissionAudioPosition(uint8) {
    return nullptr;
}
void CAEScriptAudioEntity::ClearMissionAudio(uint8) {}
void CAEScriptAudioEntity::SetMissionAudioPosition(uint8, CVector&) {}
void CAEScriptAudioEntity::AttachMissionAudioToPhysical(uint8, CPhysical*) {}
void CAEScriptAudioEntity::ReportMissionAudioEvent(uint16, CVector&) {}
void CAEScriptAudioEntity::ReportMissionAudioEvent(uint16, CPhysical*,
                                                   float, float) {}

void CAECollisionAudioEntity::Service() {}
void CAECollisionAudioEntity::Reset() {}
void CAECollisionAudioEntity::InitialisePostLoading() {}
void CAECollisionAudioEntity::ReportCollision(CEntity*, CEntity*, uint8,
                                              uint8, CVector&, CVector*,
                                              float, float, uint8, uint8) {}
void CAECollisionAudioEntity::ReportBulletHit(CEntity*, uint8, CVector&,
                                              float) {}
void CAECollisionAudioEntity::ReportObjectDestruction(CEntity*) {}
void CAECollisionAudioEntity::ReportGlassCollisionEvent(int32, CVector&,
                                                        uint32 a) {
    g.glassExtra = a;
}
void CAECollisionAudioEntity::ReportWaterSplash(CPhysical*, float, uint8) {}
void CAECollisionAudioEntity::ReportWaterSplash(CVector, float) {}

void CAEGlobalWeaponAudioEntity::AddAudioEvent(int32, eWeaponType,
                                               CPhysical*) {}
void CAEGlobalWeaponAudioEntity::ServiceAmbientGunFire() {}
void CAEWeaponAudioEntity::Initialise() { ++g.weaponInitialiseCalls; }
void CAEWeaponAudioEntity::Reset() { ++g.weaponResetCalls; }
void CAEPedlessSpeechAudioEntity::Initialise() {}
void CAEPedlessSpeechAudioEntity::AddSayEvent(int32, int16, CEntity*,
                                              uint32, float, uint8, uint8,
                                              uint8) {}
void CAEDoorAudioEntity::AddAudioEvent(int32 event, CPhysical*) {
    g.doorEvent = event;
}
void CAEWeatherAudioEntity::StaticReset() {}
void CAEPedSpeechAudioEntity::StaticInitialise() {}
void CAEPedSpeechAudioEntity::Service() {}
void CAEPedSpeechAudioEntity::Reset() {}
void CAEPoliceScannerAudioEntity::Service() {}
void CAEPoliceScannerAudioEntity::Reset() {}
void CAEPoliceScannerAudioEntity::DisableScanner(uint8, uint8) {}
void CAEPoliceScannerAudioEntity::EnableScanner() {}
void CAEPoliceScannerAudioEntity::StopScanner(uint8) {}

uint8 CAEAudioHardware::Initialise() {
    return static_cast<uint8>(g.hardwareInitialise);
}
void CAEAudioHardware::Terminate() {}
void CAEAudioHardware::Service() {}
int32 CAEAudioHardware::GetTrackPlayTime() { return g.trackPlayTime; }
void CAEAudioHardware::GetChannelPlayTimes(int16, int16*) {}
uint8 CAEAudioHardware::IsSoundBankLoaded(uint16, int16) {
    if (g.bankLoadedFailuresLeft > 0) {
        --g.bankLoadedFailuresLeft;
        return 0;
    }
    return 1;
}
void CAEAudioHardware::LoadSoundBank(uint16 bank, int16 slot) {
    ++g.loadSoundBankCalls;
    g.lastLoadSoundBank = bank;
    g.lastLoadSoundSlot = slot;
}
void CAEAudioHardware::LoadSound(uint16, uint16 sound, int16) {
    if (g.loadSoundCalls < 4)
        g.loadSoundSounds[g.loadSoundCalls] = sound;
    ++g.loadSoundCalls;
}
void CAEAudioHardware::GetBeatInfo(tBeatInfo* info) {
    info->bBeatInfoPresent = g.beatInfoPresent;
}
float CAEAudioHardware::GetEffectsFaderScalingFactor() {
    return g.effectsFader;
}
void CAEAudioHardware::SetMusicFaderScalingFactor(float) {}
void CAEAudioHardware::SetEffectsFaderScalingFactor(float f) {
    g.effectsFader = f;
}
void CAEAudioHardware::SetStreamFaderScalingFactor(float) {}
void CAEAudioHardware::SetNonStreamFaderScalingFactor(float f) {
    g.nonStreamFader = f;
}
void CAEAudioHardware::SetMusicMasterScalingFactor(float f) {
    g.musicMaster = f;
}
void CAEAudioHardware::SetEffectsMasterScalingFactor(float) {}
void CAEAudioHardware::DisableEffectsLoading() {}
void CAEAudioHardware::EnableEffectsLoading() {}
void CAEAudioHardware::PauseAllSounds() {}
void CAEAudioHardware::ResumeAllSounds() {}

uint8 CAESoundManager::Initialise() {
    return static_cast<uint8>(g.soundManagerInitialise);
}
void CAESoundManager::Terminate() {}
void CAESoundManager::Service() {}
void CAESoundManager::Reset() {}
void CAESoundManager::PauseManually(uint8 pause) {
    ++g.pauseManuallyCalls;
    g.lastPauseManually = pause;
}

void CAERadioTrackManager::Initialise(int32) {}
void CAERadioTrackManager::Service(int32) {}
void CAERadioTrackManager::Reset() {}
void CAERadioTrackManager::ResetStatistics() {}
uint8 CAERadioTrackManager::IsRadioOn() {
    return static_cast<uint8>(g.radioOn);
}
uint8 CAERadioTrackManager::IsVehicleRadioActive() {
    return static_cast<uint8>(g.vehicleRadioActive);
}
void CAERadioTrackManager::StartRadio(int8 station, int8, float, uint8) {
    ++g.startRadioStationCalls;
    g.lastStartStation = station;
}
void CAERadioTrackManager::StartRadio(tVehicleAudioSettings*) {
    ++g.startRadioSettingsCalls;
}
void CAERadioTrackManager::StopRadio(tVehicleAudioSettings*, uint8) {
    ++g.stopRadioCalls;
    g.radioOn = 0;
}
void CAERadioTrackManager::RetuneRadio(int8) { ++g.retuneCalls; }
void CAERadioTrackManager::SetRadioAutoRetuneOnOff(uint8) {}
void CAERadioTrackManager::SetBassEnhanceOnOff(uint8) {}
void CAERadioTrackManager::SetBassSetting(int8, float) {}
void CAERadioTrackManager::InitialiseRadioStationID(int8) {}
uint8 CAERadioTrackManager::HasRadioRetuneJustStarted() { return 0; }
GxtChar* CAERadioTrackManager::GetRadioStationName(int8) { return nullptr; }
void CAERadioTrackManager::GetRadioStationNameKey(int8, char*) {}
int32* CAERadioTrackManager::GetRadioStationListenTimes() { return nullptr; }
void CAERadioTrackManager::DisplayRadioStationName() {}
int8 CAERadioTrackManager::GetCurrentRadioStationID() {
    return static_cast<int8>(g.currentStation);
}

void CAECutsceneTrackManager::Service(int32) {}
uint8 CAECutsceneTrackManager::IsCutsceneTrackActive() {
    return static_cast<uint8>(g.cutsceneActive);
}
int8 CAECutsceneTrackManager::GetCutsceneTrackStatus() {
    return static_cast<int8>(g.cutsceneStatus);
}
void CAECutsceneTrackManager::PreloadCutsceneTrack(int16, uint8) {
    ++g.preloadCutsceneCalls;
}
void CAECutsceneTrackManager::PreloadBeatTrack(int16, uint8) {
    ++g.preloadBeatCalls;
}
void CAECutsceneTrackManager::PlayPreloadedCutsceneTrack() {
    ++g.playPreloadedCalls;
}
void CAECutsceneTrackManager::StopCutsceneTrack() {
    ++g.stopCutsceneCalls;
    g.cutsceneActive = 0;
}
void CAECutsceneTrackManager::PauseTrack(uint8) {}

void CAEAmbienceTrackManager::Service(int32) {}
void CAEAmbienceTrackManager::Reset() {}
uint8 CAEAmbienceTrackManager::IsAmbienceTrackActive() {
    return static_cast<uint8>(g.ambienceActive);
}
uint8 CAEAmbienceTrackManager::IsAmbienceRadioActive() { return 0; }
void CAEAmbienceTrackManager::StopAmbienceTrack() { g.ambienceActive = 0; }
void CAEAmbienceTrackManager::StopSpecialMissionAmbienceTrack() {}

template <typename T>
static T LoadAt(const void* base, std::size_t offset) {
    T v;
    std::memcpy(&v, static_cast<const uint8*>(base) + offset, sizeof(T));
    return v;
}
template <typename T>
static void StoreAt(void* base, std::size_t offset, T v) {
    std::memcpy(static_cast<uint8*>(base) + offset, &v, sizeof(T));
}

int main() {
    // Service: unpaused adds 0x1F then 0x24; mission-complete
    // track end (-4) marks stopping, -6 restarts vehicle radio.
    AudioEngine.m_bPlayingMissionCompleteTrack = 1;
    g.trackPlayTime = -4;
    AudioEngine.Service();
    CHECK(g.frontendEventCount == 2);
    CHECK(g.frontendEvents[0] == 0x1F && g.frontendEvents[1] == 0x24);
    CHECK(AudioEngine.m_bStoppingMissionCompleteTrack == 1);
    CHECK(Near(g.nonStreamFader, 1.0f));
    g.vehicleRadioActive = 1;
    g.trackPlayTime = -6;
    AudioEngine.Service();
    CHECK(AudioEngine.m_bStoppingMissionCompleteTrack == 0);
    CHECK(g.startRadioSettingsCalls == 1);
    // Paused: only 0x1F, faders forced to 1.
    g_mUserPause = 1;
    g.frontendEventCount = 0;
    g.nonStreamFader = -1.0f;
    AudioEngine.Service();
    CHECK(g.frontendEventCount == 1 && g.frontendEvents[0] == 0x1F);
    CHECK(Near(g.nonStreamFader, 1.0f));
    g_mUserPause = 0;
    // Cutscene running: non-stream fader 0.
    g_cutsceneRunning = 1;
    AudioEngine.Service();
    CHECK(Near(g.nonStreamFader, 0.0f));
    g_cutsceneRunning = 0;
    g.trackPlayTime = 0;

    // ServiceLoadingTune ramps by 0.005, capped at the factor.
    g.effectsFader = 0.0f;
    AudioEngine.ServiceLoadingTune(0.012f);
    CHECK(Near(g.effectsFader, 0.005f));
    AudioEngine.ServiceLoadingTune(0.012f);
    CHECK(Near(g.effectsFader, 0.010f));
    AudioEngine.ServiceLoadingTune(0.012f);
    CHECK(Near(g.effectsFader, 0.012f));
    AudioEngine.ServiceLoadingTune(0.001f); // never decreases
    CHECK(Near(g.effectsFader, 0.012f));

    // Radio gating on cutscene status.
    g.cutsceneStatus = 1;
    AudioEngine.m_bPlayingMissionCompleteTrack = 0;
    AudioEngine.StartRadio(static_cast<int8>(3), static_cast<int8>(0));
    AudioEngine.RetuneRadio(static_cast<int8>(3));
    AudioEngine.StartRadio(g_fakeSettings);
    CHECK(g.startRadioStationCalls == 0 && g.retuneCalls == 0);
    CHECK(g.startRadioSettingsCalls == 1); // unchanged
    AudioEngine.m_bPlayingMissionCompleteTrack = 1;
    AudioEngine.StartRadio(g_fakeSettings); // mission-complete override
    CHECK(g.startRadioSettingsCalls == 2);
    g.cutsceneStatus = 0;
    AudioEngine.StartRadio(static_cast<int8>(3), static_cast<int8>(0));
    CHECK(g.startRadioStationCalls == 1 && g.lastStartStation == 3);

    // StopCutsceneTrack(1) restarts the saved station, clears it.
    AudioEngine.m_nActiveRadioStationBeforeCutscene = 5;
    AudioEngine.m_bPlayingMissionCompleteTrack = 1;
    g.vehicleRadioActive = 1;
    AudioEngine.StopCutsceneTrack(1);
    CHECK(g.lastStartStation == 5);
    CHECK(AudioEngine.m_nActiveRadioStationBeforeCutscene == -1);
    CHECK(AudioEngine.m_bPlayingMissionCompleteTrack == 0);
    // No saved station: restart via vehicle settings.
    AudioEngine.StopCutsceneTrack(1);
    CHECK(g.startRadioSettingsCalls == 3);
    // StopCutsceneTrack(0) only marks stopping.
    AudioEngine.m_bPlayingMissionCompleteTrack = 1;
    AudioEngine.m_bStoppingMissionCompleteTrack = 0;
    AudioEngine.StopCutsceneTrack(0);
    CHECK(AudioEngine.m_bPlayingMissionCompleteTrack == 0);
    CHECK(AudioEngine.m_bStoppingMissionCompleteTrack == 1);

    // PreloadBeatTrack stops the radio, saves the station.
    g.radioOn = 1;
    g.currentStation = 9;
    AudioEngine.PreloadBeatTrack(12);
    CHECK(g.stopRadioCalls == 1);
    CHECK(AudioEngine.m_nActiveRadioStationBeforeCutscene == 9);
    CHECK(g.preloadBeatCalls == 1);
    AudioEngine.PlayPreloadedBeatTrack(1);
    CHECK(g.playPreloadedCalls == 1);
    CHECK(AudioEngine.m_bPlayingMissionCompleteTrack == 1);

    // Volume scaling: int8 * 1/64.
    AudioEngine.SetMusicMasterVolume(64);
    CHECK(Near(g.musicMaster, 1.0f));
    AudioEngine.SetMusicMasterVolume(-32);
    CHECK(Near(g.musicMaster, -0.5f));

    // Beat info.
    g.beatInfoPresent = 0;
    CHECK(!AudioEngine.IsBeatInfoPresent());
    g.beatInfoPresent = 1;
    CHECK(AudioEngine.IsBeatInfoPresent());
    CHECK(AudioEngine.GetBeatInfo() == &AudioEngine.m_BeatInfo);

    // Small delegations with fixed arguments.
    CVector pos{1.0f, 2.0f, 3.0f};
    AudioEngine.ReportGlassCollisionEvent(1, pos);
    CHECK(g.glassExtra == 0);
    AudioEngine.ReportDoorMovement(nullptr);
    CHECK(g.doorEvent == 0xA3);
    AEAmbienceTrackManager.m_bOverrideRadio = 1;
    CHECK(AudioEngine.DoesAmbienceTrackOverrideRadio() == 1);
    AudioEngine.Restart();
    CHECK(g.lastPauseManually == 0);
    AudioEngine.PlayRadioAnnouncement(123); // empty in original

    // IsPostLoading / SetPostLoadingTimer.
    g.timeMs = 1000;
    SetPostLoadingTimer(500);
    CHECK(g_isPostLoading == 1 && g_postLoadingTimer == 1500);
    CHECK(IsPostLoading());
    g.timeMs = 1501;
    CHECK(!IsPostLoading());
    CHECK(g_isPostLoading == 0);
    g_theCamera[0x43] = 1;
    CHECK(IsPostLoading());
    g_theCamera[0x43] = 0;

    // Initialise: channel allocation + inline sub-inits.
    std::memset(&AEAudioHardware, 0, sizeof(AEAudioHardware));
    StoreAt<uint16>(&AEAudioHardware, 0x48, 2); // free channels
    StoreAt<uint16>(&AEAudioHardware, 0x4C, 3); // occupied span
    // entry at 0x4C + 3*2 = 0x52 is zero -> handle 3
    CHECK(AudioEngine.Initialise() == 1);
    CHECK(AudioEngine.m_nAudioStreamClientHandle == 3);
    CHECK(LoadAt<uint16>(&AEAudioHardware, 0x48) == 1);
    CHECK(LoadAt<uint16>(&AEAudioHardware, 0x52) == 1);
    CHECK(LoadAt<int32>(&AECutsceneTrackManager, 0x04) == 3);
    CHECK(LoadAt<int32>(&AECutsceneTrackManager, 0x08) == 8);
    CHECK(LoadAt<int32>(&AECutsceneTrackManager, 0x0C) == -1);
    CHECK(Near(LoadAt<float>(&AEAmbienceTrackManager, 0x18), -100.0f));
    CHECK(Near(LoadAt<float>(&AEAmbienceTrackManager, 0x1C), 1.0f));
    CHECK(LoadAt<uint8>(&AEAmbienceTrackManager, 0x28) == 3);
    CHECK(g_pAudioEventVolumes != nullptr);
    uint8* self = reinterpret_cast<uint8*>(&AudioEngine);
    CHECK(LoadAt<int8>(self, 0x149) == 2); // random tune
    CHECK(g.loadSoundSounds[0] == 4 && g.loadSoundSounds[1] == 5);
    CHECK(Near(g_sfLogLookup[0], 0.0f));
    CHECK(Near(g_sfLogLookup[1], -100.0f));
    CHECK(Near(g_sfLogLookup[3], 1.0f)); // log10(10)
    CHECK(Near(g_sfLogLookup[4],
               10.0f / std::pow(1.2f, 47.0f)));
    CHECK(Near(g_sfLogLookup[6],
               10.0f / std::pow(1.2f, 46.0f))); // 8-byte stride
    CHECK(g_dummyEngineSlots[0] == -1 && g_dummyEngineSlots[1] == 0);
    CHECK(g_dummyEngineSlots[18] == -1 && g_dummyEngineSlots[19] == 0);
    for (int i = 0; i < 4; ++i) {
        uint8* slot = self + 0x3A8 + i * 0x30;
        CHECK(Near(LoadAt<float>(slot, 0x00), -1000.0f));
        CHECK(LoadAt<int64>(slot, 0x20) == -1);
        CHECK(LoadAt<int32>(slot, 0x28) == -1);
    }
    uint8* entry = self + 0x7C8 + 299 * 0x20;
    CHECK(LoadAt<uint16>(entry, 0x1C) == 0xC300);
    CHECK(LoadAt<uint8>(entry, 0x1E) == 0xC3);
    CHECK(self[0x638] == 0xFF && self[0x638 + 0x187] == 0xFF);
    CHECK(AudioEngine.m_nActiveRadioStationBeforeCutscene == -1);
    CHECK(AudioEngine.m_bPlayingMissionCompleteTrack == 0);
    // Failure path: hardware initialise fails -> 0.
    g.hardwareInitialise = 0;
    CHECK(AudioEngine.Initialise() == 0);
    g.hardwareInitialise = 1;

    // InitialisePostLoading: weapon entity + bank wait loop.
    g.bankLoadedFailuresLeft = 1;
    g.sleepCalls = 0;
    AudioEngine.InitialisePostLoading();
    CHECK(AudioEngine.m_pGlobalWeaponAudioEntity != nullptr);
    CHECK(g.physicalCtorCalls == 1);
    CHECK(g.weaponInitialiseCalls == 1);
    CHECK(g.sleepCalls == 1 && g.lastSleepMs == 20000);

    // Save/Load round-trip of the 4 script slots with fences.
    for (int i = 0; i < 4 * 0x30; ++i)
        self[0x3A8 + i] = static_cast<uint8>(i * 7 + 1);
    g_useDataFence = 1;
    g_dataFence = 0x100;
    g_currentSaveFenceCount = 5;
    AudioEngine.Save();
    CHECK(g.saveBuffer.size() == 4 * (2 + 0x30));
    CHECK(g_currentSaveFenceCount == 9);
    CHECK(g_useDataFence == 1);
    uint16 fence0;
    std::memcpy(&fence0, g.saveBuffer.data(), 2);
    CHECK(fence0 == 0x105);
    uint8 saved[4 * 0x30];
    std::memcpy(saved, self + 0x3A8, sizeof(saved));
    std::memset(self + 0x3A8, 0, sizeof(saved));
    g.loadPos = 0;
    AudioEngine.Load();
    CHECK(std::memcmp(saved, self + 0x3A8, sizeof(saved)) == 0);
    CHECK(g_useDataFence == 1);

    // Shutdown: deletes weapon entity + event volumes, but does
    // not null m_pGlobalWeaponAudioEntity (quirk).
    void* weapon = AudioEngine.m_pGlobalWeaponAudioEntity;
    AudioEngine.Shutdown();
    CHECK(g.physicalDeletingDtorCalls == 1);
    CHECK(g_pAudioEventVolumes == nullptr);
    CHECK(static_cast<void*>(AudioEngine.m_pGlobalWeaponAudioEntity) ==
          weapon);
    AudioEngine.m_pGlobalWeaponAudioEntity = nullptr; // test cleanup

    // Destructor sequence counts (explicit call on a copy would
    // double-run; the global's own dtor runs at exit).
    CHECK(g.soundDtorCalls >= 1); // from Shutdown's weapon sound

    if (failures == 0)
        std::printf("test_audio_engine: all checks passed\n");
    return failures ? 1 : 0;
}
