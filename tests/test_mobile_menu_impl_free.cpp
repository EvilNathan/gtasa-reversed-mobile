// Host tests for MobileMenuImplFree (source/game/HUD/
// MobileMenuImplFree.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_mobile_menu_impl_free.cpp
//       source/game/HUD/MobileMenuImplFree.cpp
//       -o /tmp/test_mobile_menu_impl_free
// Stubs for already-reversed classes (MobileMenu,
// MobileSettings, CAudioEngine, CText, CFileMgr, CTimer,
// CGenericGameStorage, C_PcSave, CMessages, CLoadingScreen,
// Fx_c, CMissionCleanup, CStats, CHud, CCheat, CGame,
// SCSetCurrentLangauge) are weak out-of-line definitions; the
// rest (CRadar, CCamera, CPad, CFont, CTouchInterface,
// CWidgetHelpText, CHID, DoRWStuff*, OS_FileRead,
// emu_ShaderListCompile, GxtCharToAscii) are strong test
// doubles. No libc/libm/std/new/delete/vtable stubs.
#include "../source/game/HUD/MobileMenuImplFree.h"

#include "../source/game/Audio/AudioEngine.h"
#include "../source/game/Control/MissionCleanup.h"
#include "../source/game/Core/Cheat.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/Game.h"
#include "../source/game/Core/GenericGameStorage.h"
#include "../source/game/Core/PcSave.h"
#include "../source/game/Core/Stats.h"
#include "../source/game/Core/Text.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Fx/Fx.h"
#include "../source/game/HUD/Hud.h"
#include "../source/game/HUD/LoadingScreen.h"
#include "../source/game/HUD/Messages.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::string log_; // ordered call log, "name;" entries
static void Log(const char* name) { log_ += name; log_ += ';'; }
static bool Contains(const char* s) {
    return log_.find(s) != std::string::npos;
}

// fake file (single open file at a time is enough here)
static bool fileOpenFails = false;
static std::string lastOpenName, lastOpenMode, lastSetDir;
static int cntSetDirMyDocs = 0, cntCloseFile = 0;
static std::vector<uint8> writeBytes;
static std::vector<uint8> readBytes;
static size_t readPos = 0;
static std::vector<std::string> readLines;
static size_t readLinePos = 0;
static int64 seekOffset = -1;

static bool slotValid = true;
static int32 lastCheckSlot = -1;
static bool lastCheckDelete = false;
static bool corruptOk[9];
static int32 deleteSlotResult = 1, lastDeleteSlot = -1;
static int32 fxQualityStub = 2, lastSetFxQuality = -1;
static std::string missionTextNameStub;
static int cntTextLoad = 0, cntLoadMissionText = 0;
static std::string lastScLanguage;
static int cntScLanguage = 0;
static int32 musicVol = -1, sfxVol = -1, bassOn = -1, retuneOn = -1;
static bool mutateAllowOnReset = false;
static uint32 pcScreenA = 99, pcScreenB = 99;
static int cntStartPause = 0, cntEndPause = 0;
static int cntMissionCleanup = 0, cntSaveToFile = 0, cntLoadFromFile = 0;
static uint16 textGetBuffer[64];
static uint16 fecBuffer[64];

// ---- globals ---------------------------------------------------------------
int32 AllowMissionReplay;
uint32 gGameState;
int32 skipFrame;
MobileMenu gMobileMenu;
alignas(16) uint8 stubFrontEnd[0x100] asm("FrontEndMenuManager");
alignas(16) uint8 stubCamera[0x100] asm("TheCamera");
alignas(16) uint8 stubMouseHelper[8] asm("MousePointerStateHelper");
alignas(16) uint8 stubAudioEngine[0x100] asm("AudioEngine");
alignas(16) uint8 stubTheText[0xAB0] asm("TheText");
alignas(16) uint8 stubPcSave[8] asm("PcSaveHelper");
alignas(16) uint8 stubFx[0x100] asm("g_fx");
alignas(16) uint8 stubMissionCleanUp[0x260]
    asm("_ZN11CTheScripts14MissionCleanUpE");
