// MobileMenuImplFree — free functions of original
// FrontEnd/MobileMenuImpl.cpp. Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - SettingsBeforeStartingGame deletes widget 156 (WIDGET_SHOP
//   in TouchInterface.h) after clearing the help-text queue of
//   widget 162 (WIDGET_HELP_TEXT); the two ids differ.
// - SendLanguageToSC: language values outside 0..6 (including
//   negative, via unsigned compare) send nothing.
// - Menu_ApplyLanguage only touches fonts when the language
//   actually changed; values <5 add the EFIGS font, 5 Russian,
//   6 Japanese, >6 none. m_PrefsLanguage is stored truncated
//   to int8 before the font choice re-reads the full setting.
// - Menu_ApplyAudioSettings hardcodes bass enhance off.
// - Menu_SaveSettings/Menu_LoadSettings always SetDir("") at
//   the end, even when the file could not be opened.
// - Menu_LoadSettings presets m_bUpAndDownInverted to 1 before
//   reading, forces both mouse-steering/flying flags to 0
//   after reading them, and applies audio+language only when
//   the stored version is >= 8; the fx-quality local is
//   uninitialised if its read comes up short (BELUM TERBUKTI
//   whether the original source initialised it; the locked
//   build does not).
// - Menu_DrawLoadScreen ignores its int argument and passes
//   (lastOne, !lastOne) to DoPCScreenChange; Menu_IsPlayingGame
//   and Menu_PopulateSaves ignore their bool argument.
// - Menu_RetryMission/Menu_LoadSlot load AllowMissionReplay
//   after SettingsBeforeStartingGame but before writing
//   SelectedSlot/WantsToLoad, and clear it unless that load
//   reads 6; a value changed during SettingsBeforeStartingGame
//   is therefore seen and cleared.
// - Menu_Resume sets SelectedSlot before
//   SettingsBeforeStartingGame and WantsToLoad after it, with
//   no gGameState/AllowMissionReplay/bMissionPackGame handling.
// - ProcessShaderCache picks scache_small.txt when
//   MS_Visuals != 0 and scache_small_low.txt when it is 0;
//   sscanf's result is ignored (hash preset 0 per line),
//   malloc failure is unchecked, and emu_ShaderListCompile is
//   called even with (null, 0) when the first line read fails.
// - Menu_ClearSlots/Menu_PopulateSaves zero only the first
//   GxtChar of each slot name/date and set every ms_Slots[i]
//   to 1; PopulateSaves copies exactly 0x30 bytes of GXT text
//   into ms_SlotFileName[slot] and forces element [24] to 0.
#include "MobileMenuImplFree.h"

#include "../Audio/AudioEngine.h"     // CAudioEngine, AudioEngine
#include "../Control/MissionCleanup.h" // CMissionCleanup
#include "../Core/Cheat.h"            // CCheat
#include "../Core/FileMgr.h"          // CFileMgr
#include "../Core/Game.h"             // CGame::bMissionPackGame
#include "../Core/GenericGameStorage.h" // CGenericGameStorage
#include "../Core/PcSave.h"           // C_PcSave, PcSaveHelper,
                                      // TopLineEmptyFile
#include "../Core/Stats.h"            // CStats
#include "../Core/Text.h"             // CText, TheText
#include "../Core/Timer.h"            // CTimer
#include "../Fx/Fx.h"                 // Fx_c, g_fx
#include "Hud.h"                      // CHud
#include "LoadingScreen.h"            // CLoadingScreen
#include "Messages.h"                 // CMessages

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

