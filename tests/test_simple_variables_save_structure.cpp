// Host tests for CSimpleVariablesSaveStructure (reversed, NOT
// verified on device). External stubs are at the front; stubs for
// symbols already reversed in this repo are weak.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Clock.h"
#include "../source/game/Core/GenericGameStorage.h"
#include "../source/game/Core/SimpleVariablesSaveStructure.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Renderer/Weather.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- external stub storage -------------------------------------------
// Already-reversed statics: weak, so the real definitions win when
// linked into the full build.
__attribute__((weak)) uint8 CGame::bMissionPackGame;
__attribute__((weak)) eLevelName CGame::currLevel;
__attribute__((weak)) eVisibleArea CGame::currArea;
__attribute__((weak)) uint32 CClock::ms_nMillisecondsPerGameMinute;
__attribute__((weak)) uint32 CClock::ms_nLastClockTick;
__attribute__((weak)) uint8 CClock::ms_nGameClockMonths;
__attribute__((weak)) uint8 CClock::ms_nGameClockDays;
__attribute__((weak)) uint8 CClock::ms_nGameClockHours;
__attribute__((weak)) uint8 CClock::ms_nGameClockMinutes;
__attribute__((weak)) uint8 CClock::CurrentDay;
__attribute__((weak)) uint8 CClock::ms_Stored_nGameClockMonths;
__attribute__((weak)) uint8 CClock::ms_Stored_nGameClockDays;
__attribute__((weak)) uint8 CClock::ms_Stored_nGameClockHours;
__attribute__((weak)) uint8 CClock::ms_Stored_nGameClockMinutes;
__attribute__((weak)) uint8 CClock::bClockHasBeenStored;
__attribute__((weak)) uint8 CCheat::m_bHasPlayerCheated;
__attribute__((weak)) uint8 CCheat::m_aCheatsActive[CCheat::NUM_CHEATS];
__attribute__((weak)) CCheat::CheatFunction
    CCheat::m_aCheatFunctions[CCheat::NUM_CHEATS];
__attribute__((weak)) char CStats::LastMissionPassedName[8];
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;
__attribute__((weak)) float CTimer::ms_fTimeScale;
__attribute__((weak)) float CTimer::ms_fTimeStep;
__attribute__((weak)) float CTimer::ms_fTimeStepNonClipped;
__attribute__((weak)) uint32 CTimer::m_FrameCounter;
__attribute__((weak)) int16 CWeather::OldWeatherType;
__attribute__((weak)) int16 CWeather::NewWeatherType;
__attribute__((weak)) int16 CWeather::ForcedWeatherType;
__attribute__((weak)) float CWeather::InterpolationValue;
__attribute__((weak)) int32 CWeather::WeatherTypeInList;
__attribute__((weak)) float CWeather::Rain;
__attribute__((weak)) eWantedLevel CWanted::MaximumWantedLevel;
__attribute__((weak)) int32 CWanted::nMaximumWantedLevel;
__attribute__((weak)) bool8 CLocalisation::frenchGame;
__attribute__((weak)) bool8 CLocalisation::germanGame;
__attribute__((weak)) bool8 CLocalisation::nastyGame;

static uint32 g_version = 0x1234;
__attribute__((weak)) uint32
CGenericGameStorage::GetCurrentVersionNumber() {
    return g_version;
}

static float g_setTranslate[3];
static void* g_setTranslateThis;
extern "C" __attribute__((weak)) void stub_SetTranslate(void* self, float x,
                                                        float y, float z)
    asm("_ZN7CMatrix12SetTranslateEfff");
extern "C" __attribute__((weak)) void stub_SetTranslate(void* self, float x,
                                                        float y, float z) {
    g_setTranslateThis = self;
    g_setTranslate[0] = x;
    g_setTranslate[1] = y;
    g_setTranslate[2] = z;
}

__attribute__((weak)) void AsciiToGxtChar(const char* src, uint16* dst)
    asm("_Z14AsciiToGxtCharPKcPt");
__attribute__((weak)) void AsciiToGxtChar(const char* src, uint16* dst) {
    while (*src)
        *dst++ = static_cast<uint8>(*src++);
    *dst = 0;
}

