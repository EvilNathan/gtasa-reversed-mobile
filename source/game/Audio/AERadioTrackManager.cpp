// CAERadioTrackManager — see AERadioTrackManager.h. Reversed
// from the arm64 disassembly of the locked build; NOT verified
// on device. Quirks of the original are preserved and marked
// "quirk" where they look like bugs.
#include "AERadioTrackManager.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Core/Clock.h"
#include "../Core/Pad.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "AEAudioHardware.h"
#include "AEPedSpeechAudioEntity.h" // s_bForceAudible

// --- externals not yet reversed / conflicting headers --------
// Minimal local declarations (cpp only) so this TU does not
// pull in AudioEngine.h, which defines an opaque
// CAERadioTrackManager. Mangling checked against nm (TERAMATI).

class CAudioEngine {
public:
    uint8 IsAmbienceTrackActive();          // 0x49B030
    void StopAmbienceTrack(uint8 flag);     // 0x49B03C
    uint8 DoesAmbienceTrackOverrideRadio(); // 0x49BA10
    uint8 IsAmbienceRadioActive();          // 0x49BA20
    int8 GetCutsceneTrackStatus();          // 0x49B7E0
    void ReportFrontendAudioEvent(int32 event, float a, float b); // 0x49AADC
    void StopRadio(tVehicleAudioSettings* settings, uint8 flag);  // 0x49B46C
    uint8 IsMissionAudioSampleFinished(uint8 slot); // 0x49BA44
    int32 GetMissionAudioEvent(uint8 slot);         // 0x49BA4C
    CVector* GetMissionAudioPosition(uint8 slot);   // 0x49BA54
};
extern CAudioEngine AudioEngine; // 0xBB65F8

class CAEAudioUtility {
public:
    static uint8 ResolveProbability(float probability); // 0x46DC60
    static int GetRandomNumberInRange(int min, int max); // 0x46DBD0
};

class CAEAudioEnvironment {
public:
    static void GetPositionRelativeToCamera(CVector* out, CVector* pos); // 0x46C2E0
};

class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int size); // 0x575490
    static void _LoadDataFromWorkBuffer(void* data, int size); // 0x575588
};

class CGameLogic {
public:
    static bool LaRiotsActiveHere(); // 0x3CF7C4
};

class CWeather {
public:
    static bool ForecastWeather(int weather, int hours); // 0x6F2F14
};

class CWidgetHelpText {
public:
    static void ConditionSatisfied(uint32 condition); // 0x377E4C
};

class CText {
public:
    uint16* Get(const char* key); // 0x66DB9C, GxtChar*
};
extern CText TheText; // 0xCA0888

// CRGBA: user-declared ctor (0x6C5998) + inline dtor make it
// non-trivially-copyable, so it passes/returns by invisible
// reference exactly as observed at the call sites (TERAMATI).
// No dtor symbol exists in the original.
struct CRGBA {
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
    ~CRGBA() {}
};

class CHudColours {
public:
    CRGBA GetRGBA(uint8 index); // 0x51FED0
};
extern CHudColours HudColour; // 0xC20E91

class CFont {
public:
    static void SetFontStyle(uint8 style);       // 0x6CEFF8
    static void SetJustify(uint8 justify);       // 0x6CF1CC
    static void SetBackground(uint8 a, uint8 b); // 0x6CF18C
    static void SetWrapx(float wrap);            // 0x6CF0B0
    static void SetScale(float scale);           // 0x6CEFBC
    static void SetProportional(uint8 prop);     // 0x6CF17C
    static void SetOrientation(uint8 orient);    // 0x6CF1DC
    static void SetRightJustifyWrap(float wrap); // 0x6CF0D0
    static void SetEdge(int8 edge);              // 0x6CF148
    static void SetDropColor(CRGBA color);       // 0x6CF0F0
    static void SetColor(CRGBA color);           // 0x6CF0E0
    static float GetHeight(bool full);           // 0x6CCE5C
    static void PrintString(float x, float y, uint16* text); // 0x6CDEB0
    static void RenderFontBuffer();              // 0x6CCEA0
};

// CVehicle layout is not needed beyond m_vehicleType (+0x738,
// Vehicles/Vehicle.h:674, TERAMATI from that header).
uint8* FindPlayerVehicleRaw(int player, bool flag)
    asm("_Z17FindPlayerVehicleib"); // 0x4EFDEC
int OS_ScreenGetWidth();  // 0x31E0B8
int OS_ScreenGetHeight(); // 0x31E0C8

extern uint8 TheCamera[] asm("TheCamera"); // 0xBBA8D0
extern uint8 FrontEndMenuManager[] asm("FrontEndMenuManager"); // 0xC1DE40
extern uint8 RsGlobal[] asm("RsGlobal"); // 0xC9B320
extern int32 MobileSettingsSettings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38
extern int32 CGameCurrArea asm("_ZN5CGame8currAreaE"); // 0xBC2418

// RadioLookup.h tables (external TU; shapes INFERENSI from size
// + access pattern, TERAMATI addresses/sizes).
extern int32 gRadioAdverts[2] asm("gRadioAdverts"); // 0x882348
extern int32 gRadioDJBanterBC[12][2] asm("gRadioDJBanterBC"); // 0x8823B0
extern int32 gRadioDJBanterBO[12][2] asm("gRadioDJBanterBO"); // 0x882410
extern int32 gRadioDJBanterGN[12][2] asm("gRadioDJBanterGN"); // 0x882470
extern int32 gRadioDJBanterTE[12][2] asm("gRadioDJBanterTE"); // 0x882530
extern int32 gRadioDJBanterTM[12][2] asm("gRadioDJBanterTM"); // 0x882590
extern int32 gRadioDJBanterTN[12][2] asm("gRadioDJBanterTN"); // 0x8825F0
extern int32 gRadioDJBanterWR[12][2] asm("gRadioDJBanterWR"); // 0x882650
extern int32 gRadioDJBanterWF[12][2] asm("gRadioDJBanterWF"); // 0x882710
extern int32 gRadioIdents[12][2] asm("gRadioIdents"); // 0x882770
// KEPUTUSAN layout station-12 (batch35, TERAMATI): tabel ini
// berdimensi [12]; station 12 membaca di luar dimensi dan orig
// bergantung adjacency .data (0x8827D0 tepat diikuti
// gRadioMusicTracks 0x882800, Intros 0x882DD0, Outros 0x883970,
// gnTalkRadioShowLengthsMs 0x884510) sehingga [12] = 59. Layout
// rev (revstor_* di InitOverlay.cpp) TIDAK menjamin adjacency
// itu ([12] membaca bit float gRadiusScalarForLengthToVehicle).
// Divergensi ini TIDAK ditutupi adapter/source di batch ini;
// perbaikan layout (satu struct kontigu meniru adjacency orig +
// alias simbol) ditunda ke batch khusus. Case concat station-12
// tetap divergensi layout yang diketahui sampai saat itu.
extern int32 gRadioNumMusicTracksPerStation[12]
    asm("gRadioNumMusicTracksPerStation"); // 0x8827D0
extern int32 gRadioMusicTracks[12][31] asm("gRadioMusicTracks"); // 0x882800
extern int32 gRadioMusicIntros[12][31][2]
    asm("gRadioMusicIntros"); // 0x882DD0
extern int32 gRadioMusicOutros[12][31][2]
    asm("gRadioMusicOutros"); // 0x883970

namespace {

bool Paused() {
    return (CTimer::m_UserPause | CTimer::m_CodePause) & 0xFF;
}

// Track IDs the original always rejects and re-rolls
// (TERAMATI, repeated verbatim in every Choose* function).
// lastWidth differs: QueueUpTracksForStation case 4 uses 6,
// everywhere else 7 (quirk, preserved).
bool IsBadTrackID(int32 id, int32 lastWidth = 7) {
    static const int32 ranges[][2] = {
        {0x711, 5}, {0x6F6, 5}, {0x6DA, 14}, {0x6CD, 7},
        {0x6AA, 7}, {0x614, 14}, {0x515, 14}, {0x480, 6},
        {0x45E, 7}, {0x3A4, 7}, {0x373, 7}, {0x350, 7},
        {0x20F, 7}, {0x126, 7},
    };
    for (auto& r : ranges)
        if (static_cast<uint32>(id - r[0]) < static_cast<uint32>(r[1]))
            return true;
    return static_cast<uint32>(id - 0x201) <
           static_cast<uint32>(lastWidth);
}

template <typename T, int N>
void AddToHistory(T (&history)[N], T id) {
    if (history[0] == id)
        return;
    for (int i = N - 1; i > 0; --i)
        history[i] = history[i - 1];
    history[0] = id;
}

void ResetSettingsQueue(tRadioSettings& s) {
    for (int i = 0; i < 5; ++i) {
        s.TrackTypes[i] = 6;
        s.TrackIDs[i] = -1;
        s.MusicTrackIndices[i] = -1;
    }
}

// Requested-settings setup for "radio off" (station 13),
// shared by StartRadio / CheckForStationRetuneDuringPause.
void SetupOffSettings(tRadioSettings& s, int8 bassSetting,
                      float bassFactor) {
    s.StationID = 13;
    s.BassSetting = bassSetting;
    s.BassFactor = bassFactor;
    s.TrackTypes[0] = s.TrackTypes[1] = s.TrackTypes[2] =
        s.TrackTypes[3] = s.TrackTypes[4] = 6;
    s.MusicTrackIndices[0] = s.MusicTrackIndices[1] =
        s.MusicTrackIndices[2] = s.MusicTrackIndices[3] =
            s.MusicTrackIndices[4] = -1;
    s.TrackIDs[0] = s.TrackIDs[1] = s.TrackIDs[2] =
        s.TrackIDs[3] = s.TrackIDs[4] = -1;
}

// Whole game-clock hours from (days, hours) to now, wrapping
// over the previous month when the day went backwards
// (TERAMATI, inlined in several functions).
int GameClockHoursSince(int8 days, int8 hours) {
    int dayDiff = CClock::ms_nGameClockDays - days;
    if (dayDiff < 0) {
        int month = CClock::ms_nGameClockMonths;
        int prev = month - 1;
        dayDiff += CClock::daysInMonth[prev < 0 ? month + 11
                                                : month - 1];
    }
    return dayDiff * 24 + CClock::ms_nGameClockHours - hours;
}

} // namespace

// --- data defined in this TU ---------------------------------
// gnTalkRadioShowLengthsMs @ 0x884510 (124 B), extracted verbatim
// from the locked build .data (TERAMATI).
int32 gnTalkRadioShowLengthsMs[31] asm("gnTalkRadioShowLengthsMs") = {
    156000, 167000, 178000, 356000, 282000, 400000, 21000, 334000,
    272000, 219000, 178000, 318000, 58000, 80000, 241000, 351000,
    128000, 117000, 100000, 112000, 141000, 129000, 129000, 120000,
    46000, 58000, 165000, 355000, 243000, 325000, 351000,
};