// ---- external functions (asm-labelled to original symbols) ----
// Their canonical headers conflict with Sprite2d.h in this TU
// (see header note); signatures/offsets are TERAMATI.
extern "C" {
void CRadarClearBlip(int32 id) asm("_ZN6CRadar9ClearBlipEi");
void CCameraSetFadeColour(void* self, uint8 r, uint8 g, uint8 b)
    asm("_ZN7CCamera13SetFadeColourEhhh");
void CCameraFade(void* self, float duration, int16 direction)
    asm("_ZN7CCamera4FadeEfs");
void CCameraProcessFade(void* self) asm("_ZN7CCamera11ProcessFadeEv");
void CWidgetHelpTextClearQueue(void* self, bool clearCurrent)
    asm("_ZN15CWidgetHelpText10ClearQueueEb");
void CHIDRemoveQueuedText() asm("_ZN4CHID16RemoveQueuedTextEv");
void CTouchInterfaceDeleteWidget(int32 id)
    asm("_ZN15CTouchInterface12DeleteWidgetENS_9WidgetIDsE");
void CFontAddEFIGSFont() asm("_ZN5CFont12AddEFIGSFontEv");
void CFontAddRussianTexture() asm("_ZN5CFont17AddRussianTextureEv");
void CFontAddJapaneseTexture() asm("_ZN5CFont18AddJapaneseTextureEv");
void* CPadGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
void CPadClear(void* self, bool clearDisableFlags, bool keepPhase)
    asm("_ZN4CPad5ClearEbb");
void CPadClearKeyBoardHistory(void* self)
    asm("_ZN4CPad20ClearKeyBoardHistoryEv");
void CPadClearMouseHistory(void* self)
    asm("_ZN4CPad17ClearMouseHistoryEv");
bool DoRWStuffStartOfFrame(int16 r1, int16 g1, int16 b1, int16 r2,
                           int16 g2, int16 b2, int16 a)
    asm("_Z21DoRWStuffStartOfFramesssssss");
void DoRWStuffEndOfFrame(bool noSwap) asm("_Z19DoRWStuffEndOfFrameb");
int32 OSFileRead(void* file, void* data, int32 size)
    asm("_Z11OS_FileReadPvS_i");
void EmuShaderListCompile(uint32* hashes, uint32 count)
    asm("_Z21emu_ShaderListCompilePjj");
char* GxtCharToAscii(uint16* text, uint8 flag)
    asm("_Z14GxtCharToAsciiPth");
} // extern "C"

// CPad::DisablePlayerControls at +0x110 (Pad.h, TERAMATI).
uint16& DisablePlayerControls(void* pad) {
    return *reinterpret_cast<uint16*>(static_cast<uint8*>(pad) + 0x110);
}

} // namespace

// Globals owned elsewhere (asm labels, exact original names).
extern uint8 frontEndMenuManagerRaw[] asm("FrontEndMenuManager");
extern uint8 theCameraRaw[] asm("TheCamera");
extern float cameraMouseAccelHorzntl
    asm("_ZN7CCamera20m_fMouseAccelHorzntlE");
extern void* touchInterfaceWidgets[]
    asm("_ZN15CTouchInterface10m_pWidgetsE");
extern uint8 mousePointerStateHelperRaw[] asm("MousePointerStateHelper");
extern bool vehicleEnableMouseSteering
    asm("_ZN8CVehicle22m_bEnableMouseSteeringE");
extern bool vehicleEnableMouseFlying
    asm("_ZN8CVehicle20m_bEnableMouseFlyingE");
extern CMissionCleanup missionCleanUp
    asm("_ZN11CTheScripts14MissionCleanUpE");

// File-statics of the original TU (asm labels, see header note).
const int32 SETTINGS_VERSION_NUM asm("_ZL20SETTINGS_VERSION_NUM") = 8;
uint16 oldDisablePlayerControls asm("_ZL24oldDisablePlayerControls");

// 0x367A40
void SettingsBeforeStartingGame() {
    std::memset(CStats::FavoriteRadioStationList, 0,
                sizeof(CStats::FavoriteRadioStationList));
    AudioEngine.Reset();
    int32 waypointBlip = gMobileMenu.waypoint_blip;
    gMobileMenu.m_WantsToRestartGame = 1;
    if (waypointBlip) {
        CRadarClearBlip(waypointBlip);
        gMobileMenu.waypoint_blip = 0;
    }
    CStats::UpdateRespectStat(1);
    CCheat::m_bHasPlayerCheated = 0;
    CHud::SetZoneName(nullptr, 1);
    CCameraSetFadeColour(theCameraRaw, 0, 0, 0);
    CCameraFade(theCameraRaw, 0.0f, 0);
    CCameraProcessFade(theCameraRaw);
    CCameraFade(theCameraRaw, 2.0f, 1);
    // m_pWidgets[162] is WIDGET_HELP_TEXT (TouchInterface.h).
    if (touchInterfaceWidgets[162])
        CWidgetHelpTextClearQueue(touchInterfaceWidgets[162], true);
    CHIDRemoveQueuedText();
    CTouchInterfaceDeleteWidget(156); // WIDGET_SHOP, sic
}

