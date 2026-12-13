// Host tests for CAERadioTrackManager. Externals not yet
// reversed are stubbed strong here only; symbols already
// reversed elsewhere are stubbed weak. No libc/std::/new/delete
// or vtable/typeinfo stubs.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#define private public // reach private helpers under test
#include "../source/game/Audio/AERadioTrackManager.h"
#undef private
#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Audio/AEPedSpeechAudioEntity.h"
#include "../source/game/Core/Clock.h"
#include "../source/game/Core/Pad.h"
#include "../source/game/Core/Stats.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- recording / control state --------------------------------
static int randomQueue[64];
static int randomCount = 0, randomPos = 0;
static int probabilityQueue[64];
static int probabilityCount = 0, probabilityPos = 0;
static float statValues[0x200];
static int32 favoriteStations[14];
static tVehicleAudioSettings vehicleSettings;
static bool vehicleSettingsValid = true;
static int hwPlayTrackCalls = 0, hwStopTrackCalls = 0;
static int hwStartPlaybackCalls = 0, hwSetVolumeCalls = 0;
static float hwLastVolume = 0.0f;
static int32 hwPlayingTrackID = -1, hwActiveTrackID = -1;
static long hwTrackLengthMs = 100000;
static int frontendEvents[32];
static int frontendEventCount = 0;
static bool ambienceTrackActive = false;
static bool ambienceRadioActive = false;
static bool ambienceOverride = false;
static int8 cutsceneStatus = 0;
static uint8 saveBuffer[65536];
static int savePos = 0, loadPos = 0;
static char lastTextKey[16];
static uint16 fakeGxt[4] = {1, 2, 3, 0};
static int fontPrintCalls = 0;
static bool padNext = false, padLast = false;
static uint8 fakeVehicle[0x800];

// --- global storage (raw, no ctor runs) ------------------------
asm(".weak AEAudioHardware\n.data\n"
    "AEAudioHardware:\n.zero 8192\n"
    ".globl AudioEngine\nAudioEngine:\n.zero 8192\n"
    ".globl TheCamera\nTheCamera:\n.zero 8192\n"
    ".globl FrontEndMenuManager\nFrontEndMenuManager:\n.zero 8192\n"
    ".globl RsGlobal\nRsGlobal:\n.zero 256\n"
    ".globl HudColour\nHudColour:\n.zero 256\n"
    ".globl TheText\nTheText:\n.zero 256\n.text");
extern uint8 TheCamera[] asm("TheCamera");
extern uint8 FrontEndMenuManager[] asm("FrontEndMenuManager");
extern uint8 RsGlobal[] asm("RsGlobal");

// --- weak stubs: already reversed ------------------------------
__attribute__((weak)) void CAEAudioHardware::SetChannelFlags(
    int16, uint16, int16) {}
__attribute__((weak)) void CAEAudioHardware::StartTrackPlayback() {
    hwStartPlaybackCalls++;
}
__attribute__((weak)) void CAEAudioHardware::StopTrack() {
    hwStopTrackCalls++;
}
__attribute__((weak)) void CAEAudioHardware::PlayTrack(
    uint32, int, uint32, char, bool, bool) {
    hwPlayTrackCalls++;
}
__attribute__((weak)) long CAEAudioHardware::GetTrackLengthMs() {
    return hwTrackLengthMs;
}
__attribute__((weak)) int CAEAudioHardware::GetPlayingTrackID() {
    return hwPlayingTrackID;
}
__attribute__((weak)) int CAEAudioHardware::GetActiveTrackID() {
    return hwActiveTrackID;
}
__attribute__((weak)) void CAEAudioHardware::SetBassSetting(int8,
                                                             float) {}
__attribute__((weak)) void CAEAudioHardware::SetChannelVolume(
    int16, uint16, float volume, uint8) {
    hwSetVolumeCalls++;
    hwLastVolume = volume;
}
__attribute__((weak)) void
CAEAudioHardware::SetChannelFrequencyScalingFactor(int16, uint16,
                                                   float) {}