// Not yet reversed in this repo: strong base definitions.
void TextCopy(uint16* dst, const uint16* src) asm("_Z8TextCopyPtPKt");
void TextCopy(uint16* dst, const uint16* src) {
    while (*src)
        *dst++ = *src++;
    *dst = 0;
}
int32 GxtCharStrlen(const uint16* s) asm("_Z13GxtCharStrlenPKt");
int32 GxtCharStrlen(const uint16* s) {
    int32 n = 0;
    while (s[n])
        ++n;
    return n;
}

alignas(8) uint8 TheCamera[0xDB0];
alignas(8) uint8 FrontEndMenuManager[0x100];
alignas(8) uint8 gMobileMenu[0x100];
extern uint8 MobileSettings_settings[] asm("_ZN14MobileSettings8settingsE");
alignas(8) uint8 MobileSettings_settings[37 * 0x28];
int32 stub_ExtraColour asm("_ZN10CTimeCycle13m_ExtraColourE");
int32 stub_ExtraColourOn asm("_ZN10CTimeCycle16m_bExtraColourOnE");
float stub_ExtraColourInter asm("_ZN10CTimeCycle18m_ExtraColourInterE");
int32 stub_ExtraColourWeatherType
    asm("_ZN10CTimeCycle24m_ExtraColourWeatherTypeE");
int32 stub_WaterConfiguration asm("_ZN11CWaterLevel21m_nWaterConfigurationE");
bool stub_BlurOn asm("_ZN6CMBlur6BlurOnE");
bool stub_QuitHelp asm(
    "_ZN10CPlayerPed39bHasDisplayedPlayerQuitEnterCarHelpTextE");
int8 gbCineyCamMessageDisplayed;
bool gbLARiots;
bool gbLARiots_NoPoliceCars;
uint8 ForceGermanBuild;
int32 CPIndex;

template <typename T>
static T& At(uint8* base, std::size_t off) {
    return *reinterpret_cast<T*>(base + off);
}

static int g_cheatCalls[2];
static void Cheat99() { ++g_cheatCalls[0]; }
static void Cheat98() { ++g_cheatCalls[1]; }

static void ResetGlobals() {
    std::memset(TheCamera, 0, sizeof(TheCamera));
    std::memset(FrontEndMenuManager, 0, sizeof(FrontEndMenuManager));
    std::memset(gMobileMenu, 0, sizeof(gMobileMenu));
    std::memset(MobileSettings_settings, 0, sizeof(MobileSettings_settings));
    std::memset(CCheat::m_aCheatsActive, 0, sizeof(CCheat::m_aCheatsActive));
    std::memset(CCheat::m_aCheatFunctions, 0,
                sizeof(CCheat::m_aCheatFunctions));
    std::memset(CStats::LastMissionPassedName, 0, 8);
    ForceGermanBuild = 0;
    gbLARiots = gbLARiots_NoPoliceCars = false;
    stub_QuitHelp = false;
    g_cheatCalls[0] = g_cheatCalls[1] = 0;
}

static bool GxtEq(const uint16* g, const char* s) {
    while (*s) {
        if (*g++ != static_cast<uint8>(*s++))
            return false;
    }
    return *g == 0;
}