// 0x367B20. m_PrefsLanguage at FrontEndMenuManager +0x48
// (MenuManager.h, TERAMATI); jump table order TERAMATI.
void SendLanguageToSC() {
    switch (*reinterpret_cast<int8*>(frontEndMenuManagerRaw + 0x48)) {
    case 0: SCSetCurrentLangauge("en"); break;
    case 1: SCSetCurrentLangauge("fr"); break;
    case 2: SCSetCurrentLangauge("de"); break;
    case 3: SCSetCurrentLangauge("it"); break;
    case 4: SCSetCurrentLangauge("es"); break;
    case 5: SCSetCurrentLangauge("ru"); break;
    case 6: SCSetCurrentLangauge("ja"); break;
    default: break;
    }
}

// 0x367BA0
void Menu_ApplyLanguage() {
    int32 language = MobileSettings::settings[MS_Language].value;
    int8& prefsLanguage =
        *reinterpret_cast<int8*>(frontEndMenuManagerRaw + 0x48);
    if (language == prefsLanguage)
        return;
    prefsLanguage = static_cast<int8>(language);
    char missionTextName[8]; // stack layout TERAMATI
    TheText.GetNameOfLoadedMissionText(missionTextName);
    TheText.Load(0);
    if (missionTextName[0])
        TheText.LoadMissionText(missionTextName);
    language = MobileSettings::settings[MS_Language].value;
    if (static_cast<uint32>(language) < 5)
        CFontAddEFIGSFont();
    else if (language == 5)
        CFontAddRussianTexture();
    else if (language == 6)
        CFontAddJapaneseTexture();
}

// 0x367C70
void Menu_ApplyAudioSettings() {
    AudioEngine.SetMusicMasterVolume(static_cast<int8>(
        MobileSettings::settings[MS_MusicVolume].value));
    AudioEngine.SetEffectsMasterVolume(static_cast<int8>(
        MobileSettings::settings[MS_SFXVolume].value));
    AudioEngine.SetBassEnhanceOnOff(0);
    AudioEngine.SetRadioAutoRetuneOnOff(static_cast<uint8>(
        MobileSettings::settings[MS_Autotune].value));
}

// 0x367CC4. MousePointerStateHelper +1 is m_bUpAndDownInverted
// (MousePointerStateHelper.h, TERAMATI).
void Menu_SaveSettings() {
    CFileMgr::SetDirMyDocuments();
    unsigned long long file = CFileMgr::OpenFile("gta_sa.set", "w+b");
    if (file) {
        CFileMgr::Write(file,
                        const_cast<char*>(reinterpret_cast<const char*>(
                            &SETTINGS_VERSION_NUM)),
                        4);
        CFileMgr::Write(file,
                        reinterpret_cast<char*>(&cameraMouseAccelHorzntl),
                        4);
        CFileMgr::Write(
            file,
            reinterpret_cast<char*>(mousePointerStateHelperRaw + 1), 1);
        CFileMgr::Write(
            file, reinterpret_cast<char*>(&vehicleEnableMouseSteering),
            1);
        CFileMgr::Write(
            file, reinterpret_cast<char*>(&vehicleEnableMouseFlying), 1);
        int32 fxQuality = g_fx.GetFxQuality();
        CFileMgr::Write(file, reinterpret_cast<char*>(&fxQuality), 4);
        MobileSettings::SaveToFile(file);
        CFileMgr::CloseFile(file);
    }
    CFileMgr::SetDir("");
}

