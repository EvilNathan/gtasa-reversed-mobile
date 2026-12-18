// CAudioEngine — see AudioEngine.h. Reimplemented from the arm64
// disassembly of the locked target build. Status: reversed, NOT
// yet verified on device.
#include "AudioEngine.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

// --- External globals/functions (original mangled names) ---
extern uint8 g_mUserPause asm("_ZN6CTimer11m_UserPauseE"); // 0xBDC594
extern uint8 g_mCodePause asm("_ZN6CTimer11m_CodePauseE"); // 0xBDC595
extern uint8 g_cutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE"); // 0xBA8925
extern uint8 g_theCamera[] asm("TheCamera"); // 0xBBA8D0, +0x43 read
extern uint8 g_isPostLoading asm("isPostLoading");       // 0xBB9548
extern int32 g_postLoadingTimer asm("PostLoadingTimer"); // 0xBB954C
extern char* g_pAudioEventVolumes
    asm("_ZN14CAEAudioEntity20m_pAudioEventVolumesE"); // 0xC55B70
extern float g_sfLogLookup[]
    asm("_ZN15CAEAudioUtility13m_sfLogLookupE"); // 0xBAADF8

CPed* FindPlayerPed(int32 player);       // 0x4EFAE0
void OS_ThreadSleep(int32 ms);           // 0x31FE08
uint32 OS_TimeMS();                      // 0x321F68

// CAEVehicleAudioEntity (another worker's class): only the
// statics/method used here, asm-labelled to avoid redefinition.
tVehicleAudioSettings* StaticGetPlayerVehicleAudioSettingsForRadio()
    asm("_ZN21CAEVehicleAudioEntity43StaticGetPlayerVehicleAudioSettingsForRadioEv");
extern int16 g_dummyEngineSlots[20]
    asm("_ZN21CAEVehicleAudioEntity18s_DummyEngineSlotsE"); // 0xBB63F0
extern void* g_pVehicleAudioSettingsForRadio
    asm("_ZN21CAEVehicleAudioEntity31s_pVehicleAudioSettingsForRadioE");
extern void* g_pPlayerAttachedForRadio
    asm("_ZN21CAEVehicleAudioEntity25s_pPlayerAttachedForRadioE");
extern void* g_pPlayerDriver
    asm("_ZN21CAEVehicleAudioEntity15s_pPlayerDriverE");
extern uint16 g_nextDummyEngineSlot
    asm("_ZN21CAEVehicleAudioEntity21s_NextDummyEngineSlotE");
extern uint8 g_helicoptorsDisabled
    asm("_ZN21CAEVehicleAudioEntity21s_HelicoptorsDisabledE");

// CAEPoliceScannerAudioEntity statics zeroed in Initialise.
extern int32 g_scannerNextDialogueTime
    asm("_ZN27CAEPoliceScannerAudioEntity28s_NextNewScannerDialogueTimeE");
extern uint8 g_scannerDisabled
    asm("_ZN27CAEPoliceScannerAudioEntity18s_bScannerDisabledE");
extern uint16 g_scannerPlaybackState
    asm("_ZN27CAEPoliceScannerAudioEntity23s_nScannerPlaybackStateE");
extern void* g_scannerControlling
    asm("_ZN27CAEPoliceScannerAudioEntity16s_pPSControllingE");
extern void* g_scannerCurrentSlots
    asm("_ZN27CAEPoliceScannerAudioEntity15s_pCurrentSlotsE");
extern float g_scannerVolumeOffset
    asm("_ZN27CAEPoliceScannerAudioEntity15s_fVolumeOffsetE");

class CLoadingScreen {
public:
    static void Pause();
    static void Continue();
};
class CFileMgr {
public:
    static uint64 OpenFile(const char* path, const char* mode);
    static int32 ReadBytes(uint64 file, char* buffer, int32 size)
        asm("_ZN8CFileMgr9ReadBytesEyPci");
    static void CloseFile(uint64 file) asm("_ZN8CFileMgr9CloseFileEy");
};
class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max);
};
class CPhysicalCtor {
public:
    CPhysicalCtor(); // CPhysical::CPhysical, asm-labelled below
};
extern "C" void CPhysical_Ctor(void*) asm("_ZN9CPhysicalC2Ev");

// Inlined member/base destructors called by ~CAudioEngine and
// Shutdown (TERAMATI 0x49B25C..0x49B2A4, 0x49BB2C..0x49BBDC).
extern "C" void CAESound_Dtor(void*) asm("_ZN8CAESoundD2Ev");
extern "C" void CAETwinLoopSoundEntity_Dtor(void*)
    asm("_ZN22CAETwinLoopSoundEntityD2Ev");
extern void* g_vtableCAEAudioEntity[] asm("_ZTV14CAEAudioEntity");
extern void* g_vtableCAEScriptAudioEntity[]
    asm("_ZTV20CAEScriptAudioEntity");
extern void* g_vtableCAEFrontendAudioEntity[]
    asm("_ZTV22CAEFrontendAudioEntity");
extern void* g_vtableCAEGlobalWeaponAudioEntity[]
    asm("_ZTV26CAEGlobalWeaponAudioEntity");

// Save/Load fence globals (savegame_overlay.cpp).
extern uint8 g_useDataFence asm("UseDataFence");             // 0xC88608
extern uint16 g_dataFence asm("DataFence");                  // 0x88BDBE
extern int32 g_currentSaveFenceCount asm("currentSaveFenceCount"); // 0xC88610
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};

