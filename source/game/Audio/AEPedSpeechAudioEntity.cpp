// CAEPedSpeechAudioEntity — see AEPedSpeechAudioEntity.h for layout,
// provenance and integration conflicts. Reimplemented from the arm64
// disassembly of the locked target build; address of each function
// is noted at its definition. Status: reversed, NOT yet verified on
// device.
//
// Mobile-vs-PC differences kept as observed (TERAMATI), e.g.:
// - AddSayEvent picks the speech slot before GetSoundAndBankIDs and
//   passes tempTimeOffset+delay to LoadAndPlaySpeech.
// - The streaming/radio checks read
//   CAEVehicleAudioEntity::s_pPlayerAttachedForRadio, not the
//   vehicle-audio-settings pointer PC uses.
// - Service() sets s_bForceAudible if any slot is requested/playing,
//   regardless of the slot's force-audible byte (csinc quirk).
// - GetCurrentCJMood()'s gang-banging flag is likewise always
//   nonzero unless a mood override replaces it (csinc quirk).
// - GetNumSlotsPlayingContext only counts slots 0..4, not the
//   player slot 5. CanPedSayGlobalContext is always false for
//   ped types 4 (GFD) and 5 (SPC).
// - StaticInitialise calls Reset() and then re-randomises
//   gGlobalSpeechContextNextPlayTime a second time; it does not
//   touch s_ConversationLength.
//
// The big lookup tables of this TU (gSpeechContextLookup and the
// per-type speech/voice/bank tables, ~90 KB) are declared extern
// below with their original symbol names and are NOT transcribed
// here; on device they bind to the original tables. Their shapes
// are TERAMATI from DWARF types + indexing in the disassembly.

#include "AEPedSpeechAudioEntity.h"
#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds/FrameCounter

#include <cstring>

namespace {

// Raw-offset field access for classes whose layout is not reversed
// yet in this repo (CPed/CEntity/CPedModelInfo/...).
template <typename T>
T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
const T& Field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

// CPlaceable position: matrix at +0x18, translation at matrix+0x30,
// or the inline vector at +0x08 when there is no matrix (TERAMATI).
CVector PositionOf(const void* entity) {
    const void* matrix = Field<const void*>(entity, 0x18);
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

// Speech entity embedded in CPed at +0x340 (TERAMATI).
CAEPedSpeechAudioEntity* SpeechOf(CPed* ped) {
    return reinterpret_cast<CAEPedSpeechAudioEntity*>(
        reinterpret_cast<uint8*>(ped) + 0x340);
}

bool IsPainContext(int16 ctx) {
    return static_cast<uint16>(ctx - 340) < 19;
}
bool IsInterruptingContext(int16 ctx) {
    return (ctx >= 125 && ctx <= 127) || ctx == 13 || ctx == 15;
}

} // namespace

// --- Externals (original mangled names; not reversed yet) ---

class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max); // 0x46DBD0
    static uint8 ResolveProbability(float probability);        // 0x46DC60
    static void* FindVehicleOfPlayer();                        // 0x46DE00
    static void GetBankAndSoundFromScriptSlotAudioEvent(
        int32* scriptID, int32* bankID, int32* soundID,
        int32 a); // mobile signature (int*,int*,int*,int)
};

class CStats {
public:
    static float GetStatValue(uint16 stat);
};

class CStreaming {
public:
    static int32 ms_numModelsRequested;
    static uint8 IsVeryBusy();
};

class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char* str);
};

class CPedModelInfo {
public:
    void IncrementVoice();
};

class CModelInfo {
public:
    static void* ms_modelInfoPtrs[];
};

class CPed {
public:
    uint8 GetPedTalking();
    uint8 CanPedHoldConversation();
    uint8 IsAlive() const;
};

class CTaskManager {
public:
    void* GetTaskSecondary(int32 slot) const;
};

class CTaskComplexFacial {
public:
    void StopAll();
    void SetRequest(int32 a, int32 b, int32 c, int32 d);
};

class CAEAudioHardware {
public:
    void LoadSound(uint16 bank, uint16 sound, int16 bankSlot);
    uint8 IsSoundLoaded(uint16 bank, uint16 sound, int16 bankSlot);
};
extern CAEAudioHardware AEAudioHardware asm("AEAudioHardware");

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
};
extern CAESoundManager AESoundManager asm("AESoundManager");

CPed* FindPlayerPed(int32 player);

class CGameLogic {
public:
    static uint8 GameState;
    static int32 FindCityClosestToPoint(CVector point);
};

class CWeather {
public:
    static float UnderWaterness;
};

class CTheScripts {
public:
    static int32 LastMissionPassedTime;
};

class CPedGroupMembership {
public:
    int32 CountMembersExcludingLeader() const;
    CPed* GetMember(int32 index) const;
};

class CPedGroups {
public:
    static uint8 ms_groups[];
};

extern uint8 TheCamera[] asm("TheCamera"); // +0x43 wide-screen byte

// Lookup tables of the original TU (see header comment). Shapes
// TERAMATI from DWARF; contents not transcribed.
extern "C" {
extern const int16 gSpeechContextLookup[360][8]; // 0x880C92
extern const uint8 gGenSpeechLookup[103][209][2];
extern const int16 gEmgSpeechLookup[34][46][2];
extern const int16 gPlySpeechLookup[111][20][2];
extern const int16 gGngSpeechLookup[112][52][2];
extern const int16 gGfdSpeechLookup[120][18][2];
extern const int16 gPainLookup[22][3][2];
extern const int16 gGenSpeechVoiceToBankLookup[209];
extern const int16 gEmgSpeechVoiceToBankLookup[46];
extern const int16 gPlySpeechVoiceToBankLookup[20];
extern const int16 gGngSpeechVoiceToBankLookup[52];
extern const int16 gGfdSpeechVoiceToBankLookup[18];
extern const int16 gPainVoiceToBankLookup[3];
extern const char gGenSpeechVoiceLookup[209][20];
extern const char gEmgSpeechVoiceLookup[46][20];
extern const char gPlySpeechVoiceLookup[20][20];
extern const char gGngSpeechVoiceLookup[52][20];
extern const char gGfdSpeechVoiceLookup[18][20];
extern const char gSpecialPedVoiceNameLookup[45][20];
extern const int16 gSpecialPedVoiceLookup[45][3];
extern int32 tempTimeOffset; // 0xBAB98C, added to say-event delay
}