__attribute__((weak)) float
CAEAudioHardware::GetEffectsMasterScalingFactor() {
    return 1.0f;
}
__attribute__((weak)) float
CAEAudioHardware::GetMusicMasterScalingFactor() {
    return 1.0f;
}
__attribute__((weak)) tVehicleAudioSettings*
CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio() {
    return vehicleSettingsValid ? &vehicleSettings : nullptr;
}
__attribute__((weak)) uint8 CAEPedSpeechAudioEntity::s_bForceAudible;

static char padStorage[8192];
__attribute__((weak)) CPad* CPad::GetPad(int32) {
    return reinterpret_cast<CPad*>(padStorage);
}
__attribute__((weak)) bool CPad::NextStationJustUp() { return padNext; }
__attribute__((weak)) bool CPad::LastStationJustUp() { return padLast; }

__attribute__((weak)) float CStats::GetStatValue(uint16 stat) {
    return stat < 0x200 ? statValues[stat] : 0.0f;
}
__attribute__((weak)) int32*
CStats::GetFullFavoriteRadioStationList() {
    return favoriteStations;
}

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;
__attribute__((weak)) uint32 CTimer::m_snTimeInMillisecondsPauseMode;
__attribute__((weak)) bool CTimer::m_UserPause;
__attribute__((weak)) bool CTimer::m_CodePause;
__attribute__((weak)) bool CTimer::GetIsSlowMotionActive() {
    return false;
}
__attribute__((weak)) uint8 CClock::daysInMonth[12] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
__attribute__((weak)) uint8 CClock::ms_nGameClockMonths;
__attribute__((weak)) uint8 CClock::ms_nGameClockDays;
__attribute__((weak)) uint8 CClock::ms_nGameClockHours;

// CAudioEngine (reversed; declared locally in the .cpp).
#define WEAK_FN(name, mangled) \
    __attribute__((weak)) name asm(mangled); \
    __attribute__((weak)) name
WEAK_FN(uint8 AudioEngineIsAmbienceTrackActive(void*),
        "_ZN12CAudioEngine21IsAmbienceTrackActiveEv") {
    return ambienceTrackActive;
}
WEAK_FN(void AudioEngineStopAmbienceTrack(void*, uint8),
        "_ZN12CAudioEngine17StopAmbienceTrackEh") {
    ambienceTrackActive = false;
}
WEAK_FN(uint8 AudioEngineDoesAmbienceTrackOverrideRadio(void*),
        "_ZN12CAudioEngine30DoesAmbienceTrackOverrideRadioEv") {
    return ambienceOverride;
}
WEAK_FN(uint8 AudioEngineIsAmbienceRadioActive(void*),
        "_ZN12CAudioEngine21IsAmbienceRadioActiveEv") {
    return ambienceRadioActive;
}
WEAK_FN(int8 AudioEngineGetCutsceneTrackStatus(void*),
        "_ZN12CAudioEngine22GetCutsceneTrackStatusEv") {
    return cutsceneStatus;
}
WEAK_FN(void AudioEngineReportFrontendAudioEvent(void*, int32 event,
                                                 float, float),
        "_ZN12CAudioEngine24ReportFrontendAudioEventEiff") {
    if (frontendEventCount < 32)
        frontendEvents[frontendEventCount++] = event;
}
WEAK_FN(void AudioEngineStopRadio(void*, tVehicleAudioSettings*, uint8),
        "_ZN12CAudioEngine9StopRadioEP21tVehicleAudioSettingsh") {}
WEAK_FN(uint8 AudioEngineIsMissionAudioSampleFinished(void*, uint8),
        "_ZN12CAudioEngine28IsMissionAudioSampleFinishedEh") {
    return 1;
}
WEAK_FN(int32 AudioEngineGetMissionAudioEvent(void*, uint8),
        "_ZN12CAudioEngine20GetMissionAudioEventEh") {
    return 0xFFFF;
}
WEAK_FN(void* AudioEngineGetMissionAudioPosition(void*, uint8),
        "_ZN12CAudioEngine23GetMissionAudioPositionEh") {
    return nullptr;
}