namespace {

template <typename T>
T LoadAt(const void* base, std::size_t offset) {
    T value;
    std::memcpy(&value, static_cast<const uint8*>(base) + offset,
                sizeof(T));
    return value;
}
template <typename T>
void StoreAt(void* base, std::size_t offset, T value) {
    std::memcpy(static_cast<uint8*>(base) + offset, &value, sizeof(T));
}
void SetVptr(void* object, void** vtable) {
    StoreAt<void*>(object, 0, vtable + 2); // address point +0x10
}

// Busy-wait shared by Reset/StopAmbienceTrack/StopCutsceneTrack/
// Preload* (inlined in the original at each site): service the
// manager + hardware, sleep 2000 ms, re-check.
template <typename Manager, typename Active>
void WaitUntilInactive(Manager& manager, Active active) {
    while (active()) {
        manager.Service(AEAudioHardware.GetTrackPlayTime());
        AEAudioHardware.Service();
        OS_ThreadSleep(2000);
    }
}

// Stop radio/ambience/cutscene before preloading a track
// (PreloadCutsceneTrack 0x49B548 / PreloadBeatTrack 0x49B7EC,
// identical in both).
void StopCurrentTrack(CAudioEngine& engine) {
    if (AERadioTrackManager.IsRadioOn()) {
        engine.m_nActiveRadioStationBeforeCutscene =
            AERadioTrackManager.GetCurrentRadioStationID();
        AERadioTrackManager.StopRadio(
            StaticGetPlayerVehicleAudioSettingsForRadio(), 1);
        engine.m_FrontendAudioEntity.AddAudioEvent(0x23, 0.0f, 1.0f);
        WaitUntilInactive(AERadioTrackManager,
                          [] { return AERadioTrackManager.IsRadioOn(); });
    } else if (AEAmbienceTrackManager.IsAmbienceTrackActive()) {
        engine.StopAmbienceTrack(1);
    } else {
        if (AECutsceneTrackManager.IsCutsceneTrackActive())
            AECutsceneTrackManager.StopCutsceneTrack();
        WaitUntilInactive(
            AECutsceneTrackManager,
            [] { return AECutsceneTrackManager.IsCutsceneTrackActive(); });
    }
}

void SaveFence() {
    const uint8 use = g_useDataFence;
    if (!use)
        return;
    g_useDataFence = 0;
    const int32 count = g_currentSaveFenceCount;
    g_currentSaveFenceCount = count + 1;
    void* buffer = std::malloc(2);
    *static_cast<uint16*>(buffer) =
        static_cast<uint16>(count + g_dataFence);
    CGenericGameStorage::_SaveDataToWorkBuffer(buffer, 2);
    std::free(buffer);
    g_useDataFence = use;
}
void LoadFence() {
    const uint8 use = g_useDataFence;
    if (!use)
        return;
    g_useDataFence = 0;
    uint16 fence = 0;
    CGenericGameStorage::_LoadDataFromWorkBuffer(&fence, 2);
    g_useDataFence = use;
}

} // namespace

// 0x49AB74
bool IsPostLoading() {
    uint8 postLoading = g_isPostLoading;
    if (postLoading) {
        if (OS_TimeMS() > static_cast<uint32>(g_postLoadingTimer)) {
            g_isPostLoading = 0;
            postLoading = 0;
        }
    }
    if (postLoading | g_theCamera[0x43])
        return true;
    return AECutsceneTrackManager.IsCutsceneTrackActive() != 0;
}

// 0x49ABF8
void SetPostLoadingTimer(int32 ms) {
    g_isPostLoading = 1;
    g_postLoadingTimer = static_cast<int32>(OS_TimeMS()) + ms;
}

