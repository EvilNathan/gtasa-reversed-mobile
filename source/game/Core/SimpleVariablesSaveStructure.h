#pragma once

#include "../../core/Types.h"
#include "Game.h"         // eLevelName, eVisibleArea
#include "Localisation.h" // bool8
#include "Vector.h"       // CVector
#include "Wanted.h"       // eWantedLevel

// CSimpleVariablesSaveStructure — SaveLoad/GenericGameStorage.h:288
// in the original (DWARF byte_size 0x1AC, all members public).
// Both ledger symbols reimplemented in
// SimpleVariablesSaveStructure.cpp from the arm64 disassembly at
// 0x575D44 (Construct) and 0x57618C (Extract) of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// NOTE (integration): GenericGameStorage.h defines GxtChar; it is
// only forward-used here as uint16 to avoid pulling that header
// (and its eLevelName forward declaration) into every includer.

using GxtChar = uint16; // DWARF typedef (also in GenericGameStorage.h)

class CSimpleVariablesSaveStructure {
public:
    uint32 m_VersionNumber;              // 0x000
    GxtChar m_MissionName[100];          // 0x004
    uint8 m_MissionPackGame;             // 0x0CC
    // 0x0CD..0x0CF padding
    eLevelName m_CurrLevel;              // 0x0D0
    CVector m_CameraPosition;            // 0x0D4
    uint32 m_MillisecondsPerGameMinute;  // 0x0E0
    uint32 m_LastClockTick;              // 0x0E4
    uint8 m_GameClockMonths;             // 0x0E8
    uint8 m_GameClockDays;               // 0x0E9
    uint8 m_GameClockHours;              // 0x0EA
    uint8 m_GameClockMinutes;            // 0x0EB
    uint8 m_CurrentDay;                  // 0x0EC
    uint8 m_StoredGameClockMonths;       // 0x0ED
    uint8 m_StoredGameClockDays;         // 0x0EE
    uint8 m_StoredGameClockHours;        // 0x0EF
    uint8 m_StoredGameClockMinutes;      // 0x0F0
    uint8 m_ClockStored;                 // 0x0F1
    uint16 m_PadMode;                    // 0x0F2
    bool m_bHasPlayerCheated;            // 0x0F4
    // 0x0F5..0x0F7 padding
    uint32 m_TimeInMilliseconds;         // 0x0F8
    float m_TimeScale;                   // 0x0FC
    float m_TimeStep;                    // 0x100
    float m_TimeStepNonClipped;          // 0x104
    uint32 m_FrameCounter;               // 0x108
    uint16 m_OldWeatherType;             // 0x10C
    uint16 m_NewWeatherType;             // 0x10E
    uint16 m_ForcedWeatherType;          // 0x110
    // 0x112..0x113 padding
    float m_InterpolationValue;          // 0x114
    int32 m_WeatherTypeInList;           // 0x118
    float m_Rain;                        // 0x11C
    int32 m_CarZoom;                     // 0x120
    int32 m_PedZoom;                     // 0x124
    eVisibleArea m_CurrArea;             // 0x128
    bool m_InvertLook4Pad;               // 0x12C
    // 0x12D..0x12F padding
    int32 m_ExtraColour;                 // 0x130
    bool m_ExtraColourOn;                // 0x134
    // 0x135..0x137 padding
    float m_ExtraColourInter;            // 0x138
    int32 m_ExtraColourWeatherType;      // 0x13C
    int32 m_WaterConfiguration;          // 0x140
    bool m_bLARiots;                     // 0x144
    bool m_bLARiots_NoPoliceCars;        // 0x145
    // 0x146..0x147 padding
    eWantedLevel m_MaximumWantedLevel;   // 0x148
    int32 m_nMaximumWantedLevel;         // 0x14C
    bool8 m_frenchGame;                  // 0x150
    bool8 m_germanGame;                  // 0x151
    bool8 m_nastyGame;                   // 0x152
    // 0x153 padding
    uint32 m_SavedRadioPosition[11];     // 0x154
    int8 m_bCineyCamMessageDisplayed;    // 0x180
    bool m_BlurOn;                       // 0x181
    int8 m_PrefsMusicVolume;             // 0x182
    int8 m_PrefsSfxVolume;               // 0x183
    bool8 m_PrefsUseVibration;           // 0x184
    int8 m_PrefsRadioStation;            // 0x185
    bool8 m_PrefsShowSubtitles;          // 0x186
    int8 m_PrefsLanguage;                // 0x187
    bool8 m_PrefsUseWideScreen;          // 0x188
    // 0x189..0x18B padding
    int32 m_ScreenXOffset;               // 0x18C
    int32 m_ScreenYOffset;               // 0x190
    bool8 m_PrefsDisplayHud;             // 0x194
    // 0x195..0x197 padding
    int32 m_PrefsRadarMode;              // 0x198
    bool8 m_PrefsUseBass;                // 0x19C
    bool8 m_PrefsAutoRetune;             // 0x19D
    int8 m_PrefsAudioOutputMode;         // 0x19E
    // 0x19F padding
    int32 m_waypoint_blip;               // 0x1A0
    bool m_bHasDisplayedPlayerQuitEnterCarHelpText; // 0x1A4
    bool m_bTaxiNitroCheat;              // 0x1A5
    bool m_bPimpCheat;                   // 0x1A6
    // 0x1A7 padding
    int32 m_CPIndex;                     // 0x1A8