// 0x367DA0
void Menu_LoadSettings() {
    CFileMgr::SetDirMyDocuments();
    unsigned long long file = CFileMgr::OpenFile("gta_sa.set", "rb");
    if (file) {
        mousePointerStateHelperRaw[1] = 1;
        int32 version = 0;
        OSFileRead(reinterpret_cast<void*>(file), &version, 4);
        if (version >= SETTINGS_VERSION_NUM) {
            OSFileRead(reinterpret_cast<void*>(file),
                       &cameraMouseAccelHorzntl, 4);
            OSFileRead(reinterpret_cast<void*>(file),
                       mousePointerStateHelperRaw + 1, 1);
            OSFileRead(reinterpret_cast<void*>(file),
                       &vehicleEnableMouseSteering, 1);
            OSFileRead(reinterpret_cast<void*>(file),
                       &vehicleEnableMouseFlying, 1);
            vehicleEnableMouseSteering = false;
            vehicleEnableMouseFlying = false;
            int32 fxQuality; // uninitialised in the locked build
            OSFileRead(reinterpret_cast<void*>(file), &fxQuality, 4);
            g_fx.SetFxQuality(static_cast<FxQuality_e>(fxQuality));
            MobileSettings::LoadFromFile(file);
            Menu_ApplyAudioSettings(); // inlined in the locked build
            Menu_ApplyLanguage();
        }
        CFileMgr::CloseFile(file);
    }
    CFileMgr::SetDir("");
}

// 0x367EEC
void CachePlayerControls() {
    oldDisablePlayerControls = DisablePlayerControls(CPadGetPad(0));
}

// 0x367F10
void RestorePlayerControls() {
    uint16 cached = oldDisablePlayerControls;
    DisablePlayerControls(CPadGetPad(0)) = cached;
}

// 0x367F3C. CachePlayerControls is inlined in the locked build.
void Menu_SwitchOnFromGame() {
    DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
    DoRWStuffEndOfFrame(false);
    CachePlayerControls();
    DisablePlayerControls(CPadGetPad(0)) = 1;
    CPadClear(CPadGetPad(0), false, true);
    CPadClearKeyBoardHistory(CPadGetPad(0));
    CPadClearMouseHistory(CPadGetPad(0));
}

// 0x367FC0
void Menu_DrawLoadScreen(bool lastOne, int32) {
    CLoadingScreen::DoPCScreenChange(lastOne ? 1 : 0,
                                     lastOne ? 0 : 1);
    skipFrame = 1;
}

// 0x367FF4
void Menu_RetryMission() {
    AllowMissionReplay = 6;
    missionCleanUp.Process();
    if (CGenericGameStorage::CheckSlotDataValid(9, true)) {
        if (gGameState == 9)
            SettingsBeforeStartingGame();
        CGame::bMissionPackGame = 0;
        int32 allowMissionReplay = AllowMissionReplay;
        gMobileMenu.SelectedSlot = 9;
        gMobileMenu.WantsToLoad = true;
        if (allowMissionReplay != 6)
            AllowMissionReplay = 0;
    }
}

// 0x368084
bool Menu_LoadSlot(int32 slot) {
    if (!CGenericGameStorage::CheckSlotDataValid(slot, true))
        return false;
    if (gGameState == 9)
        SettingsBeforeStartingGame();
    CGame::bMissionPackGame = 0;
    int32 allowMissionReplay = AllowMissionReplay;
    gMobileMenu.SelectedSlot = slot;
    gMobileMenu.WantsToLoad = true;
    if (allowMissionReplay != 6)
        AllowMissionReplay = 0;
    return true;
}