char TopLineEmptyFile[27] = "THIS FILE IS NOT VALID YET";
extern uint16 oldDisablePlayerControls
    asm("_ZL24oldDisablePlayerControls");

// ---- weak stubs: already-reversed classes ----------------------------------
WEAK MobileMenu::MobileMenu() {
    std::memset(static_cast<void*>(this), 0, sizeof(*this));
}
WEAK MobileMenu::~MobileMenu() {}
WEAK void SCSetCurrentLangauge(const char* lang) {
    lastScLanguage = lang;
    cntScLanguage++;
}
WEAK MobileSettings::Setting MobileSettings::settings[MS_MAX];
WEAK void MobileSettings::SaveToFile(unsigned long long) {
    cntSaveToFile++;
    Log("SaveToFile");
}
WEAK void MobileSettings::LoadFromFile(unsigned long long) {
    cntLoadFromFile++;
    Log("LoadFromFile");
}
WEAK void CAudioEngine::Reset() {
    Log("AudioReset");
    if (mutateAllowOnReset)
        AllowMissionReplay = 3;
}
WEAK void CAudioEngine::SetMusicMasterVolume(int8 v) { musicVol = v; }
WEAK void CAudioEngine::SetEffectsMasterVolume(int8 v) { sfxVol = v; }
WEAK void CAudioEngine::SetBassEnhanceOnOff(uint8 v) { bassOn = v; }
WEAK void CAudioEngine::SetRadioAutoRetuneOnOff(uint8 v) {
    retuneOn = v;
}
WEAK int32 CStats::FavoriteRadioStationList[14];
WEAK void CStats::UpdateRespectStat(uint8 reset) {
    Log(reset == 1 ? "Respect1" : "RespectOther");
}
WEAK uint8 CCheat::m_bHasPlayerCheated;
WEAK void CHud::SetZoneName(uint16* name, uint8 force) {
    Log(!name && force == 1 ? "ZoneNull1" : "ZoneOther");
}
WEAK void CText::GetNameOfLoadedMissionText(char* name) {
    std::strcpy(name, missionTextNameStub.c_str());
}
WEAK void CText::Load(uint8) { cntTextLoad++; Log("TextLoad"); }
WEAK void CText::LoadMissionText(char*) {
    cntLoadMissionText++;
    Log("LoadMissionText");
}
WEAK uint16* CText::Get(const char* key) {
    if (std::strcmp(key, "FEC_SLC") == 0)
        return fecBuffer;
    for (int i = 0; i < 64; i++)
        textGetBuffer[i] = static_cast<uint16>('A' + (i % 26));
    return textGetBuffer;
}
WEAK void CFileMgr::SetDirMyDocuments() { cntSetDirMyDocs++; }
WEAK void CFileMgr::SetDir(const char* dir) { lastSetDir = dir; }
WEAK unsigned long long CFileMgr::OpenFile(const char* name,
                                           const char* mode) {
    lastOpenName = name;
    lastOpenMode = mode;
    if (fileOpenFails)
        return 0;
    readPos = 0;
    readLinePos = 0;
    return 0xF11E;
}
WEAK int32 CFileMgr::Write(unsigned long long, char* buf, int32 size) {
    for (int32 i = 0; i < size; i++)
        writeBytes.push_back(static_cast<uint8>(buf[i]));
    return size;
}
WEAK bool CFileMgr::Seek(unsigned long long, int32 offset, int32) {
    seekOffset = offset;
    readPos = static_cast<size_t>(offset);
    return true;
}
WEAK bool CFileMgr::ReadLine(unsigned long long, char* buf, int32) {
    if (readLinePos >= readLines.size())
        return false;
    std::strcpy(buf, readLines[readLinePos++].c_str());
    return true;
}
WEAK int32 CFileMgr::CloseFile(unsigned long long) {
    cntCloseFile++;
    Log("CloseFile");
    return 0;
}
WEAK void CTimer::StartUserPause() { cntStartPause++; }
WEAK void CTimer::EndUserPause() { cntEndPause++; }
WEAK int32 CGenericGameStorage::ms_Slots[9];
WEAK GxtChar CGenericGameStorage::ms_SlotFileName[9][260];
WEAK GxtChar CGenericGameStorage::ms_SlotSaveDate[9][70];
WEAK bool CGenericGameStorage::CheckSlotDataValid(int32 slot,
                                                  bool deleteRw) {
    lastCheckSlot = slot;
    lastCheckDelete = deleteRw;
    return slotValid;
}
WEAK bool CGenericGameStorage::CheckDataNotCorrupt(int32 slot, char*) {
    return corruptOk[slot];
}
WEAK uint32 CGenericGameStorage::GetSavedVersionNumber(uint32 key) {
    return key; // test stores the version as the key
}
WEAK bool C_PcSave::DeleteSlot(int8 slot) {
    lastDeleteSlot = slot;
    return deleteSlotResult != 0;
}
WEAK void C_PcSave::GenerateGameFilename(int32 slot, char* name) {
    std::sprintf(name, "slot%d", slot);
}
WEAK void CMessages::InsertNumberInString(uint16*, int32 number, int32,
                                          int32, int32, int32, int32,
                                          uint16* dst) {
    dst[0] = static_cast<uint16>(0xFEC0 + number);
    dst[1] = 0;
}
WEAK void CLoadingScreen::DoPCScreenChange(Bool a, Bool b) {
    pcScreenA = a;
    pcScreenB = b;
}
WEAK FxQuality_e Fx_c::GetFxQuality() {
    return static_cast<FxQuality_e>(fxQualityStub);
}
WEAK void Fx_c::SetFxQuality(FxQuality_e q) { lastSetFxQuality = q; }
WEAK void CMissionCleanup::Process() {
    cntMissionCleanup++;
    Log("MissionCleanup");
}
WEAK uint8 CGame::bMissionPackGame;