namespace {

// gSpeechContextLookup entry: [0]=global context, [1..5]=specific
// context per ped type 0..4, [6]=repeat time, [7]=unused here.
// The table is searched linearly and terminated by a -1 entry
// (TERAMATI); ped type 5 therefore reads the repeat time as its
// "specific context" (quirk, kept by indexing [1 + pedType]).
const int16* FindContextEntry(int16 ctx) {
    for (int i = 0;; ++i) {
        const int16 entryCtx = gSpeechContextLookup[i][0];
        if (entryCtx == -1)
            return nullptr;
        if (entryCtx == ctx)
            return gSpeechContextLookup[i];
    }
}

// Rotating free-slot search over slots 0..4 (slot 5 is the
// player's); advances s_NextSpeechSlot past the slot it returns.
int16 GetFreeSpeechSlot() {
    using E = CAEPedSpeechAudioEntity;
    for (int n = 0; n < 5; ++n) {
        const int16 i = static_cast<int16>(
            (E::s_NextSpeechSlot + n) % 5);
        if (E::s_PedSpeechSlots[i].m_InUse == 0) {
            E::s_NextSpeechSlot = static_cast<int16>((i + 1) % 5);
            return i;
        }
    }
    return -1;
}

// First free slot in 0..4, no rotation (conversation reserve).
int16 FirstFreeSpeechSlot() {
    using E = CAEPedSpeechAudioEntity;
    for (int16 i = 0; i < 5; ++i)
        if (E::s_PedSpeechSlots[i].m_InUse == 0)
            return i;
    return -1;
}

// Stop the ped's facial task if it has one. The original looks the
// task up twice (check, then again to call StopAll); kept.
void StopFacialTask(void* ped) {
    void* taskManager = Field<void*>(ped, 0x538);
    if (!taskManager)
        return;
    auto* manager = reinterpret_cast<CTaskManager*>(
        static_cast<uint8*>(taskManager) + 8);
    if (!manager->GetTaskSecondary(3))
        return;
    void* again = Field<void*>(ped, 0x538);
    auto* facial = static_cast<CTaskComplexFacial*>(
        reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(again) + 8)
            ->GetTaskSecondary(3));
    facial->StopAll();
}

} // namespace

// --- Static storage (original addresses in the header) ---

int16 CAEPedSpeechAudioEntity::s_Conversation[4][2];
int16 CAEPedSpeechAudioEntity::s_ConversationLength;
uint8 CAEPedSpeechAudioEntity::s_bForceAudible;
int16 CAEPedSpeechAudioEntity::s_PhraseMemory[150][2];
CAEPedSpeechSlot CAEPedSpeechAudioEntity::s_PedSpeechSlots[6];
int16 CAEPedSpeechAudioEntity::s_NextSpeechSlot;
CPed* CAEPedSpeechAudioEntity::s_pConversationPed1;
CPed* CAEPedSpeechAudioEntity::s_pConversationPed2;
int16 CAEPedSpeechAudioEntity::s_pConversationPedSlot1;
int16 CAEPedSpeechAudioEntity::s_pConversationPedSlot2;
CPed* CAEPedSpeechAudioEntity::s_pPlayerConversationPed;
uint8 CAEPedSpeechAudioEntity::s_bPedConversationHappening;
uint8 CAEPedSpeechAudioEntity::s_bPlayerConversationHappening;
uint8 CAEPedSpeechAudioEntity::s_bAllSpeechDisabled;
uint8 CAEPedSpeechAudioEntity::s_bAPlayerSpeaking;
uint32 CAEPedSpeechAudioEntity::s_nCJMoodOverrideTime;
int16 CAEPedSpeechAudioEntity::s_nCJBasicMood;
int16 CAEPedSpeechAudioEntity::s_nCJGangBanging;
int16 CAEPedSpeechAudioEntity::s_nCJFat;
int16 CAEPedSpeechAudioEntity::s_nCJWellDressed;

extern "C" {
uint32 gGlobalSpeechContextNextPlayTime[360] = {}; // 0xBAB058
}

namespace {
const char* const aAudioPedTypeNames[6] = {
    "PED_TYPE_GEN", "PED_TYPE_EMG", "PED_TYPE_PLAYER",
    "PED_TYPE_GANG", "PED_TYPE_GFD", "PED_TYPE_SPC",
};
} // namespace

