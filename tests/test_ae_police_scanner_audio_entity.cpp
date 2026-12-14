// Host tests for CAEPoliceScannerAudioEntity (reversed, not
// verified). Weak stubs for symbols already reversed elsewhere
// come first; strong stubs for the rest follow. No
// libc/libm/std::/new/delete or vtable/typeinfo stubs for this
// class (base typeinfo comes from defining its virtual below).
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Audio/AEPoliceScannerAudioEntity.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Core/Zones.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

using Scanner = CAEPoliceScannerAudioEntity;

// --- recording / control state ---------------------------------
struct Report { int32 event; float a, b; };
static Report reports[64];
static int reportCount = 0;
static int randomValue = 0, randomCalls = 0;
static CZone testZone;
static bool zoneNull = false;
alignas(16) static char wantedBuf[2][0x400];
static void* wantedResult[2] = {nullptr, nullptr};
static void* pedResult[2] = {nullptr, nullptr};
static int findWantedCalls = 0, findPedCalls = 0;
static void* swimTask = nullptr, *jetPackTask = nullptr;
static int remapIndex = -1;
static uint8 streamingBusy = 0;
struct LoadCall { uint16 bank, sound; int16 slot; };
static LoadCall loadCalls[16];
static int loadCount = 0;
static bool soundLoaded = false;
static int isLoadedCount = 0;
struct InitCall {
    int16 bankSlot, soundId, playTime;
    CAEAudioEntity* entity;
    CVector position;
    float volume, rollOff, frequency, doppler, variance;
    uint8 frameDelay;
    uint16 environment;
};
static InitCall initCalls[16];
static int initCount = 0;
static int requestCount = 0;
static bool requestNull = false;
static CAESound requestedPool[8];
static uint16 requestedEnv = 0;
static int32 requestedEvent = 0;
static float requestedClientVar = 0.0f;
static int stopForgetCount = 0;
static CAESound* lastStopForget = nullptr;
static int setEnvCount = 0;
static uint16 lastEnvA = 0, lastEnvB = 0;
static int soundDtorCount = 0;

// --- weak stubs: already reversed ------------------------------
// CAESound, CAudioEngine::ReportFrontendAudioEvent,
// CAEAudioHardware::LoadSound/IsSoundLoaded,
// CTheZones::FindSmallestZoneForPosition, CPedIntelligence,
// CVehicle::GetRemapIndex, CStreaming::IsVeryBusy, CTimer,
// CAEVehicleAudioEntity::s_pPlayerAttachedForRadio, globals.
asm(".weak AudioEngine\n.data\nAudioEngine:\n.zero 8192\n"
    ".weak AEAudioHardware\nAEAudioHardware:\n.zero 8192\n"
    ".weak AESoundManager\nAESoundManager:\n.zero 8192\n"
    ".weak TheCamera\nTheCamera:\n.zero 8192\n.text");
extern uint8 TheCamera[] asm("TheCamera");

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) CPlayerPed*
    CAEVehicleAudioEntity::s_pPlayerAttachedForRadio = nullptr;

__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
    CVector position, float volume, float rollOff, float frequency,
    float doppler, uint8 frameDelay, uint16 environment,
    float frequencyVariance, int16 playTime) {
    if (initCount < 16)
        initCalls[initCount] = {bankSlot, sound, playTime, audioEntity,
                                position, volume, rollOff, frequency,
                                doppler, frequencyVariance, frameDelay,
                                environment};
    ++initCount;
    m_BankSlotID = bankSlot;
    m_SoundID = sound;
    m_pAudioEntity = audioEntity;
    m_Position = position;
    m_EmittedVolume = volume;
}
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++stopForgetCount;
    lastStopForget = this;
}
__attribute__((weak)) void CAESound::SetIndividualEnvironment(
    uint16 a, uint16 b) {
    ++setEnvCount;
    lastEnvA = a;
    lastEnvB = b;
}
__attribute__((weak)) CAESound::~CAESound() { ++soundDtorCount; }