// ---- strong stubs: not yet reversed ----------------------------------------
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args

static int32 lastClearBlip = -1, cntClearBlip = 0;
EXT(void, StubClearBlip, "_ZN6CRadar9ClearBlipEi", (int32 id)) {
    lastClearBlip = id;
    cntClearBlip++;
}
static int cntFadeColour = 0, cntProcessFade = 0;
static float fadeDurations[4];
static int32 fadeDirections[4], cntFade = 0;
EXT(void, StubSetFadeColour, "_ZN7CCamera13SetFadeColourEhhh",
    (void*, uint8, uint8, uint8)) {
    cntFadeColour++;
}
EXT(void, StubFade, "_ZN7CCamera4FadeEfs",
    (void*, float duration, int16 direction)) {
    fadeDurations[cntFade] = duration;
    fadeDirections[cntFade] = direction;
    cntFade++;
}
EXT(void, StubProcessFade, "_ZN7CCamera11ProcessFadeEv", (void*)) {
    cntProcessFade++;
    Log("ProcessFade");
}
float stubMouseAccel asm("_ZN7CCamera20m_fMouseAccelHorzntlE");
void* stubWidgetsAlias[190] asm("_ZN15CTouchInterface10m_pWidgetsE");
static int32 lastDeletedWidget = -1, cntClearQueue = 0;
static bool lastClearQueueArg = false;
EXT(void, StubClearQueue, "_ZN15CWidgetHelpText10ClearQueueEb",
    (void*, bool clearCurrent)) {
    cntClearQueue++;
    lastClearQueueArg = clearCurrent;
}
static int cntRemoveQueuedText = 0;
EXT(void, StubRemoveQueuedText, "_ZN4CHID16RemoveQueuedTextEv", ()) {
    cntRemoveQueuedText++;
}
EXT(void, StubDeleteWidget,
    "_ZN15CTouchInterface12DeleteWidgetENS_9WidgetIDsE", (int32 id)) {
    lastDeletedWidget = id;
}
static int cntEfigs = 0, cntRussian = 0, cntJapanese = 0;
EXT(void, StubEfigs, "_ZN5CFont12AddEFIGSFontEv", ()) { cntEfigs++; }
EXT(void, StubRussian, "_ZN5CFont17AddRussianTextureEv", ()) {
    cntRussian++;
}
EXT(void, StubJapanese, "_ZN5CFont18AddJapaneseTextureEv", ()) {
    cntJapanese++;
}
alignas(16) static uint8 stubPad[0x200];
static int cntPadClear = 0, cntClearKb = 0, cntClearMouse = 0;
static bool padClearA = true, padClearB = false;
EXT(void*, StubGetPad, "_ZN4CPad6GetPadEi", (int32)) { return stubPad; }
EXT(void, StubPadClear, "_ZN4CPad5ClearEbb",
    (void*, bool a, bool b)) {
    cntPadClear++;
    padClearA = a;
    padClearB = b;
}
EXT(void, StubClearKb, "_ZN4CPad20ClearKeyBoardHistoryEv", (void*)) {
    cntClearKb++;
}
EXT(void, StubClearMouse, "_ZN4CPad17ClearMouseHistoryEv", (void*)) {
    cntClearMouse++;
}
static int32 rwStartArgs[7], cntRwStart = 0, cntRwEnd = 0;
static bool rwEndArg = true;
EXT(bool, StubRwStart, "_Z21DoRWStuffStartOfFramesssssss",
    (int16 a, int16 b, int16 c, int16 d, int16 e, int16 f, int16 g)) {
    rwStartArgs[0] = a; rwStartArgs[1] = b; rwStartArgs[2] = c;
    rwStartArgs[3] = d; rwStartArgs[4] = e; rwStartArgs[5] = f;
    rwStartArgs[6] = g;
    cntRwStart++;
    return true;
}
EXT(void, StubRwEnd, "_Z19DoRWStuffEndOfFrameb", (bool noSwap)) {
    cntRwEnd++;
    rwEndArg = noSwap;
}
EXT(int32, StubOsFileRead, "_Z11OS_FileReadPvS_i",
    (void*, void* data, int32 size)) {
    int32 n = 0;
    while (n < size && readPos < readBytes.size())
        static_cast<uint8*>(data)[n++] = readBytes[readPos++];
    return n;
}
static std::vector<uint32> compiledHashes;
static int cntCompile = 0;
EXT(void, StubShaderCompile, "_Z21emu_ShaderListCompilePjj",
    (uint32* hashes, uint32 count)) {
    cntCompile++;
    compiledHashes.assign(hashes, hashes + count);
}
EXT(char*, StubGxtToAscii, "_Z14GxtCharToAsciiPth",
    (uint16* text, uint8)) {
    static char buf[64];
    int i = 0;
    while (text[i] && i < 63) {
        buf[i] = static_cast<char>(text[i]);
        i++;
    }
    buf[i] = 0;
    return buf;
}
bool stubMouseSteering asm("_ZN8CVehicle22m_bEnableMouseSteeringE");
bool stubMouseFlying asm("_ZN8CVehicle20m_bEnableMouseFlyingE");