// 0x475778. Only some fields are initialised; SoundPtrs, m_VoiceID,
// m_bFemale, m_bFrontEnd, m_bForceAudible and m_NextTimeCanSayPain
// are left untouched (quirk, TERAMATI).
CAEPedSpeechAudioEntity::CAEPedSpeechAudioEntity() {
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

// 0x4757C0
int16 CAEPedSpeechAudioEntity::AddSayEvent(
    int32 event, int16 ctx, uint32 startTimeDelay, float probability,
    uint8 overrideSilence, uint8 forceAudible, uint8 frontEnd) {
    if (!b_Initialised || s_bAllSpeechDisabled ||
        m_bSpeechDisabledForScriptSpeech)
        return -1;
    const uint32 timeNow = tempTimeOffset; // captured early, TERAMATI
    if (TheCamera[0x43] && !IsGlobalContextImportantForWidescreen(ctx))
        return -1;
    if (CGameLogic::GameState == 2)
        return -1;
    if (ctx == 45) { // chat
        if (CTimer::m_FrameCounter % 64 ||
            s_bPedConversationHappening ||
            s_bPlayerConversationHappening)
            return -1;
    } else if (ctx == 357 && CWeather::UnderWaterness < 0.5f) {
        return -1; // drowning
    }
    if (!CAEAudioUtility::ResolveProbability(probability) ||
        event != 52)
        return -1;
    if (m_bSpeechDisabled && !overrideSilence)
        return -1;
    if (IsPainContext(ctx) || IsInterruptingContext(ctx)) {
        if (m_bPlayingSpeech) {
            const int16 current =
                s_PedSpeechSlots[m_PedSpeechSlotID]
                    .m_GlobalSpeechContext;
            if (IsPainContext(current)) {
                if (current != 358)
                    return -1;
            } else if (IsInterruptingContext(current)) {
                return -1;
            }
            StopCurrentSpeech();
        }
    } else if (m_bPlayingSpeech) {
        return -1;
    }
    if (!IsPainContext(ctx) &&
        !reinterpret_cast<const CPed*>(m_pGameEntity)->IsAlive())
        return -1;
    if (IsGlobalContextImportantForStreaming(ctx) || forceAudible ||
        frontEnd) {
        if (CStreaming::ms_numModelsRequested >= 16 &&
            CAEVehicleAudioEntity::s_pPlayerAttachedForRadio)
            return -1;
    } else if (CStreaming::IsVeryBusy()) {
        return -1;
    }
    if (m_PedType == 2) { // player
        if (s_bAPlayerSpeaking && !m_bPlayingSpeech &&
            FindPlayerPed(0) == reinterpret_cast<CPed*>(m_pGameEntity))
            return -1;
        if (FindPlayerPed(0) != reinterpret_cast<CPed*>(m_pGameEntity))
            return -1;
    }
    if (DistSqr(PositionOf(m_pGameEntity), PositionOf(TheCamera)) >
        1600.0f)
        return -1;
    int16 slotID;
    if (m_PedType == 2) {
        if (CTimer::m_snTimeInMilliseconds < GetNextPlayTime(ctx))
            return -1;
        slotID = 5;
    } else {
        slotID = CanWePlayGlobalSpeechContext(ctx);
        if (static_cast<uint16>(slotID) > 4)
            return -1;
    }
    int16 specificContext;
    const int16 soundID = GetSoundAndBankIDs(ctx, &specificContext);
    if (soundID < 0)
        return -1;
    SetNextPlayTime(ctx);
    m_bFrontEnd = frontEnd;
    m_bForceAudible = forceAudible;
    m_fEventVolume =
        static_cast<float>(m_pAudioEventVolumes[52]);
    void* vehicle = Field<void*>(m_pGameEntity, 0x708);
    if (vehicle && (Field<uint8>(m_pGameEntity, 0x585) & 1) &&
        ctx != 337 &&
        vehicle == CAEAudioUtility::FindVehicleOfPlayer())
        m_bFrontEnd = 1;
    m_PedSpeechSlotID = slotID;
    m_bPlayingSpeech = 1;
    if (m_PedType == 2) {
        m_fEventVolume += 3.0f;
        s_bAPlayerSpeaking = 1;
    }
    m_LastUsedGlobalSpeechContext = ctx;
    m_fEventVolume += GetSpeechContextVolumeOffset(ctx);
    LoadAndPlaySpeech(timeNow + startTimeDelay);
    return soundID;
}

// 0x475D44
uint8 CAEPedSpeechAudioEntity::
    IsGlobalContextImportantForWidescreen(int16 ctx) {
    if (m_PedType == 2 || m_PedType == 4)
        return 1;
    return ctx == 13 || ctx == 15 || ctx == 116;
}

// 0x475D88
uint8 CAEPedSpeechAudioEntity::IsGlobalContextPain(int16 ctx) {
    return IsPainContext(ctx);
}

// 0x475D9C
uint8 CAEPedSpeechAudioEntity::
    IsGlobalContextImportantForInterupting(int16 ctx) {
    return IsInterruptingContext(ctx);
}

// 0x475DC8
void CAEPedSpeechAudioEntity::StopCurrentSpeech() {
    if (!b_Initialised || !m_bPlayingSpeech)
        return;
    StopFacialTask(m_pGameEntity);
    CAEPedSpeechSlot& slot = s_PedSpeechSlots[m_PedSpeechSlotID];
    if (slot.m_InUse == 5) {
        if (m_pSound)
            m_pSound->StopSoundAndForget();
        m_pSound = nullptr;
    }
    const uint8 reservedPed = slot.m_ReservedForPedConversation;
    const uint8 reservedPlayer = slot.m_ReservedForPlayerConversation;
    slot.Initialise();
    if (reservedPed || reservedPlayer) {
        slot.m_ReservedForPedConversation = reservedPed;
        slot.m_ReservedForPlayerConversation = reservedPlayer;
        slot.m_InUse = 4;
    }
    m_bPlayingSpeech = 0;
    if (m_PedType == 2)
        s_bAPlayerSpeaking = 0;
    m_PedSpeechSlotID = -1;
}

// 0x475F30. Context list TERAMATI from the jump table.
uint8 CAEPedSpeechAudioEntity::
    IsGlobalContextImportantForStreaming(int16 ctx) {
    if (m_PedType == 2 || m_PedType == 4)
        return 1;
    return ctx == 13 || ctx == 15 ||
           (ctx >= 48 && ctx <= 64) ||
           (ctx >= 125 && ctx <= 127) ||
           (ctx >= 161 && ctx <= 171);
}

// 0x475F7C
uint32 CAEPedSpeechAudioEntity::GetNextPlayTime(int16 ctx) {
    if (static_cast<uint16>(ctx) > 359)
        return 0;
    if (IsPainContext(ctx))
        return m_NextTimeCanSayPain[ctx - 340];
    return gGlobalSpeechContextNextPlayTime[ctx];
}

// 0x475FC8
int16 CAEPedSpeechAudioEntity::CanWePlayGlobalSpeechContext(
    int16 ctx) {
    if (s_bPedConversationHappening &&
        !IsInterruptingContext(ctx) && !IsPainContext(ctx)) {
        int16 slotID = -1;
        if (this == SpeechOf(s_pConversationPed1))
            slotID = s_pConversationPedSlot1;
        else if (this == SpeechOf(s_pConversationPed2))
            slotID = s_pConversationPedSlot2;
        if (slotID != -1)
            return s_PedSpeechSlots[slotID].m_InUse == 4 ? slotID : -1;
    }
    if (s_bPlayerConversationHappening &&
        !IsInterruptingContext(ctx) && !IsPainContext(ctx) &&
        s_pConversationPedSlot1 != -1 &&
        this == SpeechOf(s_pPlayerConversationPed)) {
        const int16 slotID = s_pConversationPedSlot1;
        return s_PedSpeechSlots[slotID].m_InUse == 4 ? slotID : -1;
    }
    // GetFreeSpeechSlot advances s_NextSpeechSlot even when the
    // time check below then fails (quirk, TERAMATI).
    const int16 slotID = GetFreeSpeechSlot();
    if (slotID == -1)
        return -1;
    return CTimer::m_snTimeInMilliseconds >= GetNextPlayTime(ctx)
        ? slotID
        : -1;
}

// 0x476284
int16 CAEPedSpeechAudioEntity::GetSoundAndBankIDs(
    int16 ctx, int16* specificContextOut) {
    if (static_cast<uint16>(ctx) > 359)
        return -1;
    if (static_cast<uint16>(m_PedType) > 5)
        return -1;
    const int16* entry = FindContextEntry(ctx);
    if (!entry)
        return -1;
    const int16 specific = entry[1 + m_PedType];
    if (specific < 0)
        return -1;
    *specificContextOut = specific;

    int16 firstSound;
    int16 lastSound;
    if (IsPainContext(ctx)) {
        const int16 voice = m_PedType == 2 ? 0 : (m_bFemale ? 1 : 2);
        m_BankID = gPainVoiceToBankLookup[voice];
        firstSound = gPainLookup[specific][voice][0];
        if (firstSound == -1)
            return -1;
        lastSound = gPainLookup[specific][voice][1];
    } else {
        switch (m_PedType) {
        case 0: { // GEN: sound IDs are bytes, 0xFF = unusable
            if (specific > 103)
                return -1;
            m_BankID = gGenSpeechVoiceToBankLookup[m_VoiceID];
            const uint8* pair = gGenSpeechLookup[specific][m_VoiceID];
            if (pair[0] == 0xFF)
                return -1;
            firstSound = pair[0];
            lastSound = pair[1];
            break;
        }
        case 1: // EMG
            if (specific > 34)
                return -1;
            m_BankID = gEmgSpeechVoiceToBankLookup[m_VoiceID];
            firstSound = gEmgSpeechLookup[specific][m_VoiceID][0];
            if (firstSound == -1)
                return -1;
            lastSound = gEmgSpeechLookup[specific][m_VoiceID][1];
            break;
        case 2: { // PLAYER: walk moods until a usable voice
            if (specific > 111)
                return -1;
            int16 mood = GetCurrentCJMood();
            int16 voice;
            for (;;) {
                voice = GetVoiceForMood(mood);
                if (mood == 5 ||
                    gPlySpeechLookup[specific][voice][0] != -1)
                    break;
                mood = GetNextMoodToUse(mood);
            }
            m_BankID = gPlySpeechVoiceToBankLookup[voice];
            firstSound = gPlySpeechLookup[specific][voice][0];
            if (firstSound == -1)
                return -1;
            lastSound = gPlySpeechLookup[specific][voice][1];
            break;
        }
        case 3: // GANG
            if (specific > 112)
                return -1;
            m_BankID = gGngSpeechVoiceToBankLookup[m_VoiceID];
            firstSound = gGngSpeechLookup[specific][m_VoiceID][0];
            if (firstSound == -1)
                return -1;
            lastSound = gGngSpeechLookup[specific][m_VoiceID][1];
            break;
        case 4: // GFD
            if (specific > 120)
                return -1;
            m_BankID = gGfdSpeechVoiceToBankLookup[m_VoiceID];
            firstSound = gGfdSpeechLookup[specific][m_VoiceID][0];
            if (firstSound == -1)
                return -1;
            lastSound = gGfdSpeechLookup[specific][m_VoiceID][1];
            break;
        default: // SPC
            return -1;
        }
    }

    const int16 numSounds = static_cast<int16>(lastSound - firstSound + 1);
    const int32 randomOffset = CAEAudioUtility::GetRandomNumberInRange(
        0, lastSound - firstSound);
    const int16 tries = numSounds < 20 ? numSounds : 20;
    // Candidate sounds with their phrase-memory index (150 = not in
    // memory). Stop early on the first unused candidate; otherwise
    // keep the least recently used one (TERAMATI).
    int16 candidates[20][2];
    int16 tried = 0;
    bool foundUnused = false;
    for (; tried < tries; ++tried) {
        const int16 sound = static_cast<int16>(
            firstSound + (tried + randomOffset) % numSounds);
        m_SoundID = sound;
        candidates[tried][0] = sound;
        int16 memoryIndex = 150;
        for (int16 i = 0; i < 150; ++i) {
            if (s_PhraseMemory[i][0] == sound &&
                s_PhraseMemory[i][1] == m_BankID) {
                memoryIndex = i;
                break;
            }
        }
        candidates[tried][1] = memoryIndex;
        if (memoryIndex == 150) {
            foundUnused = true;
            ++tried;
            break;
        }
    }
    if (!foundUnused && tried == tries && tries > 0) {
        int16 bestIndex = 0;
        int16 bestSound = candidates[0][0];
        for (int16 i = 0; i < tries; ++i) {
            if (candidates[i][1] > bestIndex) {
                bestIndex = candidates[i][1];
                bestSound = candidates[i][0];
            }
        }
        m_SoundID = bestSound;
    }
    for (int i = 149; i > 0; --i) {
        s_PhraseMemory[i][0] = s_PhraseMemory[i - 1][0];
        s_PhraseMemory[i][1] = s_PhraseMemory[i - 1][1];
    }
    s_PhraseMemory[0][0] = m_SoundID;
    s_PhraseMemory[0][1] = m_BankID;
    return static_cast<int16>(m_SoundID - firstSound);
}

// 0x47673C
void CAEPedSpeechAudioEntity::SetNextPlayTime(int16 ctx) {
    if (static_cast<uint16>(ctx) > 359)
        return;
    const int16* entry = FindContextEntry(ctx);
    if (!entry)
        return;
    const int32 repeat = entry[6];
    const uint32 next = CTimer::m_snTimeInMilliseconds +
        static_cast<int16>(
            repeat + CAEAudioUtility::GetRandomNumberInRange(1, 1000));
    if (IsPainContext(ctx))
        m_NextTimeCanSayPain[ctx - 340] = next;
    else
        gGlobalSpeechContextNextPlayTime[ctx] = next;
}

// 0x47680C
float CAEPedSpeechAudioEntity::GetSpeechContextVolumeOffset(
    int16 ctx) {
    switch (ctx) {
    case 337:
        return -6.0f;
    case 338:
        return -12.0f;
    case 354:
    case 355: {
        // Strain: t in [-1,1] maps to [base,0]; below -1 gives
        // base, above 1 gives 0 (TERAMATI; the original re-reads
        // the stats several times, collapsed here).
        const float base = ctx == 354 ? -18.0f : -21.0f;
        const float t = (CStats::GetStatValue(21) -
                         CStats::GetStatValue(23)) /
                        1000.0f;
        if (t < -1.0f)
            return base;
        if (t > 1.0f)
            return 0.0f;
        return static_cast<float>(
                   (static_cast<double>(t) * 0.5 + 0.5)) *
                   (-base) +
               base;
    }
    case 357:
        return 3.0f;
    default:
        return 0.0f;
    }
}

// 0x4769EC. The argument is added to the current time here;
// AddSayEvent passes tempTimeOffset+delay as that argument.
void CAEPedSpeechAudioEntity::LoadAndPlaySpeech(
    uint32 startTimeDelay) {
    CAEPedSpeechSlot& slot = s_PedSpeechSlots[m_PedSpeechSlotID];
    if (slot.m_InUse != 0 && slot.m_InUse != 4)
        return;
    AEAudioHardware.LoadSound(
        static_cast<uint16>(m_BankID), static_cast<uint16>(m_SoundID),
        static_cast<int16>(m_PedSpeechSlotID + 20));
    slot.m_InUse = 1;
    slot.m_BankID = m_BankID;
    slot.m_SoundID = m_SoundID;
    slot.m_pAudioEntity = this;
    slot.m_StartPlaybackTime =
        CTimer::m_snTimeInMilliseconds + startTimeDelay;
    slot.m_PedType = m_PedType;
    slot.m_GlobalSpeechContext = m_LastUsedGlobalSpeechContext;
    slot.m_bForceAudible = m_bForceAudible;
}

// 0x476AF8
void CAEPedSpeechAudioEntity::AddScriptSayEvent(
    int32 event, int32 scriptID, uint8 overrideSilence,
    uint8 forceAudible, uint8 frontEnd) {
    if (event != 53 || !b_Initialised || s_bAllSpeechDisabled ||
        TheCamera[0x43])
        return;
    if (m_bSpeechDisabled && !overrideSilence)
        return;
    if (m_bPlayingSpeech || CStreaming::IsVeryBusy())
        return;
    int16 slotID;
    if (m_PedType == 2) {
        if (s_bAPlayerSpeaking && !m_bPlayingSpeech)
            return;
        slotID = 5;
    } else {
        slotID = CanWePlayScriptedSpeech();
        if (static_cast<uint16>(slotID) > 4)
            return;
    }
    if (!GetSoundAndBankIDsForScriptedSpeech(scriptID))
        return;
    m_bFrontEnd = frontEnd;
    m_bForceAudible = forceAudible;
    m_fEventVolume =
        static_cast<float>(m_pAudioEventVolumes[53]);
    void* vehicle = Field<void*>(m_pGameEntity, 0x708);
    if (vehicle && (Field<uint8>(m_pGameEntity, 0x585) & 1) &&
        vehicle == CAEAudioUtility::FindVehicleOfPlayer())
        m_bFrontEnd = 1; // PC sets force-audible; mobile front-end
    m_PedSpeechSlotID = slotID;
    m_bPlayingSpeech = 1;
    if (m_PedType == 2) {
        m_fEventVolume += 3.0f;
        s_bAPlayerSpeaking = 1;
    }
    m_LastUsedGlobalSpeechContext = -1;
    LoadAndPlaySpeech(0);
}

// 0x476DD8
int16 CAEPedSpeechAudioEntity::CanWePlayScriptedSpeech() {
    return GetFreeSpeechSlot();
}

// 0x476F1C
uint8 CAEPedSpeechAudioEntity::GetSoundAndBankIDsForScriptedSpeech(
    int32 scriptID) {
    m_SoundID = -1;
    m_BankID = -1;
    int32 bankID = -1;
    int32 soundID = -1;
    CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
        &scriptID, &bankID, &soundID, -1);
    if (bankID < 0 || soundID < 0)
        return 0;
    m_BankID = static_cast<int16>(bankID);
    m_SoundID = static_cast<int16>(soundID);
    return 1;
}