// 0x368158. The hash list is an OSArray<uint32> (MobileMenu.h)
// with its pushBack growth inlined: newCap =
// 4*(numEntries+1)/3 + 3, malloc + memcpy + free (TERAMATI).
void ProcessShaderCache() {
    unsigned long long file = CFileMgr::OpenFile(
        MobileSettings::settings[MS_Visuals].value != 0
            ? "scache_small.txt"
            : "scache_small_low.txt",
        "r");
    if (!file)
        return;
    OSArray<uint32> hashes = {0, 0, nullptr};
    char line[256];
    if (CFileMgr::ReadLine(file, line, 256)) {
        do {
            uint32 hash = 0;
            std::sscanf(line, "%x", &hash);
            if (hashes.numAlloced < hashes.numEntries + 1) {
                hashes.numAlloced =
                    4 * (hashes.numEntries + 1) / 3 + 3;
                uint32* data = static_cast<uint32*>(
                    std::malloc(hashes.numAlloced * sizeof(uint32)));
                if (hashes.dataPtr) {
                    std::memcpy(data, hashes.dataPtr,
                                hashes.numEntries * sizeof(uint32));
                    std::free(hashes.dataPtr);
                }
                hashes.dataPtr = data;
            }
            hashes.dataPtr[hashes.numEntries++] = hash;
        } while (CFileMgr::ReadLine(file, line, 256));
    }
    EmuShaderListCompile(hashes.dataPtr, hashes.numEntries);
    CFileMgr::CloseFile(file);
    if (hashes.dataPtr)
        std::free(hashes.dataPtr);
}

// 0x3683E4
void Menu_NewGame() {
    AllowMissionReplay = 0;
    SettingsBeforeStartingGame();
}

// 0x3683F4
void Menu_PauseGame(bool pause) {
    if (pause)
        CTimer::StartUserPause();
    else
        CTimer::EndUserPause();
}

// 0x368400
void Menu_Resume() {
    if (CGenericGameStorage::CheckSlotDataValid(9, true)) {
        gMobileMenu.SelectedSlot = 9;
        SettingsBeforeStartingGame();
        gMobileMenu.WantsToLoad = true;
    }
}

// 0x36844C
bool Menu_IsPlayingGame(bool) {
    return gGameState == 9;
}

// 0x368464
bool Menu_DeleteSlot(int32 slot) {
    return PcSaveHelper.DeleteSlot(static_cast<int8>(slot));
}

// 0x36847C
void Menu_ClearSlots() {
    for (int32 i = 0; i < 9; i++) {
        CGenericGameStorage::ms_SlotFileName[i][0] = 0;
        CGenericGameStorage::ms_SlotSaveDate[i][0] = 0;
        CGenericGameStorage::ms_Slots[i] = 1;
    }
}

// 0x3684F0. Menu_ClearSlots is inlined at the top of the
// locked build. Filename buffer size BELUM TERBUKTI (stack
// layout suggests ~0xB4; 260 matches the PcSave/GenericGame-
// Storage filename buffers and is behaviour-identical).
void Menu_PopulateSaves(bool) {
    Menu_ClearSlots();
    char filename[260];
    for (int32 slot = 0; slot < 9; slot++) {
        PcSaveHelper.GenerateGameFilename(slot, filename);
        CFileMgr::SetDirMyDocuments();
        unsigned long long file = CFileMgr::OpenFile(filename, "rb");
        if (file) {
            CFileMgr::Seek(file, 5, 0);
            uint8 header[0x1AC];
            OSFileRead(reinterpret_cast<void*>(file), header, 0x1AC);
            uint32 key;
            std::memcpy(&key, header, 4);
            if (static_cast<int32>(
                    CGenericGameStorage::GetSavedVersionNumber(key)) >=
                    2 &&
                std::strncmp(reinterpret_cast<char*>(header + 4),
                             TopLineEmptyFile, 26) != 0) {
                CGenericGameStorage::ms_Slots[slot] = 0;
                uint16 name[24];
                std::memcpy(name, header + 4, 0x30);
                uint16* text = TheText.Get(GxtCharToAscii(name, 0));
                std::memcpy(CGenericGameStorage::ms_SlotFileName[slot],
                            text, 0x30);
                CGenericGameStorage::ms_SlotFileName[slot][24] = 0;
            }
            CFileMgr::CloseFile(file);
        }
        if (CGenericGameStorage::ms_Slots[slot] != 0 &&
            !CGenericGameStorage::CheckDataNotCorrupt(slot, filename)) {
            CMessages::InsertNumberInString(
                TheText.Get("FEC_SLC"), slot + 1, -1, -1, -1, -1, -1,
                CGenericGameStorage::ms_SlotFileName[slot]);
        }
    }
    CFileMgr::SetDir("");
}
