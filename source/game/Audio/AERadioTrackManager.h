#pragma once

#include "../../core/Types.h"
#include "AEVehicleAudioEntity.h" // tVehicleAudioSettings

// CAERadioTrackManager — original Audio/AERadioTrackManager.cpp
// (decl Audio/AERadioTrackManager.h:121, size 0x370), plus
// Initialise (Audio/AudioEngineInit_overlay.cpp, 0x558BCC) and
// Save/Load (SaveLoad/savegame_overlay.cpp, 0x581904/0x581DB4).
// All 43 ledger symbols are reimplemented in
// AERadioTrackManager.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...), main
// body 0x47B340..0x480900. Status: reversed, NOT yet verified
// on device (verified only after Farhan tests on real hardware).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. gta-reversed PC was
// used as a logic/name reference only.
//
// DWARF Bool8 is spelled uint8 here (same ABI and mangling).
// Ctor/dtor are declared in DWARF (header:125-126) but have no
// out-of-line symbol in the locked build; the global
// AERadioTrackManager @ 0x884EB0 (.data) is statically
// initialised, so neither is declared here. Member access
// levels follow DWARF (public through IsVehicleRadioActive,
// private after); layout is unaffected.
//
// Station IDs (TERAMATI): 0..11 music/talk stations, 12 user
// tracks (MP3), 13 radio off. Track types (values TERAMATI,
// names INFERENSI): 0 ident, 1 advert, 2 DJ banter, 3 intro,
// 4 music, 5 outro, 6 none/off, 7 user track.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque CAERadioTrackManager
//   (size 0x370, agrees) plus tBeatInfo/tBeatInfoBeat; it cannot
//   be included together with this header (or AEAudioHardware.h).
//   Its Initialise() return type (void) disagrees with DWARF
//   (Bool8) below. The definitions here supersede it.
// - Audio/AEVehicleAudioEntity.cpp, AEPedSpeechAudioEntity.cpp
//   and AudioEngine.cpp asm-declare methods/global below;
//   replace with this header.

// tRadioSettings (AERadioTrackManager.h:95, size 0x3C).
struct tRadioSettings {
    int32 TrackIDs[5];                // 0x00
    int32 PlayingTrackID;             // 0x14
    int32 PreviousTrackID;            // 0x18
    int PlayTime;                     // 0x1C
    int32 TrackLengthMs;              // 0x20
    char TrackFlags;                  // 0x24
    int8 StationID;                   // 0x25
    int8 BassSetting;                 // 0x26
    uint8 m_pad27;
    float BassFactor;                 // 0x28
    int8 TrackTypes[5];               // 0x2C
    int8 PlayingTrackType;            // 0x31
    int8 PreviousTrackType;           // 0x32
    int8 MusicTrackIndices[5];        // 0x33
    int8 PlayingTrackMusicTrackIndex; // 0x38
    int8 PreviousMusicTrackIndex;     // 0x39
    uint8 m_pad3A[0x2];
};
VALIDATE_SIZE(tRadioSettings, 0x3C);
VALIDATE_OFFSET(tRadioSettings, PlayingTrackID, 0x14);
VALIDATE_OFFSET(tRadioSettings, PlayTime, 0x1C);
VALIDATE_OFFSET(tRadioSettings, StationID, 0x25);
VALIDATE_OFFSET(tRadioSettings, BassFactor, 0x28);
VALIDATE_OFFSET(tRadioSettings, TrackTypes, 0x2C);
VALIDATE_OFFSET(tRadioSettings, MusicTrackIndices, 0x33);

// tRadioStationTracking (AERadioTrackManager.h, size 0x2C).
struct tRadioStationTracking {
    int32 TrackingPeriodsMs[3];     // 0x00
    int32 GameTimeWhenStartedMs;    // 0x0C
    int32 GameTimeWhenStoppedMs;    // 0x10
    int32 OldPlayTimeMs;            // 0x14
    int32 OldTrackIDs[3];           // 0x18
    int8 OldTrackTypes[3];          // 0x24
    int8 GameClockDaysWhenStopped;  // 0x27
    int8 GameClockHoursWhenStopped; // 0x28
    uint8 m_pad29[0x3];
};
VALIDATE_SIZE(tRadioStationTracking, 0x2C);
VALIDATE_OFFSET(tRadioStationTracking, GameTimeWhenStartedMs, 0x0C);
VALIDATE_OFFSET(tRadioStationTracking, OldTrackIDs, 0x18);
VALIDATE_OFFSET(tRadioStationTracking, GameClockDaysWhenStopped, 0x27);

