// Host tests for CAEPedlessSpeechAudioEntity (reversed, not
// verified). Stubs for not-yet-reversed externals are strong;
// stubs for symbols already reversed elsewhere in the repo are
// weak.
#include "../source/game/Audio/AEPedlessSpeechAudioEntity.h"
#include "../source/game/Maths/Matrix.h" // ~CMatrix stub

#include <cstdio>
#include <cstring>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

template <typename T>
static T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// --- Controllable stub state ---
static uint8 g_probability = 1;
static int g_probabilityCalls = 0;
static int16 g_slot = 2;
static int16 g_soundReturn = 7;
static int g_loadCalls = 0;
static uint32 g_loadDelay = 0;
static int g_setNextCalls = 0;
static int16 g_setNextCtx = -1;
static int g_registerCalls = 0;
static int g_cleanUpCalls = 0;
static int g_stopForget = 0;
static int g_setPosition = 0;
static CVector g_setPositionValue;
static int g_matrixDtors = 0;
static CAESound* g_requestResult = nullptr;
static int16 g_scratchBankSlot = -1;
static int16 g_scratchSound = -1;
static float g_scratchVolume = 0;
static CVector g_scratchPosition;
static CEntity* g_registeredPhysical = nullptr;

// --- Strong stubs: not reversed yet (CAEAudioEntity has weak
// inert stubs in collision_stubs.cpp, CAEAudioUtility unmapped) ---
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() = default;
static int8 g_eventVolumes[128] = {};
int8* CAEAudioEntity::m_pAudioEventVolumes = g_eventVolumes;

class CAEAudioUtility {
public:
    static uint8 ResolveProbability(float probability);
};
uint8 CAEAudioUtility::ResolveProbability(float) {
    ++g_probabilityCalls;
    return g_probability;
}

// --- Weak stubs: already reversed elsewhere ---
__attribute__((weak)) CAEPedSpeechAudioEntity::
    CAEPedSpeechAudioEntity() {
    // Mirrors the observed base-ctor field writes.
    ScratchSound.m_pPhysicalEntity = nullptr;
    m_fEventVolume = -100.0f;
    b_Initialised = 0;
    m_PedType = 0;
    m_bPlayingSpeech = 0;
    m_bSpeechDisabled = 0;
    m_bSpeechDisabledForScriptSpeech = 0;
    m_pSound = nullptr;
    m_SoundID = -1;
    m_BankID = -1;
    m_PedSpeechSlotID = -1;
    m_pGameEntity = nullptr;
    m_LastUsedGlobalSpeechContext = -1;
}
__attribute__((weak)) uint8 CAEPedSpeechAudioEntity::
    s_bAllSpeechDisabled = 0;
__attribute__((weak)) uint8 CAEPedSpeechAudioEntity::
    s_bAPlayerSpeaking = 0;
__attribute__((weak)) CAEPedSpeechSlot CAEPedSpeechAudioEntity::
    s_PedSpeechSlots[6];
__attribute__((weak)) int16 CAEPedSpeechAudioEntity::
    CanWePlayGlobalSpeechContext(int16) {
    return g_slot;
}
__attribute__((weak)) int16 CAEPedSpeechAudioEntity::
    GetSoundAndBankIDs(int16, int16* specific) {
    *specific = 3;
    m_SoundID = 11;
    m_BankID = 22;
    return g_soundReturn;
}
__attribute__((weak)) void CAEPedSpeechAudioEntity::
    LoadAndPlaySpeech(uint32 delay) {
    ++g_loadCalls;
    g_loadDelay = delay;
}
__attribute__((weak)) void CAEPedSpeechAudioEntity::
    SetNextPlayTime(int16 ctx) {
    ++g_setNextCalls;
    g_setNextCtx = ctx;
}
__attribute__((weak)) CPlayerPed* CAEVehicleAudioEntity::
    s_pPlayerAttachedForRadio = nullptr;
// Base virtuals (weak): also emit the base vtable/typeinfo.
__attribute__((weak)) void CAEPedSpeechAudioEntity::
    UpdateParameters(CAESound*, int16) {}
__attribute__((weak)) void CAEPedSpeechAudioEntity::
    AddScriptSayEvent(int32, int32, uint8, uint8, uint8) {}
__attribute__((weak)) void CAEPedSpeechAudioEntity::Terminate() {}
__attribute__((weak)) void CAEPedSpeechAudioEntity::
    PlayLoadedSound() {}
