#include "SimpleVariablesSaveStructure.h"

#include "../Renderer/Weather.h"   // CWeather
#include "Clock.h"                 // CClock, CCheat, CStats
#include "GenericGameStorage.h"    // GetCurrentVersionNumber
#include "Timer.h"                 // CTimer

// CSimpleVariablesSaveStructure implementation reversed from the
// locked arm64 libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x575D44..0x576188 (Construct) and 0x57618C..0x576540 (Extract).
// Status: reversed, NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - Construct never writes m_SavedRadioPosition, m_ScreenXOffset,
//    m_ScreenYOffset or m_PrefsRadarMode; Extract never reads them
//    either (nor m_MissionName, m_PadMode, m_InvertLook4Pad, or
//    the m_BlurOn/m_Prefs* block except m_bCineyCamMessageDisplayed).
//    Whatever was in the struct / save file there is carried raw.
//  - Mission name: empty CStats::LastMissionPassedName falls back
//    to the literal "ITBEG"; a name of >= 23 GxtChars gets "...'"
//    copied over chars 18..21 and is then truncated at char 23.
//  - m_PadMode is always saved as 0.
//  - Extract: m_TimeInMilliseconds >= 0xF6C36301 (unsigned) resets
//    both CTimer::m_snTimeInMilliseconds and CClock::ms_nLastClockTick
//    to 1, after both were already loaded from the save.
//  - Extract: ForceGermanBuild overrides the saved flags after
//    loading them (germanGame = 0, nastyGame = 1; frenchGame kept).
//  - Extract: a saved taxi-nitro / pimp cheat re-runs its cheat
//    function (CCheat::m_aCheatFunctions[99] / [98]) when one is
//    registered, otherwise toggles m_aCheatsActive[99] / [98].
//  - Byte fields are copied raw except m_bHasPlayerCheated,
//    m_InvertLook4Pad, m_ExtraColourOn, m_bTaxiNitroCheat and
//    m_bPimpCheat on save, and bClockHasBeenStored on load, which
//    are normalised to 0/1.