int main() {
    // ---- Construct: full field capture -------------------------------
    ResetGlobals();
    std::memcpy(CStats::LastMissionPassedName, "SMOKE", 6);
    CGame::bMissionPackGame = 3;
    CGame::currLevel = LEVEL_LASVEGAS;
    CGame::currArea = AREA_MALL;
    At<float>(TheCamera, 0x9A0) = 1.5f;
    At<float>(TheCamera, 0x9A4) = -2.5f;
    At<float>(TheCamera, 0x9A8) = 3.25f;
    At<int32>(TheCamera, 0xB8) = 7;
    At<int32>(TheCamera, 0xCC) = 9;
    CClock::ms_nMillisecondsPerGameMinute = 1000;
    CClock::ms_nLastClockTick = 555;
    CClock::ms_nGameClockMonths = 1;
    CClock::ms_nGameClockDays = 2;
    CClock::ms_nGameClockHours = 3;
    CClock::ms_nGameClockMinutes = 4;
    CClock::CurrentDay = 5;
    CClock::ms_Stored_nGameClockMonths = 6;
    CClock::ms_Stored_nGameClockDays = 7;
    CClock::ms_Stored_nGameClockHours = 8;
    CClock::ms_Stored_nGameClockMinutes = 9;
    CClock::bClockHasBeenStored = 0x7F; // raw byte on save
    CCheat::m_bHasPlayerCheated = 0x7F; // normalised on save
    CTimer::m_snTimeInMilliseconds = 123456;
    CTimer::ms_fTimeScale = 0.5f;
    CTimer::ms_fTimeStep = 1.25f;
    CTimer::ms_fTimeStepNonClipped = 2.5f;
    CTimer::m_FrameCounter = 42;
    CWeather::OldWeatherType = -3;
    CWeather::NewWeatherType = 4;
    CWeather::ForcedWeatherType = 5;
    CWeather::InterpolationValue = 0.75f;
    CWeather::WeatherTypeInList = 6;
    CWeather::Rain = 0.125f;
    gbCineyCamMessageDisplayed = -2;
    At<int32>(MobileSettings_settings, 0x268) = 2; // normalised
    stub_ExtraColour = 11;
    stub_ExtraColourOn = 3; // normalised
    stub_ExtraColourInter = 0.375f;
    stub_ExtraColourWeatherType = 12;
    stub_WaterConfiguration = 13;
    gbLARiots = true;
    gbLARiots_NoPoliceCars = true;
    CWanted::MaximumWantedLevel = WANTED_LEVEL4;
    CWanted::nMaximumWantedLevel = 4;
    CLocalisation::frenchGame = 1;
    CLocalisation::germanGame = 0;
    CLocalisation::nastyGame = 1;
    stub_BlurOn = true;
    FrontEndMenuManager[0x33] = static_cast<uint8>(-10);
    FrontEndMenuManager[0x32] = static_cast<uint8>(-11);
    FrontEndMenuManager[0x18] = 1;
    FrontEndMenuManager[0x35] = static_cast<uint8>(-12);
    FrontEndMenuManager[0x2C] = 1;
    FrontEndMenuManager[0x48] = static_cast<uint8>(-13);
    FrontEndMenuManager[0x2E] = 1;
    FrontEndMenuManager[0x19] = 1;
    FrontEndMenuManager[0x34] = 1;
    FrontEndMenuManager[0x30] = 1;
    FrontEndMenuManager[0x31] = static_cast<uint8>(-14);
    At<int32>(gMobileMenu, 0x68) = 77;
    stub_QuitHelp = true;
    CCheat::m_aCheatsActive[99] = 5; // normalised
    CCheat::m_aCheatsActive[98] = 0;
    CPIndex = 21;

    CSimpleVariablesSaveStructure s;
    std::memset(static_cast<void*>(&s), 0xAA, sizeof(s));
    s.Construct();
    CHECK(s.m_VersionNumber == 0x1234);
    CHECK(GxtEq(s.m_MissionName, "SMOKE"));
    CHECK(s.m_MissionPackGame == 3);
    CHECK(s.m_CurrLevel == LEVEL_LASVEGAS);
    CHECK(s.m_CameraPosition.x == 1.5f && s.m_CameraPosition.y == -2.5f &&
          s.m_CameraPosition.z == 3.25f);
    CHECK(s.m_MillisecondsPerGameMinute == 1000);
    CHECK(s.m_LastClockTick == 555);
    CHECK(s.m_GameClockMonths == 1 && s.m_GameClockDays == 2 &&
          s.m_GameClockHours == 3 && s.m_GameClockMinutes == 4);
    CHECK(s.m_CurrentDay == 5);
    CHECK(s.m_StoredGameClockMonths == 6 && s.m_StoredGameClockDays == 7 &&
          s.m_StoredGameClockHours == 8 && s.m_StoredGameClockMinutes == 9);
    CHECK(s.m_ClockStored == 0x7F);
    CHECK(s.m_PadMode == 0);
    CHECK(reinterpret_cast<uint8&>(s.m_bHasPlayerCheated) == 1);
    CHECK(s.m_TimeInMilliseconds == 123456);
    CHECK(s.m_TimeScale == 0.5f && s.m_TimeStep == 1.25f &&
          s.m_TimeStepNonClipped == 2.5f);
    CHECK(s.m_FrameCounter == 42);
    CHECK(s.m_OldWeatherType == static_cast<uint16>(-3));
    CHECK(s.m_NewWeatherType == 4 && s.m_ForcedWeatherType == 5);
    CHECK(s.m_InterpolationValue == 0.75f && s.m_WeatherTypeInList == 6 &&
          s.m_Rain == 0.125f);
    CHECK(s.m_CarZoom == 7 && s.m_PedZoom == 9);
    CHECK(s.m_bCineyCamMessageDisplayed == -2);
    CHECK(s.m_CurrArea == AREA_MALL);
    CHECK(reinterpret_cast<uint8&>(s.m_InvertLook4Pad) == 1);
    CHECK(s.m_ExtraColour == 11);
    CHECK(reinterpret_cast<uint8&>(s.m_ExtraColourOn) == 1);
    CHECK(s.m_ExtraColourInter == 0.375f && s.m_ExtraColourWeatherType == 12);
    CHECK(s.m_WaterConfiguration == 13);
    CHECK(s.m_bLARiots && s.m_bLARiots_NoPoliceCars);
    CHECK(s.m_MaximumWantedLevel == WANTED_LEVEL4 &&
          s.m_nMaximumWantedLevel == 4);
    CHECK(s.m_frenchGame == 1 && s.m_germanGame == 0 && s.m_nastyGame == 1);
    CHECK(s.m_BlurOn);
    CHECK(s.m_PrefsMusicVolume == -10 && s.m_PrefsSfxVolume == -11);
    CHECK(s.m_PrefsUseVibration == 1 && s.m_PrefsRadioStation == -12);
    CHECK(s.m_PrefsShowSubtitles == 1 && s.m_PrefsLanguage == -13);
    CHECK(s.m_PrefsUseWideScreen == 1 && s.m_PrefsDisplayHud == 1);
    CHECK(s.m_PrefsUseBass == 1 && s.m_PrefsAutoRetune == 1);
    CHECK(s.m_PrefsAudioOutputMode == -14);
    CHECK(s.m_waypoint_blip == 77);
    CHECK(s.m_bHasDisplayedPlayerQuitEnterCarHelpText);
    CHECK(reinterpret_cast<uint8&>(s.m_bTaxiNitroCheat) == 1);
    CHECK(reinterpret_cast<uint8&>(s.m_bPimpCheat) == 0);
    CHECK(s.m_CPIndex == 21);
    // Untouched by Construct (quirk): carried raw.
    CHECK(s.m_SavedRadioPosition[0] == 0xAAAAAAAAu);
    CHECK(s.m_SavedRadioPosition[10] == 0xAAAAAAAAu);
    CHECK(s.m_ScreenXOffset == static_cast<int32>(0xAAAAAAAAu));
    CHECK(s.m_ScreenYOffset == static_cast<int32>(0xAAAAAAAAu));
    CHECK(s.m_PrefsRadarMode == static_cast<int32>(0xAAAAAAAAu));

    // ---- Construct: mission-name fallback + truncation ---------------
    ResetGlobals();
    s.Construct();
    CHECK(GxtEq(s.m_MissionName, "ITBEG"));

    // LastMissionPassedName is only 8 bytes, so >= 23 chars cannot
    // occur through it; the truncation path is exercised via a
    // longer AsciiToGxtChar result is impossible here — instead pin
    // the boundary by checking char 23 is forced to 0.
    std::memcpy(CStats::LastMissionPassedName, "1234567", 8);
    std::memset(static_cast<void*>(&s), 0xAA, sizeof(s));
    s.Construct();
    CHECK(GxtEq(s.m_MissionName, "1234567"));
    CHECK(s.m_MissionName[23] == 0);

    // ---- Extract: full restore ---------------------------------------
    ResetGlobals();
    std::memset(static_cast<void*>(&s), 0, sizeof(s));
    s.m_VersionNumber = 0x9999;
    s.m_MissionPackGame = 2;
    s.m_CurrLevel = LEVEL_SANFRANCISCO;
    s.m_CameraPosition = CVector(10.0f, 20.0f, 30.0f);
    s.m_MillisecondsPerGameMinute = 2000;
    s.m_LastClockTick = 777;
    s.m_GameClockMonths = 11;
    s.m_GameClockDays = 12;
    s.m_GameClockHours = 13;
    s.m_GameClockMinutes = 14;
    s.m_CurrentDay = 15;
    s.m_StoredGameClockMonths = 16;
    s.m_StoredGameClockDays = 17;
    s.m_StoredGameClockHours = 18;
    s.m_StoredGameClockMinutes = 19;
    s.m_ClockStored = 0x7F; // normalised on load
    reinterpret_cast<uint8&>(s.m_bHasPlayerCheated) = 0x7F; // raw
    s.m_TimeInMilliseconds = 654321;
    s.m_TimeScale = 1.5f;
    s.m_TimeStep = 2.25f;
    s.m_TimeStepNonClipped = 3.5f;
    s.m_FrameCounter = 43;
    s.m_OldWeatherType = static_cast<uint16>(-6);
    s.m_NewWeatherType = 7;
    s.m_ForcedWeatherType = 8;
    s.m_InterpolationValue = 0.625f;
    s.m_WeatherTypeInList = 9;
    s.m_Rain = 0.875f;
    s.m_CarZoom = 17;
    s.m_PedZoom = 19;
    s.m_bCineyCamMessageDisplayed = -3;
    s.m_CurrArea = AREA_BANK;
    s.m_ExtraColour = 21;
    reinterpret_cast<uint8&>(s.m_ExtraColourOn) = 0x7F; // raw byte
    s.m_ExtraColourInter = 0.125f;
    s.m_ExtraColourWeatherType = 22;
    s.m_WaterConfiguration = 23;
    reinterpret_cast<uint8&>(s.m_bLARiots) = 0x7F; // raw byte
    reinterpret_cast<uint8&>(s.m_bLARiots_NoPoliceCars) = 0x7E;
    s.m_MaximumWantedLevel = WANTED_LEVEL6;
    s.m_nMaximumWantedLevel = 6;
    s.m_frenchGame = 0;
    s.m_germanGame = 1;
    s.m_nastyGame = 0;
    s.m_waypoint_blip = 88;
    reinterpret_cast<uint8&>(s.m_bHasDisplayedPlayerQuitEnterCarHelpText) =
        0x7D;
    s.m_CPIndex = 31;
    // Fields Extract must not read (quirk): poison them.
    s.m_PadMode = 0xBEEF;
    reinterpret_cast<uint8&>(s.m_InvertLook4Pad) = 1;
    s.m_BlurOn = true;
    s.m_PrefsMusicVolume = -99;
    s.m_SavedRadioPosition[0] = 0xDEADBEEFu;
    s.m_ScreenXOffset = -12345;
    s.m_PrefsRadarMode = -54321;
    stub_BlurOn = false;
    FrontEndMenuManager[0x33] = 5;

    uint32 version = 0;
    s.Extract(version);
    CHECK(version == 0x9999);
    CHECK(CGame::bMissionPackGame == 2);
    CHECK(CGame::currLevel == LEVEL_SANFRANCISCO);
    CHECK(g_setTranslateThis == TheCamera + 0x970);
    CHECK(g_setTranslate[0] == 10.0f && g_setTranslate[1] == 20.0f &&
          g_setTranslate[2] == 30.0f);
    CHECK(CClock::ms_nMillisecondsPerGameMinute == 2000);
    CHECK(CClock::ms_nLastClockTick == 777);
    CHECK(CClock::ms_nGameClockMonths == 11 && CClock::ms_nGameClockDays == 12 &&
          CClock::ms_nGameClockHours == 13 &&
          CClock::ms_nGameClockMinutes == 14);
    CHECK(CClock::CurrentDay == 15);
    CHECK(CClock::ms_Stored_nGameClockMonths == 16 &&
          CClock::ms_Stored_nGameClockDays == 17 &&
          CClock::ms_Stored_nGameClockHours == 18 &&
          CClock::ms_Stored_nGameClockMinutes == 19);
    CHECK(CClock::bClockHasBeenStored == 1);
    CHECK(CCheat::m_bHasPlayerCheated == 0x7F);
    CHECK(CTimer::m_snTimeInMilliseconds == 654321);
    CHECK(CTimer::ms_fTimeScale == 1.5f && CTimer::ms_fTimeStep == 2.25f &&
          CTimer::ms_fTimeStepNonClipped == 3.5f);
    CHECK(CTimer::m_FrameCounter == 43);
    CHECK(CWeather::OldWeatherType == -6 && CWeather::NewWeatherType == 7 &&
          CWeather::ForcedWeatherType == 8);
    CHECK(CWeather::InterpolationValue == 0.625f &&
          CWeather::WeatherTypeInList == 9 && CWeather::Rain == 0.875f);
    CHECK(At<int32>(TheCamera, 0xB8) == 17);
    CHECK(At<int32>(TheCamera, 0xCC) == 19);
    CHECK(gbCineyCamMessageDisplayed == -3);
    CHECK(CGame::currArea == AREA_BANK);
    CHECK(stub_ExtraColour == 21 && stub_ExtraColourOn == 0x7F);
    CHECK(stub_ExtraColourInter == 0.125f &&
          stub_ExtraColourWeatherType == 22);
    CHECK(stub_WaterConfiguration == 23);
    CHECK(reinterpret_cast<uint8&>(gbLARiots) == 0x7F);
    CHECK(reinterpret_cast<uint8&>(gbLARiots_NoPoliceCars) == 0x7E);
    CHECK(CWanted::MaximumWantedLevel == WANTED_LEVEL6 &&
          CWanted::nMaximumWantedLevel == 6);
    CHECK(CLocalisation::frenchGame == 0 && CLocalisation::germanGame == 1 &&
          CLocalisation::nastyGame == 0);
    CHECK(At<int32>(gMobileMenu, 0x68) == 88);
    CHECK(reinterpret_cast<uint8&>(stub_QuitHelp) == 0x7D);
    CHECK(CPIndex == 31);
    CHECK(!stub_BlurOn);                        // prefs block not read
    CHECK(FrontEndMenuManager[0x33] == 5);      // prefs block not read
    CHECK(At<int32>(MobileSettings_settings, 0x268) == 0); // InvertLook

    // ---- Extract: timer clamp boundary -------------------------------
    s.m_TimeInMilliseconds = 0xF6C36300u;
    s.m_LastClockTick = 777;
    s.Extract(version);
    CHECK(CTimer::m_snTimeInMilliseconds == 0xF6C36300u);
    CHECK(CClock::ms_nLastClockTick == 777);
    s.m_TimeInMilliseconds = 0xF6C36301u;
    s.Extract(version);
    CHECK(CTimer::m_snTimeInMilliseconds == 1);
    CHECK(CClock::ms_nLastClockTick == 1);
    s.m_TimeInMilliseconds = 0xFFFFFFFFu;
    s.Extract(version);
    CHECK(CTimer::m_snTimeInMilliseconds == 1);

    // ---- Extract: ForceGermanBuild override --------------------------
    s.m_TimeInMilliseconds = 1;
    s.m_frenchGame = 1;
    s.m_germanGame = 1;
    s.m_nastyGame = 0;
    ForceGermanBuild = 1;
    s.Extract(version);
    CHECK(CLocalisation::germanGame == 0);
    CHECK(CLocalisation::nastyGame == 1);
    CHECK(CLocalisation::frenchGame == 1);
    ForceGermanBuild = 0;

    // ---- Extract: cheat re-run / toggle ------------------------------
    ResetGlobals();
    std::memset(static_cast<void*>(&s), 0, sizeof(s));
    reinterpret_cast<uint8&>(s.m_bTaxiNitroCheat) = 1;
    reinterpret_cast<uint8&>(s.m_bPimpCheat) = 1;
    CCheat::m_aCheatFunctions[99] = &Cheat99;
    CCheat::m_aCheatFunctions[98] = &Cheat98;
    s.Extract(version);
    CHECK(g_cheatCalls[0] == 1 && g_cheatCalls[1] == 1);
    CHECK(CCheat::m_aCheatsActive[99] == 0); // function path, no toggle
    CHECK(CCheat::m_aCheatsActive[98] == 0);

    CCheat::m_aCheatFunctions[99] = nullptr;
    CCheat::m_aCheatFunctions[98] = nullptr;
    CCheat::m_aCheatsActive[99] = 0;
    CCheat::m_aCheatsActive[98] = 1;
    s.Extract(version);
    CHECK(CCheat::m_aCheatsActive[99] == 1); // toggled
    CHECK(CCheat::m_aCheatsActive[98] == 0); // toggled
    CHECK(g_cheatCalls[0] == 1 && g_cheatCalls[1] == 1);

    reinterpret_cast<uint8&>(s.m_bTaxiNitroCheat) = 0;
    reinterpret_cast<uint8&>(s.m_bPimpCheat) = 0;
    s.Extract(version);
    CHECK(CCheat::m_aCheatsActive[99] == 1); // untouched
    CHECK(CCheat::m_aCheatsActive[98] == 0);

    if (failures == 0)
        std::printf("all SimpleVariablesSaveStructure tests passed\n");
    return failures ? 1 : 0;
}