// 0x5586F4 (AudioEngineInit_overlay.cpp; sub-initialises inlined)
uint8 CAudioEngine::Initialise() {
    CLoadingScreen::Pause();
    if (!AEAudioHardware.Initialise())
        return 0;

    // Request a stereo channel from the hardware channel table
    // (inlined): entries are uint16 sizes at +0x4C, free count
    // at +0x48; first zero entry wins, scan stops past 0x1D.
    int32 handle = -1;
    const uint16 freeChannels = LoadAt<uint16>(&AEAudioHardware, 0x48);
    if (freeChannels) {
        int32 index = 0;
        for (;;) {
            const std::size_t offset =
                0x4C + static_cast<std::size_t>(index) * 2;
            const uint16 size = LoadAt<uint16>(&AEAudioHardware, offset);
            if (!size) {
                StoreAt<uint16>(&AEAudioHardware, offset, 1);
                StoreAt<uint16>(&AEAudioHardware, 0x48,
                                static_cast<uint16>(freeChannels - 1));
                handle = index;
                break;
            }
            index += size;
            if (index > 0x1D)
                break;
        }
    }
    m_nAudioStreamClientHandle = static_cast<int16>(handle);
    AERadioTrackManager.Initialise(static_cast<int16>(handle));

    // AECutsceneTrackManager inline init (only these fields).
    StoreAt<uint16>(&AECutsceneTrackManager, 0x00, 0);
    StoreAt<int32>(&AECutsceneTrackManager, 0x04,
                   m_nAudioStreamClientHandle);
    StoreAt<int32>(&AECutsceneTrackManager, 0x08, 8);
    StoreAt<int32>(&AECutsceneTrackManager, 0x0C, -1);
    StoreAt<int32>(&AECutsceneTrackManager, 0x10, -1);
    StoreAt<int32>(&AECutsceneTrackManager, 0x14, 0);
    StoreAt<int32>(&AECutsceneTrackManager, 0x18, 0);
    StoreAt<uint8>(&AECutsceneTrackManager, 0x1C, 0);

    // AEAmbienceTrackManager inline init (+0x00/+0x10 untouched).
    StoreAt<int32>(&AEAmbienceTrackManager, 0x04,
                   m_nAudioStreamClientHandle);
    StoreAt<int32>(&AEAmbienceTrackManager, 0x08, 8);
    StoreAt<float>(&AEAmbienceTrackManager, 0x18, -100.0f);
    StoreAt<float>(&AEAmbienceTrackManager, 0x1C, 1.0f);
    StoreAt<int64>(&AEAmbienceTrackManager, 0x20, -1);
    StoreAt<uint8>(&AEAmbienceTrackManager, 0x28, 3);

    if (!AESoundManager.Initialise())
        return 0;

    g_pAudioEventVolumes = new char[0xB159];
    const uint64 file =
        CFileMgr::OpenFile("AUDIO\\CONFIG\\EVENTVOL.DAT", "r");
    if (!file)
        return 0;
    const int32 read =
        CFileMgr::ReadBytes(file, g_pAudioEventVolumes, 0xB159);
    CFileMgr::CloseFile(file);
    if (read != 0xB159)
        return 0;

    // Frontend entity inline init at +0x90.
    uint8* self = reinterpret_cast<uint8*>(this);
    StoreAt<uint8>(self, 0x148, 0);
    StoreAt<int32>(self, 0x14A, 0xFFFF);
    StoreAt<uint16>(self, 0x14E, 0x1C);
    std::memset(self + 0x150, 0, 0x20);

    AEAudioHardware.LoadSoundBank(0x3C, 1);
    AEAudioHardware.LoadSoundBank(0x3B, 0);
    AEAudioHardware.LoadSoundBank(0x1C, 0x2A);
    const int8 tune = static_cast<int8>(
        CAEAudioUtility::GetRandomNumberInRange(0, 3));
    StoreAt<int8>(self, 0x149, tune);
    AEAudioHardware.LoadSound(0x52, static_cast<uint16>(tune * 2), 2);
    AEAudioHardware.LoadSound(
        0x52, static_cast<uint16>((tune << 1) | 1), 5);
    SetEffectsFaderScalingFactor(0.0f);

    // m_sfLogLookup: 4 seed floats, then 48 values stored every
    // 8 bytes (float store, 8-byte stride — quirk TERAMATI
    // 0x558924), finally log10 of the last value over seed[3].
    g_sfLogLookup[0] = 0.0f;
    g_sfLogLookup[1] = -100.0f;
    g_sfLogLookup[2] = 1.0e-5f;
    g_sfLogLookup[3] = -100.0f;
    float* lookup = g_sfLogLookup + 4;
    float value = 0.0f;
    for (int32 i = 47; i >= 0; --i) {
        value = 10.0f / std::pow(1.2f, static_cast<float>(i));
        *lookup = value;
        lookup += 2;
    }
    g_sfLogLookup[3] = std::log10(value);

    AEAudioHardware.LoadSoundBank(0x00, 0x29);
    AEAudioHardware.LoadSoundBank(0x80, 0x20);
    CAEPedSpeechAudioEntity::StaticInitialise();
    for (int32 i = 0; i < 10; ++i) {
        g_dummyEngineSlots[i * 2] = -1;
        g_dummyEngineSlots[i * 2 + 1] = 0;
    }
    AEAudioHardware.LoadSoundBank(0x8A, 0x13);
    AEAudioHardware.LoadSoundBank(0x0D, 0x12);
    AEAudioHardware.LoadSoundBank(0x4A, 0x11);
    g_pVehicleAudioSettingsForRadio = nullptr;
    g_pPlayerAttachedForRadio = nullptr;
    g_pPlayerDriver = nullptr;
    g_nextDummyEngineSlot = 0;
    g_helicoptorsDisabled = 0;
    AEAudioHardware.LoadSoundBank(0x34, 4);
    AEAudioHardware.LoadSoundBank(0x69, 6);
    AEAudioHardware.LoadSoundBank(0x33, 0x1F);
    AEAudioHardware.LoadSoundBank(0x34, 4); // duplicate, as original

    g_scannerNextDialogueTime = 0;
    g_scannerDisabled = 0;
    g_scannerPlaybackState = 0;
    g_scannerVolumeOffset = 0.0f;
    g_scannerControlling = nullptr;
    g_scannerCurrentSlots = nullptr;

    // Script entity: 4 mission-audio slots at +0x3A8, stride 0x30.
    for (int32 i = 0; i < 4; ++i) {
        uint8* slot = self + 0x3A8 + i * 0x30;
        StoreAt<float>(slot, 0x00, -1000.0f);
        StoreAt<float>(slot, 0x04, -1000.0f);
        StoreAt<float>(slot, 0x08, -1000.0f);
        StoreAt<int64>(slot, 0x10, 0);
        StoreAt<int64>(slot, 0x18, 0);
        StoreAt<int64>(slot, 0x20, -1);
        StoreAt<int32>(slot, 0x28, -1);
    }
    m_PedlessSpeechAudioEntity.Initialise();

    // Collision entity: 300 entries at +0x7C8, stride 0x20.
    StoreAt<int32>(self, 0x7C0, 0);
    for (int32 i = 0; i < 300; ++i) {
        uint8* entry = self + 0x7C8 + i * 0x20;
        std::memset(entry, 0, 0x1C);
        StoreAt<uint16>(entry, 0x1C, 0xC300);
        StoreAt<uint8>(entry, 0x1E, 0xC3);
    }
    std::memset(self + 0x638, 0xFF, 0x188);

    m_nActiveRadioStationBeforeCutscene = -1;
    m_bPlayingMissionCompleteTrack = 0;
    m_bStoppingMissionCompleteTrack = 0;
    CLoadingScreen::Continue();
    return 1;
}