namespace svss_ext {

#define EXTV(type, name, sym) extern type name asm(sym)
#define EXT(ret, name, args, sym) ret name args asm(sym)

EXTV(int8, gbCineyCamMessageDisplayed, "gbCineyCamMessageDisplayed");
EXTV(bool, gbLARiots, "gbLARiots");
EXTV(bool, gbLARiots_NoPoliceCars, "gbLARiots_NoPoliceCars");
EXTV(bool, bHasDisplayedPlayerQuitEnterCarHelpText,
     "_ZN10CPlayerPed39bHasDisplayedPlayerQuitEnterCarHelpTextE");
EXTV(uint8, ForceGermanBuild, "ForceGermanBuild");
EXTV(int32, CPIndex, "CPIndex");
// Camera.h, TimeCycle.h, WaterLevel.h, MenuManager.h, MBlur.h and
// MobileSettings.h cannot be included together here (duplicate
// CRGBA/CRect/CVector2D placeholder definitions across them;
// coordinator dedupe), so the fields they own are reached at their
// DWARF offsets through asm-labelled storage. Canonical headers
// are used for everything else (CGame, CClock, CCheat, CStats,
// CTimer, CWeather, CWanted, CLocalisation).
EXTV(uint8, TheCamera[], "TheCamera");
EXTV(uint8, FrontEndMenuManager[], "FrontEndMenuManager");
EXTV(uint8, MobileSettings_settings[], "_ZN14MobileSettings8settingsE");
EXTV(uint8, gMobileMenu[], "gMobileMenu");
EXTV(int32, ExtraColour, "_ZN10CTimeCycle13m_ExtraColourE");
EXTV(int32, ExtraColourOn, "_ZN10CTimeCycle16m_bExtraColourOnE");
EXTV(float, ExtraColourInter, "_ZN10CTimeCycle18m_ExtraColourInterE");
EXTV(int32, ExtraColourWeatherType,
     "_ZN10CTimeCycle24m_ExtraColourWeatherTypeE");
EXTV(int32, WaterConfiguration, "_ZN11CWaterLevel21m_nWaterConfigurationE");
EXTV(bool, BlurOn, "_ZN6CMBlur6BlurOnE");

template <typename T>
inline T& At(uint8* base, std::size_t off) {
    return *reinterpret_cast<T*>(base + off);
}
// TheCamera.m_cameraMatrix (0x970) translation / zooms (Camera.h).
inline float& CamTx() { return At<float>(TheCamera, 0x9A0); }
inline float& CamTy() { return At<float>(TheCamera, 0x9A4); }
inline float& CamTz() { return At<float>(TheCamera, 0x9A8); }
inline int32& CamCarZoom() { return At<int32>(TheCamera, 0xB8); }
inline int32& CamPedZoom() { return At<int32>(TheCamera, 0xCC); }
// MobileSettings::settings[MS_InvertLook=15].value (Setting 0x28,
// value +0x10) and gMobileMenu.waypoint_blip (+0x68).
inline int32& InvertLookValue() {
    return At<int32>(MobileSettings_settings, 0x268);
}
inline int32& WaypointBlip() { return At<int32>(gMobileMenu, 0x68); }

EXT(void, MatrixSetTranslate, (void*, float, float, float),
    "_ZN7CMatrix12SetTranslateEfff");

EXT(void, AsciiToGxtChar, (const char*, GxtChar*),
    "_Z14AsciiToGxtCharPKcPt");
EXT(void, TextCopy, (GxtChar*, const GxtChar*), "_Z8TextCopyPtPKt");
EXT(int32, GxtCharStrlen, (const GxtChar*), "_Z13GxtCharStrlenPKt");

#undef EXTV
#undef EXT

} // namespace svss_ext