    void Construct();                    // 0x575D44
    void Extract(uint32& versionNumber); // 0x57618C
};

VALIDATE_SIZE(CSimpleVariablesSaveStructure, 0x1AC);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_VersionNumber, 0x0);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_MissionName, 0x4);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_MissionPackGame, 0xCC);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_CurrLevel, 0xD0);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_CameraPosition, 0xD4);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_MillisecondsPerGameMinute, 0xE0);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_LastClockTick, 0xE4);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_GameClockMonths, 0xE8);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_GameClockDays, 0xE9);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_GameClockHours, 0xEA);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_GameClockMinutes, 0xEB);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_CurrentDay, 0xEC);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_StoredGameClockMonths, 0xED);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_StoredGameClockDays, 0xEE);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_StoredGameClockHours, 0xEF);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_StoredGameClockMinutes, 0xF0);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_ClockStored, 0xF1);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PadMode, 0xF2);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_bHasPlayerCheated, 0xF4);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_TimeInMilliseconds, 0xF8);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_TimeScale, 0xFC);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_TimeStep, 0x100);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_TimeStepNonClipped, 0x104);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_FrameCounter, 0x108);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_OldWeatherType, 0x10C);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_NewWeatherType, 0x10E);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_ForcedWeatherType, 0x110);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_InterpolationValue, 0x114);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_WeatherTypeInList, 0x118);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_Rain, 0x11C);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_CarZoom, 0x120);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PedZoom, 0x124);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_CurrArea, 0x128);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_InvertLook4Pad, 0x12C);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_ExtraColour, 0x130);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_ExtraColourOn, 0x134);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_ExtraColourInter, 0x138);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_ExtraColourWeatherType, 0x13C);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_WaterConfiguration, 0x140);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_bLARiots, 0x144);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_bLARiots_NoPoliceCars, 0x145);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_MaximumWantedLevel, 0x148);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_nMaximumWantedLevel, 0x14C);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_frenchGame, 0x150);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_germanGame, 0x151);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_nastyGame, 0x152);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_SavedRadioPosition, 0x154);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_bCineyCamMessageDisplayed, 0x180);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_BlurOn, 0x181);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsMusicVolume, 0x182);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsSfxVolume, 0x183);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsUseVibration, 0x184);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsRadioStation, 0x185);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsShowSubtitles, 0x186);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsLanguage, 0x187);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsUseWideScreen, 0x188);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_ScreenXOffset, 0x18C);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_ScreenYOffset, 0x190);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsDisplayHud, 0x194);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsRadarMode, 0x198);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsUseBass, 0x19C);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsAutoRetune, 0x19D);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_PrefsAudioOutputMode, 0x19E);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_waypoint_blip, 0x1A0);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure,
                m_bHasDisplayedPlayerQuitEnterCarHelpText, 0x1A4);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_bTaxiNitroCheat, 0x1A5);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_bPimpCheat, 0x1A6);
VALIDATE_OFFSET(CSimpleVariablesSaveStructure, m_CPIndex, 0x1A8);
