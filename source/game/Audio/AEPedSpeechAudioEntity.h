#pragma once

#include "../../core/Types.h"
#include "AEVehicleAudioEntity.h" // CAEAudioEntity, CAESound, CVector

// CAEPedSpeechAudioEntity — original Audio/AEPedSpeechAudioEntity.cpp
// (decl Audio/AEPedSpeechAudioEntity.h:156, size 0x130). All 59 ledger
// symbols (58 unique addresses; C1/C2 alias at 0x475778) are
// reimplemented in AEPedSpeechAudioEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), main body 0x475778..0x479080 plus StaticInitialise
// 0x559264. Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was used as a logic/name
// reference only; mobile differs in places (noted in the .cpp).
//
// Vtable _ZTV23CAEPedSpeechAudioEntity @ 0x82F640 (size 0x50), slots
// in order: UpdateParameters, AddScriptSayEvent, Terminate,
// PlayLoadedSound, GetAllocatedVoice, WillPedChatAboutTopic,
// GetPedType, IsPedFemaleForAudio (TERAMATI relocations). The
// destructor is NOT virtual and has no out-of-line symbol (inlined),
// so it is defaulted here. DWARF Bool8/Int16/UInt32 etc. are spelled
// uint8/int16/uint32 here (same ABI and mangling).
//
// Declared in DWARF but with no out-of-line symbol in the original
// (inlined at call sites): AddAudioEvent, IsSpeechDisabled,
// IsSpeechDisabledForScriptedSpeech, GetLastUsedGlobalSpeechContext.
// They are declared only; do not expect symbols for them.
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating):
// - Audio/AudioEngine.h defines a static-only CAEPedSpeechAudioEntity
//   (StaticInitialise/Service/Reset); it cannot be included together
//   with this header. Signatures match.
// - Peds/Ped.h defines an opaque CAEPedSpeechAudioEntity (size 0x130,
//   agrees, embedded in CPed at +0x340) and Ped.cpp/PlayerPed.cpp
//   asm-declare several methods below. Replace with this header.
// - Core/FileLoader.cpp asm-declares GetAudioPedType/GetVoice with a
//   wrong length prefix (24CAEPedSpeechAudioEntity; real is 23...),
//   so those references never bound to the real symbols.
// - tests/collision_stubs.cpp weak-stubs several symbols below.

class CPed;
class CAEPedSpeechAudioEntity;

// CAEPedSpeechSlot (AEPedSpeechAudioEntity.h:90, size 0x28).
// m_InUse is the slot status: 0 free, 1 loading, 2 waiting,
// 3 requested, 4 reserved, 5 playing (TERAMATI from use).
// Initialise() is inlined everywhere in the original; the body
// below is the exact field writes observed (TERAMATI).
class CAEPedSpeechSlot {
public:
    void Initialise() {
        m_InUse = 0;
        m_pAudioEntity = nullptr;
        m_pSound = nullptr;
        m_SoundID = -1;
        m_BankID = -1;
        m_StartPlaybackTime = -1; // 0xFFFFFFFF, TERAMATI
        m_GlobalSpeechContext = -1;
        m_PedType = -1;
        m_bForceAudible = 0;
        m_ReservedForPedConversation = 0;
        m_ReservedForPlayerConversation = 0;
    }

    int16 m_InUse;                        // 0x00
    uint8 m_pad02[0x6];
    CAEPedSpeechAudioEntity* m_pAudioEntity; // 0x08
    CAESound* m_pSound;                   // 0x10
    int16 m_SoundID;                      // 0x18
    int16 m_BankID;                       // 0x1A
    uint32 m_StartPlaybackTime;           // 0x1C
    int16 m_GlobalSpeechContext;          // 0x20
    int16 m_PedType;                      // 0x22
    uint8 m_bForceAudible;                // 0x24 (Bool8)
    uint8 m_ReservedForPedConversation;   // 0x25 (Bool8)
    uint8 m_ReservedForPlayerConversation; // 0x26 (Bool8)
    uint8 m_pad27;
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEPedSpeechSlot, 0x28);
VALIDATE_OFFSET(CAEPedSpeechSlot, m_pAudioEntity, 0x08);
VALIDATE_OFFSET(CAEPedSpeechSlot, m_pSound, 0x10);
VALIDATE_OFFSET(CAEPedSpeechSlot, m_SoundID, 0x18);
VALIDATE_OFFSET(CAEPedSpeechSlot, m_StartPlaybackTime, 0x1C);
VALIDATE_OFFSET(CAEPedSpeechSlot, m_GlobalSpeechContext, 0x20);
VALIDATE_OFFSET(CAEPedSpeechSlot, m_bForceAudible, 0x24);
VALIDATE_OFFSET(CAEPedSpeechSlot, m_ReservedForPlayerConversation, 0x26);