// 0x476F88
void CAEPedSpeechAudioEntity::UpdateParameters(CAESound* sound,
                                               int16 playPosition) {
    if (playPosition != -1) {
        s_PedSpeechSlots[m_PedSpeechSlotID].m_InUse = 5;
        if ((Field<uint8>(m_pGameEntity, 0x585) & 0x80) &&
            Field<uint8>(m_pGameEntity, 0x930) == 2) {
            sound->StopSound(); // head removed while talking
        } else if (!m_bFrontEnd && m_pGameEntity) {
            sound->SetPosition(PositionOf(m_pGameEntity));
        }
        return;
    }
    m_bPlayingSpeech = 0;
    if (m_PedType == 2)
        s_bAPlayerSpeaking = 0;
    s_PedSpeechSlots[m_PedSpeechSlotID].Initialise();
    m_pSound = nullptr;
    m_SoundID = -1;
    m_BankID = -1;
    // Restore the reserved state of a conversation slot.
    if (s_bPedConversationHappening) {
        if ((this == SpeechOf(s_pConversationPed1) &&
             m_PedSpeechSlotID == s_pConversationPedSlot1) ||
            (this == SpeechOf(s_pConversationPed2) &&
             m_PedSpeechSlotID == s_pConversationPedSlot2))
            s_PedSpeechSlots[m_PedSpeechSlotID].m_InUse = 4;
    } else if (s_bPlayerConversationHappening) {
        if (this == SpeechOf(s_pPlayerConversationPed) &&
            m_PedSpeechSlotID == s_pConversationPedSlot1)
            s_PedSpeechSlots[m_PedSpeechSlotID].m_InUse = 4;
    }
    m_PedSpeechSlotID = -1;
    m_bForceAudible = 0;
    StopFacialTask(m_pGameEntity);
}