// --- strong stubs: not yet reversed ----------------------------
#define STRONG_FN(name, mangled) \
    name asm(mangled);           \
    name
STRONG_FN(uint8 CAEAudioUtilityResolveProbability(float),
          "_ZN15CAEAudioUtility18ResolveProbabilityEf") {
    if (probabilityPos < probabilityCount)
        return probabilityQueue[probabilityPos++];
    return 0;
}
STRONG_FN(int CAEAudioUtilityGetRandomNumberInRange(int min, int),
          "_ZN15CAEAudioUtility22GetRandomNumberInRangeEii") {
    if (randomPos < randomCount)
        return randomQueue[randomPos++];
    return min;
}
STRONG_FN(void CAEAudioEnvironmentGetPositionRelativeToCamera(void* out,
                                                              void* pos),
          "_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorS1_") {
    std::memcpy(out, pos, 12);
}
STRONG_FN(void CGenericGameStorageSave(void* data, int size),
          "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi") {
    std::memcpy(saveBuffer + savePos, data, size);
    savePos += size;
}
STRONG_FN(void CGenericGameStorageLoad(void* data, int size),
          "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi") {
    std::memcpy(data, saveBuffer + loadPos, size);
    loadPos += size;
}
STRONG_FN(bool CGameLogicLaRiotsActiveHere(),
          "_ZN10CGameLogic17LaRiotsActiveHereEv") {
    return false;
}
STRONG_FN(bool CWeatherForecastWeather(int, int),
          "_ZN8CWeather15ForecastWeatherEii") {
    return false;
}
STRONG_FN(void CWidgetHelpTextConditionSatisfied(uint32),
          "_ZN15CWidgetHelpText18ConditionSatisfiedEj") {}

struct CRGBA {
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
    ~CRGBA() {}
};
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

class CText {
public:
    uint16* Get(const char* key);
};
uint16* CText::Get(const char* key) {
    std::strncpy(lastTextKey, key, sizeof(lastTextKey) - 1);
    return fakeGxt;
}
class CHudColours {
public:
    CRGBA GetRGBA(uint8 index);
};
CRGBA CHudColours::GetRGBA(uint8 index) {
    return CRGBA(index, 0, 0, 255);
}
class CFont {
public:
    static void SetFontStyle(uint8);
    static void SetJustify(uint8);
    static void SetBackground(uint8, uint8);
    static void SetWrapx(float);
    static void SetScale(float);
    static void SetProportional(uint8);
    static void SetOrientation(uint8);
    static void SetRightJustifyWrap(float);
    static void SetEdge(int8);
    static void SetDropColor(CRGBA);
    static void SetColor(CRGBA);
    static float GetHeight(bool);
    static void PrintString(float, float, uint16*);
    static void RenderFontBuffer();
};
void CFont::SetFontStyle(uint8) {}
void CFont::SetJustify(uint8) {}
void CFont::SetBackground(uint8, uint8) {}
void CFont::SetWrapx(float) {}
void CFont::SetScale(float) {}
void CFont::SetProportional(uint8) {}
void CFont::SetOrientation(uint8) {}
void CFont::SetRightJustifyWrap(float) {}
void CFont::SetEdge(int8) {}
void CFont::SetDropColor(CRGBA) {}
void CFont::SetColor(CRGBA) {}
float CFont::GetHeight(bool) { return 20.0f; }
void CFont::PrintString(float, float, uint16*) { fontPrintCalls++; }
void CFont::RenderFontBuffer() {}
uint8* FindPlayerVehicleRaw(int, bool)
    asm("_Z17FindPlayerVehicleib");
uint8* FindPlayerVehicleRaw(int, bool) { return fakeVehicle; }
int OS_ScreenGetWidth() { return 1920; }
int OS_ScreenGetHeight() { return 1080; }

extern int32 MobileSettingsSettings[]
    asm("_ZN14MobileSettings8settingsE");
int32 MobileSettingsSettings[256] asm("_ZN14MobileSettings8settingsE");
extern int32 CGameCurrArea asm("_ZN5CGame8currAreaE");
int32 CGameCurrArea asm("_ZN5CGame8currAreaE");