__attribute__((weak)) void StubReport(void*, int32 event, float a,
                                      float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
__attribute__((weak)) void StubReport(void*, int32 event, float a,
                                      float b) {
    if (reportCount < 64)
        reports[reportCount] = {event, a, b};
    ++reportCount;
}
__attribute__((weak)) void StubLoadSound(void*, uint16 bank,
                                         uint16 sound, int16 slot)
    asm("_ZN16CAEAudioHardware9LoadSoundEtts");
__attribute__((weak)) void StubLoadSound(void*, uint16 bank,
                                         uint16 sound, int16 slot) {
    if (loadCount < 16)
        loadCalls[loadCount] = {bank, sound, slot};
    ++loadCount;
}
__attribute__((weak)) uint8 StubIsSoundLoaded(void*, uint16, uint16,
                                              int16)
    asm("_ZN16CAEAudioHardware13IsSoundLoadedEtts");
__attribute__((weak)) uint8 StubIsSoundLoaded(void*, uint16, uint16,
                                              int16) {
    ++isLoadedCount;
    return soundLoaded ? 1 : 0;
}
__attribute__((weak)) CZone* CTheZones::FindSmallestZoneForPosition(
    const CVector*, uint8) {
    return zoneNull ? nullptr : &testZone;
}
__attribute__((weak)) void* StubSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
__attribute__((weak)) void* StubSwim(const void*) { return swimTask; }
__attribute__((weak)) void* StubJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
__attribute__((weak)) void* StubJetPack(const void*) {
    return jetPackTask;
}
__attribute__((weak)) int32 StubRemap(void*)
    asm("_ZN8CVehicle13GetRemapIndexEv");
__attribute__((weak)) int32 StubRemap(void*) { return remapIndex; }
__attribute__((weak)) uint8 StubBusy()
    asm("_ZN10CStreaming10IsVeryBusyEv");
__attribute__((weak)) uint8 StubBusy() { return streamingBusy; }

// --- strong stubs: not reversed yet ----------------------------
static int8 eventVolumes[256];
int8* CAEAudioEntity::m_pAudioEventVolumes = eventVolumes;
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() { ScratchSound.~CAESound(); }

int32 StubRandom(int32, int32)
    asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
int32 StubRandom(int32, int32) {
    ++randomCalls;
    return randomValue;
}
void* StubFindWanted(int32 player) asm("_Z16FindPlayerWantedi");
void* StubFindWanted(int32 player) {
    ++findWantedCalls;
    return wantedResult[player];
}
void* StubFindPed(int32 player) asm("_Z13FindPlayerPedi");
void* StubFindPed(int32 player) {
    ++findPedCalls;
    return pedResult[player];
}
CAESound* StubRequest(void*, CAESound* sound)
    asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
CAESound* StubRequest(void*, CAESound* sound) {
    requestedEnv = sound->m_Environment;
    requestedEvent = sound->m_AudioEvent;
    requestedClientVar = sound->m_ClientVariable;
    CAESound* result =
        requestNull ? nullptr : &requestedPool[requestCount % 8];
    ++requestCount;
    return result;
}

// --- fixture -----------------------------------------------------
static Scanner* entity[2];
alignas(16) static char pedBuf[0x800];
alignas(16) static char vehicleBuf[0x600];

static void ResetAll() {
    Scanner::s_NextNewScannerDialogueTime = 0;
    Scanner::s_bScannerDisabled = 0;
    Scanner::s_nScannerPlaybackState = 0;
    Scanner::s_pPSControlling = nullptr;
    for (int i = 0; i < 5; ++i) {
        Scanner::s_ScannerSlotFirst[i] = {-1, -1};
        Scanner::s_ScannerSlotSecond[i] = {-1, -1};
        Scanner::s_SlotState[i] = 1;
    }
    Scanner::s_pCurrentSlots = nullptr;
    Scanner::s_nPlaybackStartTime = 0;
    Scanner::s_nAbortPlaybackTime = 0;
    Scanner::s_nSectionPlaying = 0;
    Scanner::s_pSound = nullptr;
    Scanner::s_bStoppingScanner = 0;
    Scanner::s_fVolumeOffset = 0.0f;
    CTimer::m_snTimeInMilliseconds = 100000;
    TheCamera[0x43] = 0;
    CAEVehicleAudioEntity::s_pPlayerAttachedForRadio = nullptr;
    reportCount = randomCalls = loadCount = isLoadedCount = 0;
    initCount = requestCount = stopForgetCount = setEnvCount = 0;
    findWantedCalls = findPedCalls = 0;
    randomValue = 0;
    zoneNull = false;
    swimTask = jetPackTask = nullptr;
    remapIndex = -1;
    streamingBusy = 0;
    soundLoaded = false;
    requestNull = false;
    wantedResult[0] = wantedBuf[0];
    wantedResult[1] = wantedBuf[1];
    pedResult[0] = pedBuf;
    pedResult[1] = nullptr;
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(vehicleBuf, 0, sizeof(vehicleBuf));
    std::memset(eventVolumes, 0, sizeof(eventVolumes));
    eventVolumes[164] = -3;
    testZone = {};
    std::memcpy(&testZone.TextLabel, "ALDEA", 6);
    testZone.x1 = 0; testZone.x2 = 400;
    testZone.y1 = 0; testZone.y2 = 400;
}

static bool SlotEq(const tScannerSlot& s, int bank, int sound) {
    return s.BankID == bank && s.SoundID == sound;
}

int main() {
    entity[0] = new (wantedBuf[0] + 0x308) Scanner();
    entity[1] = new (wantedBuf[1] + 0x308) Scanner();

    // StaticInitialise touches only six statics.
    ResetAll();
    Scanner::s_NextNewScannerDialogueTime = 9;
    Scanner::s_bScannerDisabled = 1;
    Scanner::s_nScannerPlaybackState = 7;
    Scanner::s_pPSControlling = entity[0];
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    Scanner::s_fVolumeOffset = -8.0f;
    Scanner::s_SlotState[0] = 3;
    Scanner::s_nSectionPlaying = 1;
    Scanner::StaticInitialise();
    CHECK(Scanner::s_NextNewScannerDialogueTime == 0);
    CHECK(Scanner::s_bScannerDisabled == 0);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    CHECK(Scanner::s_pPSControlling == nullptr);
    CHECK(Scanner::s_pCurrentSlots == nullptr);
    CHECK_NEAR(Scanner::s_fVolumeOffset, 0.0f);
    CHECK(Scanner::s_SlotState[0] == 3);      // untouched
    CHECK(Scanner::s_nSectionPlaying == 1);   // untouched

    // CanWePlayNewScannerDialogue gates.
    ResetAll();
    CHECK(Scanner::CanWePlayNewScannerDialogue() == 1);
    Scanner::s_nScannerPlaybackState = 2;
    CHECK(Scanner::CanWePlayNewScannerDialogue() == 0);
    Scanner::s_nScannerPlaybackState = 0;
    Scanner::s_NextNewScannerDialogueTime = 100001;
    CHECK(Scanner::CanWePlayNewScannerDialogue() == 0);
    Scanner::s_NextNewScannerDialogueTime = 100000;
    CHECK(Scanner::CanWePlayNewScannerDialogue() == 1);
    TheCamera[0x43] = 1;
    CHECK(Scanner::CanWePlayNewScannerDialogue() == 0);
    TheCamera[0x43] = 0;
    Scanner::s_bScannerDisabled = 1;
    CHECK(Scanner::CanWePlayNewScannerDialogue() == 0);

    // PopulateScannerDialogueLists.
    ResetAll();
    tScannerSlot first[5] = {{1, 2}, {3, 4}, {-1, -1}, {5, -1}, {6, 7}};
    tScannerSlot second[5] = {{8, 9}, {-1, -1}, {-1, -1}, {-1, -1}, {10, 11}};
    Scanner::PopulateScannerDialogueLists(first, second);
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[1], 3, 4));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[4], 10, 11));
    Scanner::s_nScannerPlaybackState = 2;
    first[0] = {99, 99};
    Scanner::PopulateScannerDialogueLists(first, second);
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[0], 1, 2));

    // PlayPoliceScannerDialogue + slot-state formula.
    ResetAll();
    Scanner::s_NextNewScannerDialogueTime = 100001;
    entity[0]->PlayPoliceScannerDialogue(first, second);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    Scanner::s_NextNewScannerDialogueTime = 0;
    first[0] = {99, 99};
    entity[0]->PlayPoliceScannerDialogue(first, second);
    CHECK(Scanner::s_nScannerPlaybackState == 2);
    CHECK(Scanner::s_pPSControlling == entity[0]);
    CHECK(Scanner::s_pCurrentSlots == Scanner::s_ScannerSlotFirst);
    CHECK(Scanner::s_nPlaybackStartTime == 102000);
    CHECK(Scanner::s_nAbortPlaybackTime == 105000);
    CHECK(Scanner::s_SlotState[0] == 1); // valid
    CHECK(Scanner::s_SlotState[2] == 1); // bank -1
    CHECK(Scanner::s_SlotState[3] == 2); // bank ok, sound -1
    entity[0]->PlayPoliceScannerDialogue(first, second); // busy
    CHECK(Scanner::s_nPlaybackStartTime == 102000);

    // PrepSlots formula + null current.
    ResetAll();
    entity[0]->PrepSlots();
    CHECK(Scanner::s_SlotState[0] == 1);
    Scanner::s_ScannerSlotFirst[0] = {1, 2};
    Scanner::s_ScannerSlotFirst[1] = {1, -1};
    Scanner::s_ScannerSlotFirst[2] = {-1, 2};
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    entity[0]->PrepSlots();
    CHECK(Scanner::s_SlotState[0] == 0);
    CHECK(Scanner::s_SlotState[1] == 1);
    CHECK(Scanner::s_SlotState[2] == 1);

    // LoadSlots transitions.
    ResetAll();
    Scanner::s_nScannerPlaybackState = 2;
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    Scanner::s_ScannerSlotFirst[0] = {0x96, 5};
    Scanner::s_ScannerSlotFirst[1] = {0x97, 7};
    Scanner::s_ScannerSlotFirst[2] = {-1, -1};
    Scanner::s_ScannerSlotFirst[3] = {0x95, 2};
    Scanner::s_ScannerSlotFirst[4] = {0x93, 0};
    for (int i = 0; i < 5; ++i)
        Scanner::s_SlotState[i] = 0;
    Scanner::s_SlotState[3] = 1;
    Scanner::LoadSlots();
    CHECK(loadCount == 3);
    CHECK(loadCalls[0].bank == 0x96 && loadCalls[0].sound == 5 &&
          loadCalls[0].slot == 33);
    CHECK(loadCalls[2].slot == 37);
    CHECK(Scanner::s_SlotState[0] == 2);
    CHECK(Scanner::s_SlotState[2] == 1); // invalid -> skip
    CHECK(Scanner::s_nScannerPlaybackState == 2);
    Scanner::LoadSlots(); // not loaded yet
    CHECK(isLoadedCount == 3);
    CHECK(Scanner::s_nScannerPlaybackState == 2);
    soundLoaded = true;
    Scanner::LoadSlots();
    CHECK(Scanner::s_SlotState[0] == 3);
    CHECK(Scanner::s_nScannerPlaybackState == 4);
    // Streaming busy blocks the load request.
    ResetAll();
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    Scanner::s_ScannerSlotFirst[0] = {0x96, 5};
    Scanner::s_SlotState[0] = 0;
    streamingBusy = 1;
    Scanner::LoadSlots();
    CHECK(loadCount == 0);
    CHECK(Scanner::s_SlotState[0] == 0);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    streamingBusy = 2; // only bit 0 counts
    Scanner::LoadSlots();
    CHECK(loadCount == 1);

    // Service state 2: load, abort timeout, stopping.
    ResetAll();
    Scanner::s_nScannerPlaybackState = 2;
    Scanner::s_nAbortPlaybackTime = 105000;
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    Scanner::Service();
    CHECK(Scanner::s_nScannerPlaybackState == 4); // all skip
    ResetAll();
    Scanner::s_nScannerPlaybackState = 2;
    Scanner::s_nAbortPlaybackTime = 99999;
    Scanner::Service();
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    CHECK(reportCount == 1 && reports[0].event == 48);
    CHECK(Scanner::s_NextNewScannerDialogueTime == 110000);
    ResetAll();
    Scanner::s_nScannerPlaybackState = 2;
    Scanner::s_nAbortPlaybackTime = 100000; // == now: not abort
    Scanner::s_bStoppingScanner = 1;
    Scanner::Service();
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    CHECK(Scanner::s_bStoppingScanner == 0);

    // Service state 4: volume offset + frontend events.
    ResetAll();
    Scanner::s_nScannerPlaybackState = 4;
    Scanner::s_nPlaybackStartTime = 100001;
    Scanner::Service();
    CHECK(reportCount == 0);
    Scanner::s_nPlaybackStartTime = 100000;
    Scanner::Service();
    CHECK_NEAR(Scanner::s_fVolumeOffset, -8.0f);
    CHECK(reportCount == 2);
    CHECK(reports[0].event == 49);
    CHECK_NEAR(reports[0].a, -8.0f);
    CHECK(reports[1].event == 47);
    CHECK_NEAR(reports[1].a, -14.0f);
    CHECK(Scanner::s_nScannerPlaybackState == 5);
    CHECK(Scanner::s_nPlaybackStartTime == 100300);
    ResetAll();
    Scanner::s_nScannerPlaybackState = 4;
    CAEVehicleAudioEntity::s_pPlayerAttachedForRadio =
        reinterpret_cast<CPlayerPed*>(pedBuf);
    Scanner::Service();
    CHECK_NEAR(Scanner::s_fVolumeOffset, 0.0f);
    CHECK_NEAR(reports[1].a, -6.0f);

    // Service state 5 -> PlayLoadedDialogue; widescreen stopping.
    ResetAll();
    Scanner::s_nScannerPlaybackState = 5;
    Scanner::s_pPSControlling = entity[0];
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    Scanner::s_ScannerSlotFirst[2] = {0x95, 2};
    Scanner::s_SlotState[2] = 3;
    Scanner::s_fVolumeOffset = -8.0f;
    Scanner::Service();
    CHECK(initCount == 1);
    CHECK(initCalls[0].bankSlot == 35);
    CHECK(initCalls[0].soundId == 2);
    CHECK(initCalls[0].entity == entity[0]);
    CHECK_NEAR(initCalls[0].position.x, 0.0f);
    CHECK_NEAR(initCalls[0].position.y, 1.0f);
    CHECK_NEAR(initCalls[0].volume, -11.0f); // -8 + volumes[164]
    CHECK(requestedEnv == 0x107);
    CHECK(requestedEvent == 164);
    CHECK_NEAR(requestedClientVar, 2.0f);
    CHECK(Scanner::s_SlotState[2] == 5);
    CHECK(Scanner::s_nScannerPlaybackState == 7);
    CHECK(Scanner::s_pSound == &requestedPool[0]);
    ResetAll();
    Scanner::s_nScannerPlaybackState = 5;
    TheCamera[0x43] = 1;
    Scanner::Service();
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    CHECK(reportCount == 1 && reports[0].event == 48);

    // PlayLoadedDialogue: request fails; section advance; finish.
    ResetAll();
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    Scanner::s_SlotState[0] = 3;
    requestNull = true;
    entity[0]->PlayLoadedDialogue();
    CHECK(Scanner::s_pSound == nullptr);
    CHECK(Scanner::s_SlotState[0] == 3);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    ResetAll();
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    Scanner::s_ScannerSlotSecond[0] = {0x96, 7};
    Scanner::s_ScannerSlotSecond[1] = {0x96, -1};
    Scanner::s_fVolumeOffset = -8.0f;
    entity[0]->PlayLoadedDialogue();
    CHECK(reportCount == 2);
    CHECK(reports[0].event == 49);
    CHECK_NEAR(reports[0].a, -8.0f);
    CHECK(reports[1].event == 48);
    CHECK(Scanner::s_nSectionPlaying == 1);
    CHECK(Scanner::s_pCurrentSlots == Scanner::s_ScannerSlotSecond);
    CHECK(Scanner::s_nPlaybackStartTime == 0);
    CHECK(Scanner::s_nAbortPlaybackTime == 105000);
    CHECK(Scanner::s_SlotState[0] == 1);
    CHECK(Scanner::s_SlotState[1] == 2);
    CHECK(Scanner::s_nScannerPlaybackState == 2);
    // Second section exhausted -> finished (section not reset).
    for (int i = 0; i < 5; ++i)
        Scanner::s_SlotState[i] = 1;
    entity[0]->PlayLoadedDialogue();
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    CHECK(Scanner::s_nSectionPlaying == 1);
    CHECK(Scanner::s_pCurrentSlots == nullptr);

    // UpdateParameters.
    ResetAll();
    CAESound sound;
    sound.m_EmittedVolume = 0.0f;
    sound.m_nLength = 100;
    sound.m_BankSlotID = 33;
    Scanner::s_bStoppingScanner = 1;
    entity[0]->UpdateParameters(&sound, 50);
    CHECK_NEAR(sound.m_EmittedVolume, -6.0f);
    Scanner::s_bStoppingScanner = 0;
    entity[0]->UpdateParameters(&sound, 60); // == length-40
    CHECK(setEnvCount == 0);
    sound.m_BankSlotID = 0x25;
    entity[0]->UpdateParameters(&sound, 61);
    CHECK(setEnvCount == 0);
    sound.m_BankSlotID = 33;
    Scanner::s_pCurrentSlots = Scanner::s_ScannerSlotFirst;
    Scanner::s_SlotState[1] = 3;
    Scanner::s_ScannerSlotFirst[1] = {0x97, 7};
    Scanner::s_pSound = &sound;
    entity[0]->UpdateParameters(&sound, 61);
    CHECK(setEnvCount == 1 && lastEnvA == 4 && lastEnvB == 0);
    CHECK(initCount == 1 && initCalls[0].bankSlot == 34);
    CHECK(Scanner::s_nScannerPlaybackState == 7);
    // playPosition -1 while stopping -> finished.
    ResetAll();
    Scanner::s_nScannerPlaybackState = 7;
    Scanner::s_bStoppingScanner = 1;
    Scanner::s_pSound = &sound;
    entity[0]->UpdateParameters(&sound, -1);
    CHECK(Scanner::s_pSound == nullptr);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    CHECK(reportCount == 1);

    // StopScanner / Reset / DisableScanner / EnableScanner.
    ResetAll();
    Scanner::StopScanner(1);
    CHECK(reportCount == 0);
    Scanner::s_nScannerPlaybackState = 7;
    Scanner::s_pSound = &sound;
    Scanner::StopScanner(0);
    CHECK(Scanner::s_bStoppingScanner == 1); // stays set
    CHECK(stopForgetCount == 0);
    Scanner::StopScanner(1);
    CHECK(stopForgetCount == 1 && lastStopForget == &sound);
    CHECK(Scanner::s_pSound == nullptr);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    CHECK(reportCount == 1);
    ResetAll();
    Scanner::Reset(); // idle: finished once
    CHECK(reportCount == 1);
    Scanner::s_nScannerPlaybackState = 7;
    Scanner::s_pSound = &sound;
    Scanner::Reset(); // active: finished twice
    CHECK(reportCount == 3);
    CHECK(stopForgetCount == 1);
    ResetAll();
    Scanner::DisableScanner(0, 1);
    CHECK(Scanner::s_bScannerDisabled == 1);
    CHECK(reportCount == 0);
    Scanner::s_nScannerPlaybackState = 7;
    Scanner::DisableScanner(1, 1); // no controlling entity
    CHECK(Scanner::s_bStoppingScanner == 0);
    Scanner::s_pPSControlling = entity[0];
    Scanner::s_pSound = &sound;
    Scanner::DisableScanner(1, 0);
    CHECK(Scanner::s_bStoppingScanner == 1);
    CHECK(reportCount == 0);
    Scanner::DisableScanner(1, 1);
    CHECK(reportCount == 1);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    Scanner::EnableScanner();
    CHECK(Scanner::s_bScannerDisabled == 0);

    // AddAudioEvent: gates before zone lookup.
    ResetAll();
    entity[0]->AddAudioEvent(163, CRIME_HIT_COP, CVector(200, 200, 0));
    CHECK(randomCalls == 0);
    entity[0]->AddAudioEvent(164, CRIME_POSSESSION_GUN,
                             CVector(200, 200, 0));
    CHECK(randomCalls == 0);
    entity[0]->AddAudioEvent(164, MAX_CRIMES, CVector(200, 200, 0));
    CHECK(randomCalls == 0);
    zoneNull = true;
    entity[0]->AddAudioEvent(164, CRIME_HIT_COP, CVector(200, 200, 0));
    CHECK(randomCalls == 1);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    zoneNull = false;
    std::memcpy(&testZone.TextLabel, "ZZZZ", 5);
    entity[0]->AddAudioEvent(164, CRIME_HIT_COP, CVector(200, 200, 0));
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    std::memcpy(&testZone.TextLabel, "SAN_AND", 8); // sound -1
    entity[0]->AddAudioEvent(164, CRIME_HIT_COP, CVector(200, 200, 0));
    CHECK(Scanner::s_nScannerPlaybackState == 0);

    // AddAudioEvent: centre, on foot, no task.
    ResetAll();
    randomValue = 1; // instruction 5
    entity[0]->AddAudioEvent(164, CRIME_HIT_COP, CVector(200, 200, 0));
    CHECK(Scanner::s_nScannerPlaybackState == 2);
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[0], 0x96, 5));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[1], 0x97, 7));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[2], -1, -1));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[3], -1, -1));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[4], 0x93, 0)); // ALDEA
    CHECK(Scanner::s_SlotState[0] == 0);
    CHECK(Scanner::s_SlotState[2] == 1);
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[0], -1, -1));
    CHECK(Scanner::s_pPSControlling == entity[0]);
    CHECK(Scanner::s_nPlaybackStartTime == 102000);
    // Busy gate runs after computing (random still called).
    entity[0]->AddAudioEvent(164, CRIME_HIT_COP, CVector(200, 200, 0));
    CHECK(randomCalls == 2);

    // Directions: north-east / south-west / north-centre.
    ResetAll();
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(350, 350, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[2], 0x95, 2));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[3], 0x95, 1));
    ResetAll();
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(50, 50, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[2], 0x95, 3));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[3], 0x95, 4));
    ResetAll();
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 350, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[2], 0x95, 2));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[3], 0x95, 0));
    // Area without directions (SUNMA, index 7, sound 7).
    ResetAll();
    std::memcpy(&testZone.TextLabel, "SUNMA", 6);
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(350, 350, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[2], -1, -1));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[4], 0x93, 7));
    // Duplicate label CALT: first match (index 17, sound 17).
    ResetAll();
    std::memcpy(&testZone.TextLabel, "CALT", 5);
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotFirst[4], 0x93, 17));

    // On foot swimming / jetpack.
    ResetAll();
    swimTask = pedBuf;
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[0], 0x96, 7));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[4], 0x96, 2));
    ResetAll();
    jetPackTask = pedBuf;
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[4], 0x96, 4));
    // Player 2's wanted matches entity[1] and overwrites ped.
    ResetAll();
    pedResult[1] = pedBuf;
    swimTask = pedBuf;
    entity[1]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(Scanner::s_pPSControlling == entity[1]);
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[4], 0x96, 2));
    // No wanted matches: no player ped.
    ResetAll();
    wantedResult[0] = nullptr;
    wantedResult[1] = nullptr;
    swimTask = pedBuf;
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[0], -1, -1));

    // In vehicle: type 0, colour 1 -> colour sound 14.
    ResetAll();
    At<uint8>(pedBuf, 0x585) = 1;
    At<void*>(pedBuf, 0x708) = vehicleBuf;
    At<int8>(vehicleBuf, 0x248) = 0;
    At<uint8>(vehicleBuf, 0x574) = 1;
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[0], 0x96, 7));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[1], 0x96, 1));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[3], 0x94, 14));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[4], 0x98, 34));
    // Remap overrides colour; slow type 37 -> sound 3.
    ResetAll();
    At<uint8>(pedBuf, 0x585) = 1;
    At<void*>(pedBuf, 0x708) = vehicleBuf;
    At<int8>(vehicleBuf, 0x248) = 37;
    remapIndex = 2;
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[1], 0x96, 3));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[3], 0x94, 4));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[4], 0x98, 29));
    // Colour 6 / out of range -> no colour slot. Type 5 -> none.
    ResetAll();
    At<uint8>(pedBuf, 0x585) = 1;
    At<void*>(pedBuf, 0x708) = vehicleBuf;
    At<int8>(vehicleBuf, 0x248) = 0;
    At<uint8>(vehicleBuf, 0x574) = 6;
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[3], -1, -1));
    ResetAll();
    At<uint8>(pedBuf, 0x585) = 1;
    At<void*>(pedBuf, 0x708) = vehicleBuf;
    At<int8>(vehicleBuf, 0x248) = 5;
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(SlotEq(Scanner::s_ScannerSlotSecond[0], -1, -1));
    // Disabled gate after computing.
    ResetAll();
    Scanner::s_bScannerDisabled = 1;
    entity[0]->AddAudioEvent(164, CRIME_HIT_PED, CVector(200, 200, 0));
    CHECK(randomCalls == 1);
    CHECK(Scanner::s_nScannerPlaybackState == 0);

    // Destructor: controlling + active stops playback.
    ResetAll();
    Scanner::s_pPSControlling = entity[0];
    Scanner::s_nScannerPlaybackState = 7;
    Scanner::s_pSound = &sound;
    entity[0]->~Scanner();
    CHECK(stopForgetCount == 1);
    CHECK(Scanner::s_nScannerPlaybackState == 0);
    CHECK(reportCount == 1);
    // Destructor: not controlling does nothing to statics.
    ResetAll();
    Scanner::s_pPSControlling = entity[0];
    Scanner::s_nScannerPlaybackState = 7;
    entity[1]->~Scanner();
    CHECK(Scanner::s_nScannerPlaybackState == 7);
    CHECK(reportCount == 0);

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