// 0x49AC38
void CAudioEngine::InitialisePostLoading() {
    m_FrontendAudioEntity.AddAudioEvent(0x33, 0.0f, 1.0f);
    AudioEngine.Service(); // global, not this (TERAMATI 0x49AC64)
    m_CollisionAudioEntity.InitialisePostLoading();

    uint8* weapon = static_cast<uint8*>(
        operator new(sizeof(CAEGlobalWeaponAudioEntity)));
    StoreAt<void*>(weapon, 0x20, nullptr);
    StoreAt<uint16>(weapon, 0x90, 0);
    StoreAt<uint8>(weapon, 0x92, 0);
    std::memset(weapon + 0x98, 0, 0x20);
    SetVptr(weapon, g_vtableCAEGlobalWeaponAudioEntity);
    StoreAt<uint8>(weapon, 0xC0, 0);
    void* physical = operator new(0x198); // sizeof(CPhysical)
    CPhysical_Ctor(physical);
    StoreAt<void*>(weapon, 0xB8, physical);
    m_pGlobalWeaponAudioEntity =
        reinterpret_cast<CAEGlobalWeaponAudioEntity*>(weapon);
    reinterpret_cast<CAEWeaponAudioEntity*>(weapon)->Initialise();

    OS_TimeMS(); // result discarded (quirk)
    static const struct {
        uint16 bank;
        int16 slot;
    } kBanks[] = {{0x27, 2},  {0x1B, 3},  {0x8A, 0x13}, {0x00, 0x29},
                  {0x3B, 0},  {0x34, 4},  {0x8F, 5},    {0x33, 0x1F},
                  {0x69, 6},  {0x4A, 0x11}, {0x80, 0x20}, {0x0D, 0x12}};
    for (;;) {
        bool loaded = true;
        for (const auto& bank : kBanks) {
            if (!AEAudioHardware.IsSoundBankLoaded(bank.bank, bank.slot)) {
                loaded = false;
                break;
            }
        }
        if (loaded)
            break;
        OS_ThreadSleep(20000);
        AEAudioHardware.Service();
    }
}

// 0x49A900
void CAudioEngine::Service() {
    m_FrontendAudioEntity.AddAudioEvent(0x1F, 0.0f, 1.0f);
    const uint8 paused =
        static_cast<uint8>(g_mUserPause | g_mCodePause);
    if (!paused)
        m_FrontendAudioEntity.AddAudioEvent(0x24, 0.0f, 1.0f);

    const int32 trackPlayTime = AEAudioHardware.GetTrackPlayTime();
    AEAudioHardware.GetChannelPlayTimes(
        static_cast<int16>(m_nAudioStreamClientHandle), nullptr);
    if (trackPlayTime == -4) {
        if (m_bPlayingMissionCompleteTrack)
            m_bStoppingMissionCompleteTrack = 1;
    } else if (trackPlayTime == -6) {
        if (m_bStoppingMissionCompleteTrack) {
            m_bStoppingMissionCompleteTrack = 0;
            if (AERadioTrackManager.IsVehicleRadioActive())
                AERadioTrackManager.StartRadio(
                    StaticGetPlayerVehicleAudioSettingsForRadio());
        }
    }
    AECutsceneTrackManager.Service(trackPlayTime);
    AEAmbienceTrackManager.Service(trackPlayTime);
    AERadioTrackManager.Service(trackPlayTime);

    if (FindPlayerPed(0) && m_pGlobalWeaponAudioEntity)
        m_pGlobalWeaponAudioEntity->ServiceAmbientGunFire();
    m_CollisionAudioEntity.Service();

    if (paused) {
        AEAudioHardware.SetMusicFaderScalingFactor(1.0f);
        AEAudioHardware.SetEffectsFaderScalingFactor(1.0f);
        AEAudioHardware.SetNonStreamFaderScalingFactor(1.0f);
    } else if (g_cutsceneRunning) {
        AEAudioHardware.SetNonStreamFaderScalingFactor(0.0f);
    } else {
        AEAudioHardware.SetNonStreamFaderScalingFactor(1.0f);
    }
    m_ScriptAudioEntity.Service();
    CAEPedSpeechAudioEntity::Service();
    AESoundManager.Service();
    CAEPoliceScannerAudioEntity::Service();
}

// 0x49AB14
void CAudioEngine::ServiceLoadingTune(float factor) {
    float current = AEAudioHardware.GetEffectsFaderScalingFactor();
    if (current < factor)
        current = std::fmin(current + 0.005f, factor);
    AEAudioHardware.SetEffectsFaderScalingFactor(current);
    AESoundManager.Service();
}