// 0x477198
void CAEPedSpeechAudioEntity::Service() {
    int32 forceAudibleCount = 0;
    for (int16 i = 0; i < 6; ++i) {
        CAEPedSpeechSlot& slot = s_PedSpeechSlots[i];
        if (slot.m_InUse == 1 &&
            AEAudioHardware.IsSoundLoaded(
                static_cast<uint16>(slot.m_BankID),
                static_cast<uint16>(slot.m_SoundID),
                static_cast<int16>(20 + i)))
            slot.m_InUse = 2;
        if (slot.m_InUse == 2 &&
            slot.m_StartPlaybackTime <=
                CTimer::m_snTimeInMilliseconds) {
            if (slot.m_pAudioEntity)
                slot.m_pAudioEntity->PlayLoadedSound();
            else
                slot.m_InUse = 0;
        }
        if (slot.m_InUse == 5 || slot.m_InUse == 3) {
            // csinc quirk: increments whether or not the slot is
            // force-audible, so any requested/playing slot sets
            // s_bForceAudible (TERAMATI).
            forceAudibleCount =
                slot.m_bForceAudible ? 1 : forceAudibleCount + 1;
        }
    }
    s_bForceAudible = forceAudibleCount != 0;
}

// 0x47728C
void CAEPedSpeechAudioEntity::Reset() {
    for (int i = 0; i < 360; ++i)
        gGlobalSpeechContextNextPlayTime[i] =
            CTimer::m_snTimeInMilliseconds +
            CAEAudioUtility::GetRandomNumberInRange(3000, 7000);
    s_nCJMoodOverrideTime = 0;
}

// 0x4772F0. First two free slots in 0..4, no rotation.
uint8 CAEPedSpeechAudioEntity::ReservePedConversationSpeechSlots() {
    int16 first = -1;
    int16 second = -1;
    for (int16 i = 0; i < 5; ++i) {
        if (s_PedSpeechSlots[i].m_InUse != 0)
            continue;
        if (first == -1)
            first = i;
        else {
            second = i;
            break;
        }
    }
    if (second == -1)
        return 0;
    s_pConversationPedSlot1 = first;
    s_pConversationPedSlot2 = second;
    s_PedSpeechSlots[first].m_ReservedForPedConversation = 1;
    s_PedSpeechSlots[second].m_ReservedForPedConversation = 1;
    s_PedSpeechSlots[first].m_InUse = 4;
    s_PedSpeechSlots[second].m_InUse = 4;
    return 1;
}

// 0x4773CC
uint8 CAEPedSpeechAudioEntity::ReservePlayerConversationSpeechSlot() {
    const int16 slotID = FirstFreeSpeechSlot();
    if (slotID == -1)
        return 0;
    s_PedSpeechSlots[slotID].m_ReservedForPlayerConversation = 1;
    s_PedSpeechSlots[slotID].m_InUse = 4;
    s_pConversationPedSlot1 = slotID;
    return 1;
}

// 0x47744C. Speech-disabled bytes are read straight from the ped
// (+0x401/+0x402 = speech entity +0xC1/+0xC2).
uint8 CAEPedSpeechAudioEntity::RequestPlayerConversation(CPed* ped) {
    if (s_bAllSpeechDisabled ||
        Field<uint8>(ped, 0x402) || Field<uint8>(ped, 0x401))
        return 0;
    if (!FindPlayerPed(-1))
        return 0;
    if (Field<uint8>(FindPlayerPed(-1), 0x401))
        return 0;
    CPed* player = FindPlayerPed(-1);
    if (Field<uint8>(player, 0x402) || s_bPedConversationHappening ||
        s_bPlayerConversationHappening || ped->GetPedTalking())
        return 0;
    if (!ReservePlayerConversationSpeechSlot())
        return 0;
    s_bPlayerConversationHappening = 1;
    s_pPlayerConversationPed = ped;
    return 1;
}

// 0x477574
void CAEPedSpeechAudioEntity::ReleasePlayerConversation() {
    if (!s_bPlayerConversationHappening)
        return;
    if (s_pConversationPedSlot1 < 0) {
        s_bPlayerConversationHappening = 0;
        return;
    }
    CAEPedSpeechSlot& slot = s_PedSpeechSlots[s_pConversationPedSlot1];
    if (slot.m_InUse == 0 || slot.m_InUse == 4)
        slot.Initialise();
    slot.m_ReservedForPlayerConversation = 0;
    s_bPlayerConversationHappening = 0;
    s_pConversationPedSlot1 = -1;
    s_pPlayerConversationPed = nullptr;
}

// 0x477614
uint8 CAEPedSpeechAudioEntity::RequestPedConversation(CPed* ped1,
                                                      CPed* ped2) {
    if (s_bAllSpeechDisabled || Field<uint8>(ped1, 0x402) ||
        Field<uint8>(ped1, 0x401) || Field<uint8>(ped2, 0x402) ||
        Field<uint8>(ped2, 0x401) || s_bPedConversationHappening ||
        s_bPlayerConversationHappening)
        return 0;
    if (Field<int16>(ped1, 0x3FC) == Field<int16>(ped2, 0x3FC))
        return 0; // same allocated voice
    if (!ped1->CanPedHoldConversation() ||
        !ped2->CanPedHoldConversation())
        return 0;
    if (ped1->GetPedTalking() || ped2->GetPedTalking())
        return 0;
    const CVector cameraPos = PositionOf(TheCamera);
    if (DistSqr(PositionOf(ped1), cameraPos) > 1600.0f ||
        DistSqr(PositionOf(ped2), cameraPos) > 1600.0f)
        return 0;
    if (!ReservePedConversationSpeechSlots())
        return 0;
    s_bPedConversationHappening = 1;
    s_pConversationPed1 = ped1;
    s_pConversationPed2 = ped2;
    SetUpConversation();
    return 1;
}

