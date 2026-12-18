// Host tests for CAEPedSpeechAudioEntity (reversed, not verified).
// Stubs for not-yet-reversed externals are strong; stubs for symbols
// already reversed elsewhere in the repo are weak.
#include "../source/game/Audio/AEPedSpeechAudioEntity.h"
#include "../source/game/Core/Timer.h"

#include <cstdio>
#include <cstring>
#include <new>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

// --- Controllable stub state ---
static int32 g_randQueue[64];
static int g_randCount = 0;
static int g_randIndex = 0;
static uint8 g_probability = 1;
static uint8 g_alive = 1;
static uint8 g_veryBusy = 0;
static uint8 g_loaded = 1;
static void* g_player = nullptr;
static void* g_vehicleOfPlayer = nullptr;
static float g_stats[128] = {};
static int32 g_scriptBank = 4;
static int32 g_scriptSound = 9;
static int g_loadCalls = 0;
static int16 g_loadBankSlot = -1;
static CAESound* g_requestResult = nullptr;
static uint16 g_scratchEnvironment = 0;
static float g_scratchVolume = 0;
static float g_scratchRollOff = 0;
static int g_facialStops = 0;
static int g_facialRequests = 0;
static int g_stopForget = 0;
static int g_stopSound = 0;
static int g_setPosition = 0;
static int g_incrementVoice = 0;
static int32 g_city = 1;
static uint32 g_upperKey = 0;
static int32 g_memberCount = 0;
static void* g_member = nullptr;
static uint8 g_pedTalking = 0;
static uint8 g_canHold = 1;

template <typename T>
static T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// --- Stub classes (mangled names must match the .cpp) ---
class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max);
    static uint8 ResolveProbability(float probability);
    static void* FindVehicleOfPlayer();
    static void GetBankAndSoundFromScriptSlotAudioEvent(
        int32* scriptID, int32* bank, int32* sound, int32 a);
};
int32 CAEAudioUtility::GetRandomNumberInRange(int32 min, int32) {
    if (g_randIndex < g_randCount)
        return g_randQueue[g_randIndex++];
    return min;
}
uint8 CAEAudioUtility::ResolveProbability(float) {
    return g_probability;
}
void* CAEAudioUtility::FindVehicleOfPlayer() {
    return g_vehicleOfPlayer;
}
void CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
    int32*, int32* bank, int32* sound, int32) {
    *bank = g_scriptBank;
    *sound = g_scriptSound;
}
class CStats {
public:
    static float GetStatValue(uint16 stat);
};
__attribute__((weak)) float CStats::GetStatValue(uint16 s) {
    return g_stats[s];
}
class CStreaming {
public:
    static int32 ms_numModelsRequested;
    static uint8 IsVeryBusy();
};
int32 CStreaming::ms_numModelsRequested = 0;
__attribute__((weak)) uint8 CStreaming::IsVeryBusy() {
    return g_veryBusy;
}
class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char* str);
};
uint32 CKeyGen::GetUppercaseKey(const char*) { return g_upperKey; }
class CPedModelInfo {
public:
    void IncrementVoice();
};
__attribute__((weak)) void CPedModelInfo::IncrementVoice() {
    ++g_incrementVoice;
}
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[20000];
};
void* CModelInfo::ms_modelInfoPtrs[20000] = {};
class CPed {
public:
    uint8 GetPedTalking();
    uint8 CanPedHoldConversation();
    uint8 IsAlive() const;
};
__attribute__((weak)) uint8 CPed::GetPedTalking() {
    return g_pedTalking;
}
__attribute__((weak)) uint8 CPed::CanPedHoldConversation() {
    return g_canHold;
}
__attribute__((weak)) uint8 CPed::IsAlive() const { return g_alive; }
class CTaskManager {
public:
    void* GetTaskSecondary(int32 slot) const;
};
void* CTaskManager::GetTaskSecondary(int32) const {
    return reinterpret_cast<void*>(0x1000);
}
class CTaskComplexFacial {
public:
    void StopAll();
    void SetRequest(int32 a, int32 b, int32 c, int32 d);
};
void CTaskComplexFacial::StopAll() { ++g_facialStops; }
void CTaskComplexFacial::SetRequest(int32, int32, int32, int32) {
    ++g_facialRequests;
}
class CAEAudioHardware {
public:
    void LoadSound(uint16 bank, uint16 sound, int16 bankSlot);
    uint8 IsSoundLoaded(uint16 bank, uint16 sound, int16 bankSlot);
};
void CAEAudioHardware::LoadSound(uint16, uint16, int16 bankSlot) {
    ++g_loadCalls;
    g_loadBankSlot = bankSlot;
}
uint8 CAEAudioHardware::IsSoundLoaded(uint16, uint16, int16) {
    return g_loaded;
}
CAEAudioHardware AEAudioHardware;
class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
};
CAESound* CAESoundManager::RequestNewSound(CAESound* scratch) {
    g_scratchEnvironment = scratch->m_Environment;
    g_scratchVolume = scratch->m_EmittedVolume;
    g_scratchRollOff = scratch->m_RollOffFactor;
    return g_requestResult;
}
CAESoundManager AESoundManager;
CPed* FindPlayerPed(int32 player);
__attribute__((weak)) CPed* FindPlayerPed(int32) {
    return static_cast<CPed*>(g_player);
}
class CGameLogic {
public:
    static uint8 GameState;
    static int32 FindCityClosestToPoint(CVector point);
};
uint8 CGameLogic::GameState = 0;
int32 CGameLogic::FindCityClosestToPoint(CVector) { return g_city; }
class CWeather {
public:
    static float UnderWaterness;
};
float CWeather::UnderWaterness = 0;
class CTheScripts {
public:
    static int32 LastMissionPassedTime;
};
int32 CTheScripts::LastMissionPassedTime = -1;
class CPedGroupMembership {
public:
    int32 CountMembersExcludingLeader() const;
    CPed* GetMember(int32 index) const;
};
int32 CPedGroupMembership::CountMembersExcludingLeader() const {
    return g_memberCount;
}
CPed* CPedGroupMembership::GetMember(int32) const {
    return static_cast<CPed*>(g_member);
}
class CPedGroups {
public:
    static uint8 ms_groups[0x4A0 * 8];
};
uint8 CPedGroups::ms_groups[0x4A0 * 8] = {};