// 0x49AE1C
void CAudioEngine::Reset() {
    AESoundManager.Service();
    if (AERadioTrackManager.IsRadioOn()) {
        AERadioTrackManager.StopRadio(nullptr, 1);
        WaitUntilInactive(AERadioTrackManager,
                          [] { return AERadioTrackManager.IsRadioOn(); });
    } else if (AEAmbienceTrackManager.IsAmbienceTrackActive()) {
        StopAmbienceTrack(1);
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
    } else if (AECutsceneTrackManager.IsCutsceneTrackActive()) {
        AECutsceneTrackManager.StopCutsceneTrack();
        WaitUntilInactive(
            AECutsceneTrackManager,
            [] { return AECutsceneTrackManager.IsCutsceneTrackActive(); });
    }
    m_CollisionAudioEntity.Reset();
    AERadioTrackManager.Reset();
    AEAmbienceTrackManager.Reset();
    m_FrontendAudioEntity.AddAudioEvent(0x24, 0.0f, 1.0f);
    m_FrontendAudioEntity.AddAudioEvent(0x23, 0.0f, 1.0f);
    m_FrontendAudioEntity.Reset();
    m_ScriptAudioEntity.Reset();
    if (m_pGlobalWeaponAudioEntity)
        reinterpret_cast<CAEWeaponAudioEntity*>(
            m_pGlobalWeaponAudioEntity)
            ->Reset();
    CAEWeatherAudioEntity::StaticReset();
    CAEPedSpeechAudioEntity::Reset();
    CAEPoliceScannerAudioEntity::Reset();
    AESoundManager.Reset();
    AESoundManager.Service();
    AESoundManager.PauseManually(1);
    m_nActiveRadioStationBeforeCutscene = -1;
    m_bPlayingMissionCompleteTrack = 0;
    m_bStoppingMissionCompleteTrack = 0;
}

// 0x49B0C0
void CAudioEngine::ResetSoundEffects() {
    AESoundManager.Service();
    m_CollisionAudioEntity.Reset();
    m_FrontendAudioEntity.AddAudioEvent(0x24, 0.0f, 1.0f);
    m_FrontendAudioEntity.AddAudioEvent(0x23, 0.0f, 1.0f);
    m_FrontendAudioEntity.Reset();
    m_ScriptAudioEntity.Reset();
    CAEWeatherAudioEntity::StaticReset();
    CAEPedSpeechAudioEntity::Reset();
    AESoundManager.Reset();
    AESoundManager.Service();
    AESoundManager.PauseManually(1);
}

// 0x49B180
void CAudioEngine::Shutdown() {
    if (AERadioTrackManager.IsRadioOn())
        AERadioTrackManager.StopRadio(nullptr, 1);
    else if (AEAmbienceTrackManager.IsAmbienceTrackActive())
        StopAmbienceTrack(1);
    else if (AECutsceneTrackManager.IsCutsceneTrackActive())
        AECutsceneTrackManager.StopCutsceneTrack();

    m_CollisionAudioEntity.Reset();
    AERadioTrackManager.Reset();
    // No AEAmbienceTrackManager/PoliceScanner reset here (quirk).
    m_FrontendAudioEntity.AddAudioEvent(0x24, 0.0f, 1.0f);
    m_FrontendAudioEntity.AddAudioEvent(0x23, 0.0f, 1.0f);
    m_FrontendAudioEntity.Reset();
    m_ScriptAudioEntity.Reset();
    CAEWeatherAudioEntity::StaticReset();
    CAEPedSpeechAudioEntity::Reset();

    if (m_pGlobalWeaponAudioEntity) {
        uint8* weapon =
            reinterpret_cast<uint8*>(m_pGlobalWeaponAudioEntity);
        SetVptr(weapon, g_vtableCAEGlobalWeaponAudioEntity);
        void* physical = LoadAt<void*>(weapon, 0xB8);
        if (physical) {
            void** vtable = LoadAt<void**>(physical, 0);
            using DeletingDtor = void (*)(void*);
            reinterpret_cast<DeletingDtor>(vtable[1])(physical);
        }
        SetVptr(weapon, g_vtableCAEAudioEntity);
        CAESound_Dtor(weapon + 0x10);
        operator delete(weapon);
        // m_pGlobalWeaponAudioEntity is not nulled (quirk).
    }
    AESoundManager.Reset();
    AESoundManager.Terminate();
    AEAudioHardware.Terminate();
    if (g_pAudioEventVolumes)
        delete[] g_pAudioEventVolumes;
    g_pAudioEventVolumes = nullptr;
}

// 0x49BB2C — member destructors inlined in the original; the
// vptr resets + CAESound/CAETwinLoopSoundEntity dtor calls below
// are the exact sequence (TERAMATI).
CAudioEngine::~CAudioEngine() {
    uint8* self = reinterpret_cast<uint8*>(this);
    SetVptr(self + 0x2EB0, g_vtableCAEAudioEntity); // door entity
    CAESound_Dtor(self + 0x2EC0);
    SetVptr(self + 0x2D50, g_vtableCAEAudioEntity); // pedless entity
    CAESound_Dtor(self + 0x2D60);
    SetVptr(self + 0x5A8, g_vtableCAEAudioEntity); // collision entity
    CAESound_Dtor(self + 0x5B8);
    SetVptr(self + 0x510, g_vtableCAEAudioEntity); // script sub-entities
    CAESound_Dtor(self + 0x520);
    SetVptr(self + 0x470, g_vtableCAEAudioEntity);
    CAESound_Dtor(self + 0x480);
    SetVptr(self + 0x300, g_vtableCAEAudioEntity);
    CAESound_Dtor(self + 0x310);
    SetVptr(self + 0x300, g_vtableCAEScriptAudioEntity);
    SetVptr(self + 0xB8, g_vtableCAEFrontendAudioEntity);
    CAETwinLoopSoundEntity_Dtor(self + 0x238);
    CAETwinLoopSoundEntity_Dtor(self + 0x170);
    SetVptr(self + 0xB8, g_vtableCAEAudioEntity);
    CAESound_Dtor(self + 0xC8);
}

// --- One-line delegations (tail calls in the original) ---