// 0x477890
int16 CAEPedSpeechAudioEntity::GetAllocatedVoice() {
    return m_VoiceID;
}

// 0x477898. s_Conversation is filled as a flat int16[8]; ped2's
// line comes before ped1's (TERAMATI).
void CAEPedSpeechAudioEntity::SetUpConversation() {
    int16* conversation = &s_Conversation[0][0];
    for (int i = 0; i < 8; ++i)
        conversation[i] = 0;
    auto greetOrPart = [](CPed* ped, int16 femaleCtx) {
        const int32 pedType = Field<int32>(ped, 0x720);
        return static_cast<int16>(
            (pedType == 5 || pedType == 22) ? femaleCtx
                                            : femaleCtx + 1);
    };
    conversation[0] = greetOrPart(s_pConversationPed2, 165);
    conversation[1] = greetOrPart(s_pConversationPed1, 165);
    const int32 choice =
        CAEAudioUtility::GetRandomNumberInRange(1, 10);
    if (choice >= 1 && choice <= 4) {
        s_ConversationLength = 3;
        const bool good =
            CAEAudioUtility::GetRandomNumberInRange(0, 1) != 0;
        conversation[2] = good ? 171 : 170;
        conversation[3] = good ? 162 : 161;
        conversation[4] = 169;
        const int32 answer =
            CAEAudioUtility::GetRandomNumberInRange(0, 2);
        conversation[5] = answer == 0 ? 162 : (answer == 1 ? 161 : 163);
        conversation[6] = greetOrPart(s_pConversationPed2, 167);
        conversation[7] = greetOrPart(s_pConversationPed1, 167);
    } else if (choice >= 5 && choice <= 8) {
        s_ConversationLength = 2;
        // Coin flip whose result is discarded (TERAMATI).
        CAEAudioUtility::GetRandomNumberInRange(0, 1);
        conversation[2] = 169;
        const int32 answer =
            CAEAudioUtility::GetRandomNumberInRange(0, 2);
        conversation[3] = answer == 0 ? 162 : (answer == 1 ? 161 : 163);
        conversation[4] = greetOrPart(s_pConversationPed2, 167);
        conversation[5] = greetOrPart(s_pConversationPed1, 167);
    } else if (choice == 9 || choice == 10) {
        s_ConversationLength = 1;
        const bool good =
            CAEAudioUtility::GetRandomNumberInRange(0, 1) != 0;
        conversation[2] = good ? 171 : 170;
        conversation[3] = 164;
    }
}

// 0x477AB0
void CAEPedSpeechAudioEntity::ReleasePedConversation() {
    if (!s_bPedConversationHappening)
        return;
    if (s_pConversationPedSlot1 < 0 || s_pConversationPedSlot2 < 0) {
        s_bPedConversationHappening = 0;
        return;
    }
    const int16 slotIDs[2] = {s_pConversationPedSlot1,
                              s_pConversationPedSlot2};
    for (int16 slotID : slotIDs) {
        CAEPedSpeechSlot& slot = s_PedSpeechSlots[slotID];
        if (slot.m_InUse >= 1 && slot.m_InUse <= 5 &&
            slot.m_InUse != 4)
            slot.m_pAudioEntity->StopCurrentSpeech();
        slot.Initialise();
    }
    s_bPedConversationHappening = 0;
    s_pConversationPedSlot1 = -1;
    s_pConversationPedSlot2 = -1;
    s_pConversationPed1 = nullptr;
    s_pConversationPed2 = nullptr;
}

// 0x477C10
int16 CAEPedSpeechAudioEntity::GetAudioPedType(char* name) {
    for (int16 i = 0; i < 6; ++i)
        if (!std::strcmp(name, aAudioPedTypeNames[i]))
            return i;
    return -1;
}

// 0x477CB8. Ped type 5 (SPC) has no voice table here.
int16 CAEPedSpeechAudioEntity::GetVoice(char* name, int16 pedType) {
    const char (*table)[20] = nullptr;
    int16 count = 0;
    switch (pedType) {
    case 0: table = gGenSpeechVoiceLookup; count = 209; break;
    case 1: table = gEmgSpeechVoiceLookup; count = 46; break;
    case 2: table = gPlySpeechVoiceLookup; count = 20; break;
    case 3: table = gGngSpeechVoiceLookup; count = 52; break;
    case 4: table = gGfdSpeechVoiceLookup; count = 18; break;
    default: return -1;
    }
    for (int16 i = 0; i < count; ++i)
        if (!std::strcmp(name, table[i]))
            return i;
    return -1;
}

// 0x4780B0
void CAEPedSpeechAudioEntity::DisableAllPedSpeech() {
    s_bAllSpeechDisabled = 1;
}

// 0x4780C4
void CAEPedSpeechAudioEntity::EnableAllPedSpeech() {
    s_bAllSpeechDisabled = 0;
}

// 0x4780D4. Moods: 0 AG, 1 AR, 2 CD, 3 CF, 4 CG, 5 CR, 6 PG,
// 7 PR, 8 WG, 9 WR (INFERENSI names, TERAMATI values).
int16 CAEPedSpeechAudioEntity::GetCurrentCJMood() {
    CPed* player = FindPlayerPed(0);
    if (!player)
        return 5;
    int16 wellDressed =
        (CStats::GetStatValue(66) >= 650.0f &&
         CStats::GetStatValue(14) >= 10000.0f)
            ? 1
            : 0;
    int16 gangBanging = 0;
    void* playerInfo = Field<void*>(player, 0x540);
    const int32 groupID = Field<int32>(playerInfo, 0x4C);
    auto* membership = reinterpret_cast<CPedGroupMembership*>(
        CPedGroups::ms_groups + groupID * 0x4A0 + 0x10);
    const int32 memberCount =
        membership->CountMembersExcludingLeader();
    if (memberCount > 1) {
        gangBanging = 1;
    } else if (memberCount == 1) {
        for (int32 i = 0; i < 8; ++i) {
            CPed* member = membership->GetMember(i);
            const int16 voice = Field<int16>(member, 0x3FC);
            if (Field<int32>(member, 0x720) == 8 ||
                ((voice == 37 || voice == 32 || voice == 26) &&
                 Field<int16>(member, 0x3FA) == 3)) {
                gangBanging = 1;
                break;
            }
        }
    }
    // csinc quirk: dressed -> 1, otherwise group result + 1, so
    // this is always nonzero before a mood override (TERAMATI).
    gangBanging = IsCJDressedInForGangSpeech()
        ? 1
        : static_cast<int16>(gangBanging + 1);
    const float fatStat = CStats::GetStatValue(21);
    int16 fat = (fatStat >= 600.0f &&
                 CStats::GetStatValue(23) < fatStat - 200.0f)
        ? 1
        : 0;
    void* wanted = Field<void*>(playerInfo, 0);
    const int32 wantedLevel = Field<int32>(wanted, 0x2C);
    int16 basicMood;
    if (wantedLevel > 3) {
        basicMood = 7;
    } else if (wantedLevel > 1) {
        basicMood = 1;
    } else if (CTheScripts::LastMissionPassedTime == -1) {
        basicMood = 5;
    } else {
        const int32 now =
            static_cast<int32>(CTimer::m_snTimeInMilliseconds);
        if (now < CTheScripts::LastMissionPassedTime) {
            CTheScripts::LastMissionPassedTime = now;
            basicMood = 5;
        } else if (now < CTheScripts::LastMissionPassedTime + 180000) {
            basicMood = 9;
        } else {
            basicMood = 5;
        }
    }
    if (s_nCJMoodOverrideTime > CTimer::m_snTimeInMilliseconds) {
        if (s_nCJBasicMood != -1)
            basicMood = s_nCJBasicMood;
        if (s_nCJGangBanging != -1)
            gangBanging = s_nCJGangBanging;
        if (s_nCJFat != -1)
            fat = s_nCJFat;
        if (s_nCJWellDressed != -1)
            wellDressed = s_nCJWellDressed;
    }
    switch (basicMood) {
    case 1:
        return gangBanging ? 0 : 1;
    case 5:
        return gangBanging ? 4 : (fat ? 3 : (wellDressed ? 2 : 5));
    case 7:
        return gangBanging ? 6 : 7;
    case 9:
        return gangBanging ? 8 : 9;
    default:
        return 5;
    }
}