extern uint8 TheCamera[] asm("TheCamera");
uint8 TheCamera[0x1000] = {};

// Base/sound definitions the header only declares.
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() = default;
static int8 g_eventVolumes[128] = {};
int8* CAEAudioEntity::m_pAudioEventVolumes = g_eventVolumes;
__attribute__((weak)) CPlayerPed* CAEVehicleAudioEntity::
    s_pPlayerAttachedForRadio = nullptr;
void CAESound::Initialise(int16, int16, CAEAudioEntity*, CVector,
                          float volume, float rollOff, float, float,
                          uint8, uint16, float, int16) {
    m_EmittedVolume = volume;
    m_RollOffFactor = rollOff;
}
void CAESound::SetPosition(CVector) { ++g_setPosition; }
void CAESound::StopSound() { ++g_stopSound; }
void CAESound::StopSoundAndForget() { ++g_stopForget; }
CAESound::~CAESound() = default;

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 100000;
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;

// --- Lookup tables (non-const here so tests can craft entries) ---
extern "C" {
int16 gSpeechContextLookup[360][8] = {};
uint8 gGenSpeechLookup[103][209][2] = {};
int16 gEmgSpeechLookup[34][46][2] = {};
int16 gPlySpeechLookup[111][20][2] = {};
int16 gGngSpeechLookup[112][52][2] = {};
int16 gGfdSpeechLookup[120][18][2] = {};
int16 gPainLookup[22][3][2] = {};
int16 gGenSpeechVoiceToBankLookup[209] = {};
int16 gEmgSpeechVoiceToBankLookup[46] = {};
int16 gPlySpeechVoiceToBankLookup[20] = {};
int16 gGngSpeechVoiceToBankLookup[52] = {};
int16 gGfdSpeechVoiceToBankLookup[18] = {};
int16 gPainVoiceToBankLookup[3] = {};
char gGenSpeechVoiceLookup[209][20] = {};
char gEmgSpeechVoiceLookup[46][20] = {};
char gPlySpeechVoiceLookup[20][20] = {};
char gGngSpeechVoiceLookup[52][20] = {};
char gGfdSpeechVoiceLookup[18][20] = {};
char gSpecialPedVoiceNameLookup[45][20] = {};
int16 gSpecialPedVoiceLookup[45][3] = {};
int32 tempTimeOffset = 0;
extern uint32 gGlobalSpeechContextNextPlayTime[360];
}