void CAudioEngine::ReportFrontendAudioEvent(int32 event, float a,
                                            float b) { // 0x49AADC
    m_FrontendAudioEntity.AddAudioEvent(event, a, b);
}
uint8 CAudioEngine::IsVehicleRadioActive() { // 0x49AAE4
    return AERadioTrackManager.IsVehicleRadioActive();
}
void CAudioEngine::SetMusicFaderScalingFactor(float factor) { // 0x49AAF0
    AEAudioHardware.SetMusicFaderScalingFactor(factor);
}
void CAudioEngine::SetEffectsFaderScalingFactor(float factor) { // 0x49AAFC
    AEAudioHardware.SetEffectsFaderScalingFactor(factor);
}
void CAudioEngine::SetNonStreamFaderScalingFactor(float factor) { // 0x49AB08
    AEAudioHardware.SetNonStreamFaderScalingFactor(factor);
}
uint8 CAudioEngine::IsLoadingTuneActive() { // 0x49AB6C
    return m_FrontendAudioEntity.IsLoadingTuneActive();
}
uint8 CAudioEngine::IsRadioOn() { // 0x49B024
    return AERadioTrackManager.IsRadioOn();
}
uint8 CAudioEngine::IsAmbienceTrackActive() { // 0x49B030
    return AEAmbienceTrackManager.IsAmbienceTrackActive();
}
void CAudioEngine::ResetStatistics() { // 0x49B164
    AERadioTrackManager.ResetStatistics();
}
void CAudioEngine::Restart() { // 0x49B170
    AESoundManager.PauseManually(0);
}
void CAudioEngine::SetMusicMasterVolume(int8 volume) { // 0x49B2F4
    AEAudioHardware.SetMusicMasterScalingFactor(volume * 0.015625f);
}
void CAudioEngine::SetEffectsMasterVolume(int8 volume) { // 0x49B314
    AEAudioHardware.SetEffectsMasterScalingFactor(volume * 0.015625f);
}
void CAudioEngine::SetStreamFaderScalingFactor(float factor) { // 0x49B334
    AEAudioHardware.SetStreamFaderScalingFactor(factor);
}
void CAudioEngine::DisableEffectsLoading() { // 0x49B340
    AEAudioHardware.DisableEffectsLoading();
}
void CAudioEngine::EnableEffectsLoading() { // 0x49B34C
    AEAudioHardware.EnableEffectsLoading();
}
void CAudioEngine::ReportCollision(CEntity* entityA, CEntity* entityB,
                                   uint8 surfaceA, uint8 surfaceB,
                                   CVector& position, CVector* normal,
                                   float volume, float factor, uint8 a,
                                   uint8 b) { // 0x49B358
    m_CollisionAudioEntity.ReportCollision(entityA, entityB, surfaceA,
                                           surfaceB, position, normal,
                                           volume, factor, a, b);
}
void CAudioEngine::ReportBulletHit(CEntity* entity, uint8 surface,
                                   CVector& position,
                                   float volume) { // 0x49B368
    m_CollisionAudioEntity.ReportBulletHit(entity, surface, position,
                                           volume);
}
void CAudioEngine::ReportObjectDestruction(CEntity* entity) { // 0x49B370
    m_CollisionAudioEntity.ReportObjectDestruction(entity);
}
void CAudioEngine::ReportGlassCollisionEvent(int32 event,
                                             CVector& position) { // 0x49B378
    m_CollisionAudioEntity.ReportGlassCollisionEvent(event, position, 0);
}
void CAudioEngine::ReportWaterSplash(CPhysical* physical, float volume,
                                     uint8 a) { // 0x49B384
    m_CollisionAudioEntity.ReportWaterSplash(physical, volume, a);
}
void CAudioEngine::ReportWaterSplash(CVector position,
                                     float volume) { // 0x49B38C
    m_CollisionAudioEntity.ReportWaterSplash(position, volume);
}
void CAudioEngine::ReportWeaponEvent(int32 event, eWeaponType weapon,
                                     CPhysical* physical) { // 0x49B394
    // No null check on m_pGlobalWeaponAudioEntity (quirk).
    m_pGlobalWeaponAudioEntity->AddAudioEvent(event, weapon, physical);
}
void CAudioEngine::ReportDoorMovement(CPhysical* physical) { // 0x49B39C
    m_GlobalDoorAudioEntity.AddAudioEvent(0xA3, physical);
}