// 0x4783DC
uint8 CAEPedSpeechAudioEntity::IsCJDressedInForGangSpeech() {
    CPed* player = FindPlayerPed(0);
    if (!player)
        return 0;
    if (CGameLogic::FindCityClosestToPoint(PositionOf(player)) != 1)
        return 0;
    void* clothes = Field<void*>(Field<void*>(player, 0x540), 8);
    struct ClothesCheck {
        int offset;
        const char* names[7];
    };
    // Key offsets TERAMATI; slot names (torso/legs/glasses/hats)
    // INFERENSI.
    static const ClothesCheck checks[] = {
        {0x28, {"hoodyagreen", "shirtbgang"}},
        {0x30, {"tracktrgang", "denimsgang"}},
        {0x68, {"bandgang", "hockey", "capgang", "capgangback",
                "capgangside", "capgangover", "capgangup"}},
        {0x64, {"bandred3", "bandblue3", "bandgang3", "bandblack3"}},
    };
    for (const ClothesCheck& check : checks) {
        const uint32 key = Field<uint32>(clothes, check.offset);
        for (const char* name : check.names) {
            if (!name)
                break;
            if (CKeyGen::GetUppercaseKey(name) == key)
                return 1;
        }
    }
    return 0;
}

// 0x478580. Only basic moods 1/5/7/9 are kept (mask 0x2A2).
void CAEPedSpeechAudioEntity::SetCJMood(int16 basicMood,
                                        uint32 overrideTime,
                                        int16 gangBanging, int16 fat,
                                        int16 wellDressed) {
    s_nCJMoodOverrideTime =
        CTimer::m_snTimeInMilliseconds + overrideTime;
    s_nCJBasicMood =
        (basicMood >= 0 && basicMood < 16 &&
         (0x2A2 >> basicMood) & 1)
            ? basicMood
            : -1;
    s_nCJGangBanging = gangBanging;
    s_nCJFat = fat;
    s_nCJWellDressed = wellDressed;
}

// 0x4785F8. b_Initialised is only set on success, never cleared
// here (quirk); a failed re-Initialise keeps the old value.
void CAEPedSpeechAudioEntity::Initialise(CEntity* entity) {
    m_pGameEntity = entity;
    m_pSound = nullptr;
    m_fEventVolume = -100.0f;
    m_LastUsedGlobalSpeechContext = -1;
    std::memset(m_NextTimeCanSayPain, 0, sizeof(m_NextTimeCanSayPain));
    m_bFemale = 0;
    m_bPlayingSpeech = 0;
    m_bSpeechDisabled = 0;
    m_bSpeechDisabledForScriptSpeech = 0;
    m_bFrontEnd = 0;
    m_bForceAudible = 0;
    const int16 model = Field<int16>(entity, 0x32);
    if (model < 0)
        return;
    if (!GetVoiceAndTypeFromModel(model))
        return;
    if (!GetSexFromModel(model))
        return;
    b_Initialised = 1;
}

// 0x478774
uint8 CAEPedSpeechAudioEntity::GetVoiceAndTypeFromModel(int32 model) {
    void* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
    m_PedType = static_cast<int16>(Field<uint16>(modelInfo, 0x6C));
    if (static_cast<uint16>(m_PedType) > 5)
        return 0;
    if (m_PedType == 5)
        return GetVoiceAndTypeForSpecialPed(
            Field<uint32>(modelInfo, 0x08));
    m_VoiceID = Field<int16>(modelInfo, 0x72);
    if (m_VoiceID < 0)
        return 0;
    reinterpret_cast<CPedModelInfo*>(modelInfo)->IncrementVoice();
    return 1;
}

// 0x47886C
uint8 CAEPedSpeechAudioEntity::GetSexFromModel(int32 model) {
    void* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
    const uint16 audioPedType = Field<uint16>(modelInfo, 0x6C);
    if (audioPedType > 5)
        return 0;
    if (audioPedType == 5)
        return 1; // m_bFemale untouched (quirk)
    const int32 pedType = Field<int32>(modelInfo, 0x54);
    m_bFemale = (pedType == 22 || pedType == 5) ? 1 : 0;
    return 1;
}

// 0x4788BC
void CAEPedSpeechAudioEntity::Terminate() {
    StopCurrentSpeech();
    m_pGameEntity = nullptr;
    b_Initialised = 0;
    m_bPlayingSpeech = 0;
    m_bSpeechDisabled = 0;
    m_bSpeechDisabledForScriptSpeech = 0;
    m_pSound = nullptr;
    m_PedType = -1;
    m_VoiceID = -1;
    m_SoundID = -1;
    m_BankID = -1;
    m_PedSpeechSlotID = -1;
    m_fEventVolume = -100.0f;
    // m_bFemale, m_bFrontEnd, m_bForceAudible and
    // m_LastUsedGlobalSpeechContext are untouched (quirk).
}

// 0x47890C
uint8 CAEPedSpeechAudioEntity::GetPedTalking() {
    // TERAMATI 0x47890C: returns the raw m_bPlayingSpeech byte
    // (r4 orig=54), not a normalised bool.
    return b_Initialised ? m_bPlayingSpeech : 0;
}

// 0x478924
void CAEPedSpeechAudioEntity::DisablePedSpeech(int16 stopCurrent) {
    if (!b_Initialised)
        return;
    m_bSpeechDisabled = 1;
    if (stopCurrent)
        StopCurrentSpeech();
}

// 0x478944
void CAEPedSpeechAudioEntity::EnablePedSpeech() {
    if (b_Initialised)
        m_bSpeechDisabled = 0;
}

// 0x478954
void CAEPedSpeechAudioEntity::DisablePedSpeechForScriptSpeech(
    int16 stopCurrent) {
    if (!b_Initialised)
        return;
    m_bSpeechDisabledForScriptSpeech = 1;
    if (stopCurrent)
        StopCurrentSpeech();
}

// 0x478974
void CAEPedSpeechAudioEntity::EnablePedSpeechForScriptSpeech() {
    if (b_Initialised)
        m_bSpeechDisabledForScriptSpeech = 0;
}

// 0x478984
uint8 CAEPedSpeechAudioEntity::CanPedHoldConversation() {
    return CanPedSayGlobalContext(169);
}