__attribute__((weak)) int16 CAEPedSpeechAudioEntity::
    GetAllocatedVoice() {
    return -1;
}
__attribute__((weak)) uint8 CAEPedSpeechAudioEntity::
    WillPedChatAboutTopic(int16) {
    return 0;
}
__attribute__((weak)) int16 CAEPedSpeechAudioEntity::GetPedType() {
    return -1;
}
__attribute__((weak)) uint8 CAEPedSpeechAudioEntity::
    IsPedFemaleForAudio() {
    return 0;
}

class CGameLogic {
public:
    static uint8 GameState;
};
__attribute__((weak)) uint8 CGameLogic::GameState = 0;
class CStreaming {
public:
    static int32 ms_numModelsRequested;
};
__attribute__((weak)) int32 CStreaming::ms_numModelsRequested = 0;

extern uint8 TheCamera[] asm("TheCamera");
__attribute__((weak)) uint8 TheCamera[0x1000] = {};

class CEntity {
public:
    void RegisterReference(CEntity** ref);
    void CleanUpOldReference(CEntity** ref);
};
__attribute__((weak)) void CEntity::RegisterReference(CEntity**) {
    ++g_registerCalls;
}
__attribute__((weak)) void CEntity::CleanUpOldReference(CEntity**) {
    ++g_cleanUpCalls;
}

__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity*, CVector position,
    float volume, float, float, float, uint8, uint16, float,
    int16) {
    g_scratchBankSlot = bankSlot;
    g_scratchSound = sound;
    g_scratchPosition = position;
    g_scratchVolume = volume;
    m_EmittedVolume = volume;
}
__attribute__((weak)) void CAESound::SetPosition(CVector position) {
    ++g_setPosition;
    g_setPositionValue = position;
}
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++g_stopForget;
}
__attribute__((weak)) void CAESound::RegisterWithPhysicalEntity(
    CEntity* entity) {
    g_registeredPhysical = entity;
}
__attribute__((weak)) CAESound::~CAESound() = default;

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
};
__attribute__((weak)) CAESound* CAESoundManager::RequestNewSound(
    CAESound*) {
    return g_requestResult;
}
__attribute__((weak)) CAESoundManager AESoundManager;

__attribute__((weak)) CMatrix::~CMatrix() { ++g_matrixDtors; }

using E = CAEPedlessSpeechAudioEntity;
using B = CAEPedSpeechAudioEntity;

alignas(16) static uint8 g_entityBuf[0x100];
alignas(16) static uint8 g_entityBuf2[0x100];

static CEntity* FakeEntity(uint8* buf, float x, float y, float z) {
    std::memset(buf, 0, 0x100);
    Field<void*>(buf, 0x18) = nullptr; // no matrix: inline vector
    Field<CVector>(buf, 0x08) = CVector(x, y, z);
    return reinterpret_cast<CEntity*>(buf);
}