// 0x49B3B4
void CAudioEngine::StartRadio(int8 station, int8 a) {
    if (AECutsceneTrackManager.GetCutsceneTrackStatus())
        return;
    AERadioTrackManager.StartRadio(station, a, 0.0f, 0);
}
int8 CAudioEngine::GetBeatTrackStatus() { // 0x49B40C
    return AECutsceneTrackManager.GetCutsceneTrackStatus();
}
// 0x49B418
void CAudioEngine::StartRadio(tVehicleAudioSettings* settings) {
    if (AECutsceneTrackManager.GetCutsceneTrackStatus() &&
        !m_bPlayingMissionCompleteTrack)
        return;
    AERadioTrackManager.StartRadio(settings);
}
void CAudioEngine::StopRadio(tVehicleAudioSettings* settings,
                             uint8 a) { // 0x49B46C
    AERadioTrackManager.StopRadio(settings, a);
}
// 0x49B478
void CAudioEngine::RetuneRadio(int8 station) {
    if (AECutsceneTrackManager.GetCutsceneTrackStatus())
        return;
    AERadioTrackManager.RetuneRadio(station);
}
void CAudioEngine::SetRadioAutoRetuneOnOff(uint8 on) { // 0x49B4C0
    AERadioTrackManager.SetRadioAutoRetuneOnOff(on);
}
void CAudioEngine::SetBassEnhanceOnOff(uint8 on) { // 0x49B4CC
    AERadioTrackManager.SetBassEnhanceOnOff(on);
}
void CAudioEngine::SetRadioBassSetting(int8 setting) { // 0x49B4D8
    AERadioTrackManager.SetBassSetting(setting, 1.0f);
}
void CAudioEngine::InitialiseRadioStationID(int8 station) { // 0x49B4E8
    AERadioTrackManager.InitialiseRadioStationID(station);
}
uint8 CAudioEngine::HasRadioRetuneJustStarted() { // 0x49B4F4
    return AERadioTrackManager.HasRadioRetuneJustStarted();
}
uint8 CAudioEngine::IsRadioRetuneInProgress() { // 0x49B500
    return m_FrontendAudioEntity.IsRadioTuneSoundActive();
}
GxtChar* CAudioEngine::GetRadioStationName(int8 station) { // 0x49B508
    return AERadioTrackManager.GetRadioStationName(station);
}
void CAudioEngine::GetRadioStationNameKey(int8 station,
                                          char* key) { // 0x49B514
    AERadioTrackManager.GetRadioStationNameKey(station, key);
}
int32* CAudioEngine::GetRadioStationListenTimes() { // 0x49B520
    return AERadioTrackManager.GetRadioStationListenTimes();
}
void CAudioEngine::DisplayRadioStationName() { // 0x49B52C
    AERadioTrackManager.DisplayRadioStationName();
}
int8 CAudioEngine::GetCurrentRadioStationID() { // 0x49B538
    return AERadioTrackManager.GetCurrentRadioStationID();
}
void CAudioEngine::PlayRadioAnnouncement(uint32) {} // 0x49B544, empty

// 0x49B03C
void CAudioEngine::StopAmbienceTrack(uint8 wait) {
    AEAmbienceTrackManager.StopAmbienceTrack();
    if (wait)
        WaitUntilInactive(
            AEAmbienceTrackManager,
            [] { return AEAmbienceTrackManager.IsAmbienceTrackActive(); });
}

// 0x49B548
void CAudioEngine::PreloadCutsceneTrack(int16 track, uint8 a) {
    StopCurrentTrack(*this);
    AECutsceneTrackManager.PreloadCutsceneTrack(track, a);
}
void CAudioEngine::PlayPreloadedCutsceneTrack() { // 0x49B6C4
    AECutsceneTrackManager.PlayPreloadedCutsceneTrack();
}

// 0x49B6D0
void CAudioEngine::StopCutsceneTrack(uint8 restartRadio) {
    AECutsceneTrackManager.StopCutsceneTrack();
    if (restartRadio) {
        WaitUntilInactive(
            AECutsceneTrackManager,
            [] { return AECutsceneTrackManager.IsCutsceneTrackActive(); });
        const uint8 vehicleRadioActive =
            AERadioTrackManager.IsVehicleRadioActive();
        if (m_nActiveRadioStationBeforeCutscene >= 0) {
            if (vehicleRadioActive)
                AERadioTrackManager.StartRadio(
                    m_nActiveRadioStationBeforeCutscene, 0, 0.0f, 0);
            m_nActiveRadioStationBeforeCutscene = -1;
        } else if (vehicleRadioActive) {
            AERadioTrackManager.StartRadio(
                StaticGetPlayerVehicleAudioSettingsForRadio());
        }
        m_bPlayingMissionCompleteTrack = 0;
    } else if (m_bPlayingMissionCompleteTrack) {
        m_bStoppingMissionCompleteTrack = 1;
        m_bPlayingMissionCompleteTrack = 0;
    }
}
uint8 CAudioEngine::IsCutsceneTrackActive() { // 0x49B7D4
    return AECutsceneTrackManager.IsCutsceneTrackActive();
}
int8 CAudioEngine::GetCutsceneTrackStatus() { // 0x49B7E0
    return AECutsceneTrackManager.GetCutsceneTrackStatus();
}

// 0x49B7EC
void CAudioEngine::PreloadBeatTrack(int16 track) {
    StopCurrentTrack(*this);
    AECutsceneTrackManager.PreloadBeatTrack(track, 0);
}
// 0x49B964
void CAudioEngine::PlayPreloadedBeatTrack(uint8 missionComplete) {
    AECutsceneTrackManager.PlayPreloadedCutsceneTrack();
    m_bPlayingMissionCompleteTrack = missionComplete;
}
void CAudioEngine::StopBeatTrack() { // 0x49B994
    StopCutsceneTrack(1);
}
// 0x49B99C
tBeatInfo* CAudioEngine::GetBeatInfo() {
    AEAudioHardware.GetBeatInfo(&m_BeatInfo);
    return &m_BeatInfo;
}
// 0x49B9CC
bool CAudioEngine::IsBeatInfoPresent() {
    AEAudioHardware.GetBeatInfo(&m_BeatInfo);
    return m_BeatInfo.bBeatInfoPresent != 0;
}
void CAudioEngine::PauseBeatTrack(uint8 pause) { // 0x49BA04
    AECutsceneTrackManager.PauseTrack(pause);
}
uint8 CAudioEngine::DoesAmbienceTrackOverrideRadio() { // 0x49BA10
    return AEAmbienceTrackManager.m_bOverrideRadio;
}
uint8 CAudioEngine::IsAmbienceRadioActive() { // 0x49BA20
    return AEAmbienceTrackManager.IsAmbienceRadioActive();
}