class CAEPedSpeechAudioEntity : public CAEAudioEntity {
public:
    CAEPedSpeechAudioEntity(); // 0x475778
    ~CAEPedSpeechAudioEntity() = default; // inlined in original

    void AddAudioEvent(int32 event); // decl only, no symbol
    int16 AddSayEvent(int32 event, int16 globalSpeechContext,
                      uint32 startTimeDelay, float probability,
                      uint8 overrideSilence, uint8 forceAudible,
                      uint8 frontEnd); // 0x4757C0
    virtual void AddScriptSayEvent(int32 event, int32 scriptID,
                                   uint8 overrideSilence,
                                   uint8 forceAudible,
                                   uint8 frontEnd); // 0x476AF8
    virtual void UpdateParameters(CAESound* sound,
                                  int16 playPosition); // 0x476F88

    static void StaticInitialise(); // 0x559264
    static void Service();          // 0x477198
    static void Reset();            // 0x47728C
    static uint8 RequestPedConversation(CPed* ped1, CPed* ped2); // 0x477614
    static void ReleasePedConversation();                        // 0x477AB0
    static uint8 ReservePedConversationSpeechSlots();            // 0x4772F0
    static void SetUpConversation();                             // 0x477898
    static uint8 RequestPlayerConversation(CPed* ped);           // 0x47744C
    static void ReleasePlayerConversation();                     // 0x477574
    static uint8 ReservePlayerConversationSpeechSlot();          // 0x4773CC
    static int16 GetAudioPedType(char* name);                    // 0x477C10
    static int16 GetVoice(char* name, int16 pedType);            // 0x477CB8
    static void DisableAllPedSpeech();                           // 0x4780B0
    static void EnableAllPedSpeech();                            // 0x4780C4
    static int16 GetCurrentCJMood();                             // 0x4780D4
    static void SetCJMood(int16 basicMood, uint32 overrideTime,
                          int16 gangBanging, int16 fat,
                          int16 wellDressed); // 0x478580
    static uint8 IsCJDressedInForGangSpeech();  // 0x4783DC

    void Initialise(CEntity* entity);     // 0x4785F8
    virtual void Terminate();             // 0x4788BC
    virtual void PlayLoadedSound();       // 0x478E2C
    uint8 GetPedTalking();                // 0x47890C
    void DisablePedSpeech(int16 stopCurrent); // 0x478924
    void EnablePedSpeech();                   // 0x478944
    void DisablePedSpeechForScriptSpeech(int16 stopCurrent); // 0x478954
    void EnablePedSpeechForScriptSpeech();                   // 0x478974
    uint8 CanPedHoldConversation();                          // 0x478984
    virtual int16 GetAllocatedVoice();                       // 0x477890
    uint8 IsSpeechDisabled();            // decl only, no symbol
    uint8 IsSpeechDisabledForScriptedSpeech(); // decl only
    virtual uint8 WillPedChatAboutTopic(int16 topic); // 0x478B7C
    virtual int16 GetPedType();                       // 0x478BF0
    int16 GetLastUsedGlobalSpeechContext(); // decl only, no symbol
    virtual uint8 IsPedFemaleForAudio();    // 0x478C08

    void StopCurrentSpeech();                 // 0x475DC8
    uint8 GetVoiceAndTypeFromModel(int32 model); // 0x478774
    uint8 GetVoiceAndTypeForSpecialPed(uint32 nameHash); // 0x478C20
    uint8 GetSexFromModel(int32 model);       // 0x47886C
    uint8 GetSexForSpecialPed(uint32 nameHash); // 0x478CE0
    void LoadAndPlaySpeech(uint32 startTimeDelay); // 0x4769EC
    int16 GetSoundAndBankIDs(int16 globalSpeechContext,
                             int16* specificSpeechContext); // 0x476284
    uint8 GetSoundAndBankIDsForScriptedSpeech(int32 scriptID); // 0x476F1C
    int16 GetSpecificSpeechContext(int16 globalSpeechContext,
                                   int16 pedType); // 0x478B08
    uint8 IsGlobalContextPain(int16 globalSpeechContext); // 0x475D88
    uint8 IsGlobalContextImportantForStreaming(int16 ctx); // 0x475F30
    uint8 IsGlobalContextImportantForWidescreen(int16 ctx); // 0x475D44
    uint8 IsGlobalContextImportantForInterupting(int16 ctx); // 0x475D9C
    uint8 IsGlobalContextUberImportant(int16 ctx);           // 0x478DBC
    int16 GetRepeatTime(int16 globalSpeechContext);          // 0x478DC4
    int16 CanWePlayGlobalSpeechContext(int16 ctx);           // 0x475FC8
    uint8 CanPedSayGlobalContext(int16 ctx);                 // 0x47898C
    int16 CanWePlayScriptedSpeech();                         // 0x476DD8
    int16 GetNumSlotsPlayingContext(int16 ctx);              // 0x479004
    uint32 GetNextPlayTime(int16 globalSpeechContext);       // 0x475F7C
    void SetNextPlayTime(int16 globalSpeechContext);         // 0x47673C
    int16 GetNextMoodToUse(int16 mood);                      // 0x478D80
    int16 GetVoiceForMood(int16 mood);                       // 0x478CE8
    float GetSpeechContextVolumeOffset(int16 ctx);           // 0x47680C