int main() {
    g_eventVolumes[52] = -4;
    CEntity* entity = FakeEntity(g_entityBuf, 10.0f, 0.0f, 0.0f);
    CEntity* entity2 = FakeEntity(g_entityBuf2, 0.0f, 0.0f, 0.0f);
    std::memset(TheCamera, 0, 0x1000);

    // Ctor + trivial overrides.
    E e;
    CHECK(e.b_Initialised == 0 && e.m_PedType == 0);
    CHECK(e.m_fEventVolume == -100.0f);
    CHECK(e.m_SoundID == -1 && e.m_PedSpeechSlotID == -1);
    CHECK(e.GetAllocatedVoice() == -1);
    CHECK(e.WillPedChatAboutTopic(5) == 0);
    CHECK(e.GetPedType() == -1);
    CHECK(e.IsPedFemaleForAudio() == 0);
    e.AddScriptSayEvent(52, 1, 1, 1, 1); // empty, must not crash

    // AddSayEvent before Initialise fails.
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    CHECK(e.AddSayEvent(52, 173, nullptr, 0, 1.0f, 0, 0, 0) == -1);

    // Initialise: ped type 4, voice/IDs untouched (quirk).
    e.m_VoiceID = 99;
    e.m_SoundID = 55;
    e.m_NextTimeCanSayPain[0] = 123;
    e.Initialise();
    CHECK(e.b_Initialised == 1 && e.m_PedType == 4);
    CHECK(e.m_VoiceID == 99 && e.m_SoundID == 55);
    CHECK(e.m_NextTimeCanSayPain[0] == 0);
    CHECK(e.m_pEntityAttachedTo == nullptr);
    CHECK(e.GetPedType() == -1); // still -1 when initialised

    // Happy path: ctx 174, volume parameter ignored.
    g_slot = 2;
    g_soundReturn = 7;
    CHECK(e.AddSayEvent(52, 174, entity, 250, 9.0f, 0, 1, 0) == 7);
    CHECK(e.m_PedType == 4 && e.m_VoiceID == 10);
    CHECK(e.m_bPlayingSpeech == 1 && e.m_PedSpeechSlotID == 2);
    CHECK(e.m_bForceAudible == 1 && e.m_bFrontEnd == 0);
    CHECK(e.m_fEventVolume == -4.0f); // volumes[52], not 9.0
    CHECK(e.m_LastUsedGlobalSpeechContext == 174);
    CHECK(e.m_pEntityAttachedTo == entity);
    CHECK(g_registerCalls == 1);
    CHECK(g_setNextCalls == 1 && g_setNextCtx == 174);
    CHECK(g_loadCalls == 1 && g_loadDelay == 250);

    // Already playing: rejected.
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);

    // PlayLoadedSound (non-front-end): fixed volume 12, env 0x86,
    // roll-off 3.5, bank slot 20+2, entity detached afterwards.
    CAESound playing;
    g_requestResult = &playing;
    e.PlayLoadedSound();
    CHECK(g_scratchBankSlot == 22 && g_scratchSound == 11);
    CHECK(g_scratchVolume == 12.0f);
    CHECK(g_scratchPosition.x == 10.0f);
    CHECK(e.ScratchSound.m_Environment == 0x86);
    CHECK(e.ScratchSound.m_RollOffFactor == 3.5f);
    CHECK(e.ScratchSound.m_EmittedVolume == 3.0f); // force audible
    CHECK(g_registeredPhysical == entity);
    CHECK(e.m_pEntityAttachedTo == nullptr);
    CHECK(g_cleanUpCalls == 1);
    CHECK(e.m_pSound == &playing);
    CHECK(B::s_PedSpeechSlots[2].m_InUse == 5);
    CHECK(B::s_PedSpeechSlots[2].m_pSound == &playing);

    // UpdateParameters while playing: follows attached entity
    // only for event-52 sounds; dead CMatrix dtor runs.
    e.m_pEntityAttachedTo = entity2;
    CAESound sound;
    sound.m_AudioEvent = 52;
    const int dtorsBefore = g_matrixDtors;
    e.UpdateParameters(&sound, 100);
    CHECK(g_matrixDtors == dtorsBefore + 1);
    CHECK(g_setPosition == 1);
    sound.m_AudioEvent = 53;
    e.UpdateParameters(&sound, 100);
    CHECK(g_setPosition == 1); // wrong event: no follow
    e.m_bFrontEnd = 1;
    sound.m_AudioEvent = 52;
    e.UpdateParameters(&sound, 100);
    CHECK(g_setPosition == 1); // front-end: no follow
    e.m_bFrontEnd = 0;

    // UpdateParameters(-1): slot freed, fields reset.
    e.UpdateParameters(&sound, -1);
    CHECK(e.m_bPlayingSpeech == 0);
    CHECK(B::s_PedSpeechSlots[2].m_InUse == 0);
    CHECK(e.m_pSound == nullptr && e.m_SoundID == -1);
    CHECK(e.m_BankID == -1 && e.m_PedSpeechSlotID == -1);
    CHECK(e.m_bForceAudible == 0);

    // Rejection paths (entity still attached from above).
    e.m_pEntityAttachedTo = nullptr;
    CHECK(e.AddSayEvent(51, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    CHECK(e.AddSayEvent(52, 172, entity, 0, 1.0f, 0, 0, 0) == -1);
    CHECK(e.AddSayEvent(52, 176, entity, 0, 1.0f, 0, 0, 0) == -1);
    g_probability = 0;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    g_probability = 1;
    CGameLogic::GameState = 2;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    CGameLogic::GameState = 0;
    B::s_bAllSpeechDisabled = 1;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    B::s_bAllSpeechDisabled = 0;
    e.m_bSpeechDisabled = 1;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    e.m_bSpeechDisabledForScriptSpeech = 1;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 1, 0, 0) == -1);
    e.m_bSpeechDisabledForScriptSpeech = 0;
    // overrideSilence bypasses m_bSpeechDisabled; far entity
    // (distSqr 10000 > 3600) still rejected, but ped type/voice
    // were already forced.
    CEntity* far = FakeEntity(g_entityBuf2, 100.0f, 0.0f, 0.0f);
    e.m_PedType = 0;
    e.m_VoiceID = 0;
    CHECK(e.AddSayEvent(52, 175, far, 0, 1.0f, 1, 0, 0) == -1);
    CHECK(e.m_PedType == 4 && e.m_VoiceID == 10);
    e.m_bSpeechDisabled = 0;
    // Streaming gate needs both conditions.
    CStreaming::ms_numModelsRequested = 16;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == 7);
    e.m_bPlayingSpeech = 0;
    e.m_pEntityAttachedTo = nullptr;
    CAEVehicleAudioEntity::s_pPlayerAttachedForRadio =
        reinterpret_cast<CPlayerPed*>(entity);
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    CAEVehicleAudioEntity::s_pPlayerAttachedForRadio = nullptr;
    CStreaming::ms_numModelsRequested = 0;
    // Wide-screen gate: ped type 4 bypasses; type 0 + ctx 173
    // is rejected, type 0 + ctx 13 passes the gate (then fails
    // the 173..175 range check).
    TheCamera[0x43] = 1;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == 7);
    e.m_bPlayingSpeech = 0;
    e.m_pEntityAttachedTo = nullptr;
    e.m_PedType = 0;
    const int probBefore = g_probabilityCalls;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    CHECK(g_probabilityCalls == probBefore); // gated before it
    CHECK(e.AddSayEvent(52, 13, entity, 0, 1.0f, 0, 0, 0) == -1);
    CHECK(g_probabilityCalls == probBefore + 1);
    TheCamera[0x43] = 0;
    // No free slot / no sound.
    g_slot = -1;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    g_slot = 1;
    g_soundReturn = -1;
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 0) == -1);
    g_soundReturn = 7;

    // Front-end PlayLoadedSound: volume 3, env 0x387, position
    // (0,1,0); RequestNewSound failure frees the slot.
    CHECK(e.AddSayEvent(52, 173, entity, 0, 1.0f, 0, 0, 1) == 7);
    CHECK(e.m_bFrontEnd == 1 && e.m_PedSpeechSlotID == 1);
    B::s_PedSpeechSlots[1].m_InUse = 3;
    g_requestResult = nullptr;
    e.PlayLoadedSound();
    CHECK(g_scratchVolume == 3.0f);
    CHECK(g_scratchPosition.x == 0.0f && g_scratchPosition.y == 1.0f);
    CHECK(e.ScratchSound.m_Environment == 0x387);
    CHECK(e.m_pSound == nullptr && e.m_bPlayingSpeech == 0);
    CHECK(e.m_PedSpeechSlotID == -1);
    CHECK(B::s_PedSpeechSlots[1].m_InUse == 0);
    CHECK(e.m_pEntityAttachedTo == nullptr);

    // PlayLoadedSound with nothing attached stops current speech.
    e.m_bPlayingSpeech = 1;
    e.m_PedSpeechSlotID = 3;
    B::s_PedSpeechSlots[3].m_InUse = 5;
    e.m_pSound = &playing;
    const int forgetBefore = g_stopForget;
    e.PlayLoadedSound();
    CHECK(g_stopForget == forgetBefore + 1);
    CHECK(e.m_bPlayingSpeech == 0 && e.m_PedSpeechSlotID == -1);
    CHECK(B::s_PedSpeechSlots[3].m_InUse == 0);

    // StopCurrentSpeech guards.
    e.StopCurrentSpeech(); // not playing: no-op
    CHECK(g_stopForget == forgetBefore + 1);

    // Terminate: resets identity fields, detaches entity,
    // leaves front-end/force-audible/last-context untouched.
    e.m_bPlayingSpeech = 1;
    e.m_PedSpeechSlotID = 4;
    B::s_PedSpeechSlots[4].m_InUse = 5;
    e.m_pSound = &playing;
    e.m_pEntityAttachedTo = entity;
    e.m_bFrontEnd = 1;
    e.m_bForceAudible = 1;
    e.m_LastUsedGlobalSpeechContext = 173;
    const int cleanBefore = g_cleanUpCalls;
    e.Terminate();
    CHECK(g_stopForget == forgetBefore + 2);
    CHECK(e.b_Initialised == 0 && e.m_bPlayingSpeech == 0);
    CHECK(e.m_PedType == -1 && e.m_VoiceID == -1);
    CHECK(e.m_SoundID == -1 && e.m_BankID == -1);
    CHECK(e.m_PedSpeechSlotID == -1);
    CHECK(e.m_fEventVolume == -100.0f);
    CHECK(e.m_pSound == nullptr && e.m_pGameEntity == nullptr);
    CHECK(e.m_pEntityAttachedTo == nullptr);
    CHECK(g_cleanUpCalls == cleanBefore + 1);
    CHECK(e.m_bFrontEnd == 1 && e.m_bForceAudible == 1);
    CHECK(e.m_LastUsedGlobalSpeechContext == 173);
    CHECK(B::s_PedSpeechSlots[4].m_InUse == 0);

    if (g_failures == 0)
        std::printf("all pedless speech tests passed\n");
    return g_failures ? 1 : 0;
}