// RadioLookup tables (external TU in the original).
int32 gRadioAdverts[2] asm("gRadioAdverts") = {66, 134};
int32 gRadioDJBanterBC[12][2] asm("gRadioDJBanterBC");
int32 gRadioDJBanterBO[12][2] asm("gRadioDJBanterBO");
int32 gRadioDJBanterGN[12][2] asm("gRadioDJBanterGN");
int32 gRadioDJBanterTE[12][2] asm("gRadioDJBanterTE");
int32 gRadioDJBanterTM[12][2] asm("gRadioDJBanterTM");
int32 gRadioDJBanterTN[12][2] asm("gRadioDJBanterTN");
int32 gRadioDJBanterWR[12][2] asm("gRadioDJBanterWR");
int32 gRadioDJBanterWF[12][2] asm("gRadioDJBanterWF");
int32 gRadioIdents[12][2] asm("gRadioIdents");
int32 gRadioNumMusicTracksPerStation[12]
    asm("gRadioNumMusicTracksPerStation");
int32 gRadioMusicTracks[12][31] asm("gRadioMusicTracks");
int32 gRadioMusicIntros[12][31][2] asm("gRadioMusicIntros");
int32 gRadioMusicOutros[12][31][2] asm("gRadioMusicOutros");

static void QueueRandom(std::initializer_list<int> values) {
    randomCount = 0;
    randomPos = 0;
    for (int v : values)
        randomQueue[randomCount++] = v;
}
static void QueueProbability(std::initializer_list<int> values) {
    probabilityCount = 0;
    probabilityPos = 0;
    for (int v : values)
        probabilityQueue[probabilityCount++] = v;
}

