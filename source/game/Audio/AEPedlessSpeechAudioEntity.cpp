// CAEPedlessSpeechAudioEntity — see AEPedlessSpeechAudioEntity.h
// for layout, provenance and integration conflicts.
// Reimplemented from the arm64 disassembly of the locked target
// build; address of each function is noted at its definition.
// Status: reversed, NOT yet verified on device.
//
// Differences from the base CAEPedSpeechAudioEntity kept as
// observed (TERAMATI): no facial-task or conversation-slot
// handling anywhere; PlayLoadedSound plays through the member
// ScratchSound at a fixed volume (3.0 front-end, 12.0
// otherwise, m_fEventVolume unused) with roll-off 3.5 and
// environment 0x387/0x86; UpdateParameters only follows
// m_pEntityAttachedTo for sounds whose m_AudioEvent is 52.
// SetNextPlayTime/StopCurrentSpeech are inlined at some call
// sites in the original; the out-of-line calls below have
// identical semantics (checked against the inlined code).

#include "AEPedlessSpeechAudioEntity.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#include "../Core/Entity.h" // CEntity Register/CleanUpOldReference
#pragma GCC diagnostic pop
#include "../Maths/Matrix.h" // CMatrix local in UpdateParameters

#include <cstring>

namespace {

// CPlaceable position: matrix at +0x18, translation at
// matrix+0x30, or the inline vector at +0x08 when there is no
// matrix (TERAMATI, same pattern as the base TU).
CVector PositionOf(const void* entity) {
    const void* matrix = *reinterpret_cast<void* const*>(
        static_cast<const uint8*>(entity) + 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x08;
    return *reinterpret_cast<const CVector*>(base);
}

float DistSqr(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

} // namespace

// --- Externals (original mangled names; not reversed yet) ---

class CAEAudioUtility {
public:
    static uint8 ResolveProbability(float probability); // 0x46DC60
};

class CGameLogic {
public:
    static uint8 GameState; // 0x982111
};

class CStreaming {
public:
    static int32 ms_numModelsRequested; // 0x9729D8
};

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
};
extern CAESoundManager AESoundManager asm("AESoundManager");

extern uint8 TheCamera[] asm("TheCamera"); // +0x43 wide-screen byte

// 0x47907C. The base ctor is inlined here in the original and
// writes exactly the same fields; SoundPtrs (both), m_VoiceID,
// m_bFemale, m_bFrontEnd, m_bForceAudible,
// m_NextTimeCanSayPain and m_pEntityAttachedTo are left
// untouched (quirk, TERAMATI).
CAEPedlessSpeechAudioEntity::CAEPedlessSpeechAudioEntity() {}

// 0x4790C4
int16 CAEPedlessSpeechAudioEntity::AddSayEvent(
    int32 event, int16 globalSpeechContext, CEntity* entity,
    uint32 startTimeDelay, float volume, uint8 overrideSilence,
    uint8 forceAudible, uint8 frontEnd) {
    if (!entity || !b_Initialised || s_bAllSpeechDisabled ||
        m_bSpeechDisabledForScriptSpeech)
        return -1;
    // Wide-screen gate: ped types 2/4 bypass it, other types
    // only pass contexts 13/15/116 (TERAMATI; Initialise sets
    // m_PedType=4, so the gate is normally bypassed — quirk).
    if (TheCamera[0x43] && m_PedType != 2 && m_PedType != 4 &&
        globalSpeechContext != 13 && globalSpeechContext != 116 &&
        globalSpeechContext != 15)
        return -1;
    if (CGameLogic::GameState == 2)
        return -1;
    // ResolveProbability runs before the event check (TERAMATI).
    if (!CAEAudioUtility::ResolveProbability(volume) || event != 52)
        return -1;
    if (!overrideSilence && m_bSpeechDisabled)
        return -1;
    if (m_bPlayingSpeech)
        return -1;
    if (static_cast<uint16>(globalSpeechContext - 173) > 2)
        return -1;
    // Forced before the remaining checks, so it persists on
    // failure below (quirk, TERAMATI).
    m_PedType = 4;
    m_VoiceID = 10;
    if (CStreaming::ms_numModelsRequested >= 16 &&
        CAEVehicleAudioEntity::s_pPlayerAttachedForRadio)
        return -1;
    if (DistSqr(PositionOf(entity), PositionOf(TheCamera)) > 3600.0f)
        return -1;
    const int16 slotID =
        CanWePlayGlobalSpeechContext(globalSpeechContext);
    if (static_cast<uint16>(slotID) > 4)
        return -1;
    int16 specificSpeechContext; // written, never read (TERAMATI)
    const int16 soundID = GetSoundAndBankIDs(globalSpeechContext,
                                             &specificSpeechContext);
    if (soundID < 0)
        return -1;
    if (m_pEntityAttachedTo) {
        m_pEntityAttachedTo->CleanUpOldReference(&m_pEntityAttachedTo);
        m_pEntityAttachedTo = nullptr;
    }
    m_pEntityAttachedTo = entity;
    entity->RegisterReference(&m_pEntityAttachedTo);
    SetNextPlayTime(globalSpeechContext); // inlined in original
    m_bFrontEnd = frontEnd;
    m_bForceAudible = forceAudible;
    m_PedSpeechSlotID = slotID;
    // The volume parameter is ignored (quirk, TERAMATI).
    m_fEventVolume = static_cast<float>(m_pAudioEventVolumes[52]);
    m_bPlayingSpeech = 1;
    m_LastUsedGlobalSpeechContext = globalSpeechContext;
    LoadAndPlaySpeech(startTimeDelay);
    return soundID;
}

// 0x479894. Empty in the original (TERAMATI).
void CAEPedlessSpeechAudioEntity::AddScriptSayEvent(int32, int32,
                                                    uint8, uint8,
                                                    uint8) {}

// 0x4793C4
void CAEPedlessSpeechAudioEntity::UpdateParameters(
    CAESound* sound, int16 playPosition) {
    CMatrix matrix; // dead local, only its dtor runs (TERAMATI)
    (void)matrix;
    if (playPosition != -1) {
        s_PedSpeechSlots[m_PedSpeechSlotID].m_InUse = 5;
        if (!m_bFrontEnd && sound->m_AudioEvent == 52 &&
            m_pEntityAttachedTo)
            sound->SetPosition(PositionOf(m_pEntityAttachedTo));
        return;
    }
    m_bPlayingSpeech = 0;
    s_PedSpeechSlots[m_PedSpeechSlotID].Initialise();
    m_pSound = nullptr;
    m_SoundID = -1;
    m_BankID = -1;
    m_PedSpeechSlotID = -1;
    m_bForceAudible = 0;
}

// 0x4794A0. m_VoiceID, m_SoundID, m_BankID and
// m_PedSpeechSlotID are not reset (quirk, TERAMATI).
void CAEPedlessSpeechAudioEntity::Initialise() {
    m_pGameEntity = nullptr;
    m_pEntityAttachedTo = nullptr;
    m_pSound = nullptr;
    m_fEventVolume = -100.0f;
    m_LastUsedGlobalSpeechContext = -1;
    std::memset(m_NextTimeCanSayPain, 0, sizeof(m_NextTimeCanSayPain));
    m_bForceAudible = 0;
    m_bPlayingSpeech = 0;
    m_bSpeechDisabled = 0;
    m_bSpeechDisabledForScriptSpeech = 0;
    m_bFrontEnd = 0;
    m_bFemale = 0;
    m_PedType = 4;
    b_Initialised = 1;
}

// 0x479504. m_bFemale, m_bFrontEnd, m_bForceAudible and
// m_LastUsedGlobalSpeechContext are untouched (quirk).
void CAEPedlessSpeechAudioEntity::Terminate() {
    StopCurrentSpeech(); // inlined in original
    m_PedType = -1;
    m_VoiceID = -1;
    m_SoundID = -1;
    m_BankID = -1;
    m_PedSpeechSlotID = -1;
    m_fEventVolume = -100.0f;
    m_pGameEntity = nullptr;
    b_Initialised = 0;
    m_bPlayingSpeech = 0;
    m_bSpeechDisabled = 0;
    m_bSpeechDisabledForScriptSpeech = 0;
    m_pSound = nullptr;
    if (m_pEntityAttachedTo) {
        m_pEntityAttachedTo->CleanUpOldReference(&m_pEntityAttachedTo);
        m_pEntityAttachedTo = nullptr;
    }
}

// 0x4795E4
void CAEPedlessSpeechAudioEntity::StopCurrentSpeech() {
    if (!b_Initialised || !m_bPlayingSpeech)
        return;
    CAEPedSpeechSlot& slot = s_PedSpeechSlots[m_PedSpeechSlotID];
    if (slot.m_InUse == 5) {
        if (m_pSound)
            m_pSound->StopSoundAndForget();
        m_pSound = nullptr;
    }
    slot.Initialise();
    m_bPlayingSpeech = 0;
    m_PedSpeechSlotID = -1;
}

// 0x47967C
void CAEPedlessSpeechAudioEntity::PlayLoadedSound() {
    if (!m_pEntityAttachedTo) {
        StopCurrentSpeech(); // inlined in original
        return;
    }
    const int16 bankSlot =
        static_cast<int16>(20 + m_PedSpeechSlotID);
    if (m_bFrontEnd) {
        ScratchSound.Initialise(bankSlot, m_SoundID, this,
                                CVector(0.0f, 1.0f, 0.0f), 3.0f,
                                1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
        ScratchSound.m_Environment = 0x387;
    } else {
        ScratchSound.Initialise(
            bankSlot, m_SoundID, this,
            PositionOf(m_pEntityAttachedTo), 12.0f, 1.0f, 1.0f,
            1.0f, 0, 0, 0.0f, 0);
        ScratchSound.m_RollOffFactor = 3.5f;
        ScratchSound.m_Environment = 0x86;
    }
    if (m_bForceAudible)
        ScratchSound.m_EmittedVolume = 3.0f;
    if (m_pEntityAttachedTo) {
        ScratchSound.RegisterWithPhysicalEntity(m_pEntityAttachedTo);
        m_pEntityAttachedTo->CleanUpOldReference(&m_pEntityAttachedTo);
        m_pEntityAttachedTo = nullptr;
    }
    m_pSound = AESoundManager.RequestNewSound(&ScratchSound);
    CAEPedSpeechSlot& slot = s_PedSpeechSlots[m_PedSpeechSlotID];
    if (!m_pSound) {
        slot.Initialise();
        m_bPlayingSpeech = 0;
        if (m_PedType == 2)
            s_bAPlayerSpeaking = 0;
        m_PedSpeechSlotID = -1;
        return;
    }
    slot.m_pSound = m_pSound;
    slot.m_InUse = 5;
}

// 0x479898
int16 CAEPedlessSpeechAudioEntity::GetAllocatedVoice() { return -1; }

// 0x4798A0
uint8 CAEPedlessSpeechAudioEntity::WillPedChatAboutTopic(int16) {
    return 0;
}

// 0x4798A8. Always -1, even when initialised (quirk, TERAMATI).
int16 CAEPedlessSpeechAudioEntity::GetPedType() { return -1; }

// 0x4798B0
uint8 CAEPedlessSpeechAudioEntity::IsPedFemaleForAudio() { return 0; }