void CAudioEngine::PreloadMissionAudio(uint8 slot, int32 event) { // 0x49BA2C
    m_ScriptAudioEntity.PreloadMissionAudio(slot, event);
}
uint8 CAudioEngine::GetMissionAudioLoadingStatus(uint8 slot) { // 0x49BA34
    return m_ScriptAudioEntity.GetMissionAudioLoadingStatus(slot);
}
void CAudioEngine::PlayLoadedMissionAudio(uint8 slot) { // 0x49BA3C
    m_ScriptAudioEntity.PlayLoadedMissionAudio(slot);
}
uint8 CAudioEngine::IsMissionAudioSampleFinished(uint8 slot) { // 0x49BA44
    return m_ScriptAudioEntity.IsMissionAudioSampleFinished(slot);
}
tAudioEvent CAudioEngine::GetMissionAudioEvent(uint8 slot) { // 0x49BA4C
    return m_ScriptAudioEntity.GetMissionAudioEvent(slot);
}
CVector* CAudioEngine::GetMissionAudioPosition(uint8 slot) { // 0x49BA54
    return m_ScriptAudioEntity.GetMissionAudioPosition(slot);
}
void CAudioEngine::ClearMissionAudio(uint8 slot) { // 0x49BA5C
    m_ScriptAudioEntity.ClearMissionAudio(slot);
}
void CAudioEngine::SetMissionAudioPosition(uint8 slot,
                                           CVector& position) { // 0x49BA64
    m_ScriptAudioEntity.SetMissionAudioPosition(slot, position);
}
void CAudioEngine::AttachMissionAudioToPed(uint8 slot, CPed* ped) { // 0x49BA6C
    m_ScriptAudioEntity.AttachMissionAudioToPhysical(
        slot, reinterpret_cast<CPhysical*>(ped));
}
void CAudioEngine::AttachMissionAudioToObject(uint8 slot,
                                              CObject* object) { // 0x49BA74
    m_ScriptAudioEntity.AttachMissionAudioToPhysical(
        slot, reinterpret_cast<CPhysical*>(object));
}
void CAudioEngine::AttachMissionAudioToPhysical(
    uint8 slot, CPhysical* physical) { // 0x49BA7C
    m_ScriptAudioEntity.AttachMissionAudioToPhysical(slot, physical);
}
void CAudioEngine::ReportMissionAudioEvent(uint16 event,
                                           CVector& position) { // 0x49BA84
    m_ScriptAudioEntity.ReportMissionAudioEvent(event, position);
}
void CAudioEngine::ReportMissionAudioEvent(uint16 event,
                                           CObject* object) { // 0x49BA8C
    m_ScriptAudioEntity.ReportMissionAudioEvent(
        event, reinterpret_cast<CPhysical*>(object), 0.0f, 1.0f);
}
void CAudioEngine::ReportMissionAudioEvent(uint16 event,
                                           CPed* ped) { // 0x49BA9C
    m_ScriptAudioEntity.ReportMissionAudioEvent(
        event, reinterpret_cast<CPhysical*>(ped), 0.0f, 1.0f);
}
void CAudioEngine::ReportMissionAudioEvent(uint16 event,
                                           CVehicle* vehicle) { // 0x49BAAC
    m_ScriptAudioEntity.ReportMissionAudioEvent(
        event, reinterpret_cast<CPhysical*>(vehicle), 0.0f, 1.0f);
}
void CAudioEngine::ReportMissionAudioEvent(uint16 event,
                                           CPhysical* physical, float a,
                                           float b) { // 0x49BABC
    m_ScriptAudioEntity.ReportMissionAudioEvent(event, physical, a, b);
}
void CAudioEngine::SayPedless(int32 event, int16 a, CEntity* entity,
                              uint32 b, float volume, uint8 c, uint8 d,
                              uint8 e) { // 0x49BAC4
    m_PedlessSpeechAudioEntity.AddSayEvent(event, a, entity, b, volume,
                                           c, d, e);
}
void CAudioEngine::DisablePoliceScanner(uint8 a, uint8 b) { // 0x49BAD0
    CAEPoliceScannerAudioEntity::DisableScanner(a, b);
}
void CAudioEngine::EnablePoliceScanner() { // 0x49BADC
    CAEPoliceScannerAudioEntity::EnableScanner();
}
void CAudioEngine::StopPoliceScanner(uint8 a) { // 0x49BAE0
    CAEPoliceScannerAudioEntity::StopScanner(a);
}
// 0x49BAE8
void CAudioEngine::StartLoadingTune() {
    m_FrontendAudioEntity.AddAudioEvent(0x32, 0.0f, 1.0f);
    AESoundManager.Service();
}
void CAudioEngine::PauseAllSounds() { // 0x49BB14
    AEAudioHardware.PauseAllSounds();
}
void CAudioEngine::ResumeAllSounds() { // 0x49BB20
    AEAudioHardware.ResumeAllSounds();
}

// 0x57B868 — saves the 4 script mission-audio slots (0x30 each)
// of the global AudioEngine; `this` is ignored (quirk).
void CAudioEngine::Save() {
    uint8* slots = reinterpret_cast<uint8*>(&AudioEngine) + 0x3A8;
    for (int32 i = 0; i < 4; ++i) {
        SaveFence();
        void* buffer = std::malloc(0x30);
        std::memcpy(buffer, slots + i * 0x30, 0x30);
        CGenericGameStorage::_SaveDataToWorkBuffer(buffer, 0x30);
        std::free(buffer);
    }
}

// 0x57C634 — mirror of Save, into the global.
void CAudioEngine::Load() {
    uint8* slots = reinterpret_cast<uint8*>(&AudioEngine) + 0x3A8;
    for (int32 i = 0; i < 4; ++i) {
        LoadFence();
        CGenericGameStorage::_LoadDataFromWorkBuffer(slots + i * 0x30,
                                                     0x30);
    }
}