// gnRadioStationRestrictedAdverts @ 0x88458C (1196 B = 13x23),
// extracted verbatim from .data (TERAMATI). Row 12 is all zero
// in the original (quirk: station 12 is never advert-checked
// against -1 padding).
int32 gnRadioStationRestrictedAdverts[13][23] asm("gnRadioStationRestrictedAdverts") = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {70, 71, 72, 77, 94, 95, 103, 106, 107, 120, 121, 122, 125, 127, 128, 129, -1, -1, -1, -1, -1, -1, -1},
    {68, 69, 76, 99, 100, 121, 123, 127, 129, 130, 133, 134, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {76, 78, 92, 112, 118, 119, 122, 123, 126, 128, 130, 132, 133, 134, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {70, 72, 77, 81, 95, 122, 123, 126, 128, 130, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {67, 70, 72, 73, 74, 77, 78, 79, 81, 82, 83, 84, 86, 94, 113, 114, 121, 122, 123, 124, 126, 129, 130},
    {71, 72, 77, 81, 82, 92, 95, 103, 106, 107, 115, 116, 120, 121, 122, 125, 127, 128, 130, -1, -1, -1, -1},
    {70, 71, 73, 74, 75, 77, 78, 79, 86, 94, 113, 114, 121, 122, 127, 128, 129, 133, 134, -1, -1, -1, -1},
    {68, 69, 81, 85, 99, 118, 119, 122, 123, 126, 128, 129, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {70, 72, 75, 76, 78, 92, 95, 103, 115, 116, 121, 123, 126, 129, 130, -1, -1, -1, -1, -1, -1, -1, -1},
    {68, 69, 72, 77, 95, 99, 121, 123, 127, 129, 130, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {66, 68, 69, 74, 78, 99, 110, 133, 134, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

// gnRadioStationSpecificNewsLookup @ 0x884A38 (1144 B = 13x22),
// extracted verbatim from .data (TERAMATI). Row 12 all zero.
int32 gnRadioStationSpecificNewsLookup[13][22] asm("gnRadioStationSpecificNewsLookup") = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 344, 341, 343, -1, 340, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, 487, -1, -1, -1, -1, -1, 485, -1, -1, 486, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, 803, -1, -1, -1, -1, -1, 804, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, 1082, -1, -1, -1, -1, -1, -1, 1084, -1, -1, 1085, -1, 1083, -1, -1, -1, -1, -1, -1},
    {1232, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1234, -1, -1, -1, 1233, -1, 1231, -1, -1},
    {-1, -1, -1, -1, -1, -1, 1377, -1, -1, 1379, -1, -1, -1, -1, -1, -1, -1, 1378, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, 1516, -1, -1, -1, 1518, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, 1683, 1684, -1, 1681, -1, -1, -1, -1, -1, -1, -1, 1682, -1, -1, -1, -1, -1, -1, -1, -1, 1685},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

// Statics (BSS in the original; zero-initialised here).
int8 CAERadioTrackManager::m_nSpecialDJBanterPending;
int8 CAERadioTrackManager::m_nSpecialDJBanterIndex;
int8 CAERadioTrackManager::m_nStatsCitiesPassed;
int8 CAERadioTrackManager::m_nStatsPassedCasino3;
int8 CAERadioTrackManager::m_nStatsPassedCasino6;
int8 CAERadioTrackManager::m_nStatsPassedCasino10;
int8 CAERadioTrackManager::m_nStatsPassedCat1;
int8 CAERadioTrackManager::m_nStatsPassedDesert1;
int8 CAERadioTrackManager::m_nStatsPassedDesert3;
int8 CAERadioTrackManager::m_nStatsPassedDesert5;
int8 CAERadioTrackManager::m_nStatsPassedDesert8;
int8 CAERadioTrackManager::m_nStatsPassedDesert10;
int8 CAERadioTrackManager::m_nStatsPassedFarlie3;
int8 CAERadioTrackManager::m_nStatsPassedLAFin2;
int8 CAERadioTrackManager::m_nStatsPassedMansion2;
int8 CAERadioTrackManager::m_nStatsPassedRyder2;
int8 CAERadioTrackManager::m_nStatsPassedRiot1;
int8 CAERadioTrackManager::m_nStatsPassedSCrash1;
int8 CAERadioTrackManager::m_nStatsPassedStrap4;
int8 CAERadioTrackManager::m_nStatsPassedSweet2;
int8 CAERadioTrackManager::m_nStatsPassedTruth2;
int8 CAERadioTrackManager::m_nStatsPassedVCrash2;
int8 CAERadioTrackManager::m_nStatsStartedBadlands;
int8 CAERadioTrackManager::m_nStatsStartedCat2;
int8 CAERadioTrackManager::m_nStatsStartedCrash1;
int8 CAERadioTrackManager::m_nStatsLastHitGameClockDays;
int8 CAERadioTrackManager::m_nStatsLastHitGameClockHours;
uint8 CAERadioTrackManager::m_nStatsLastHitTimeOutHours;
int8 CAERadioTrackManager::m_nMusicTrackIndexHistory[14][20];
int32 CAERadioTrackManager::m_nIdentIndexHistory[14][8];
int32 CAERadioTrackManager::m_nAdvertIndexHistory[14][40];
int32 CAERadioTrackManager::m_nDJBanterIndexHistory[14][15];

// 0x884EB0. Original .data contents TERAMATI (batch44 audit
// libGTASA.so build device-test): all zero except
// m_nHardwareClientHandle (+0x64) = -1, reproduced by the
// in-class initializer in the header. Initialise/Reset set
// every other field that matters except the two BassFactors
// — see ResetCommon quirk.
CAERadioTrackManager AERadioTrackManager;

// --- small functions -----------------------------------------

uint8 CAERadioTrackManager::IsVehicleRadioActive() { // 0x47CC40
    tVehicleAudioSettings* settings =
        CAEVehicleAudioEntity::
            StaticGetPlayerVehicleAudioSettingsForRadio();
    if (!settings)
        return 0;
    if (static_cast<uint8>(settings->RadioType) > 3)
        return 0;
    // RadioType 0,2,3 -> 1; 1 -> 0 (TERAMATI).
    return settings->RadioType != 1;
}

void CAERadioTrackManager::StartTrackPlayback() { // 0x47CC80
    AEAudioHardware.SetChannelFlags(
        static_cast<int16>(m_nHardwareClientHandle), 0, 0x37);
    AEAudioHardware.StartTrackPlayback();
    UpdateRadioVolumes();
}

void CAERadioTrackManager::AddMusicTrackIndexToHistory( // 0x47D054
    int8 station, int8 index) {
    if (index < 0)
        return;
    if (m_nMusicTrackIndexHistory[station][0] == index)
        return;
    AddToHistory(m_nMusicTrackIndexHistory[station], index);
    m_nTracksSinceLastAdvertOrDJList[station]++;
}

void CAERadioTrackManager::AddIdentIndexToHistory( // 0x47D0B8
    int8 station, int32 id) {
    AddToHistory(m_nIdentIndexHistory[station], id);
}

void CAERadioTrackManager::AddAdvertIndexToHistory( // 0x47D0EC
    int8 station, int32 id) {
    AddToHistory(m_nAdvertIndexHistory[station], id);
    m_nTracksSinceLastAdvertOrDJList[station] = 0;
}

void CAERadioTrackManager::AddDJBanterIndexToHistory( // 0x47D144
    int8 station, int32 id) {
    AddToHistory(m_nDJBanterIndexHistory[station], id);
    m_nTracksSinceLastAdvertOrDJList[station] = 0;
}

uint8 CAERadioTrackManager::IsRadioOn() { // 0x47DEC8
    // Quirk: only "off" when fully stopped with nothing pending.
    if (m_nRadioStatus == 7 && !m_bStationChangePending &&
        m_nRetunesPending == 0 && m_nPreviousRetunesPending == 0)
        return 0;
    return 1;
}

void CAERadioTrackManager::RetuneRadio(int8 station) { // 0x47F0C0
    int value = static_cast<uint8>(station) == 12 ? 13 : station;
    if (Paused()) {
        m_nRetuneStationID = value;
        m_nRetuneTimeMs = CTimer::m_snTimeInMillisecondsPauseMode;
    } else {
        m_nScriptRetuneStationID = value;
    }
}

void CAERadioTrackManager::SetRadioAutoRetuneOnOff(uint8 on) { // 0x47F118
    m_bUseRadioAutoRetune = on;
}

void CAERadioTrackManager::SetBassEnhanceOnOff(uint8 on) { // 0x47F120
    m_bUseBassEnhance = on;
    if (m_nRadioStatus == 2) {
        m_RequestedSettings.BassSetting =
            m_ActiveSettings.BassSetting;
        m_RequestedSettings.BassFactor = m_ActiveSettings.BassFactor;
        AEAudioHardware.SetBassSetting(
            on ? m_ActiveSettings.BassSetting : int8(0),
            m_ActiveSettings.BassFactor);
    }
}

void CAERadioTrackManager::SetBassSetting(int8 setting,
                                          float factor) { // 0x47F164
    m_RequestedSettings.BassSetting = setting;
    m_ActiveSettings.BassSetting = setting;
    m_RequestedSettings.BassFactor = factor;
    m_ActiveSettings.BassFactor = factor;
    AEAudioHardware.SetBassSetting(
        m_bUseBassEnhance ? setting : int8(0), factor);
}

void CAERadioTrackManager::InitialiseRadioStationID( // 0x47F190
    int8 station) {
    m_RequestedSettings.StationID = station;
    m_ActiveSettings.StationID = station;
}

uint8 CAERadioTrackManager::HasRadioRetuneJustStarted() { // 0x47F19C
    return m_bRetuneStartedThisFrame;
}

void CAERadioTrackManager::GetRadioStationNameKey( // 0x47F234
    int8 station, char* key) {
    if (static_cast<uint8>(station) == 12)
        std::strcpy(key, "FEA_MP3");
    else if (static_cast<uint8>(station) == 13)
        std::strcpy(key, "FEA_NON");
    else
        std::sprintf(key, "FEA_R%d", station - 1);
}

uint16* CAERadioTrackManager::GetRadioStationName( // 0x47F1A4
    int8 station) {
    if (station <= 0)
        return nullptr;
    char key[8];
    GetRadioStationNameKey(station, key);
    return TheText.Get(key);
}

int32* CAERadioTrackManager::GetRadioStationListenTimes() { // 0x47F294
    return m_nStationListenTimes;
}

int8 CAERadioTrackManager::GetCurrentRadioStationID() { // 0x47F5A0
    int8 station = m_ActiveSettings.StationID;
    return static_cast<uint8>(station) == 0xFF ? int8(13) : station;
}

void CAERadioTrackManager::PlayRadioAnnouncement(uint32) { // 0x47F5B4
    // Empty in the original (single ret).
}

void CAERadioTrackManager::ResetStatistics() { // 0x47DB50
    m_nStatsLastHitGameClockDays = -1;
    m_nStatsLastHitGameClockHours = -1;
    m_nStatsLastHitTimeOutHours = static_cast<uint8>(-1);
    m_nStatsCitiesPassed = 0;
    m_nStatsPassedCasino3 = 0;
    m_nStatsPassedCasino6 = 0;
    m_nStatsPassedCasino10 = 0;
    m_nStatsPassedCat1 = 0;
    m_nStatsPassedDesert1 = 0;
    m_nStatsPassedDesert3 = 0;
    m_nStatsPassedDesert5 = 0;
    m_nStatsPassedDesert8 = 0;
    m_nStatsPassedDesert10 = 0;
    m_nStatsPassedFarlie3 = 0;
    m_nStatsPassedLAFin2 = 0;
    m_nStatsPassedMansion2 = 0;
    m_nStatsPassedRyder2 = 0;
    m_nStatsPassedRiot1 = 0;
    m_nStatsPassedSCrash1 = 0;
    m_nStatsPassedStrap4 = 0;
    m_nStatsPassedSweet2 = 0;
    m_nStatsPassedTruth2 = 0;
    m_nStatsPassedVCrash2 = 0;
    m_nStatsStartedBadlands = 0;
    m_nStatsStartedCat2 = 0;
    m_nStatsStartedCrash1 = 0;
}

void CAERadioTrackManager::CheckForPause() { // 0x47D1A0
    if (Paused()) {
        m_bPausedLastFrame = 1;
        AEAudioHardware.SetChannelFrequencyScalingFactor(
            static_cast<int16>(m_nHardwareClientHandle), 0,
            m_bPlayRadioDuringPause ? 1.0f : 0.0f);
        return;
    }
    if (IsVehicleRadioActive() || AudioEngine.IsAmbienceRadioActive()) {
        m_bPausedLastFrame = 0;
        AEAudioHardware.SetChannelFrequencyScalingFactor(
            static_cast<int16>(m_nHardwareClientHandle), 0, 1.0f);
    } else {
        StopRadio(nullptr, 0);
        AudioEngine.ReportFrontendAudioEvent(0x23, 0.0f, 1.0f);
        m_bPausedLastFrame = 0;
    }
}

void CAERadioTrackManager::UpdateRadioVolumes() { // 0x47D280
    float volume;
    if (Paused() && m_bPlayRadioDuringPause) {
        volume = -4.0f;
    } else {
        if (CTimer::GetIsSlowMotionActive()) {
            volume = -100.0f;
        } else if (TheCamera[0x43]) { // m_WideScreenOn
            volume = -16.0f;
        } else {
            volume = -4.0f;
            // Short-circuit TERAMATI disasm orig 0x47D308-328:
            // GetEffects, fcmp/b.le lewati GetMusic; GetMusic,
            // fcmp/b.le langsung IsAmbienceRadioActive. Jalur
            // duck memanggil ulang keduanya (0x47D348/354);
            // release-step hanya tercapai bila keduanya > 0
            // dan tidak duck (0x47D4F8).
            bool duck = false;
            if (AEAudioHardware.GetEffectsMasterScalingFactor() >
                    0.0f &&
                AEAudioHardware.GetMusicMasterScalingFactor() >
                    0.0f) {
                if (CAEPedSpeechAudioEntity::s_bForceAudible) {
                    duck = true;
                } else {
                    for (uint8 slot = 0; slot < 2 && !duck; ++slot) {
                        if (AudioEngine.IsMissionAudioSampleFinished(slot))
                            continue;
                        if (AudioEngine.GetMissionAudioEvent(slot) ==
                            0xFFFF)
                            continue;
                        CVector* pos =
                            AudioEngine.GetMissionAudioPosition(slot);
                        if (!pos) {
                            duck = true;
                        } else {
                            CVector relative;
                            CAEAudioEnvironment::
                                GetPositionRelativeToCamera(&relative,
                                                            pos);
                            float dist = std::sqrt(
                                relative.x * relative.x +
                                relative.y * relative.y +
                                relative.z * relative.z);
                            if (dist <= 15.0f)
                                duck = true;
                        }
                    }
                }
                if (duck) {
                    const float effects =
                        AEAudioHardware
                            .GetEffectsMasterScalingFactor();
                    const float music =
                        AEAudioHardware
                            .GetMusicMasterScalingFactor();
                    float ducking =
                        20.0f * std::log10(effects / music) - 9.0f;
                    if (ducking > 0.0f)
                        ducking = 0.0f;
                    m_fDialogueRadioDuckingVolume = ducking;
                    m_fDialogueRadioDuckingReleaseStep =
                        ducking / -50.0f;
                    volume = ducking - 4.0f;
                } else if (m_fDialogueRadioDuckingVolume < 0.0f) {
                    float ducking = m_fDialogueRadioDuckingVolume +
                                    m_fDialogueRadioDuckingReleaseStep;
                    if (ducking > 0.0f)
                        ducking = 0.0f;
                    m_fDialogueRadioDuckingVolume = ducking;
                    volume = ducking - 4.0f;
                }
            }
        }
        if (AudioEngine.IsAmbienceRadioActive())
            volume -= 20.0f;
    }
    if (m_bUseBassEnhance) {
        if (m_ActiveSettings.BassSetting == 2)
            volume += 1.5f;
        else if (m_ActiveSettings.BassSetting == 1)
            volume -= 2.0f;
    }
    AEAudioHardware.SetChannelVolume(
        static_cast<int16>(m_nHardwareClientHandle), 0, volume, 0);
}

void CAERadioTrackManager::DisplayRadioStationName() { // 0x47F29C
    if (Paused() || TheCamera[0x43]) // m_WideScreenOn
        return;
    if (!FindPlayerVehicleRaw(-1, false))
        return;
    // Quirk: vehicle looked up three times (TERAMATI).
    int32 vehicleType = *reinterpret_cast<int32*>(
        FindPlayerVehicleRaw(-1, false) + 0x738);
    if (vehicleType == 10)
        return;
    vehicleType = *reinterpret_cast<int32*>(
        FindPlayerVehicleRaw(-1, false) + 0x738);
    if (vehicleType == 6)
        return;
    if (m_bDisplayNewStationName && IsVehicleRadioActive()) {
        m_bDisplayNewStationName = 0;
        m_nStationNameDisplayEndTimeMs =
            CTimer::m_snTimeInMilliseconds + 2500;
    }
    if (CTimer::m_snTimeInMilliseconds >=
        m_nStationNameDisplayEndTimeMs)
        return;
    int station = m_RequestedSettings.StationID + m_nRetunesPending;
    if (station == 12)
        station += m_nRetunesPending; // skip user tracks
    if (station == 0)
        return;
    if (station <= 0)
        station += 13;
    else if (station > 13)
        station -= 13;
    uint16* name = GetRadioStationName(static_cast<int8>(station));
    CFont::SetFontStyle(2);
    CFont::SetJustify(0);
    CFont::SetBackground(0, 0);
    CFont::SetWrapx(static_cast<float>(
        *reinterpret_cast<int32*>(RsGlobal + 0x8)));
    float height = static_cast<float>(
        *reinterpret_cast<int32*>(RsGlobal + 0xC));
    CFont::SetScale(height / 448.0f * 0.9f);
    CFont::SetProportional(1);
    CFont::SetOrientation(1);
    CFont::SetRightJustifyWrap(0.0f);
    CFont::SetEdge(1);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetColor(HudColour.GetRGBA(
        (m_nRetunesPending || m_nPreviousRetunesPending) ? 9 : 7));
    float aspect = static_cast<float>(OS_ScreenGetWidth()) /
                   static_cast<float>(OS_ScreenGetHeight());
    float x = aspect > 1.9f ? 100.0f : 0.0f;
    float y = height - height * 20.0f / 448.0f;
    float y2 = height - CFont::GetHeight(false);
    if (y2 < y)
        y = y2;
    CFont::PrintString(x, y, name);
    CFont::RenderFontBuffer();
}

// --- track choosing ------------------------------------------
// All Choose* loops re-roll forever on bad track IDs (quirk:
// no attempt cap on that path, TERAMATI).

int8 CAERadioTrackManager::ChooseMusicTrackIndex( // 0x47F5B8
    int8 station) {
    if (station == 11)
        return ChooseTalkRadioShow();
    int32 numTracks = gRadioNumMusicTracksPerStation[station];
    int attempts = 0;
    for (;;) {
        int8 index = static_cast<int8>(
            CAEAudioUtility::GetRandomNumberInRange(0, numTracks - 1));
        bool valid = true;
        if (attempts < numTracks && numTracks >= 3) {
            int check = numTracks - 2 < 20 ? numTracks - 2 : 20;
            for (int i = 0; i < check; ++i)
                if (m_nMusicTrackIndexHistory[station][i] == index)
                    valid = false;
        }
        attempts++;
        if (valid && !IsBadTrackID(
                         gRadioMusicTracks[station][index]))
            return index;
    }
}

int8 CAERadioTrackManager::ChooseTalkRadioShow() { // 0x4800B4
    // Builds a list of currently-available talk shows from
    // mission stats, then picks one like ChooseMusicTrackIndex.
    // Stat calls are repeated exactly as in the original
    // (compiler did not CSE them; values assumed stable).
    int8 shows[32];
    for (int i = 0; i < 32; ++i)
        shows[i] = -1;
    int count = 0;
    auto stat = [](uint16 id) {
        return CStats::GetStatValue(id) != 0.0f;
    };
    if (stat(0x136) && !stat(0x137)) {
        shows[count++] = 14;
    } else if (stat(0x138)) {
        shows[count++] = 15;
    }
    if (!stat(0x139))
        shows[count++] = 12;
    else if (stat(0x139) && !stat(0x138))
        shows[count++] = 13;
    if (stat(0x13B) && !stat(0x13C))
        shows[count++] = 6;
    if (stat(0x12E) && !stat(0x13A))
        shows[count++] = 3;
    else if (stat(0x13C) && !stat(0x13D))
        shows[count++] = 4;
    else if (stat(0x13D))
        shows[count++] = 5;
    if (!stat(0x13E))
        shows[count++] = 7;
    else if (stat(0x13E))
        shows[count++] = 8;
    if (!stat(0x13F))
        shows[count++] = 9;
    else if (stat(0x13F) && !stat(0x130) && !stat(0x140))
        shows[count++] = 10;
    else if (stat(0x140))
        shows[count++] = 11;
    if (!stat(0x141))
        shows[count++] = 27;
    else if (stat(0x141))
        shows[count++] = 28;
    if (!stat(0x142))
        shows[count++] = 29;
    else if (stat(0x142))
        shows[count++] = 30;
    if (!stat(0x143))
        shows[count++] = 0;
    else if (stat(0x144) && !stat(0x145))
        shows[count++] = 1;
    else if (stat(0x146))
        shows[count++] = 2;
    // Chain as in the original (disasm 0x4803B0..0x480564,
    // batch37): each stat is queried twice -- once as the
    // "unset" test of its own show and once as the "set"
    // guard of the next -- and the tail can append nothing
    // at all when the repeated 0xB5 query disagrees.
    if (!stat(0x12E))
        shows[count++] = 16;
    else if (stat(0x12E) && !stat(0x12F))
        shows[count++] = 17;
    else if (stat(0x12F) && !stat(0x143))
        shows[count++] = 18;
    else if (stat(0x143) && !stat(0x130))
        shows[count++] = 19;
    else if (stat(0x130) && !stat(0x131))
        shows[count++] = 20;
    else if (stat(0x131) && !stat(0x132))
        shows[count++] = 21;
    else if (stat(0x132) && !stat(0x133))
        shows[count++] = 22;
    else if (stat(0x133) && !stat(0x134))
        shows[count++] = 23;
    else if (stat(0x134) && !stat(0x135))
        shows[count++] = 24;
    else if (stat(0x135) && CStats::GetStatValue(0xB5) != 4.0f)
        shows[count++] = 25;
    else if (CStats::GetStatValue(0xB5) == 4.0f)
        shows[count++] = 26;

    int attempts = 0;
    for (;;) {
        int8 index = shows[CAEAudioUtility::GetRandomNumberInRange(
            0, count - 1)];
        bool valid = true;
        // Quirk: attempt cap reads the per-station track count
        // indexed by the show count, not station 11 (TERAMATI).
        if (attempts < gRadioNumMusicTracksPerStation[count] &&
            count >= 2) {
            for (int i = 0; i < count - 1; ++i)
                if (m_nMusicTrackIndexHistory[11][i] == index)
                    valid = false;
        }
        attempts++;
        if (valid && !IsBadTrackID(index))
            return index;
    }
}

int32 CAERadioTrackManager::ChooseIdentIndex(int8 station) { // 0x47F74C
    if (gRadioIdents[station][0] == 0x782)
        return -1;
    int attempts = 0;
    for (;;) {
        int32 id = CAEAudioUtility::GetRandomNumberInRange(
            gRadioIdents[station][0], gRadioIdents[station][1]);
        if (station == 6 && id == 0x44C &&
            CStats::GetStatValue(0x152) == 0.0f)
            continue; // quirk: does not count as an attempt
        int32 range = gRadioIdents[station][1] -
                      gRadioIdents[station][0];
        bool valid = true;
        if (attempts < range && range >= 2) {
            int check = range > 9 ? 8 : range - 1;
            for (int i = 0; i < check; ++i)
                if (m_nIdentIndexHistory[station][i] == id)
                    valid = false;
        }
        attempts++;
        if (valid && !IsBadTrackID(id))
            return id;
    }
}

int32 CAERadioTrackManager::ChooseAdvertIndex(int8 station) { // 0x47F954
    int attempts = 0;
    for (;;) {
        int32 id = CAEAudioUtility::GetRandomNumberInRange(
            gRadioAdverts[0], gRadioAdverts[1]);
        bool valid = true;
        for (int i = 0; i < 23; ++i)
            if (gnRadioStationRestrictedAdverts[station][i] == id)
                valid = false;
        if (valid) {
            if (attempts <= 39) {
                for (int i = 0; i < 40; ++i)
                    if (m_nAdvertIndexHistory[station][i] == id)
                        valid = false;
            }
            attempts++;
        }
        // Quirk: restricted hits do not count as attempts.
        if (valid && !IsBadTrackID(id))
            return id;
    }
}

int32 CAERadioTrackManager::ChooseDJBanterIndexFromList( // 0x4806D8
    int8 station, int (*list)[2]) {
    if (list[station][0] == 0x782)
        return -1;
    int32 range = list[station][1] - list[station][0];
    int32 start = CAEAudioUtility::GetRandomNumberInRange(0, range);
    if (range < 0)
        return -1;
    for (int attempt = 0;; ++attempt) {
        int32 id = list[station][0] +
                   (attempt + start) % (range + 1);
        bool valid = true;
        if (attempt <= 14) {
            // Quirk: history depth comes from the GN list for
            // every station/list (TERAMATI).
            int32 gnRange = gRadioDJBanterGN[station][1] -
                            gRadioDJBanterGN[station][0];
            if (gnRange >= 2) {
                int check = gnRange > 16 ? 15 : gnRange - 1;
                for (int i = 0; i < check; ++i)
                    if (m_nDJBanterIndexHistory[station][i] == id)
                        valid = false;
            }
        }
        if (valid && !IsBadTrackID(id))
            return id;
        if (attempt >= range)
            return -1;
    }
}

int32 CAERadioTrackManager::ChooseDJBanterIndex( // 0x47FCBC
    int8 station) {
    int32 id;
    if (m_nSpecialDJBanterPending == 2) {
        id = gnRadioStationSpecificNewsLookup
            [station][m_nSpecialDJBanterIndex];
    } else if (m_nSpecialDJBanterPending == 1) {
        if (m_nSpecialDJBanterIndex == 1) {
            id = gRadioDJBanterBO[station][0] ==
                         gRadioDJBanterBO[station][1]
                     ? gRadioDJBanterBO[station][1]
                     : -1;
        } else if (m_nSpecialDJBanterIndex == 0) {
            id = gRadioDJBanterBO[station][0];
        } else {
            id = -1;
        }
    } else if (m_nSpecialDJBanterPending == 0) {
        id = gRadioDJBanterBC[station][0];
    } else {
        id = -1;
    }
    if (id == 0x782)
        id = -1;
    if (id >= 0) {
        bool inHistory = false;
        for (int i = 0; i < 15; ++i)
            if (m_nDJBanterIndexHistory[station][i] == id)
                inHistory = true;
        if (!inHistory)
            return id;
    } else if (id != -1) {
        return id;
    }
    // Generic banter: weather/time-of-day flavoured lists.
    if (station == 0) {
        return ChooseDJBanterIndexFromList(
            0, CGameLogic::LaRiotsActiveHere() ? gRadioDJBanterTN
                                               : gRadioDJBanterGN);
    }
    if (!CAEAudioUtility::ResolveProbability(0.6f))
        return -1;
    if (CGameCurrArea != 0)
        return -1;
    int hours = CClock::ms_nGameClockHours;
    bool weatherBanter = false;
    if (CWeather::ForecastWeather(16, 3) ||
        CWeather::ForecastWeather(8, 3)) {
        if (CAEAudioUtility::ResolveProbability(0.5f)) {
            id = ChooseDJBanterIndexFromList(station,
                                             gRadioDJBanterWR);
            if (id != -1)
                return id;
        }
        weatherBanter = true;
    }
    if (!weatherBanter) {
        bool forecast = CWeather::ForecastWeather(0, 3) ||
                        CWeather::ForecastWeather(2, 3) ||
                        CWeather::ForecastWeather(13, 3) ||
                        CWeather::ForecastWeather(6, 3) ||
                        CWeather::ForecastWeather(11, 3) ||
                        CWeather::ForecastWeather(17, 3);
        (void)forecast; // original falls through either way
        if (CWeather::ForecastWeather(9, 3) &&
            CAEAudioUtility::ResolveProbability(0.5f)) {
            id = ChooseDJBanterIndexFromList(station,
                                             gRadioDJBanterWF);
            if (id != -1)
                return id;
        }
    }
    if (static_cast<uint32>(hours - 6) <= 2) {
        if (CAEAudioUtility::ResolveProbability(0.3f)) {
            id = ChooseDJBanterIndexFromList(station,
                                             gRadioDJBanterTM);
            if (id != -1)
                return id;
        }
    } else if (static_cast<uint32>(hours - 18) <= 2) {
        if (CAEAudioUtility::ResolveProbability(0.3f)) {
            id = ChooseDJBanterIndexFromList(station,
                                             gRadioDJBanterTE);
            if (id != -1)
                return id;
        }
    } else if (static_cast<uint32>(hours - 3) >= 0x13) {
        if (CAEAudioUtility::ResolveProbability(0.3f)) {
            id = ChooseDJBanterIndexFromList(station,
                                             gRadioDJBanterTN);
            if (id != -1)
                return id;
        }
    }
    return ChooseDJBanterIndexFromList(station, gRadioDJBanterGN);
}

uint8 CAERadioTrackManager::QueueUpTracksForStation( // 0x47CCC4
    int8 station, int8* index, int8 trackType,
    tRadioSettings* settings) {
    if (static_cast<uint8>(trackType) > 5)
        return 1;
    int8 typeOut = trackType;
    switch (trackType) {
    case 0: { // ident
        if (station == 12)
            return 0;
        int32 id = ChooseIdentIndex(station);
        settings->TrackIDs[*index] = id;
        if (id == -1)
            return 0;
        break;
    }
    case 1: // advert (no station/-1 check, quirk)
        settings->TrackIDs[*index] = ChooseAdvertIndex(station);
        break;
    case 2: { // DJ banter
        if (station == 12)
            return 0;
        int32 id = ChooseDJBanterIndex(station);
        settings->TrackIDs[*index] = id;
        if (id == -1)
            return 0;
        break;
    }
    case 3: { // intro + music + outro
        if (station == 12)
            return 0;
        int8 musicIndex = ChooseMusicTrackIndex(station);
        settings->MusicTrackIndices[*index] = musicIndex;
        settings->TrackIDs[*index] =
            CAEAudioUtility::GetRandomNumberInRange(
                gRadioMusicIntros[station][musicIndex][0],
                gRadioMusicIntros[station][musicIndex][1]);
        settings->TrackTypes[*index] = 3;
        (*index)++;
        settings->MusicTrackIndices[*index] = musicIndex;
        settings->TrackIDs[*index] =
            gRadioMusicTracks[station][musicIndex];
        settings->TrackTypes[*index] = 4;
        (*index)++;
        settings->MusicTrackIndices[*index] = musicIndex;
        settings->TrackIDs[*index] =
            CAEAudioUtility::GetRandomNumberInRange(
                gRadioMusicOutros[station][musicIndex][0],
                gRadioMusicOutros[station][musicIndex][1]);
        typeOut = 5;
        break;
    }
    case 4: { // music + outro (also used for user tracks)
        int8 musicIndex = ChooseMusicTrackIndex(station);
        settings->MusicTrackIndices[*index] = musicIndex;
        settings->TrackIDs[*index] =
            gRadioMusicTracks[station][musicIndex];
        settings->TrackTypes[*index] = 4;
        (*index)++;
        settings->MusicTrackIndices[*index] = musicIndex;
        int32 outro = -1;
        for (int attempt = 0; attempt < 12; ++attempt) {
            outro = CAEAudioUtility::GetRandomNumberInRange(
                gRadioMusicOutros[station][musicIndex][0],
                gRadioMusicOutros[station][musicIndex][1]);
            if (!IsBadTrackID(outro, 6))
                break;
            outro = -1;
        }
        settings->TrackIDs[*index] = outro;
        typeOut = 5;
        break;
    }
    case 5: { // outro only
        if (station == 12)
            return 0;
        int8 musicIndex = ChooseMusicTrackIndex(station);
        settings->MusicTrackIndices[*index] = musicIndex;
        settings->TrackIDs[*index] =
            CAEAudioUtility::GetRandomNumberInRange(
                gRadioMusicOutros[station][musicIndex][0],
                gRadioMusicOutros[station][musicIndex][1]);
        break;
    }
    }
    settings->TrackTypes[*index] = typeOut;
    (*index)++;
    return 1;
}

void CAERadioTrackManager::ChooseTracksForStation( // 0x47E638
    int8 station) {
    ResetSettingsQueue(m_RequestedSettings);
    int8 index = 0;
    if (CAEAudioUtility::ResolveProbability(0.95f)) {
        if (station == 12) {
            QueueUpTracksForStation(12, &index, 4,
                                    &m_RequestedSettings);
            QueueUpTracksForStation(12, &index, 4,
                                    &m_RequestedSettings);
            if (!FrontEndMenuManager[0x80] &&
                CAEAudioUtility::ResolveProbability(0.17f))
                QueueUpTracksForStation(12, &index, 1,
                                        &m_RequestedSettings);
            return;
        }
        if (CAEAudioUtility::ResolveProbability(0.9f)) {
            QueueUpTracksForStation(station, &index, 3,
                                    &m_RequestedSettings);
            return;
        }
        if (CAEAudioUtility::ResolveProbability(0.5f)) {
            if (CAEAudioUtility::ResolveProbability(0.5f)) {
                int32 ident = ChooseIdentIndex(station);
                if (ident != -1) {
                    m_RequestedSettings.TrackIDs[0] = ident;
                    m_RequestedSettings.TrackTypes[0] = 0;
                    index = 1;
                }
            }
            QueueUpTracksForStation(station, &index, 3,
                                    &m_RequestedSettings);
            return;
        }
        // Outro first, then banter/advert.
        int8 musicIndex = ChooseMusicTrackIndex(station);
        m_RequestedSettings.MusicTrackIndices[0] = musicIndex;
        m_RequestedSettings.TrackIDs[0] =
            CAEAudioUtility::GetRandomNumberInRange(
                gRadioMusicOutros[station][musicIndex][0],
                gRadioMusicOutros[station][musicIndex][1]);
        m_RequestedSettings.TrackTypes[0] = 5;
        AddMusicTrackIndexToHistory(station, musicIndex);
        index = 1;
        if (station == 0) {
            QueueUpTracksForStation(0, &index, 2,
                                    &m_RequestedSettings);
            return;
        }
        bool a = CAEAudioUtility::ResolveProbability(0.5f);
        bool b = CAEAudioUtility::ResolveProbability(0.5f);
        if (a) {
            if (b) {
                int32 ident = ChooseIdentIndex(station);
                if (ident != -1) {
                    m_RequestedSettings.TrackIDs[1] = ident;
                    m_RequestedSettings.TrackTypes[1] = 0;
                    index = 2;
                }
            }
            QueueUpTracksForStation(station, &index, 3,
                                    &m_RequestedSettings);
        } else {
            if (b) {
                int32 ident = ChooseIdentIndex(station);
                if (ident != -1) {
                    m_RequestedSettings.TrackIDs[1] = ident;
                    m_RequestedSettings.TrackTypes[1] = 0;
                    index = 2;
                }
            }
            if (!QueueUpTracksForStation(station, &index, 2,
                                         &m_RequestedSettings))
                QueueUpTracksForStation(station, &index, 1,
                                        &m_RequestedSettings);
        }
        return;
    }
    if (station == 0) {
        QueueUpTracksForStation(0, &index, 2, &m_RequestedSettings);
        QueueUpTracksForStation(0, &index, 3, &m_RequestedSettings);
        return;
    }
    if (CAEAudioUtility::ResolveProbability(0.5f) && station != 12) {
        int32 ident = ChooseIdentIndex(station);
        if (ident != -1) {
            m_RequestedSettings.TrackIDs[0] = ident;
            m_RequestedSettings.TrackTypes[0] = 0;
            index = 1;
        }
    }
    if (station == 12) {
        QueueUpTracksForStation(12, &index, 1, &m_RequestedSettings);
        QueueUpTracksForStation(12, &index, 4, &m_RequestedSettings);
    } else {
        if (!QueueUpTracksForStation(station, &index, 2,
                                     &m_RequestedSettings))
            QueueUpTracksForStation(station, &index, 1,
                                    &m_RequestedSettings);
        QueueUpTracksForStation(station, &index, 3,
                                &m_RequestedSettings);
    }
}

// --- station tracking / start / stop -------------------------

uint8 CAERadioTrackManager::TrackRadioStation( // 0x47DEFC
    int8 station, uint8 flag) {
    tRadioStationTracking& tracking =
        m_StationTrackingList[station];
    if (tracking.GameClockDaysWhenStopped >= 0 &&
        GameClockHoursSince(tracking.GameClockDaysWhenStopped,
                            tracking.GameClockHoursWhenStopped) > 5)
        return 0;
    int32 elapsed = static_cast<int32>(
        CTimer::m_snTimeInMilliseconds -
        static_cast<uint32>(tracking.GameTimeWhenStoppedMs));
    if (elapsed < 7000)
        elapsed = 7000;
    if (flag && elapsed < tracking.TrackingPeriodsMs[0] + 1)
        elapsed = tracking.TrackingPeriodsMs[0] + 1;
    ResetSettingsQueue(m_RequestedSettings);
    int8 index = 0;
    int32 p0 = tracking.TrackingPeriodsMs[0];
    int32 p1 = tracking.TrackingPeriodsMs[1];
    int32 p2 = tracking.TrackingPeriodsMs[2];
    if (elapsed <= p0 || elapsed <= p0 + p1 ||
        elapsed <= p0 + p1 + p2) {
        int slot = elapsed <= p0 ? 0 : (elapsed <= p0 + p1 ? 1 : 2);
        m_RequestedSettings.PlayTime =
            slot == 0 ? tracking.OldPlayTimeMs + elapsed
                      : elapsed - (slot == 1 ? p0 : p0 + p1);
        int8 oldType = tracking.OldTrackTypes[slot];
        if (static_cast<uint8>(oldType) > 7)
            oldType = 0;
        auto copyOld = [&](int from, int count) {
            for (int i = 0; i < count; ++i) {
                m_RequestedSettings.TrackIDs[index] =
                    tracking.OldTrackIDs[from + i];
                m_RequestedSettings.TrackTypes[index] =
                    tracking.OldTrackTypes[from + i];
                index++;
            }
        };
        switch (oldType) {
        case 0:
        case 1:
        case 2:
            copyOld(slot, 1);
            QueueUpTracksForStation(station == 12 ? 12 : station,
                                    &index, station == 12 ? 4 : 3,
                                    &m_RequestedSettings);
            break;
        case 3:
            copyOld(slot, 3);
            break;
        case 4:
            copyOld(slot, 2);
            break;
        case 5:
            copyOld(slot, 1);
            if (station == 0) {
                QueueUpTracksForStation(0, &index, 2,
                                        &m_RequestedSettings);
            } else {
                bool a = CAEAudioUtility::ResolveProbability(0.5f);
                bool b = CAEAudioUtility::ResolveProbability(0.5f);
                if (station == 12) {
                    QueueUpTracksForStation(12, &index, 1,
                                            &m_RequestedSettings);
                } else if (a) {
                    if (b) {
                        int32 ident = ChooseIdentIndex(station);
                        if (ident != -1) {
                            m_RequestedSettings.TrackIDs[index] =
                                ident;
                            m_RequestedSettings.TrackTypes[index] = 0;
                            index++;
                        }
                    }
                    QueueUpTracksForStation(station, &index, 3,
                                            &m_RequestedSettings);
                } else {
                    if (b) {
                        int32 ident = ChooseIdentIndex(station);
                        if (ident != -1) {
                            m_RequestedSettings.TrackIDs[index] =
                                ident;
                            m_RequestedSettings.TrackTypes[index] = 0;
                            index++;
                        }
                    }
                    if (!QueueUpTracksForStation(
                            station, &index, 2, &m_RequestedSettings))
                        QueueUpTracksForStation(
                            station, &index, 1, &m_RequestedSettings);
                }
            }
            break;
        case 6:
            return 0;
        case 7:
            copyOld(slot, 2);
            if (m_RequestedSettings.TrackIDs[1] != -1)
                return 1;
            index = 1;
            // Quirk: station 12 hardcoded (TERAMATI).
            QueueUpTracksForStation(12, &index, 4,
                                    &m_RequestedSettings);
            break;
        }
        return 1;
    }
    if (elapsed <= p2 + 7000) {
        if (station == 12) {
            QueueUpTracksForStation(12, &index, 4,
                                    &m_RequestedSettings);
            QueueUpTracksForStation(12, &index, 4,
                                    &m_RequestedSettings);
        } else {
            QueueUpTracksForStation(station, &index, 3,
                                    &m_RequestedSettings);
        }
        int32 playTime = elapsed - p2;
        m_RequestedSettings.PlayTime = playTime < 5000 ? playTime : 5000;
        return 1;
    }
    if (elapsed <= p2 + 154744) {
        QueueUpTracksForStation(station, &index, 4,
                                &m_RequestedSettings);
        m_RequestedSettings.PlayTime = elapsed - p2 - 5000;
        return 1;
    }
    if (elapsed > p2 + 160000)
        return 0;
    // Long absence: same shape as ChooseTracksForStation.
    if (station == 12) {
        QueueUpTracksForStation(12, &index, 4, &m_RequestedSettings);
        QueueUpTracksForStation(12, &index, 4, &m_RequestedSettings);
        if (!FrontEndMenuManager[0x80] &&
            CAEAudioUtility::ResolveProbability(0.17f))
            QueueUpTracksForStation(12, &index, 1,
                                    &m_RequestedSettings);
    } else {
        int8 musicIndex = ChooseMusicTrackIndex(station);
        m_RequestedSettings.MusicTrackIndices[0] = musicIndex;
        m_RequestedSettings.TrackIDs[0] =
            CAEAudioUtility::GetRandomNumberInRange(
                gRadioMusicOutros[station][musicIndex][0],
                gRadioMusicOutros[station][musicIndex][1]);
        m_RequestedSettings.TrackTypes[0] = 5;
        AddMusicTrackIndexToHistory(station, musicIndex);
        index = 1;
        if (station == 0) {
            QueueUpTracksForStation(0, &index, 2,
                                    &m_RequestedSettings);
        } else {
            bool a = CAEAudioUtility::ResolveProbability(0.5f);
            bool b = CAEAudioUtility::ResolveProbability(0.5f);
            if (a) {
                if (b) {
                    int32 ident = ChooseIdentIndex(station);
                    if (ident != -1) {
                        m_RequestedSettings.TrackIDs[1] = ident;
                        m_RequestedSettings.TrackTypes[1] = 0;
                        index = 2;
                    }
                }
                QueueUpTracksForStation(station, &index, 3,
                                        &m_RequestedSettings);
            } else {
                if (b) {
                    int32 ident = ChooseIdentIndex(station);
                    if (ident != -1) {
                        m_RequestedSettings.TrackIDs[1] = ident;
                        m_RequestedSettings.TrackTypes[1] = 0;
                        index = 2;
                    }
                }
                if (!QueueUpTracksForStation(station, &index, 2,
                                             &m_RequestedSettings))
                    QueueUpTracksForStation(station, &index, 1,
                                            &m_RequestedSettings);
            }
        }
    }
    m_RequestedSettings.PlayTime = elapsed - p2 - 154744;
    return 1;
}

void CAERadioTrackManager::CheckForTrackConcatenation() { // 0x47D524
    tRadioSettings& s = m_ActiveSettings;
    int32 activeID = AEAudioHardware.GetActiveTrackID();
    if (activeID != s.TrackIDs[1] || s.TrackIDs[1] < 0)
        return;
    int32 oldID2 = s.TrackIDs[2];
    s.PreviousTrackID = s.TrackIDs[0];
    s.PreviousTrackType = s.TrackTypes[0];
    s.PreviousMusicTrackIndex = s.MusicTrackIndices[0];
    s.TrackIDs[0] = activeID;
    s.TrackIDs[1] = s.TrackIDs[2];
    s.TrackIDs[2] = s.TrackIDs[3];
    s.TrackIDs[3] = s.TrackIDs[4];
    s.TrackIDs[4] = -1;
    s.TrackTypes[0] = s.TrackTypes[1];
    s.TrackTypes[1] = s.TrackTypes[2];
    s.TrackTypes[2] = s.TrackTypes[3];
    s.TrackTypes[3] = s.TrackTypes[4];
    s.TrackTypes[4] = 6;
    s.MusicTrackIndices[0] = s.MusicTrackIndices[1];
    s.MusicTrackIndices[1] = s.MusicTrackIndices[2];
    s.MusicTrackIndices[2] = s.MusicTrackIndices[3];
    s.MusicTrackIndices[3] = s.MusicTrackIndices[4];
    s.MusicTrackIndices[4] = -1;
    int8 station = s.StationID;
    if (oldID2 != -1) {
        // Queue already has a next track; just re-arm playback.
    } else if (station == 12) {
        int8 index = 1;
        if (!FrontEndMenuManager[0x80] &&
            CAEAudioUtility::ResolveProbability(0.17f))
            QueueUpTracksForStation(12, &index, 1, &s);
        QueueUpTracksForStation(12, &index, 4, &s);
        QueueUpTracksForStation(12, &index, 4, &s);
    } else if (s.TrackTypes[0] >= 3 && s.TrackTypes[0] <= 5) {
        int8 index = 1;
        if (station == 0) {
            QueueUpTracksForStation(0, &index, 2, &s);
        } else if (m_nTracksSinceLastAdvertOrDJList[station] <= 1 &&
                   CAEAudioUtility::ResolveProbability(0.5f)) {
            if (CAEAudioUtility::ResolveProbability(0.5f)) {
                int32 ident = ChooseIdentIndex(station);
                if (ident != -1) {
                    s.TrackIDs[1] = ident;
                    s.TrackTypes[1] = 0;
                    index = 2;
                }
            }
            QueueUpTracksForStation(station, &index, 3, &s);
        } else {
            bool b = CAEAudioUtility::ResolveProbability(0.5f);
            if (b) {
                int32 ident = ChooseIdentIndex(station);
                if (ident != -1) {
                    s.TrackIDs[1] = ident;
                    s.TrackTypes[1] = 0;
                    index = 2;
                }
            }
            if (!QueueUpTracksForStation(station, &index, 2, &s))
                QueueUpTracksForStation(station, &index, 1, &s);
        }
    } else {
        int8 index = 1;
        QueueUpTracksForStation(station, &index, 3, &s);
    }
    AEAudioHardware.PlayTrack(
        static_cast<uint32>(s.TrackIDs[0]), s.TrackIDs[1], 0,
        s.TrackFlags, s.TrackTypes[0] == 7, s.TrackTypes[1] == 7);
}

void CAERadioTrackManager::StartRadio( // 0x47DC90
    int8 station, int8 bassSetting, float bassFactor, uint8 flag) {
    int8 clamped = station < 13 ? station : int8(13);
    if (Paused()) {
        m_bPlayRadioDuringPause = 1;
        if (IsRadioOn() &&
            m_ActiveSettings.StationID ==
                static_cast<uint8>(clamped)) {
            m_StationTrackingList[station].GameTimeWhenStartedMs =
                static_cast<int32>(
                    CTimer::m_snTimeInMillisecondsPauseMode);
            return;
        }
    }
    if (station > 12) {
        SetupOffSettings(m_RequestedSettings, bassSetting, bassFactor);
    } else {
        if (AudioEngine.IsAmbienceTrackActive()) {
            if (Paused())
                AudioEngine.StopAmbienceTrack(0);
            else if (AudioEngine.DoesAmbienceTrackOverrideRadio()) {
                AudioEngine.ReportFrontendAudioEvent(0x23, 0.0f, 1.0f);
                return;
            }
        }
        m_RequestedSettings.StationID = station;
        m_RequestedSettings.BassSetting = bassSetting;
        m_RequestedSettings.BassFactor = bassFactor;
        if (!(m_StationTrackingList[station]
                      .GameTimeWhenStoppedMs >= 0 &&
              TrackRadioStation(station, flag))) {
            ChooseTracksForStation(m_RequestedSettings.StationID);
            m_RequestedSettings.PlayTime =
                CAEAudioUtility::GetRandomNumberInRange(0, 300000);
        }
    }
    m_bStationChangePending = 1;
    if (static_cast<uint32>(m_nRadioStatus) <= 2)
        m_nRadioStatus = 3;
    m_StationTrackingList[m_RequestedSettings.StationID]
        .GameTimeWhenStartedMs = -1;
}

void CAERadioTrackManager::StartRadio( // 0x47EA28
    tVehicleAudioSettings* settings) {
    if (settings->RadioType == 0) {
        bool autoRetune =
            m_bUseRadioAutoRetune && m_nLastVehicleStationID >= 0 &&
            m_nLastVehicleStationID != settings->RadioStation &&
            m_nLastVehicleStationID != 0 &&
            m_nLastVehicleStationID != 13 &&
            CTimer::m_snTimeInMilliseconds <=
                m_nLastVehicleExitTimeMs + 60000 &&
            m_nLastVehicleExitGameClockDays >= 0 &&
            GameClockHoursSince(m_nLastVehicleExitGameClockDays,
                                m_nLastVehicleExitGameClockHours) <= 5;
        if (autoRetune) {
            AudioEngine.ReportFrontendAudioEvent(0x22, 0.0f, 1.0f);
            StartRadio(static_cast<int8>(m_nLastVehicleStationID),
                       settings->BassSetting, settings->BassFactor, 0);
        } else {
            StartRadio(settings->RadioStation, settings->BassSetting,
                       settings->BassFactor, 0);
        }
    } else if (settings->RadioType == 3) {
        StartRadio(0, settings->BassSetting, settings->BassFactor, 0);
    }
}

void CAERadioTrackManager::StopRadio( // 0x47EB78
    tVehicleAudioSettings* settings, uint8 flag) {
    if (static_cast<uint32>(m_nRadioStatus) <= 2) {
        if (flag || !Paused())
            m_nRadioStatus = 3;
        int8 station = m_ActiveSettings.StationID;
        tRadioStationTracking& tracking =
            m_StationTrackingList[station];
        tracking.TrackingPeriodsMs[0] = 0;
        tracking.TrackingPeriodsMs[1] = 0;
        tracking.TrackingPeriodsMs[2] = 0;
        tracking.OldPlayTimeMs = -1;
        tracking.OldTrackIDs[0] = -1;
        tracking.OldTrackIDs[1] = -1;
        tracking.OldTrackIDs[2] = -1;
        tracking.OldTrackTypes[0] = 6;
        tracking.OldTrackTypes[1] = 6;
        tracking.OldTrackTypes[2] = 6;
        tracking.GameTimeWhenStoppedMs =
            static_cast<int32>(CTimer::m_snTimeInMilliseconds);
        tracking.GameClockDaysWhenStopped =
            static_cast<int8>(CClock::ms_nGameClockDays);
        tracking.GameClockHoursWhenStopped =
            static_cast<int8>(CClock::ms_nGameClockHours);
        if (tracking.GameTimeWhenStartedMs >= 0 && station != 0 &&
            station != 13)
            m_nStationListenTimes[station] +=
                static_cast<int32>(
                    CTimer::m_snTimeInMillisecondsPauseMode) -
                tracking.GameTimeWhenStartedMs;
        if (station == 13) {
            tracking.TrackingPeriodsMs[1] = 0;
        } else {
            tracking.TrackingPeriodsMs[0] =
                m_ActiveSettings.TrackLengthMs - 100 -
                m_ActiveSettings.PlayTime;
            int8 playingType = m_ActiveSettings.PlayingTrackType;
            if (playingType == 0 || playingType == 1 ||
                playingType == 2 || playingType == 5) {
                tracking.OldTrackIDs[0] =
                    m_ActiveSettings.PlayingTrackID;
                tracking.OldTrackTypes[0] = playingType;
            } else if (playingType == 4 || playingType == 7) {
                tracking.TrackingPeriodsMs[1] = 5000;
                if (m_ActiveSettings.TrackIDs[0] ==
                    m_ActiveSettings.PlayingTrackID) {
                    tracking.OldTrackIDs[0] =
                        m_ActiveSettings.TrackIDs[0];
                    tracking.OldTrackTypes[0] =
                        m_ActiveSettings.TrackTypes[0];
                    tracking.OldTrackIDs[1] =
                        m_ActiveSettings.TrackIDs[1];
                    tracking.OldTrackTypes[1] =
                        m_ActiveSettings.TrackTypes[1];
                } else {
                    tracking.OldTrackIDs[0] =
                        m_ActiveSettings.PlayingTrackID;
                    tracking.OldTrackTypes[0] = playingType;
                    tracking.OldTrackIDs[1] =
                        m_ActiveSettings.TrackIDs[0];
                    tracking.OldTrackTypes[1] =
                        m_ActiveSettings.TrackTypes[0];
                }
            } else if (playingType == 3) {
                tracking.TrackingPeriodsMs[1] =
                    station == 11
                        ? gnTalkRadioShowLengthsMs
                              [m_ActiveSettings
                                   .PlayingTrackMusicTrackIndex]
                        : 150000;
                tracking.TrackingPeriodsMs[2] = 5000;
                if (m_ActiveSettings.TrackIDs[0] ==
                    m_ActiveSettings.PlayingTrackID) {
                    for (int i = 0; i < 3; ++i) {
                        tracking.OldTrackIDs[i] =
                            m_ActiveSettings.TrackIDs[i];
                        tracking.OldTrackTypes[i] =
                            m_ActiveSettings.TrackTypes[i];
                    }
                } else {
                    tracking.OldTrackIDs[0] =
                        m_ActiveSettings.PlayingTrackID;
                    tracking.OldTrackTypes[0] = playingType;
                    tracking.OldTrackIDs[1] =
                        m_ActiveSettings.TrackIDs[0];
                    tracking.OldTrackTypes[1] =
                        m_ActiveSettings.TrackTypes[0];
                    tracking.OldTrackIDs[2] =
                        m_ActiveSettings.TrackIDs[1];
                    tracking.OldTrackTypes[2] =
                        m_ActiveSettings.TrackTypes[1];
                }
            }
        }
    }
    m_bStationChangePending = 0;
    m_bPlayRadioDuringPause = 0;
    if (Paused() && !flag) {
        m_nRetuneStationID = -1;
        m_nRetuneTimeMs = 0;
    }
    if (settings) {
        m_nRetunesPending = 0;
        m_nPreviousRetunesPending = 0;
        m_bDisplayNewStationName = 0;
        m_nScriptRetuneStationID = -1;
        m_bRetuneStartedThisFrame = 0;
        AudioEngine.ReportFrontendAudioEvent(0x23, 0.0f, 1.0f);
        if (static_cast<uint8>(m_ActiveSettings.StationID) == 0xFF)
            m_ActiveSettings.StationID = 13;
        settings->RadioStation = m_ActiveSettings.StationID;
        settings->BassSetting = m_ActiveSettings.BassSetting;
        if (IsRadioOn()) {
            m_nLastVehicleExitTimeMs =
                CTimer::m_snTimeInMilliseconds;
            m_nLastVehicleExitGameClockDays =
                static_cast<int8>(CClock::ms_nGameClockDays);
            m_nLastVehicleExitGameClockHours =
                static_cast<int8>(CClock::ms_nGameClockHours);
            m_nLastVehicleStationID = m_ActiveSettings.StationID;
            if (m_ActiveSettings.StationID == 0)
                m_nLastVehicleStationID =
                    CAEAudioUtility::GetRandomNumberInRange(1, 13);
        } else if (m_ActiveSettings.StationID == 0) {
            m_nLastVehicleStationID =
                CAEAudioUtility::GetRandomNumberInRange(1, 13);
        }
    } else if (flag) {
        m_nRetunesPending = 0;
        m_nPreviousRetunesPending = 0;
        m_bRetuneStartedThisFrame = 0;
    }
}

// --- retune checks -------------------------------------------

void CAERadioTrackManager::CheckForStationRetuneDuringPause() { // 0x47B990
    if (m_ActiveSettings.StationID == 0 && IsRadioOn())
        return;
    if (m_nRetuneStationID == 13) {
        AudioEngine.ReportFrontendAudioEvent(0x26, 0.0f, 1.0f);
        AudioEngine.ReportFrontendAudioEvent(0x23, 0.0f, 1.0f);
        if (Paused()) {
            m_bPlayRadioDuringPause = 1;
            if (IsRadioOn() && m_ActiveSettings.StationID == 13) {
                m_StationTrackingList[13].GameTimeWhenStoppedMs =
                    static_cast<int32>(
                        CTimer::m_snTimeInMillisecondsPauseMode);
                m_nRetuneStationID = -1;
                return;
            }
        }
        SetupOffSettings(m_RequestedSettings,
                         m_ActiveSettings.BassSetting,
                         m_ActiveSettings.BassFactor);
        m_bStationChangePending = 1;
        if (static_cast<uint32>(m_nRadioStatus) <= 2)
            m_nRadioStatus = 3;
        m_StationTrackingList[13].GameTimeWhenStoppedMs = -1;
        m_nRetuneStationID = -1;
        return;
    }
    if (m_nRetuneStationID < 0)
        return;
    if (m_ActiveSettings.StationID == 13) {
        AudioEngine.ReportFrontendAudioEvent(0x25, 0.0f, 1.0f);
        m_ActiveSettings.StationID = -1;
    } else {
        AudioEngine.StopRadio(nullptr, 1);
    }
    AudioEngine.ReportFrontendAudioEvent(0x22, 0.0f, 1.0f);
    if (CTimer::m_snTimeInMillisecondsPauseMode >
        m_nRetuneTimeMs + 700) {
        StartRadio(static_cast<int8>(m_nRetuneStationID),
                   m_ActiveSettings.BassSetting,
                   m_ActiveSettings.BassFactor, 0);
        m_nRetuneStationID = -1;
    }
}

void CAERadioTrackManager::CheckForStationRetune() { // 0x47C960
    if (m_ActiveSettings.StationID == 0)
        return;
    m_bRetuneStartedThisFrame = 0;
    bool inputActive = m_nRadioStatus < 3 ||
                       m_bStationChangePending ||
                       m_nRetunesPending != 0 ||
                       m_nPreviousRetunesPending != 0 ||
                       m_ActiveSettings.StationID == 13;
    if (!inputActive)
        return;
    if (AudioEngine.GetCutsceneTrackStatus() == 0) {
        tVehicleAudioSettings* settings =
            CAEVehicleAudioEntity::
                StaticGetPlayerVehicleAudioSettingsForRadio();
        if (settings &&
            static_cast<uint8>(settings->RadioType) <= 3 &&
            settings->RadioType != 1 && settings->RadioType == 0) {
            if (m_nScriptRetuneStationID >= 0) {
                m_nPreviousRetunesPending = m_nRetunesPending;
                m_nRetunesPending = m_nScriptRetuneStationID -
                                    m_RequestedSettings.StationID;
                m_nScriptRetuneStationID = -1;
                m_bDisplayNewStationName = 1;
                m_nLastRetuneTimeMs =
                    CTimer::m_snTimeInMilliseconds;
                m_bRetuneStartedThisFrame = 1;
            } else if (CPad::GetPad(0)->NextStationJustUp()) {
                CWidgetHelpText::ConditionSatisfied(0x40);
                m_nPreviousRetunesPending = m_nRetunesPending;
                m_nRetunesPending++;
                m_bDisplayNewStationName = 1;
                m_nLastRetuneTimeMs =
                    CTimer::m_snTimeInMilliseconds;
                m_bRetuneStartedThisFrame = 1;
            } else if (CPad::GetPad(0)->LastStationJustUp()) {
                CWidgetHelpText::ConditionSatisfied(0x40);
                m_nPreviousRetunesPending = m_nRetunesPending;
                m_nRetunesPending--;
                m_bDisplayNewStationName = 1;
                m_nLastRetuneTimeMs =
                    CTimer::m_snTimeInMilliseconds;
                m_bRetuneStartedThisFrame = 1;
            }
        }
    }
    if (m_nRetunesPending == 0 && m_nPreviousRetunesPending == 0)
        return;
    int station = static_cast<uint8>(m_RequestedSettings.StationID) +
                  m_nRetunesPending;
    if (static_cast<int8>(station) <= 0)
        station = static_cast<int8>(station) + 13;
    else if (static_cast<int8>(station) > 13)
        station = static_cast<int8>(station) - 13;
    if (static_cast<uint8>(station) == 12)
        station += m_nRetunesPending >= 1 ? 1 : -1; // skip MP3
    if (static_cast<uint8>(station) == 13) {
        StopRadio(nullptr, 0);
        AudioEngine.ReportFrontendAudioEvent(0x26, 0.0f, 1.0f);
        AudioEngine.ReportFrontendAudioEvent(0x23, 0.0f, 1.0f);
        StartRadio(13, m_ActiveSettings.BassSetting,
                   m_ActiveSettings.BassFactor, 0);
        m_nRetunesPending = 0;
        m_nPreviousRetunesPending = 0;
        return;
    }
    if (m_ActiveSettings.StationID == 13) {
        AudioEngine.ReportFrontendAudioEvent(0x25, 0.0f, 1.0f);
        m_ActiveSettings.StationID = -1;
    } else {
        StopRadio(nullptr, 0);
    }
    AudioEngine.ReportFrontendAudioEvent(0x22, 0.0f, 1.0f);
    float cameraSpeed = *reinterpret_cast<float*>(TheCamera + 0x128);
    uint32 delay = cameraSpeed > 0.9f ? 4000 : 2000;
    if (CTimer::m_snTimeInMilliseconds > m_nLastRetuneTimeMs + 1500 &&
        CTimer::m_snTimeInMilliseconds >
            m_nLastPlayStartTimeMs + delay) {
        StartRadio(static_cast<int8>(station),
                   m_ActiveSettings.BassSetting,
                   m_ActiveSettings.BassFactor, 0);
        m_nRetunesPending = 0;
        m_nPreviousRetunesPending = 0;
    }
}

// --- mission stats -------------------------------------------

namespace {

void CheckMissionStat(uint16 stat, int8& flag, int8 index) {
    if (CStats::GetStatValue(stat) > static_cast<float>(flag)) {
        int32 value =
            static_cast<int32>(CStats::GetStatValue(stat));
        flag = static_cast<int8>(value);
        if (value == 1) {
            CAERadioTrackManager::m_nStatsLastHitTimeOutHours = 168;
            CAERadioTrackManager::m_nSpecialDJBanterPending = 2;
            CAERadioTrackManager::m_nStatsLastHitGameClockDays =
                static_cast<int8>(CClock::ms_nGameClockDays);
            CAERadioTrackManager::m_nStatsLastHitGameClockHours =
                static_cast<int8>(CClock::ms_nGameClockHours);
            CAERadioTrackManager::m_nSpecialDJBanterIndex = index;
        }
    }
}

} // namespace

void CAERadioTrackManager::CheckForMissionStatsChanges() { // 0x47BBB0
    if (m_nSpecialDJBanterPending != 3) {
        int elapsed = GameClockHoursSince(
            m_nStatsLastHitGameClockDays,
            m_nStatsLastHitGameClockHours);
        if (elapsed >= m_nStatsLastHitTimeOutHours)
            m_nSpecialDJBanterPending = 3;
    }
    if (CStats::GetStatValue(0xB5) >
        static_cast<float>(m_nStatsCitiesPassed)) {
        int32 value =
            static_cast<int32>(CStats::GetStatValue(0xB5));
        m_nStatsCitiesPassed = static_cast<int8>(value);
        if (static_cast<uint32>(value - 1) <= 1) {
            m_nStatsLastHitTimeOutHours = 24;
            m_nStatsLastHitGameClockDays =
                static_cast<int8>(CClock::ms_nGameClockDays);
            m_nStatsLastHitGameClockHours =
                static_cast<int8>(CClock::ms_nGameClockHours);
            m_nSpecialDJBanterPending = 1;
            m_nSpecialDJBanterIndex = static_cast<int8>(value - 1);
        }
    }
    CheckMissionStat(0x147, m_nStatsPassedCasino3, 0);
    CheckMissionStat(0x148, m_nStatsPassedCasino6, 1);
    CheckMissionStat(0x149, m_nStatsPassedCasino10, 2);
    CheckMissionStat(0x13E, m_nStatsPassedCat1, 3);
    CheckMissionStat(0x140, m_nStatsPassedDesert1, 4);
    CheckMissionStat(0x14A, m_nStatsPassedDesert3, 5);
    CheckMissionStat(0x14B, m_nStatsPassedDesert5, 6);
    CheckMissionStat(0x14C, m_nStatsPassedDesert8, 7);
    CheckMissionStat(0x14D, m_nStatsPassedDesert10, 8);
    CheckMissionStat(0x137, m_nStatsPassedFarlie3, 9);
    CheckMissionStat(0x143, m_nStatsPassedLAFin2, 10);
    CheckMissionStat(0x134, m_nStatsPassedMansion2, 11);
    CheckMissionStat(0x136, m_nStatsPassedRyder2, 12);
    CheckMissionStat(0x14F, m_nStatsPassedRiot1, 13);
    CheckMissionStat(0x150, m_nStatsPassedSCrash1, 14);
    CheckMissionStat(0x151, m_nStatsPassedStrap4, 15);
    CheckMissionStat(0x12E, m_nStatsPassedSweet2, 16);
    CheckMissionStat(0x152, m_nStatsPassedTruth2, 17);
    CheckMissionStat(0x153, m_nStatsPassedVCrash2, 18);
    CheckMissionStat(0x154, m_nStatsStartedBadlands, 19);
    CheckMissionStat(0x155, m_nStatsStartedCat2, 20);
    CheckMissionStat(0x156, m_nStatsStartedCrash1, 21);
}

// --- reset / initialise --------------------------------------

namespace {

// Shared body of Reset/Initialise (inlined in both originals).
void ResetCommon(CAERadioTrackManager& m) {
    m.m_bStationChangePending = 0;
    m.m_bDisplayNewStationName = 0;
    int32* listenTimes =
        CStats::GetFullFavoriteRadioStationList();
    for (int i = 0; i < 14; ++i)
        m.m_nStationListenTimes[i] = listenTimes[i];
    for (int station = 0; station < 14; ++station) {
        for (int i = 0; i < 20; ++i)
            CAERadioTrackManager::m_nMusicTrackIndexHistory[station][i] =
                -1;
        for (int i = 0; i < 8; ++i)
            CAERadioTrackManager::m_nIdentIndexHistory[station][i] = -1;
        for (int i = 0; i < 40; ++i)
            CAERadioTrackManager::m_nAdvertIndexHistory[station][i] =
                -1;
        for (int i = 0; i < 15; ++i)
            CAERadioTrackManager::m_nDJBanterIndexHistory[station][i] =
                -1;
        m.m_nTracksSinceLastAdvertOrDJList[station] = 0;
        tRadioStationTracking& tracking =
            m.m_StationTrackingList[station];
        tracking.TrackingPeriodsMs[0] = 0;
        tracking.TrackingPeriodsMs[1] = 0;
        tracking.TrackingPeriodsMs[2] = 0;
        tracking.GameTimeWhenStartedMs = -1;
        tracking.GameTimeWhenStoppedMs = 0;
        tracking.OldPlayTimeMs = 0;
        tracking.OldTrackIDs[0] = 0; // quirk: not -1
        tracking.OldTrackIDs[1] = -1;
        tracking.OldTrackIDs[2] = -1;
        tracking.OldTrackTypes[0] = 6;
        tracking.OldTrackTypes[1] = 6;
        tracking.OldTrackTypes[2] = 6;
        tracking.GameClockDaysWhenStopped = -1;
        tracking.GameClockHoursWhenStopped = -1;
    }
    tRadioSettings& s = m.m_RequestedSettings;
    ResetSettingsQueue(s);
    s.PlayingTrackType = 6;
    s.PreviousTrackType = 6;
    s.PlayingTrackID = -1;
    s.PreviousTrackID = -1;
    s.PlayTime = 0;
    s.TrackLengthMs = 0;
    s.TrackFlags = 2;
    s.StationID = static_cast<int8>(
        CAEAudioUtility::GetRandomNumberInRange(1, 13));
    s.BassSetting = 0;
    // Quirk: BassFactor is not reset (TERAMATI).
    s.PlayingTrackMusicTrackIndex = -1;
    s.PreviousMusicTrackIndex = -1;
    m.m_ActiveSettings = s;
    m.m_nRetunesPending = 0;
    m.m_nPreviousRetunesPending = 0;
    m.m_nLastRetuneTimeMs = 0;
    m.m_nStationNameDisplayEndTimeMs = 0;
    m.m_nLastVehicleExitTimeMs = 0;
    m.m_nRetuneTimeMs = 0;
    m.m_nLastPlayStartTimeMs = 0;
    m.m_bReadyToRetune = 0;
    m.m_bPlayRadioDuringPause = 0;
    m.m_bPausedLastFrame = 0;
    m.m_bRetuneStartedThisFrame = 0;
    m.m_nLastVehicleExitGameClockDays = -1;
    m.m_nLastVehicleExitGameClockHours = -1;
    m.m_nLastVehicleStationID = -1;
    m.m_nRetuneStationID = -1;
    m.m_nScriptRetuneStationID = -1;
    m.m_bUseBassEnhance = 1;
    CAERadioTrackManager::m_nSpecialDJBanterPending = 3;
    CAERadioTrackManager::m_nSpecialDJBanterIndex = -1;
    m.m_fDialogueRadioDuckingVolume = 0.0f;
    m.m_fDialogueRadioDuckingReleaseStep = 0.0f;
}

} // namespace

void CAERadioTrackManager::Reset() { // 0x47D808
    ResetCommon(*this);
    ResetStatistics();
    // MobileSettings::settings + 0x218 (field name BELUM
    // TERBUKTI; auto-retune toggle by use, INFERENSI).
    m_bUseRadioAutoRetune =
        static_cast<uint8>(MobileSettingsSettings[0x218 / 4]);
}

uint8 CAERadioTrackManager::Initialise(int hardwareClientHandle) { // 0x558BCC
    ResetCommon(*this);
    ResetStatistics();
    m_nHardwareClientHandle = hardwareClientHandle;
    m_nRadioStatus = 7;
    m_bUseRadioAutoRetune = 1;
    m_numInvalidTracks = 0;
    return 1;
}

// --- service -------------------------------------------------

void CAERadioTrackManager::Service(int playTime) { // 0x47B340
    tRadioSettings& s = m_ActiveSettings;
    s.PlayTime = playTime;
    s.TrackLengthMs =
        static_cast<int32>(AEAudioHardware.GetTrackLengthMs());
    s.PlayingTrackID = AEAudioHardware.GetPlayingTrackID();
    if (Paused()) {
        CheckForStationRetuneDuringPause();
    } else {
        CheckForMissionStatsChanges();
        CheckForStationRetune();
    }
    if (m_bStationChangePending && m_nRadioStatus == 7) {
        if (m_RequestedSettings.StationID == 13) {
            s = m_RequestedSettings;
            if (IsVehicleRadioActive())
                m_bDisplayNewStationName = 1;
            m_bStationChangePending = 0;
        } else if (!AudioEngine.IsAmbienceTrackActive()) {
            s = m_RequestedSettings;
            m_nRadioStatus = 0;
            if (IsVehicleRadioActive())
                m_bDisplayNewStationName = 1;
            m_bStationChangePending = 0;
        }
    }
    switch (m_nRadioStatus) {
    case 0:
        if (s.PlayTime < 0)
            s.PlayTime = 0;
        AEAudioHardware.SetBassSetting(
            m_bUseBassEnhance ? s.BassSetting : int8(0),
            s.BassFactor);
        AEAudioHardware.PlayTrack(
            static_cast<uint32>(s.TrackIDs[0]), s.TrackIDs[1],
            static_cast<uint32>(s.PlayTime), s.TrackFlags,
            s.TrackTypes[0] == 7, s.TrackTypes[1] == 7);
        m_nRadioStatus = 1;
        break;
    case 1:
        if (s.PlayTime == -8) {
            if (s.PlayingTrackID == s.TrackIDs[1] ||
                (s.TrackIDs[1] == -1 &&
                 s.PlayingTrackID == s.TrackIDs[0])) {
                s.TrackIDs[0] = ChooseAdvertIndex(s.StationID);
                s.TrackTypes[0] = 1;
                int8 index = 1;
                QueueUpTracksForStation(s.StationID, &index, 4, &s);
                m_nRadioStatus = 0;
            }
        } else if (s.PlayTime == -2) {
            AudioEngine.ReportFrontendAudioEvent(0x23, 0.0f, 1.0f);
            StartTrackPlayback();
            m_nLastPlayStartTimeMs = CTimer::m_snTimeInMilliseconds;
            m_StationTrackingList[s.StationID]
                .GameTimeWhenStartedMs = static_cast<int32>(
                CTimer::m_snTimeInMillisecondsPauseMode);
            m_nRadioStatus = 2;
        }
        break;
    case 2: {
        if (s.PlayTime == -6) {
            int8 index = 1;
            if (AEAudioHardware.GetActiveTrackID() == s.TrackIDs[0] &&
                s.TrackIDs[1] != -1) {
                s.TrackIDs[0] = s.TrackIDs[1];
                s.TrackTypes[0] = s.TrackTypes[1];
                s.MusicTrackIndices[0] = s.MusicTrackIndices[1];
                QueueUpTracksForStation(s.StationID, &index, 4, &s);
            } else {
                // Quirk: queued twice (TERAMATI).
                QueueUpTracksForStation(s.StationID, &index, 4, &s);
                QueueUpTracksForStation(s.StationID, &index, 4, &s);
            }
            m_nRadioStatus = 0;
        }
        auto addHistory = [&](int8 type, int32 id, int8 musicIndex) {
            switch (type) {
            case 0: AddIdentIndexToHistory(s.StationID, id); break;
            case 1: AddAdvertIndexToHistory(s.StationID, id); break;
            case 2: AddDJBanterIndexToHistory(s.StationID, id); break;
            case 3:
            case 4:
            case 5:
            case 7:
                AddMusicTrackIndexToHistory(s.StationID, musicIndex);
                break;
            default: break;
            }
        };
        if (s.TrackIDs[0] == s.PlayingTrackID) {
            addHistory(s.TrackTypes[0], s.TrackIDs[0],
                       s.MusicTrackIndices[0]);
            s.PlayingTrackType = s.TrackTypes[0];
            s.PlayingTrackMusicTrackIndex = s.MusicTrackIndices[0];
        } else if (s.PreviousTrackID == s.PlayingTrackID) {
            addHistory(s.PreviousTrackType, s.PreviousTrackID,
                       s.PreviousMusicTrackIndex);
            s.PlayingTrackType = s.PreviousTrackType;
            s.PlayingTrackMusicTrackIndex =
                s.PreviousMusicTrackIndex;
        }
        CheckForPause();
        UpdateRadioVolumes();
        CheckForTrackConcatenation();
        AudioEngine.ReportFrontendAudioEvent(0x23, 0.0f, 1.0f);
        break;
    }
    case 3:
    case 5:
        AEAudioHardware.StopTrack();
        m_nRadioStatus = 6;
        break;
    case 4:
        m_nRadioStatus = 5;
        break;
    case 6:
        if (s.PlayTime == -8 || s.PlayTime == -6)
            m_nRadioStatus = 7;
        else if (s.PlayTime == -7 || s.PlayTime == -2)
            AEAudioHardware.StopTrack();
        break;
    default:
        break;
    }
}

// --- save / load ---------------------------------------------
// Order (TERAMATI): per station 0..13 music[20] bytes,
// ident[8] ints, advert[40] ints, DJ banter[15] ints; then the
// mission-stat bytes, last-hit clock/timeout, special banter
// pending/index. Save copies each int through malloc (quirk of
// the original by-value template, preserved).

namespace {

void SaveInt32(int32 value) {
    int32* copy = static_cast<int32*>(std::malloc(4));
    *copy = value;
    CGenericGameStorage::_SaveDataToWorkBuffer(copy, 4);
    std::free(copy);
}

int8* const kStatBytes[] = {
    &CAERadioTrackManager::m_nStatsCitiesPassed,
    &CAERadioTrackManager::m_nStatsPassedCasino3,
    &CAERadioTrackManager::m_nStatsPassedCasino6,
    &CAERadioTrackManager::m_nStatsPassedCasino10,
    &CAERadioTrackManager::m_nStatsPassedCat1,
    &CAERadioTrackManager::m_nStatsPassedDesert1,
    &CAERadioTrackManager::m_nStatsPassedDesert3,
    &CAERadioTrackManager::m_nStatsPassedDesert5,
    &CAERadioTrackManager::m_nStatsPassedDesert8,
    &CAERadioTrackManager::m_nStatsPassedDesert10,
    &CAERadioTrackManager::m_nStatsPassedFarlie3,
    &CAERadioTrackManager::m_nStatsPassedLAFin2,
    &CAERadioTrackManager::m_nStatsPassedMansion2,
    &CAERadioTrackManager::m_nStatsPassedRyder2,
    &CAERadioTrackManager::m_nStatsPassedRiot1,
    &CAERadioTrackManager::m_nStatsPassedSCrash1,
    &CAERadioTrackManager::m_nStatsPassedStrap4,
    &CAERadioTrackManager::m_nStatsPassedSweet2,
    &CAERadioTrackManager::m_nStatsPassedTruth2,
    &CAERadioTrackManager::m_nStatsPassedVCrash2,
    &CAERadioTrackManager::m_nStatsStartedBadlands,
    &CAERadioTrackManager::m_nStatsStartedCat2,
    &CAERadioTrackManager::m_nStatsStartedCrash1,
    &CAERadioTrackManager::m_nStatsLastHitGameClockDays,
    &CAERadioTrackManager::m_nStatsLastHitGameClockHours,
    reinterpret_cast<int8*>(
        &CAERadioTrackManager::m_nStatsLastHitTimeOutHours),
    &CAERadioTrackManager::m_nSpecialDJBanterPending,
    &CAERadioTrackManager::m_nSpecialDJBanterIndex,
};

} // namespace

bool CAERadioTrackManager::Save() { // 0x581904
    for (int station = 0; station < 14; ++station) {
        for (int i = 0; i < 20; ++i)
            CGenericGameStorage::_SaveDataToWorkBuffer(
                &m_nMusicTrackIndexHistory[station][i], 1);
        for (int i = 0; i < 8; ++i)
            SaveInt32(m_nIdentIndexHistory[station][i]);
        for (int i = 0; i < 40; ++i)
            SaveInt32(m_nAdvertIndexHistory[station][i]);
        for (int i = 0; i < 15; ++i)
            SaveInt32(m_nDJBanterIndexHistory[station][i]);
    }
    for (int8* byte : kStatBytes)
        CGenericGameStorage::_SaveDataToWorkBuffer(byte, 1);
    return true;
}

bool CAERadioTrackManager::Load() { // 0x581DB4
    for (int station = 0; station < 14; ++station) {
        for (int i = 0; i < 20; ++i)
            CGenericGameStorage::_LoadDataFromWorkBuffer(
                &m_nMusicTrackIndexHistory[station][i], 1);
        for (int i = 0; i < 8; ++i)
            CGenericGameStorage::_LoadDataFromWorkBuffer(
                &m_nIdentIndexHistory[station][i], 4);
        for (int i = 0; i < 40; ++i)
            CGenericGameStorage::_LoadDataFromWorkBuffer(
                &m_nAdvertIndexHistory[station][i], 4);
        for (int i = 0; i < 15; ++i)
            CGenericGameStorage::_LoadDataFromWorkBuffer(
                &m_nDJBanterIndexHistory[station][i], 4);
    }
    for (int8* byte : kStatBytes)
        CGenericGameStorage::_LoadDataFromWorkBuffer(byte, 1);
    return true;
}