void CSimpleVariablesSaveStructure::Construct() {
    using namespace svss_ext;

    GxtChar name[8];
    GxtChar dots[8];
    AsciiToGxtChar(CStats::LastMissionPassedName[0]
                       ? CStats::LastMissionPassedName
                       : "ITBEG",
                   name);
    AsciiToGxtChar("...'", dots);
    TextCopy(m_MissionName, name);
    const int32 len = GxtCharStrlen(m_MissionName);
    m_MissionName[len] = 0;
    if (len >= 23)
        TextCopy(&m_MissionName[18], dots);
    m_MissionName[23] = 0;

    m_VersionNumber = CGenericGameStorage::GetCurrentVersionNumber();
    m_MissionPackGame = CGame::bMissionPackGame;
    m_CurrLevel = CGame::currLevel;
    m_CameraPosition = CVector(CamTx(),
                               CamTy(),
                               CamTz());
    m_MillisecondsPerGameMinute = CClock::ms_nMillisecondsPerGameMinute;
    m_LastClockTick = CClock::ms_nLastClockTick;
    m_GameClockMonths = CClock::ms_nGameClockMonths;
    m_GameClockDays = CClock::ms_nGameClockDays;
    m_GameClockHours = CClock::ms_nGameClockHours;
    m_GameClockMinutes = CClock::ms_nGameClockMinutes;
    m_CurrentDay = CClock::CurrentDay;
    m_StoredGameClockMonths = CClock::ms_Stored_nGameClockMonths;
    m_StoredGameClockDays = CClock::ms_Stored_nGameClockDays;
    m_StoredGameClockHours = CClock::ms_Stored_nGameClockHours;
    m_StoredGameClockMinutes = CClock::ms_Stored_nGameClockMinutes;
    m_ClockStored = CClock::bClockHasBeenStored;
    m_PadMode = 0;
    m_bHasPlayerCheated = CCheat::m_bHasPlayerCheated != 0;
    m_TimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    m_TimeScale = CTimer::ms_fTimeScale;
    m_TimeStep = CTimer::ms_fTimeStep;
    m_TimeStepNonClipped = CTimer::ms_fTimeStepNonClipped;
    m_FrameCounter = CTimer::m_FrameCounter;
    m_OldWeatherType = static_cast<uint16>(CWeather::OldWeatherType);
    m_NewWeatherType = static_cast<uint16>(CWeather::NewWeatherType);
    m_ForcedWeatherType = static_cast<uint16>(CWeather::ForcedWeatherType);
    m_InterpolationValue = CWeather::InterpolationValue;
    m_WeatherTypeInList = CWeather::WeatherTypeInList;
    m_Rain = CWeather::Rain;
    m_CarZoom = CamCarZoom();
    m_PedZoom = CamPedZoom();
    m_bCineyCamMessageDisplayed = gbCineyCamMessageDisplayed;
    m_CurrArea = CGame::currArea;
    m_InvertLook4Pad =
        InvertLookValue() != 0;
    m_ExtraColour = ExtraColour;
    m_ExtraColourOn = ExtraColourOn != 0;
    m_ExtraColourInter = ExtraColourInter;
    m_ExtraColourWeatherType = ExtraColourWeatherType;
    m_WaterConfiguration = WaterConfiguration;
    m_bLARiots = gbLARiots;
    m_bLARiots_NoPoliceCars = gbLARiots_NoPoliceCars;
    m_MaximumWantedLevel = CWanted::MaximumWantedLevel;
    m_nMaximumWantedLevel = CWanted::nMaximumWantedLevel;
    m_germanGame = CLocalisation::germanGame;
    m_frenchGame = CLocalisation::frenchGame;
    m_nastyGame = CLocalisation::nastyGame;
    m_BlurOn = BlurOn;
    m_PrefsMusicVolume = At<int8>(FrontEndMenuManager, 0x33);
    m_PrefsSfxVolume = At<int8>(FrontEndMenuManager, 0x32);
    m_PrefsUseVibration = FrontEndMenuManager[0x18];
    m_PrefsRadioStation = At<int8>(FrontEndMenuManager, 0x35);
    m_PrefsShowSubtitles = FrontEndMenuManager[0x2C];
    m_PrefsLanguage = At<int8>(FrontEndMenuManager, 0x48);
    m_PrefsUseWideScreen = FrontEndMenuManager[0x2E];
    m_PrefsDisplayHud = FrontEndMenuManager[0x19];
    m_PrefsUseBass = FrontEndMenuManager[0x34];
    m_PrefsAutoRetune = FrontEndMenuManager[0x30];
    m_PrefsAudioOutputMode = At<int8>(FrontEndMenuManager, 0x31);
    m_waypoint_blip = WaypointBlip();
    m_bHasDisplayedPlayerQuitEnterCarHelpText =
        bHasDisplayedPlayerQuitEnterCarHelpText;
    m_bTaxiNitroCheat = CCheat::m_aCheatsActive[99] != 0;
    m_bPimpCheat = CCheat::m_aCheatsActive[98] != 0;
    m_CPIndex = CPIndex;
}

