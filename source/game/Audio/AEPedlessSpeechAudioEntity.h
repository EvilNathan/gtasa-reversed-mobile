#pragma once

#include "../../core/Types.h"
#include "AEPedSpeechAudioEntity.h" // base, CAEAudioEntity, CAESound

// CAEPedlessSpeechAudioEntity — original
// Audio/AEPedSpeechAudioEntity.cpp (decl
// Audio/AEPedSpeechAudioEntity.h:306, size 0x160, public base
// CAEPedSpeechAudioEntity). All 13 ledger symbols (12 unique
// addresses; C1/C2 ctor alias at 0x47907C) are reimplemented in
// AEPedlessSpeechAudioEntity.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x47907C..0x4798B8. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. gta-reversed
// PC was used as a logic/name reference only.
//
// Vtable _ZTV27CAEPedlessSpeechAudioEntity @ 0x82F690 (size
// 0x50), slots in order: UpdateParameters, AddScriptSayEvent,
// Terminate, PlayLoadedSound, GetAllocatedVoice,
// WillPedChatAboutTopic, GetPedType, IsPedFemaleForAudio
// (TERAMATI relocations) — same slot order as the base. The
// destructor is NOT virtual and has no out-of-line symbol
// (inlined), so it is defaulted here. DWARF Bool8/Int16/UInt32
// are spelled uint8/int16/uint32 here (same ABI and mangling).
//
// Quirks kept (TERAMATI): AddSayEvent only accepts event 52
// and global speech contexts 173..175, forces m_PedType=4 /
// m_VoiceID=10, ignores its volume parameter (m_fEventVolume
// comes from m_pAudioEventVolumes[52]) and returns -1 while
// already playing; GetPedType always returns -1 and
// IsPedFemaleForAudio always 0; Initialise leaves
// m_VoiceID/m_SoundID/m_BankID/m_PedSpeechSlotID untouched.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque
//   CAEPedlessSpeechAudioEntity (size 0x160, agrees, embedded
//   in CAudioEngine at +0x2D50) with only Initialise/AddSayEvent
//   declared; it cannot be included together with this header.
//   Signatures match.
// - tests/collision_stubs.cpp weak-stubs Initialise/AddSayEvent
//   below; tests/test_audio_engine.cpp defines them strong.
//   The strong definitions in AEPedlessSpeechAudioEntity.cpp
//   must replace those.

class CAEPedlessSpeechAudioEntity : public CAEPedSpeechAudioEntity {
public:
    CAEPedlessSpeechAudioEntity(); // 0x47907C
    ~CAEPedlessSpeechAudioEntity() = default; // inlined in original

    // Hides the base AddSayEvent (different signature).
    int16 AddSayEvent(int32 event, int16 globalSpeechContext,
                      CEntity* entity, uint32 startTimeDelay,
                      float volume, uint8 overrideSilence,
                      uint8 forceAudible, uint8 frontEnd); // 0x4790C4
    void AddScriptSayEvent(int32 event, int32 scriptID,
                           uint8 overrideSilence, uint8 forceAudible,
                           uint8 frontEnd) override; // 0x479894, empty
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x4793C4

    void Initialise(); // 0x4794A0, hides base Initialise(CEntity*)
    void Terminate() override;       // 0x479504
    void PlayLoadedSound() override; // 0x47967C
    void StopCurrentSpeech();        // 0x4795E4, hides base's

    int16 GetAllocatedVoice() override; // 0x479898, always -1
    uint8 WillPedChatAboutTopic(int16 topic) override; // 0x4798A0, 0
    int16 GetPedType() override;        // 0x4798A8, always -1
    uint8 IsPedFemaleForAudio() override; // 0x4798B0, always 0

    // Hides the base SoundPtrs at 0x90 (DWARF reuses the name);
    // neither array is touched by this class's code (TERAMATI).
    CAESound* SoundPtrs[5];          // 0x130
    CEntity* m_pEntityAttachedTo;    // 0x158
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEPedlessSpeechAudioEntity, 0x160);
VALIDATE_OFFSET(CAEPedlessSpeechAudioEntity, SoundPtrs, 0x130);
VALIDATE_OFFSET(CAEPedlessSpeechAudioEntity, m_pEntityAttachedTo,
                0x158);
#pragma GCC diagnostic pop