static uint16& PadDisable() {
    return *reinterpret_cast<uint16*>(stubPad + 0x110);
}
static int8& PrefsLanguage() {
    return *reinterpret_cast<int8*>(stubFrontEnd + 0x48);
}
static void ResetLog() { log_.clear(); }

int main() {
    for (int i = 0; i < 9; i++)
        corruptOk[i] = true;

    // SettingsBeforeStartingGame
    for (int i = 0; i < 14; i++)
        CStats::FavoriteRadioStationList[i] = 7;
    CCheat::m_bHasPlayerCheated = 1;
    gMobileMenu.waypoint_blip = 42;
    gMobileMenu.m_WantsToRestartGame = 0;
    stubWidgetsAlias[162] = stubPad; // any non-null widget
    ResetLog();
    SettingsBeforeStartingGame();
    for (int i = 0; i < 14; i++)
        CHECK(CStats::FavoriteRadioStationList[i] == 0);
    CHECK(gMobileMenu.m_WantsToRestartGame == 1);
    CHECK(cntClearBlip == 1 && lastClearBlip == 42);
    CHECK(gMobileMenu.waypoint_blip == 0);
    CHECK(CCheat::m_bHasPlayerCheated == 0);
    CHECK(Contains("AudioReset;") && Contains("Respect1;") &&
          Contains("ZoneNull1;") && Contains("ProcessFade;"));
    CHECK(cntFadeColour == 1 && cntFade == 2 && cntProcessFade == 1);
    CHECK(fadeDurations[0] == 0.0f && fadeDirections[0] == 0);
    CHECK(fadeDurations[1] == 2.0f && fadeDirections[1] == 1);
    CHECK(cntClearQueue == 1 && lastClearQueueArg);
    CHECK(cntRemoveQueuedText == 1);
    CHECK(lastDeletedWidget == 156); // quirk: not 162
    stubWidgetsAlias[162] = nullptr;
    cntClearQueue = 0;
    SettingsBeforeStartingGame(); // no blip, no help widget
    CHECK(cntClearBlip == 1 && cntClearQueue == 0);

    // SendLanguageToSC
    const char* langs[7] = {"en", "fr", "de", "it", "es", "ru", "ja"};
    for (int i = 0; i < 7; i++) {
        PrefsLanguage() = static_cast<int8>(i);
        SendLanguageToSC();
        CHECK(lastScLanguage == langs[i]);
    }
    cntScLanguage = 0;
    PrefsLanguage() = 7;
    SendLanguageToSC();
    PrefsLanguage() = -1;
    SendLanguageToSC();
    CHECK(cntScLanguage == 0);

    // Menu_ApplyLanguage: unchanged -> nothing
    MobileSettings::settings[MS_Language].value = 2;
    PrefsLanguage() = 2;
    cntTextLoad = cntEfigs = 0;
    Menu_ApplyLanguage();
    CHECK(cntTextLoad == 0 && cntEfigs == 0);
    // changed, mission text present, EFIGS range
    MobileSettings::settings[MS_Language].value = 3;
    missionTextNameStub = "INTRO";
    cntLoadMissionText = 0;
    Menu_ApplyLanguage();
    CHECK(PrefsLanguage() == 3 && cntTextLoad == 1 &&
          cntLoadMissionText == 1 && cntEfigs == 1);
    // changed, no mission text, Russian / Japanese / out of range
    missionTextNameStub = "";
    MobileSettings::settings[MS_Language].value = 5;
    Menu_ApplyLanguage();
    CHECK(cntRussian == 1 && cntLoadMissionText == 1);
    MobileSettings::settings[MS_Language].value = 6;
    Menu_ApplyLanguage();
    CHECK(cntJapanese == 1);
    MobileSettings::settings[MS_Language].value = 9;
    cntEfigs = cntRussian = cntJapanese = 0;
    Menu_ApplyLanguage();
    CHECK(PrefsLanguage() == 9 && cntEfigs == 0 && cntRussian == 0 &&
          cntJapanese == 0);

    // Menu_ApplyAudioSettings (bass hardcoded off, int8 truncation)
    MobileSettings::settings[MS_MusicVolume].value = 300;
    MobileSettings::settings[MS_SFXVolume].value = 55;
    MobileSettings::settings[MS_Autotune].value = 1;
    Menu_ApplyAudioSettings();
    CHECK(musicVol == static_cast<int8>(300) && sfxVol == 55 &&
          bassOn == 0 && retuneOn == 1);

    // Menu_SaveSettings byte layout
    stubMouseAccel = 1.5f;
    stubMouseHelper[1] = 1;
    stubMouseSteering = true;
    stubMouseFlying = false;
    fxQualityStub = 3;
    writeBytes.clear();
    cntSaveToFile = cntCloseFile = cntSetDirMyDocs = 0;
    lastSetDir = "x";
    Menu_SaveSettings();
    CHECK(lastOpenName == "gta_sa.set" && lastOpenMode == "w+b");
    CHECK(cntSetDirMyDocs == 1 && cntSaveToFile == 1 &&
          cntCloseFile == 1 && lastSetDir == "");
    CHECK(writeBytes.size() == 4 + 4 + 1 + 1 + 1 + 4);
    int32 writtenVersion, writtenFx;
    float writtenAccel;
    std::memcpy(&writtenVersion, writeBytes.data(), 4);
    std::memcpy(&writtenAccel, writeBytes.data() + 4, 4);
    std::memcpy(&writtenFx, writeBytes.data() + 11, 4);
    CHECK(writtenVersion == 8 && writtenAccel == 1.5f &&
          writtenFx == 3);
    CHECK(writeBytes[8] == 1 && writeBytes[9] == 1 &&
          writeBytes[10] == 0);
    // open failure: still SetDir("")
    fileOpenFails = true;
    lastSetDir = "x";
    Menu_SaveSettings();
    CHECK(lastSetDir == "");
    fileOpenFails = false;

    // Menu_LoadSettings: version >= 8
    readBytes.clear();
    auto push32 = [&](int32 v) {
        uint8 b[4];
        std::memcpy(b, &v, 4);
        readBytes.insert(readBytes.end(), b, b + 4);
    };
    push32(8);
    float accelIn = 2.5f;
    uint8 accelBytes[4];
    std::memcpy(accelBytes, &accelIn, 4);
    readBytes.insert(readBytes.end(), accelBytes, accelBytes + 4);
    readBytes.push_back(0); // helper inverted
    readBytes.push_back(1); // steering (forced off after)
    readBytes.push_back(1); // flying (forced off after)
    push32(1);              // fx quality
    stubMouseHelper[1] = 9;
    stubMouseSteering = stubMouseFlying = false;
    MobileSettings::settings[MS_Language].value = 0;
    PrefsLanguage() = 0;
    cntLoadFromFile = cntCloseFile = 0;
    musicVol = -1;
    Menu_LoadSettings();
    CHECK(lastOpenName == "gta_sa.set" && lastOpenMode == "rb");
    CHECK(stubMouseAccel == 2.5f && stubMouseHelper[1] == 0);
    CHECK(!stubMouseSteering && !stubMouseFlying); // quirk
    CHECK(lastSetFxQuality == 1 && cntLoadFromFile == 1 &&
          cntCloseFile == 1 && lastSetDir == "");
    CHECK(musicVol == static_cast<int8>(300)); // audio applied
    // version < 8: nothing applied, file still closed
    readBytes.clear();
    push32(7);
    stubMouseHelper[1] = 9;
    cntLoadFromFile = cntCloseFile = 0;
    lastSetFxQuality = -1;
    Menu_LoadSettings();
    CHECK(stubMouseHelper[1] == 1); // preset before read
    CHECK(cntLoadFromFile == 0 && lastSetFxQuality == -1 &&
          cntCloseFile == 1 && lastSetDir == "");
    // open failure
    fileOpenFails = true;
    lastSetDir = "x";
    Menu_LoadSettings();
    CHECK(lastSetDir == "");
    fileOpenFails = false;

    // Cache/Restore/SwitchOnFromGame
    PadDisable() = 0x1234;
    CachePlayerControls();
    CHECK(oldDisablePlayerControls == 0x1234);
    PadDisable() = 9;
    RestorePlayerControls();
    CHECK(PadDisable() == 0x1234);
    PadDisable() = 0x77;
    cntRwStart = cntRwEnd = cntPadClear = cntClearKb = cntClearMouse = 0;
    Menu_SwitchOnFromGame();
    CHECK(cntRwStart == 1 && cntRwEnd == 1 && !rwEndArg);
    CHECK(rwStartArgs[0] == 0 && rwStartArgs[6] == 255);
    CHECK(oldDisablePlayerControls == 0x77 && PadDisable() == 1);
    CHECK(cntPadClear == 1 && !padClearA && padClearB);
    CHECK(cntClearKb == 1 && cntClearMouse == 1);

    // Menu_DrawLoadScreen (int arg ignored)
    skipFrame = 0;
    Menu_DrawLoadScreen(true, 12345);
    CHECK(pcScreenA == 1 && pcScreenB == 0 && skipFrame == 1);
    Menu_DrawLoadScreen(false, -7);
    CHECK(pcScreenA == 0 && pcScreenB == 1);

    // Menu_RetryMission
    slotValid = true;
    gGameState = 9;
    CGame::bMissionPackGame = 1;
    gMobileMenu.SelectedSlot = -1;
    gMobileMenu.WantsToLoad = false;
    cntMissionCleanup = 0;
    Menu_RetryMission();
    CHECK(AllowMissionReplay == 6); // set to 6, snapshot 6, kept
    CHECK(cntMissionCleanup == 1 && lastCheckSlot == 9 &&
          lastCheckDelete);
    CHECK(CGame::bMissionPackGame == 0 &&
          gMobileMenu.SelectedSlot == 9 && gMobileMenu.WantsToLoad);
    // snapshot is loaded after Settings...: a change to 3
    // during it is seen and cleared
    mutateAllowOnReset = true;
    Menu_RetryMission();
    CHECK(AllowMissionReplay == 0);
    mutateAllowOnReset = false;
    // invalid slot: Allow still set to 6, nothing else
    slotValid = false;
    gMobileMenu.SelectedSlot = -1;
    Menu_RetryMission();
    CHECK(AllowMissionReplay == 6 && gMobileMenu.SelectedSlot == -1);
    slotValid = true;

    // Menu_LoadSlot
    gGameState = 0; // no SettingsBeforeStartingGame
    AllowMissionReplay = 5;
    CHECK(Menu_LoadSlot(4));
    CHECK(gMobileMenu.SelectedSlot == 4 && gMobileMenu.WantsToLoad);
    CHECK(AllowMissionReplay == 0); // snapshot 5 != 6, cleared
    AllowMissionReplay = 6;
    CHECK(Menu_LoadSlot(2));
    CHECK(AllowMissionReplay == 6); // snapshot 6, kept
    slotValid = false;
    gMobileMenu.SelectedSlot = -1;
    CHECK(!Menu_LoadSlot(1));
    CHECK(gMobileMenu.SelectedSlot == -1);
    slotValid = true;

    // ProcessShaderCache
    MobileSettings::settings[MS_Visuals].value = 1;
    readLines = {"a", "1F", "zz", "deadBEEF"};
    cntCompile = cntCloseFile = 0;
    ProcessShaderCache();
    CHECK(lastOpenName == "scache_small.txt" && lastOpenMode == "r");
    CHECK(cntCompile == 1 && compiledHashes.size() == 4);
    CHECK(compiledHashes[0] == 0xa && compiledHashes[1] == 0x1f &&
          compiledHashes[2] == 0 && compiledHashes[3] == 0xdeadbeef);
    CHECK(cntCloseFile == 1);
    // growth: 40 lines
    readLines.clear();
    for (int i = 0; i < 40; i++) {
        char buf[16];
        std::sprintf(buf, "%x", i);
        readLines.push_back(buf);
    }
    MobileSettings::settings[MS_Visuals].value = 0;
    ProcessShaderCache();
    CHECK(lastOpenName == "scache_small_low.txt");
    CHECK(compiledHashes.size() == 40 && compiledHashes[39] == 39);
    // empty file: compile (null, 0)
    readLines.clear();
    ProcessShaderCache();
    CHECK(compiledHashes.empty());
    // no file: no compile
    fileOpenFails = true;
    cntCompile = 0;
    ProcessShaderCache();
    CHECK(cntCompile == 0);
    fileOpenFails = false;

    // Menu_NewGame / PauseGame / Resume / IsPlayingGame
    AllowMissionReplay = 6;
    Menu_NewGame();
    CHECK(AllowMissionReplay == 0);
    cntStartPause = cntEndPause = 0;
    Menu_PauseGame(true);
    Menu_PauseGame(false);
    CHECK(cntStartPause == 1 && cntEndPause == 1);
    slotValid = true;
    gMobileMenu.SelectedSlot = -1;
    gMobileMenu.WantsToLoad = false;
    Menu_Resume();
    CHECK(gMobileMenu.SelectedSlot == 9 && gMobileMenu.WantsToLoad);
    slotValid = false;
    gMobileMenu.SelectedSlot = -1;
    Menu_Resume();
    CHECK(gMobileMenu.SelectedSlot == -1);
    slotValid = true;
    gGameState = 9;
    CHECK(Menu_IsPlayingGame(false));
    gGameState = 8;
    CHECK(!Menu_IsPlayingGame(true));

    // Menu_DeleteSlot (int8 truncation)
    deleteSlotResult = 1;
    CHECK(Menu_DeleteSlot(300));
    CHECK(lastDeleteSlot == static_cast<int8>(300));
    deleteSlotResult = 0;
    CHECK(!Menu_DeleteSlot(1));

    // Menu_ClearSlots: only first GxtChar zeroed
    for (int i = 0; i < 9; i++) {
        CGenericGameStorage::ms_Slots[i] = 0;
        CGenericGameStorage::ms_SlotFileName[i][0] = 'X';
        CGenericGameStorage::ms_SlotFileName[i][1] = 'Y';
        CGenericGameStorage::ms_SlotSaveDate[i][0] = 'D';
        CGenericGameStorage::ms_SlotSaveDate[i][1] = 'E';
    }
    Menu_ClearSlots();
    for (int i = 0; i < 9; i++) {
        CHECK(CGenericGameStorage::ms_Slots[i] == 1);
        CHECK(CGenericGameStorage::ms_SlotFileName[i][0] == 0 &&
              CGenericGameStorage::ms_SlotFileName[i][1] == 'Y');
        CHECK(CGenericGameStorage::ms_SlotSaveDate[i][0] == 0 &&
              CGenericGameStorage::ms_SlotSaveDate[i][1] == 'E');
    }

    // Menu_PopulateSaves: slot 0 valid name, slot 1 empty-file
    // header, slot 2 old version, rest missing/corrupt mix.
    // Fake file content depends on the opened filename via a
    // hook in readBytes preparation: OpenFile stub cannot vary
    // content, so serve one header and vary version through
    // the key: all slots get the same header here; per-slot
    // behaviour is covered by corruptOk below.
    readBytes.assign(5 + 0x1AC, 0);
    int32 versionKey = 2;
    std::memcpy(readBytes.data() + 5, &versionKey, 4);
    const char* saveName = "HOME";
    for (int i = 0; saveName[i]; i++) {
        uint16 c = static_cast<uint16>(saveName[i]);
        std::memcpy(readBytes.data() + 5 + 4 + i * 2, &c, 2);
    }
    for (int i = 0; i < 9; i++)
        corruptOk[i] = true;
    cntCloseFile = 0;
    lastSetDir = "x";
    Menu_PopulateSaves(true); // arg ignored
    CHECK(seekOffset == 5);
    CHECK(cntCloseFile == 9 && lastSetDir == "");
    for (int i = 0; i < 9; i++) {
        CHECK(CGenericGameStorage::ms_Slots[i] == 0);
        CHECK(CGenericGameStorage::ms_SlotFileName[i][0] == 'A');
        CHECK(CGenericGameStorage::ms_SlotFileName[i][24] == 0);
    }
    // empty-file header: ms_Slots stays 1, corrupt check runs
    std::memcpy(readBytes.data() + 5 + 4, TopLineEmptyFile, 26);
    corruptOk[3] = false; // -> FEC_SLC insert for slot 3
    Menu_PopulateSaves(false);
    for (int i = 0; i < 9; i++)
        CHECK(CGenericGameStorage::ms_Slots[i] == 1);
    CHECK(CGenericGameStorage::ms_SlotFileName[3][0] == 0xFEC0 + 4);
    CHECK(CGenericGameStorage::ms_SlotFileName[0][0] == 0);
    // old version: same fallthrough
    versionKey = 1;
    std::memcpy(readBytes.data() + 5, &versionKey, 4);
    corruptOk[3] = true;
    Menu_PopulateSaves(false);
    for (int i = 0; i < 9; i++)
        CHECK(CGenericGameStorage::ms_Slots[i] == 1);
    // no files at all
    fileOpenFails = true;
    corruptOk[0] = false;
    Menu_PopulateSaves(false);
    CHECK(CGenericGameStorage::ms_SlotFileName[0][0] == 0xFEC0 + 1);
    fileOpenFails = false;

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