void CSimpleVariablesSaveStructure::Extract(uint32& versionNumber) {
    using namespace svss_ext;

    versionNumber = m_VersionNumber;
    CGame::bMissionPackGame = m_MissionPackGame;
    CGame::currLevel = m_CurrLevel;
    MatrixSetTranslate(TheCamera + 0x970, m_CameraPosition.x,
                       m_CameraPosition.y, m_CameraPosition.z);
    CClock::ms_nMillisecondsPerGameMinute = m_MillisecondsPerGameMinute;
    CClock::ms_nLastClockTick = m_LastClockTick;
    CClock::ms_nGameClockMonths = m_GameClockMonths;
    CClock::ms_nGameClockDays = m_GameClockDays;
    CClock::ms_nGameClockHours = m_GameClockHours;
    CClock::ms_nGameClockMinutes = m_GameClockMinutes;
    CClock::CurrentDay = m_CurrentDay;
    CClock::ms_Stored_nGameClockMonths = m_StoredGameClockMonths;
    CClock::ms_Stored_nGameClockDays = m_StoredGameClockDays;
    CClock::ms_Stored_nGameClockHours = m_StoredGameClockHours;
    CClock::ms_Stored_nGameClockMinutes = m_StoredGameClockMinutes;
    CClock::bClockHasBeenStored = m_ClockStored != 0;
    CCheat::m_bHasPlayerCheated =
        reinterpret_cast<uint8&>(m_bHasPlayerCheated);
    CTimer::m_snTimeInMilliseconds = m_TimeInMilliseconds;
    if (m_TimeInMilliseconds >= 0xF6C36301u) {
        CClock::ms_nLastClockTick = 1;
        CTimer::m_snTimeInMilliseconds = 1;
    }
    CTimer::ms_fTimeScale = m_TimeScale;
    CTimer::ms_fTimeStep = m_TimeStep;
    CTimer::ms_fTimeStepNonClipped = m_TimeStepNonClipped;
    CTimer::m_FrameCounter = m_FrameCounter;
    CWeather::OldWeatherType = static_cast<int16>(m_OldWeatherType);
    CWeather::NewWeatherType = static_cast<int16>(m_NewWeatherType);
    CWeather::ForcedWeatherType = static_cast<int16>(m_ForcedWeatherType);
    CWeather::InterpolationValue = m_InterpolationValue;
    CWeather::WeatherTypeInList = m_WeatherTypeInList;
    CWeather::Rain = m_Rain;
    CamCarZoom() = m_CarZoom;
    CamPedZoom() = m_PedZoom;
    gbCineyCamMessageDisplayed = m_bCineyCamMessageDisplayed;
    CGame::currArea = m_CurrArea;
    ExtraColour = m_ExtraColour;
    ExtraColourOn =
        reinterpret_cast<uint8&>(m_ExtraColourOn);
    ExtraColourInter = m_ExtraColourInter;
    ExtraColourWeatherType = m_ExtraColourWeatherType;
    WaterConfiguration = m_WaterConfiguration;
    reinterpret_cast<uint8&>(gbLARiots) =
        reinterpret_cast<uint8&>(m_bLARiots);
    reinterpret_cast<uint8&>(gbLARiots_NoPoliceCars) =
        reinterpret_cast<uint8&>(m_bLARiots_NoPoliceCars);
    CWanted::MaximumWantedLevel = m_MaximumWantedLevel;
    CWanted::nMaximumWantedLevel = m_nMaximumWantedLevel;
    CLocalisation::germanGame = m_germanGame;
    CLocalisation::frenchGame = m_frenchGame;
    CLocalisation::nastyGame = m_nastyGame;
    if (ForceGermanBuild) {
        CLocalisation::germanGame = 0;
        CLocalisation::nastyGame = 1;
    }
    WaypointBlip() = m_waypoint_blip;
    reinterpret_cast<uint8&>(bHasDisplayedPlayerQuitEnterCarHelpText) =
        reinterpret_cast<uint8&>(
            m_bHasDisplayedPlayerQuitEnterCarHelpText);
    if (reinterpret_cast<uint8&>(m_bTaxiNitroCheat)) {
        if (CCheat::m_aCheatFunctions[99])
            CCheat::m_aCheatFunctions[99]();
        else
            CCheat::m_aCheatsActive[99] = CCheat::m_aCheatsActive[99] == 0;
    }
    if (reinterpret_cast<uint8&>(m_bPimpCheat)) {
        if (CCheat::m_aCheatFunctions[98])
            CCheat::m_aCheatFunctions[98]();
        else
            CCheat::m_aCheatsActive[98] = CCheat::m_aCheatsActive[98] == 0;
    }
    CPIndex = m_CPIndex;
}