// 0x47898C. Ped types 4/5 can never say anything (TERAMATI).
uint8 CAEPedSpeechAudioEntity::CanPedSayGlobalContext(int16 ctx) {
    if (!b_Initialised || m_bSpeechDisabledForScriptSpeech)
        return 0;
    if (m_bSpeechDisabled)
        return 0;
    if (static_cast<uint16>(m_PedType) > 3)
        return 0;
    const int16* entry = FindContextEntry(ctx);
    if (!entry)
        return 0;
    return entry[1 + m_PedType] >= 0;
}

// 0x478B08
int16 CAEPedSpeechAudioEntity::GetSpecificSpeechContext(
    int16 ctx, int16 pedType) {
    if (static_cast<uint16>(ctx) > 359 ||
        static_cast<uint16>(pedType) > 5)
        return -1;
    const int16* entry = FindContextEntry(ctx);
    if (!entry)
        return -1;
    return entry[1 + pedType];
}

// 0x478B7C. Topics 6/7 map to contexts 55/54 (swapped, TERAMATI).
uint8 CAEPedSpeechAudioEntity::WillPedChatAboutTopic(int16 topic) {
    static const int16 topicContexts[8] = {48, 49, 50, 51,
                                           52, 53, 55, 54};
    if (static_cast<uint16>(topic) < 8)
        return CanPedSayGlobalContext(topicContexts[topic]);
    return topic == 8 || topic == 9;
}

// 0x478BF0
int16 CAEPedSpeechAudioEntity::GetPedType() {
    return b_Initialised ? m_PedType : -1;
}

// 0x478C08
uint8 CAEPedSpeechAudioEntity::IsPedFemaleForAudio() {
    return b_Initialised ? static_cast<uint8>(m_bFemale) : 0;
}

// 0x478C20
uint8 CAEPedSpeechAudioEntity::GetVoiceAndTypeForSpecialPed(
    uint32 nameHash) {
    for (int i = 0; i < 45; ++i) {
        if (CKeyGen::GetUppercaseKey(
                gSpecialPedVoiceNameLookup[i]) != nameHash)
            continue;
        const int16 voice = gSpecialPedVoiceLookup[i][0];
        const int16 pedType = gSpecialPedVoiceLookup[i][1];
        if (voice == -1 || pedType == -1)
            return 0;
        m_VoiceID = voice;
        m_PedType = pedType;
        m_bFemale = static_cast<uint8>(
            reinterpret_cast<const uint8*>(
                gSpecialPedVoiceLookup[i])[4]);
        return 1;
    }
    return 0;
}

// 0x478CE0
uint8 CAEPedSpeechAudioEntity::GetSexForSpecialPed(uint32) {
    return 1;
}

// 0x478CE8
int16 CAEPedSpeechAudioEntity::GetVoiceForMood(int16 mood) {
    const int32 random =
        CAEAudioUtility::GetRandomNumberInRange(0, 1);
    if (static_cast<uint16>(mood) <= 9)
        return static_cast<int16>(random + 2 * mood);
    return static_cast<int16>(static_cast<uint16>(random) + 10);
}

// 0x478D80
int16 CAEPedSpeechAudioEntity::GetNextMoodToUse(int16 mood) {
    switch (mood) {
    case 0:
        return 1;
    case 6:
        return 0;
    case 7:
        return 1;
    case 8:
        return 4;
    default:
        return 5;
    }
}

// 0x478DBC
uint8 CAEPedSpeechAudioEntity::IsGlobalContextUberImportant(int16) {
    return 0;
}

// 0x478DC4
int16 CAEPedSpeechAudioEntity::GetRepeatTime(int16 ctx) {
    if (static_cast<uint16>(ctx) > 359)
        return 0;
    const int16* entry = FindContextEntry(ctx);
    if (!entry)
        return 0;
    return static_cast<int16>(static_cast<uint16>(entry[6]));
}

// 0x478E2C
void CAEPedSpeechAudioEntity::PlayLoadedSound() {
    if (!m_pGameEntity)
        return;
    CAESound scratch;
    const CVector position =
        m_bFrontEnd ? CVector(0.0f, 1.0f, 0.0f)
                    : PositionOf(m_pGameEntity);
    const float volume = m_bFrontEnd ? 3.0f : m_fEventVolume;
    scratch.Initialise(static_cast<int16>(20 + m_PedSpeechSlotID),
                       m_SoundID, this, position, volume, 1.0f,
                       1.0f, 1.0f, 0, 0, 0.0f, 0);
    if (m_bFrontEnd) {
        scratch.m_Environment = 0x307;
    } else {
        scratch.m_Environment = 6;
        scratch.m_RollOffFactor =
            CAEVehicleAudioEntity::s_pPlayerAttachedForRadio ? 3.0f
                                                             : 2.0f;
    }
    if (m_bForceAudible)
        scratch.m_EmittedVolume = 3.0f;
    m_pSound = AESoundManager.RequestNewSound(&scratch);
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
    if (m_LastUsedGlobalSpeechContext != 337 &&
        m_LastUsedGlobalSpeechContext != 338) {
        void* taskManager = Field<void*>(m_pGameEntity, 0x538);
        auto* facial = static_cast<CTaskComplexFacial*>(
            reinterpret_cast<CTaskManager*>(
                static_cast<uint8*>(taskManager) + 8)
                ->GetTaskSecondary(3));
        facial->SetRequest(7, 2800, -1, 0);
    }
}

// 0x479004. Player slot 5 is not counted (quirk).
int16 CAEPedSpeechAudioEntity::GetNumSlotsPlayingContext(int16 ctx) {
    int16 count = 0;
    for (int i = 0; i < 5; ++i) {
        const CAEPedSpeechSlot& slot = s_PedSpeechSlots[i];
        if (slot.m_InUse != 0 && slot.m_GlobalSpeechContext == ctx)
            ++count;
    }
    return count;
}

// 0x559264
void CAEPedSpeechAudioEntity::StaticInitialise() {
    for (CAEPedSpeechSlot& slot : s_PedSpeechSlots)
        slot.Initialise();
    std::memset(s_PhraseMemory, 0xFF, sizeof(s_PhraseMemory));
    s_NextSpeechSlot = 0;
    Reset();
    // The global next-play times are randomised a second time
    // (quirk, TERAMATI).
    for (int i = 0; i < 360; ++i)
        gGlobalSpeechContextNextPlayTime[i] =
            CTimer::m_snTimeInMilliseconds +
            CAEAudioUtility::GetRandomNumberInRange(3000, 7000);
    for (auto& pair : s_Conversation)
        pair[0] = pair[1] = -1;
    s_pConversationPed1 = nullptr;
    s_pConversationPed2 = nullptr;
    s_pConversationPedSlot1 = -1;
    s_pConversationPedSlot2 = -1;
    s_pPlayerConversationPed = nullptr;
    s_bPedConversationHappening = 0;
    s_bPlayerConversationHappening = 0;
    s_bAllSpeechDisabled = 0;
    s_bAPlayerSpeaking = 0;
    s_bForceAudible = 0;
    s_nCJMoodOverrideTime = 0;
    s_nCJBasicMood = -1;
    s_nCJGangBanging = -1;
    s_nCJFat = -1;
    s_nCJWellDressed = -1;
    s_NextSpeechSlot = 0;
    // s_ConversationLength is untouched (quirk).
}