using E = CAEPedSpeechAudioEntity;

static void SetContext(int row, int16 ctx, int16 gen, int16 emg,
                       int16 ply, int16 gng, int16 gfd,
                       int16 repeat) {
    gSpeechContextLookup[row][0] = ctx;
    gSpeechContextLookup[row][1] = gen;
    gSpeechContextLookup[row][2] = emg;
    gSpeechContextLookup[row][3] = ply;
    gSpeechContextLookup[row][4] = gng;
    gSpeechContextLookup[row][5] = gfd;
    gSpeechContextLookup[row][6] = repeat;
}

alignas(16) static uint8 g_ped[0x1000];
alignas(16) static uint8 g_ped2[0x1000];
alignas(16) static uint8 g_modelInfo[0x100];

int main() {
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_ped2, 0, sizeof(g_ped2));
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    Field<void*>(g_ped, 0x538) = g_ped; // fake task manager
    SetContext(0, 10, 5, -1, 7, -1, -1, 1000);
    SetContext(1, 45, 5, -1, -1, -1, -1, 500);
    SetContext(2, 169, 5, -1, -1, -1, -1, 500);
    SetContext(3, 340, 0, 0, 0, 0, 0, 2000);
    SetContext(4, 48, 5, -1, -1, -1, -1, 500);
    SetContext(5, 55, -1, -1, -1, -1, -1, 500);
    gSpeechContextLookup[359][0] = -1;
    gGenSpeechLookup[5][0][0] = 10;
    gGenSpeechLookup[5][0][1] = 12;
    gGenSpeechVoiceToBankLookup[0] = 7;
    gPainLookup[0][2][0] = 3;
    gPainLookup[0][2][1] = 4;
    gPainVoiceToBankLookup[2] = 9;
    gPlySpeechLookup[7][10][0] = 1;
    gPlySpeechLookup[7][10][1] = 1;
    gPlySpeechVoiceToBankLookup[10] = 3;
    std::strcpy(gGenSpeechVoiceLookup[2], "VOICE_GEN_2");
    std::strcpy(gSpecialPedVoiceNameLookup[0], "SPECIAL_ONE");
    gSpecialPedVoiceLookup[0][0] = 11;
    gSpecialPedVoiceLookup[0][1] = 3;
    reinterpret_cast<uint8*>(gSpecialPedVoiceLookup[0])[4] = 1;
    g_eventVolumes[52] = -4;
    g_eventVolumes[53] = -2;

    // Ctor: only the observed fields are initialised.
    E entity;
    entity.m_VoiceID = 0;
    entity.m_bFemale = 0;
    CHECK(entity.m_fEventVolume == -100.0f);
    CHECK(entity.b_Initialised == 0 && entity.m_PedType == 0);
    CHECK(entity.m_SoundID == -1 && entity.m_PedSpeechSlotID == -1);
    CHECK(entity.m_LastUsedGlobalSpeechContext == -1);
    CHECK(entity.GetPedType() == -1);
    CHECK(entity.IsPedFemaleForAudio() == 0);

    // Context helpers.
    CHECK(entity.IsGlobalContextPain(340) == 1);
    CHECK(entity.IsGlobalContextPain(358) == 1);
    CHECK(entity.IsGlobalContextPain(359) == 0);
    CHECK(entity.IsGlobalContextImportantForInterupting(13) == 1);
    CHECK(entity.IsGlobalContextImportantForInterupting(126) == 1);
    CHECK(entity.IsGlobalContextImportantForInterupting(10) == 0);
    CHECK(entity.IsGlobalContextImportantForWidescreen(116) == 1);
    CHECK(entity.IsGlobalContextImportantForWidescreen(10) == 0);
    CHECK(entity.IsGlobalContextImportantForStreaming(60) == 1);
    CHECK(entity.IsGlobalContextImportantForStreaming(10) == 0);
    CHECK(entity.IsGlobalContextUberImportant(13) == 0);
    entity.m_PedType = 2;
    CHECK(entity.IsGlobalContextImportantForWidescreen(10) == 1);
    entity.m_PedType = 0;
    CHECK(entity.GetRepeatTime(10) == 1000);
    CHECK(entity.GetRepeatTime(999) == 0);
    CHECK(entity.GetSpecificSpeechContext(10, 0) == 5);
    CHECK(entity.GetSpecificSpeechContext(10, 6) == -1);

    // StaticInitialise / Reset (double randomisation, rand = min).
    E::s_ConversationLength = 77;
    E::StaticInitialise();
    CHECK(E::s_PedSpeechSlots[0].m_InUse == 0);
    CHECK(E::s_PedSpeechSlots[5].m_SoundID == -1);
    CHECK(E::s_PhraseMemory[0][0] == -1);
    CHECK(E::s_Conversation[0][0] == -1);
    CHECK(E::s_ConversationLength == 77); // untouched quirk
    CHECK(E::s_nCJBasicMood == -1);

    // Next-play times: global vs pain.
    entity.SetNextPlayTime(10);
    CHECK(entity.GetNextPlayTime(10) ==
          CTimer::m_snTimeInMilliseconds + 1001);
    entity.SetNextPlayTime(340);
    CHECK(entity.m_NextTimeCanSayPain[0] ==
          CTimer::m_snTimeInMilliseconds + 2001);
    CHECK(entity.GetNextPlayTime(999) == 0);

    // GetSoundAndBankIDs GEN + phrase memory.
    int16 specific = -1;
    CHECK(entity.GetSoundAndBankIDs(10, &specific) == 0);
    CHECK(specific == 5 && entity.m_SoundID == 10);
    CHECK(entity.m_BankID == 7);
    CHECK(E::s_PhraseMemory[0][0] == 10 &&
          E::s_PhraseMemory[0][1] == 7);
    // Pain, male voice 2.
    CHECK(entity.GetSoundAndBankIDs(340, &specific) == 0);
    CHECK(entity.m_SoundID == 3 && entity.m_BankID == 9);

    // AddSayEvent success (GEN, ctx 10).
    entity.b_Initialised = 1;
    entity.m_pGameEntity = reinterpret_cast<CEntity*>(g_ped);
    tempTimeOffset = 50;
    gGlobalSpeechContextNextPlayTime[10] = 0; // allow ctx 10
    g_loadCalls = 0;
    const int16 said = entity.AddSayEvent(52, 10, 25, 1.0f, 0, 0, 0);
    CHECK(said == 1); // sound 11 (10 in phrase memory), first 10
    CHECK(entity.m_bPlayingSpeech == 1);
    CHECK(entity.m_PedSpeechSlotID == 0);
    CHECK(E::s_PedSpeechSlots[0].m_InUse == 1);
    CHECK(E::s_PedSpeechSlots[0].m_StartPlaybackTime ==
          CTimer::m_snTimeInMilliseconds + 75);
    CHECK(g_loadCalls == 1 && g_loadBankSlot == 20);
    CHECK(entity.m_fEventVolume == -4.0f);
    CHECK(entity.GetPedTalking() == 1);
    // Already playing: ordinary context rejected.
    CHECK(entity.AddSayEvent(52, 10, 0, 1.0f, 0, 0, 0) == -1);

    // Service: loading -> waiting -> PlayLoadedSound.
    CAESound requested;
    g_requestResult = &requested;
    E::Service();
    CHECK(E::s_PedSpeechSlots[0].m_InUse == 2);
    CTimer::m_snTimeInMilliseconds += 100;
    E::Service();
    CHECK(E::s_PedSpeechSlots[0].m_InUse == 5);
    CHECK(entity.m_pSound == &requested);
    CHECK(g_scratchEnvironment == 6);
    CHECK(g_scratchRollOff == 2.0f);
    CHECK(g_facialRequests == 1);
    CHECK(E::s_bForceAudible == 1); // csinc quirk

    // UpdateParameters while playing, then finished.
    entity.UpdateParameters(&requested, 100);
    CHECK(g_setPosition == 1);
    entity.UpdateParameters(&requested, -1);
    CHECK(entity.m_bPlayingSpeech == 0);
    CHECK(entity.m_PedSpeechSlotID == -1);
    CHECK(E::s_PedSpeechSlots[0].m_InUse == 0);
    CHECK(g_facialStops >= 1);

    // Script speech.
    g_loadCalls = 0;
    entity.AddScriptSayEvent(53, 123, 0, 1, 0);
    CHECK(entity.m_bPlayingSpeech == 1);
    CHECK(entity.m_SoundID == 9 && entity.m_BankID == 4);
    CHECK(entity.m_LastUsedGlobalSpeechContext == -1);
    CHECK(g_loadCalls == 1);
    // StopCurrentSpeech on a reserved slot restores reservation.
    E::s_PedSpeechSlots[entity.m_PedSpeechSlotID]
        .m_ReservedForPedConversation = 1;
    entity.StopCurrentSpeech();
    CHECK(entity.m_bPlayingSpeech == 0);
    CHECK(E::s_PedSpeechSlots[1].m_InUse == 4);
    CHECK(E::s_PedSpeechSlots[1].m_ReservedForPedConversation == 1);
    E::s_PedSpeechSlots[1].Initialise();

    // CanPedSay / chat topics (6 -> ctx 55, unavailable here).
    CHECK(entity.CanPedSayGlobalContext(169) == 1);
    CHECK(entity.CanPedHoldConversation() == 1);
    CHECK(entity.WillPedChatAboutTopic(0) == 1);
    CHECK(entity.WillPedChatAboutTopic(6) == 0);
    CHECK(entity.WillPedChatAboutTopic(8) == 1);
    CHECK(entity.WillPedChatAboutTopic(99) == 0);
    entity.m_PedType = 4;
    CHECK(entity.CanPedSayGlobalContext(169) == 0);
    entity.m_PedType = 0;

    // Conversation reserve/request/release with embedded entities.
    E* speech1 = new (g_ped + 0x340) E();
    E* speech2 = new (g_ped2 + 0x340) E();
    speech1->b_Initialised = 1;
    speech2->b_Initialised = 1;
    Field<int16>(g_ped, 0x3FC) = 1;
    Field<int16>(g_ped2, 0x3FC) = 2;
    g_randQueue[0] = 2; // SetUpConversation choice 1..4
    g_randQueue[1] = 1; // good
    g_randQueue[2] = 2; // answer 163
    g_randCount = 3;
    g_randIndex = 0;
    CHECK(E::RequestPedConversation(
              reinterpret_cast<CPed*>(g_ped),
              reinterpret_cast<CPed*>(g_ped2)) == 1);
    CHECK(E::s_bPedConversationHappening == 1);
    CHECK(E::s_ConversationLength == 3);
    CHECK(E::s_Conversation[0][0] == 166);
    CHECK(E::s_Conversation[1][0] == 171);
    CHECK(E::s_Conversation[2][1] == 163);
    E::ReleasePedConversation();
    CHECK(E::s_bPedConversationHappening == 0);
    CHECK(E::s_pConversationPed1 == nullptr);
    g_randCount = 0;
    g_randIndex = 0;

    // Player conversation.
    g_player = g_ped2;
    CHECK(E::RequestPlayerConversation(
              reinterpret_cast<CPed*>(g_ped)) == 1);
    CHECK(E::s_bPlayerConversationHappening == 1);
    E::ReleasePlayerConversation();
    CHECK(E::s_bPlayerConversationHappening == 0);
    CHECK(E::s_pPlayerConversationPed == nullptr);
    g_player = nullptr;

    // Mood helpers.
    entity.SetCJMood(3, 5000, 1, 0, 0);
    CHECK(E::s_nCJBasicMood == -1); // 3 not in mask
    entity.SetCJMood(5, 5000, 1, 0, 0);
    CHECK(E::s_nCJBasicMood == 5);
    CHECK(E::s_nCJMoodOverrideTime ==
          CTimer::m_snTimeInMilliseconds + 5000);
    CHECK(entity.GetNextMoodToUse(0) == 1);
    CHECK(entity.GetNextMoodToUse(6) == 0);
    CHECK(entity.GetNextMoodToUse(8) == 4);
    CHECK(entity.GetNextMoodToUse(2) == 5);
    CHECK(entity.GetVoiceForMood(5) == 10);
    CHECK(entity.GetVoiceForMood(99) == 10);
    CHECK(E::GetCurrentCJMood() == 5); // no player
    CHECK(entity.GetSpeechContextVolumeOffset(337) == -6.0f);
    CHECK(entity.GetSpeechContextVolumeOffset(338) == -12.0f);
    CHECK(entity.GetSpeechContextVolumeOffset(357) == 3.0f);
    g_stats[21] = 0;
    g_stats[23] = 0;
    CHECK(entity.GetSpeechContextVolumeOffset(354) == -9.0f);
    g_stats[21] = 2000;
    CHECK(entity.GetSpeechContextVolumeOffset(354) == 0.0f);
    g_stats[21] = 0;
    g_stats[23] = 2000;
    CHECK(entity.GetSpeechContextVolumeOffset(355) == -21.0f);

    // Names / voices / special ped.
    char genName[] = "PED_TYPE_GANG";
    CHECK(E::GetAudioPedType(genName) == 3);
    char badName[] = "PED_TYPE_X";
    CHECK(E::GetAudioPedType(badName) == -1);
    char voiceName[] = "VOICE_GEN_2";
    CHECK(E::GetVoice(voiceName, 0) == 2);
    CHECK(E::GetVoice(voiceName, 5) == -1);
    g_upperKey = 4242;
    CHECK(entity.GetVoiceAndTypeForSpecialPed(4242) == 1);
    CHECK(entity.m_VoiceID == 11 && entity.m_PedType == 3);
    CHECK(entity.m_bFemale == 1);
    CHECK(entity.GetSexForSpecialPed(0) == 1);

    // Initialise from model info.
    Field<uint16>(g_modelInfo, 0x6C) = 0;
    Field<int16>(g_modelInfo, 0x72) = 0;
    Field<int32>(g_modelInfo, 0x54) = 22;
    CModelInfo::ms_modelInfoPtrs[7] = g_modelInfo;
    Field<int16>(g_ped, 0x32) = 7;
    E fromModel;
    fromModel.Initialise(reinterpret_cast<CEntity*>(g_ped));
    CHECK(fromModel.b_Initialised == 1);
    CHECK(fromModel.m_PedType == 0 && fromModel.m_VoiceID == 0);
    CHECK(fromModel.m_bFemale == 1);
    CHECK(g_incrementVoice == 1);
    fromModel.Terminate();
    CHECK(fromModel.b_Initialised == 0 && fromModel.m_PedType == -1);
    CHECK(fromModel.m_bFemale == 1); // untouched quirk

    // PlayLoadedSound with no sound available cleans up.
    entity.b_Initialised = 1;
    entity.m_PedType = 0;
    entity.m_pGameEntity = reinterpret_cast<CEntity*>(g_ped);
    entity.m_bPlayingSpeech = 1;
    entity.m_PedSpeechSlotID = 2;
    E::s_PedSpeechSlots[2].m_InUse = 2;
    g_requestResult = nullptr;
    entity.PlayLoadedSound();
    CHECK(entity.m_bPlayingSpeech == 0);
    CHECK(entity.m_PedSpeechSlotID == -1);
    CHECK(E::s_PedSpeechSlots[2].m_InUse == 0);

    // GetNumSlotsPlayingContext ignores slot 5.
    E::s_PedSpeechSlots[5].m_InUse = 5;
    E::s_PedSpeechSlots[5].m_GlobalSpeechContext = 10;
    CHECK(entity.GetNumSlotsPlayingContext(10) == 0);
    E::s_PedSpeechSlots[5].Initialise();

    // Disable/enable all + ped.
    E::DisableAllPedSpeech();
    CHECK(E::s_bAllSpeechDisabled == 1);
    E::EnableAllPedSpeech();
    CHECK(E::s_bAllSpeechDisabled == 0);
    entity.DisablePedSpeech(0);
    CHECK(entity.m_bSpeechDisabled == 1);
    entity.EnablePedSpeech();
    CHECK(entity.m_bSpeechDisabled == 0);

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