    static int16 s_Conversation[4][2];        // 0xBAB96A
    static int16 s_ConversationLength;        // 0xBAB97A
    static uint8 s_bForceAudible;             // 0xBAB97E (Bool8)
    static int16 s_PhraseMemory[150][2];      // 0xBAB5F8
    static CAEPedSpeechSlot s_PedSpeechSlots[6]; // 0xBAB850
    static int16 s_NextSpeechSlot;            // 0xBAB940
    static CPed* s_pConversationPed1;         // 0xBAB948
    static CPed* s_pConversationPed2;         // 0xBAB950
    static int16 s_pConversationPedSlot1;     // 0xBAB958
    static int16 s_pConversationPedSlot2;     // 0xBAB95A
    static CPed* s_pPlayerConversationPed;    // 0xBAB960
    static uint8 s_bPedConversationHappening;    // 0xBAB968 (Bool8)
    static uint8 s_bPlayerConversationHappening; // 0xBAB969 (Bool8)
    static uint8 s_bAllSpeechDisabled;        // 0xBAB97C (Bool8)
    static uint8 s_bAPlayerSpeaking;          // 0xBAB97D (Bool8)
    static uint32 s_nCJMoodOverrideTime;      // 0xBAB980
    static int16 s_nCJBasicMood;              // 0xBAB984
    static int16 s_nCJGangBanging;            // 0xBAB986
    static int16 s_nCJFat;                    // 0xBAB988
    static int16 s_nCJWellDressed;            // 0xBAB98A

    CAESound* SoundPtrs[5];          // 0x90 (unused by this TU)
    uint8 b_Initialised;             // 0xB8 (Bool8)
    uint8 m_padB9;
    int16 m_PedType;                 // 0xBA
    int16 m_VoiceID;                 // 0xBC
    int16 m_bFemale;                 // 0xBE (Int16)
    uint8 m_bPlayingSpeech;          // 0xC0 (Bool8)
    uint8 m_bSpeechDisabled;         // 0xC1 (Bool8)
    uint8 m_bSpeechDisabledForScriptSpeech; // 0xC2 (Bool8)
    uint8 m_bFrontEnd;               // 0xC3 (Bool8)
    uint8 m_bForceAudible;           // 0xC4 (Bool8)
    uint8 m_padC5[0x3];
    CAESound* m_pSound;              // 0xC8
    int16 m_SoundID;                 // 0xD0
    int16 m_BankID;                 // 0xD2
    int16 m_PedSpeechSlotID;         // 0xD4
    uint8 m_padD6[0x2];
    float m_fEventVolume;            // 0xD8
    int16 m_LastUsedGlobalSpeechContext; // 0xDC
    uint8 m_padDE[0x2];
    uint32 m_NextTimeCanSayPain[19]; // 0xE0
};
VALIDATE_SIZE(CAEPedSpeechAudioEntity, 0x130);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, SoundPtrs, 0x90);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, b_Initialised, 0xB8);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_PedType, 0xBA);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_VoiceID, 0xBC);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_bFemale, 0xBE);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_bPlayingSpeech, 0xC0);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_pSound, 0xC8);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_SoundID, 0xD0);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_PedSpeechSlotID, 0xD4);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_fEventVolume, 0xD8);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_LastUsedGlobalSpeechContext, 0xDC);
VALIDATE_OFFSET(CAEPedSpeechAudioEntity, m_NextTimeCanSayPain, 0xE0);
#pragma GCC diagnostic pop