class CAERadioTrackManager {
public:
    uint8 Initialise(int hardwareClientHandle);            // 0x558BCC
    void Reset();                                          // 0x47D808
    void Service(int playTime);                            // 0x47B340
    void StartRadio(tVehicleAudioSettings* settings);      // 0x47EA28
    void StopRadio(tVehicleAudioSettings* settings,
                   uint8 flag);                            // 0x47EB78
    void RetuneRadio(int8 station);                        // 0x47F0C0
    void SetRadioAutoRetuneOnOff(uint8 on);                // 0x47F118
    void SetBassEnhanceOnOff(uint8 on);                    // 0x47F120
    void SetBassSetting(int8 setting, float factor);       // 0x47F164
    void InitialiseRadioStationID(int8 station);           // 0x47F190
    uint8 HasRadioRetuneJustStarted();                     // 0x47F19C
    // GxtChar* in DWARF (uint16 text).
    uint16* GetRadioStationName(int8 station);             // 0x47F1A4
    void GetRadioStationNameKey(int8 station, char* key);  // 0x47F234
    int32* GetRadioStationListenTimes();                   // 0x47F294
    void DisplayRadioStationName();                        // 0x47F29C
    int8 GetCurrentRadioStationID();                       // 0x47F5A0
    void PlayRadioAnnouncement(uint32 announcement);       // 0x47F5B4 (empty)
    uint8 IsRadioOn();                                     // 0x47DEC8
    uint8 IsVehicleRadioActive();                          // 0x47CC40
    bool Save();                                           // 0x581904
    bool Load();                                           // 0x581DB4

private:
    void StartTrackPlayback();                             // 0x47CC80
    void StartRadio(int8 station, int8 bassSetting,
                    float bassFactor, uint8 flag);         // 0x47DC90
    uint8 TrackRadioStation(int8 station, uint8 flag);     // 0x47DEFC
    void ChooseTracksForStation(int8 station);             // 0x47E638
    uint8 QueueUpTracksForStation(int8 station, int8* index,
                                  int8 trackType,
                                  tRadioSettings* settings); // 0x47CCC4
    int8 ChooseMusicTrackIndex(int8 station);              // 0x47F5B8
    int8 ChooseTalkRadioShow();                            // 0x4800B4
    int32 ChooseIdentIndex(int8 station);                  // 0x47F74C
    int32 ChooseAdvertIndex(int8 station);                 // 0x47F954
    int32 ChooseDJBanterIndex(int8 station);               // 0x47FCBC
    int32 ChooseDJBanterIndexFromList(int8 station,
                                      int (*list)[2]);     // 0x4806D8
    void AddMusicTrackIndexToHistory(int8 station,
                                     int8 index);          // 0x47D054
    void AddIdentIndexToHistory(int8 station, int32 id);   // 0x47D0B8
    void AddAdvertIndexToHistory(int8 station, int32 id);  // 0x47D0EC
    void AddDJBanterIndexToHistory(int8 station, int32 id);// 0x47D144
    void CheckForPause();                                  // 0x47D1A0
    void UpdateRadioVolumes();                             // 0x47D280
    void CheckForTrackConcatenation();                     // 0x47D524
    void CheckForStationRetune();                          // 0x47C960
    void CheckForStationRetuneDuringPause();               // 0x47B990
    void CheckForMissionStatsChanges();                    // 0x47BBB0
    void ResetStatistics();                                // 0x47DB50

public:
    // Statics (BSS, addresses TERAMATI from nm).
    static int8 m_nSpecialDJBanterPending;      // 0xBABA00
    static int8 m_nSpecialDJBanterIndex;        // 0xBABA01
    static int8 m_nStatsCitiesPassed;           // 0xBABA02
    static int8 m_nStatsPassedCasino3;          // 0xBABA03
    static int8 m_nStatsPassedCasino6;          // 0xBABA04
    static int8 m_nStatsPassedCasino10;         // 0xBABA05
    static int8 m_nStatsPassedCat1;             // 0xBABA06
    static int8 m_nStatsPassedDesert1;          // 0xBABA07
    static int8 m_nStatsPassedDesert3;          // 0xBABA08
    static int8 m_nStatsPassedDesert5;          // 0xBABA09
    static int8 m_nStatsPassedDesert8;          // 0xBABA0A
    static int8 m_nStatsPassedDesert10;         // 0xBABA0B
    static int8 m_nStatsPassedFarlie3;          // 0xBABA0C
    static int8 m_nStatsPassedLAFin2;           // 0xBABA0D
    static int8 m_nStatsPassedMansion2;         // 0xBABA0E
    static int8 m_nStatsPassedRyder2;           // 0xBABA0F
    static int8 m_nStatsPassedRiot1;           // 0xBABA10
    static int8 m_nStatsPassedSCrash1;          // 0xBABA11
    static int8 m_nStatsPassedStrap4;           // 0xBABA12
    static int8 m_nStatsPassedSweet2;           // 0xBABA13
    static int8 m_nStatsPassedTruth2;           // 0xBABA14
    static int8 m_nStatsPassedVCrash2;          // 0xBABA15
    static int8 m_nStatsStartedBadlands;        // 0xBABA16
    static int8 m_nStatsStartedCat2;            // 0xBABA17
    static int8 m_nStatsStartedCrash1;          // 0xBABA18
    static int8 m_nStatsLastHitGameClockDays;   // 0xBABA19
    static int8 m_nStatsLastHitGameClockHours;  // 0xBABA1A
    static uint8 m_nStatsLastHitTimeOutHours;   // 0xBABA1B
    static int8 m_nMusicTrackIndexHistory[14][20];   // 0xBABA1C
    static int32 m_nIdentIndexHistory[14][8];        // 0xBABB34
    static int32 m_nAdvertIndexHistory[14][40];      // 0xBABCF4
    static int32 m_nDJBanterIndexHistory[14][15];    // 0xBAC5B4