int main() {
    // Lookup tables: plausible ranges, no bad track IDs.
    for (int s = 0; s < 12; ++s) {
        gRadioNumMusicTracksPerStation[s] = 10;
        gRadioIdents[s][0] = 300;
        gRadioIdents[s][1] = 310;
        gRadioDJBanterBC[s][0] = 400;
        gRadioDJBanterBC[s][1] = 410;
        gRadioDJBanterBO[s][0] = 420;
        gRadioDJBanterBO[s][1] = 420;
        gRadioDJBanterGN[s][0] = 440;
        gRadioDJBanterGN[s][1] = 450;
        for (int i = 0; i < 31; ++i) {
            gRadioMusicTracks[s][i] = 1000 + i;
            gRadioMusicIntros[s][i][0] = 2000 + i;
            gRadioMusicIntros[s][i][1] = 2000 + i;
            gRadioMusicOutros[s][i][0] = 3000 + i;
            gRadioMusicOutros[s][i][1] = 3000 + i;
        }
    }
    for (int i = 0; i < 14; ++i)
        favoriteStations[i] = i * 100;
    vehicleSettings.RadioType = 0;
    vehicleSettings.RadioStation = 3;
    *reinterpret_cast<int32*>(RsGlobal + 0x8) = 1920;
    *reinterpret_cast<int32*>(RsGlobal + 0xC) = 1080;

    CAERadioTrackManager& m = AERadioTrackManager;
    QueueRandom({5});
    CHECK(m.Initialise(7) == 1);
    CHECK(m.m_nHardwareClientHandle == 7);
    CHECK(m.m_nRadioStatus == 7);
    CHECK(m.m_RequestedSettings.StationID == 5);
    CHECK(m.m_ActiveSettings.StationID == 5);
    CHECK(m.m_bUseRadioAutoRetune == 1);
    CHECK(m.m_nStationListenTimes[3] == 300);
    CHECK(CAERadioTrackManager::m_nSpecialDJBanterPending == 3);
    CHECK(m.m_StationTrackingList[0].OldTrackIDs[0] == 0);
    CHECK(m.IsRadioOn() == 0);
    m.m_bStationChangePending = 1;
    CHECK(m.IsRadioOn() == 1);
    m.m_bStationChangePending = 0;

    // RetuneRadio: script vs pause path, 12 -> 13.
    m.RetuneRadio(12);
    CHECK(m.m_nScriptRetuneStationID == 13);
    CTimer::m_UserPause = true;
    CTimer::m_snTimeInMillisecondsPauseMode = 1234;
    m.RetuneRadio(4);
    CHECK(m.m_nRetuneStationID == 4);
    CHECK(m.m_nRetuneTimeMs == 1234);
    CTimer::m_UserPause = false;

    // Station name keys.
    char key[16];
    m.GetRadioStationNameKey(1, key);
    CHECK(std::strcmp(key, "FEA_R0") == 0);
    m.GetRadioStationNameKey(12, key);
    CHECK(std::strcmp(key, "FEA_MP3") == 0);
    m.GetRadioStationNameKey(13, key);
    CHECK(std::strcmp(key, "FEA_NON") == 0);
    CHECK(m.GetRadioStationName(0) == nullptr);
    CHECK(m.GetRadioStationName(2) == fakeGxt);
    CHECK(std::strcmp(lastTextKey, "FEA_R1") == 0);
    m.m_ActiveSettings.StationID = -1;
    CHECK(m.GetCurrentRadioStationID() == 13);

    // History helpers via Service-visible statics.
    CAERadioTrackManager::m_nAdvertIndexHistory[3][0] = 70;
    QueueRandom({70, 71}); // 70 restricted for station 1, re-roll
    // (advert history check is per station; restricted list is
    // the real extracted table)
    QueueRandom({66});
    // QueueUp advert for station 3: 66 is not restricted there.
    tRadioSettings settings{};
    int8 index = 0;
    CHECK(m.QueueUpTracksForStation(3, &index, 1, &settings) == 1);
    CHECK(settings.TrackIDs[0] == 66);
    CHECK(settings.TrackTypes[0] == 1);
    CHECK(index == 1);
    // Ident/DJ refused for user station, bad type accepted.
    index = 0;
    CHECK(m.QueueUpTracksForStation(12, &index, 0, &settings) == 0);
    CHECK(m.QueueUpTracksForStation(12, &index, 6, &settings) == 1);
    // Intro+music+outro fills three slots.
    QueueRandom({2, 2002, 3002});
    index = 0;
    CHECK(m.QueueUpTracksForStation(3, &index, 3, &settings) == 1);
    CHECK(index == 3);
    CHECK(settings.TrackTypes[0] == 3);
    CHECK(settings.TrackTypes[1] == 4);
    CHECK(settings.TrackTypes[2] == 5);
    CHECK(settings.TrackIDs[1] == 1002);
    CHECK(settings.MusicTrackIndices[2] == 2);

    // DJ banter: special pending 0 reads BC list head.
    CAERadioTrackManager::m_nSpecialDJBanterPending = 0;
    for (int i = 0; i < 15; ++i)
        CAERadioTrackManager::m_nDJBanterIndexHistory[3][i] = -1;
    index = 0;
    CHECK(m.QueueUpTracksForStation(3, &index, 2, &settings) == 1);
    CHECK(settings.TrackIDs[0] == 400);

    // StartRadio off + Service station-change to off.
    m.m_nRadioStatus = 7;
    m.StartRadio(13, 1, 0.5f, 0);
    CHECK(m.m_bStationChangePending == 1);
    CHECK(m.m_RequestedSettings.StationID == 13);
    CHECK(m.m_RequestedSettings.TrackTypes[0] == 6);
    m.Service(0);
    CHECK(m.m_bStationChangePending == 0);
    CHECK(m.m_ActiveSettings.StationID == 13);

    // StartRadio normal station, then Service 0->1->2.
    QueueProbability({1, 1}); // 0.95, 0.9 -> intro queue
    QueueRandom({1, 2001, 3001, 0});
    m.StartRadio(3, 0, 1.0f, 0);
    CHECK(m.m_RequestedSettings.StationID == 3);
    m.m_nRadioStatus = 7;
    hwPlayingTrackID = -1;
    m.Service(0); // pending -> active, status 0 -> PlayTrack -> 1
    CHECK(m.m_nRadioStatus == 1);
    CHECK(hwPlayTrackCalls >= 1);
    hwPlayingTrackID = m.m_ActiveSettings.TrackIDs[0];
    m.Service(-2); // playback started
    CHECK(m.m_nRadioStatus == 2);
    CHECK(hwStartPlaybackCalls >= 1);
    m.Service(1000); // playing: history + volumes
    CHECK(CAERadioTrackManager::m_nMusicTrackIndexHistory[3][0] == 1);
    CHECK(hwSetVolumeCalls >= 1);

    // StopRadio records tracking for the active station.
    CTimer::m_snTimeInMilliseconds = 50000;
    m.m_ActiveSettings.PlayTime = 1000;
    m.m_ActiveSettings.TrackLengthMs = 100000;
    m.m_ActiveSettings.PlayingTrackType = 4;
    m.m_ActiveSettings.PlayingTrackID =
        m.m_ActiveSettings.TrackIDs[0];
    tVehicleAudioSettings out{};
    m.StopRadio(&out, 0);
    CHECK(m.m_nRadioStatus == 3);
    CHECK(out.RadioStation == 3);
    CHECK(m.m_StationTrackingList[3].TrackingPeriodsMs[0] == 98900);
    CHECK(m.m_StationTrackingList[3].TrackingPeriodsMs[1] == 5000);
    m.Service(0); // status 3 -> StopTrack -> 6
    CHECK(m.m_nRadioStatus == 6);
    m.Service(-8);
    CHECK(m.m_nRadioStatus == 7);

    // Mission stats: casino3 passed -> special banter pending 2.
    CAERadioTrackManager::m_nSpecialDJBanterPending = 3;
    CAERadioTrackManager::m_nStatsPassedCasino3 = 0;
    statValues[0x147] = 1.0f;
    CClock::ms_nGameClockDays = 10;
    CClock::ms_nGameClockHours = 12;
    m.m_nRadioStatus = 7;
    m.Service(0);
    CHECK(CAERadioTrackManager::m_nSpecialDJBanterPending == 2);
    CHECK(CAERadioTrackManager::m_nSpecialDJBanterIndex == 0);
    CHECK(CAERadioTrackManager::m_nStatsLastHitTimeOutHours == 168);
    statValues[0x147] = 0.0f;

    // Save/Load roundtrip.
    CAERadioTrackManager::m_nMusicTrackIndexHistory[2][0] = 9;
    CAERadioTrackManager::m_nAdvertIndexHistory[2][0] = 123;
    CAERadioTrackManager::m_nStatsPassedSweet2 = 1;
    savePos = 0;
    CHECK(m.Save());
    int savedBytes = savePos;
    CHECK(savedBytes == 14 * (20 + 8 * 4 + 40 * 4 + 15 * 4) + 28);
    CAERadioTrackManager::m_nMusicTrackIndexHistory[2][0] = -1;
    CAERadioTrackManager::m_nAdvertIndexHistory[2][0] = -1;
    CAERadioTrackManager::m_nStatsPassedSweet2 = 0;
    loadPos = 0;
    CHECK(m.Load());
    CHECK(loadPos == savedBytes);
    CHECK(CAERadioTrackManager::m_nMusicTrackIndexHistory[2][0] == 9);
    CHECK(CAERadioTrackManager::m_nAdvertIndexHistory[2][0] == 123);
    CHECK(CAERadioTrackManager::m_nStatsPassedSweet2 == 1);

    // Display smoke test (vehicle type 0, display window open).
    m.m_bDisplayNewStationName = 1;
    m.m_RequestedSettings.StationID = 3;
    m.m_nRetunesPending = 0;
    CTimer::m_snTimeInMilliseconds = 60000;
    m.DisplayRadioStationName();
    CHECK(fontPrintCalls == 1);

    // Reset reads the MobileSettings auto-retune byte.
    MobileSettingsSettings[0x218 / 4] = 0;
    QueueRandom({2});
    m.Reset();
    CHECK(m.m_bUseRadioAutoRetune == 0);
    CHECK(m.m_RequestedSettings.StationID == 2);

    if (failures == 0)
        std::printf("all radio track manager tests passed\n");
    return failures ? 1 : 0;
}