    uint8 m_bStationChangePending;       // 0x00
    uint8 m_bDisplayNewStationName;      // 0x01
    uint8 m_bReadyToRetune;              // 0x02
    uint8 m_bPlayRadioDuringPause;       // 0x03
    uint8 m_bUseBassEnhance;             // 0x04
    uint8 m_bPausedLastFrame;            // 0x05
    uint8 m_bRetuneStartedThisFrame;     // 0x06
    uint8 m_bUseRadioAutoRetune;         // 0x07
    int8 m_nTracksSinceLastAdvertOrDJList[14]; // 0x08
    int8 m_nLastVehicleExitGameClockDays;      // 0x16
    int8 m_nLastVehicleExitGameClockHours;     // 0x17
    int32 m_nStationListenTimes[14];     // 0x18
    uint32 m_nLastRetuneTimeMs;          // 0x50
    uint32 m_nStationNameDisplayEndTimeMs; // 0x54
    uint32 m_nLastVehicleExitTimeMs;     // 0x58
    uint32 m_nRetuneTimeMs;              // 0x5C
    uint32 m_nLastPlayStartTimeMs;       // 0x60
    int m_nHardwareClientHandle = -1;    // 0x64 (.data init -1, TERAMATI)
    int m_nRadioStatus;                  // 0x68
    int m_nRetunesPending;               // 0x6C
    int m_nPreviousRetunesPending;       // 0x70
    int m_nLastVehicleStationID;         // 0x74
    int m_nRetuneStationID;              // 0x78
    int m_nScriptRetuneStationID;        // 0x7C
    float m_fDialogueRadioDuckingVolume;     // 0x80
    float m_fDialogueRadioDuckingReleaseStep; // 0x84
    tRadioSettings m_RequestedSettings;  // 0x88
    tRadioSettings m_ActiveSettings;     // 0xC4
    tRadioStationTracking m_StationTrackingList[14]; // 0x100
    uint32 m_numInvalidTracks;           // 0x368
    int8 m_lastRadioMode;                // 0x36C
    uint8 m_pad36D[0x3];
};
VALIDATE_SIZE(CAERadioTrackManager, 0x370);
VALIDATE_OFFSET(CAERadioTrackManager, m_nTracksSinceLastAdvertOrDJList, 0x08);
VALIDATE_OFFSET(CAERadioTrackManager, m_nStationListenTimes, 0x18);
VALIDATE_OFFSET(CAERadioTrackManager, m_nLastRetuneTimeMs, 0x50);
VALIDATE_OFFSET(CAERadioTrackManager, m_nHardwareClientHandle, 0x64);
VALIDATE_OFFSET(CAERadioTrackManager, m_fDialogueRadioDuckingVolume, 0x80);
VALIDATE_OFFSET(CAERadioTrackManager, m_RequestedSettings, 0x88);
VALIDATE_OFFSET(CAERadioTrackManager, m_ActiveSettings, 0xC4);
VALIDATE_OFFSET(CAERadioTrackManager, m_StationTrackingList, 0x100);
VALIDATE_OFFSET(CAERadioTrackManager, m_numInvalidTracks, 0x368);
VALIDATE_OFFSET(CAERadioTrackManager, m_lastRadioMode, 0x36C);

extern CAERadioTrackManager AERadioTrackManager; // 0x884EB0
