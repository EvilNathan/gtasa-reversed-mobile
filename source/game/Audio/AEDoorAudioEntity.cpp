// CAEDoorAudioEntity — see AEDoorAudioEntity.h.
// Reimplemented from the arm64 disassembly of the locked target
// build, 0x4702EC..0x47087C plus 0x55951C. Status: reversed,
// NOT verified.
#include "AEDoorAudioEntity.h"

#include "../Core/Placeable.h" // CPlaceable, CMatrix
#include "../Core/Timer.h"     // CTimer::m_snTimeInMilliseconds
#include "AEAudioHardware.h"   // CAEAudioHardware, AEAudioHardware
#include "AESoundManager.h"    // CAESoundManager, AESoundManager

// CPhysical (Entities/Physical.h) is reversed in
// Core/Physical.h, but only its CPlaceable base is touched
// below (m_transform.m_translate at +0x08, m_pMat at +0x18,
// TERAMATI); this minimal derived declaration keeps the TU
// standalone. Dedupe against Core/Physical.h when integrating.
class CPhysical : public CPlaceable {};

// 0x55951C. Bank 51 into slot 31, the slot PlayDoorSound uses.
void CAEDoorAudioEntity::StaticInitialise() {
    AEAudioHardware.LoadSoundBank(51, 31);
}

// 0x4702EC. Both event times are zeroed with one 8-byte store;
// m_fDoorTurnSpeedLastFrame is left alone (quirk).
void CAEDoorAudioEntity::Reset() {
    m_nLastGarageDoorEventTimeMs = 0;
    m_nLastEntryExitDoorEventTimeMs = 0;
    AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
}

// 0x470308. Garage-door events 159..162; anything else is
// ignored. Every handled event stamps m_nLastGarageDoorEvent
// TimeMs with the entry time, even when nothing plays (quirk).
// 159/161 are the moving door: refused while the same event is
// already playing, then a sound-0 loop at the caller's volume/
// frequency, preceded — only if the last garage event was more
// than 300 ms ago (unsigned compare, wraps) — by a sound-2
// start sound (frequency 0.79 for 159, 1.0 for 161). 160/162
// are the stopped door: refused while they themselves play or
// while the preceding moving event (159/161) does not, then
// owned sounds are cancelled and one sound-2 plays (frequency
// 1.0 for 160, 0.79 for 162). Note 159 cancels owned sounds
// before playing, 161 does not (quirk).
void CAEDoorAudioEntity::AddAudioEvent(int32 event, CVector& position,
                                       float volume, float frequency) {
    if (static_cast<uint32>(event - 159) > 3)
        return;
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    switch (event) {
    case 159:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                159, this)) {
            AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
            if (now > m_nLastGarageDoorEventTimeMs + 300)
                PlayDoorSound(2, 159, position, volume, 0.79f);
            PlayDoorSound(0, 159, position, volume, frequency);
        }
        break;
    case 160:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                160, this) &&
            AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                159, this)) {
            AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
            PlayDoorSound(2, 160, position, volume, 1.0f);
        }
        break;
    case 161:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                161, this)) {
            if (now > m_nLastGarageDoorEventTimeMs + 300)
                PlayDoorSound(2, 161, position, volume, 1.0f);
            PlayDoorSound(0, 161, position, volume, frequency);
        }
        break;
    case 162:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                162, this) &&
            AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                161, this)) {
            AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
            PlayDoorSound(2, 162, position, volume, 0.79f);
        }
        break;
    }
    m_nLastGarageDoorEventTimeMs = now;
}

// 0x470670. Entry/exit doors: only event 163, at most once per
// 4000 ms (unsigned compare, wraps) and not while it already
// plays; refused events do not stamp the time (unlike the
// garage overload, quirk). Position is the physical's matrix
// translation when it has a matrix, else its simple transform
// (inlined GetPosition, TERAMATI offsets +0x18/+0x30/+0x08).
// No null check on physical (quirk).
void CAEDoorAudioEntity::AddAudioEvent(int32 event,
                                       CPhysical* physical) {
    if (event != 163)
        return;
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(163,
                                                                this))
        return;
    if (now <= m_nLastEntryExitDoorEventTimeMs + 4000)
        return;
    CVector& position =
        physical->m_pMat
            ? reinterpret_cast<CVector&>(physical->m_pMat->tx)
            : physical->m_transform.m_translate;
    PlayDoorSound(1, 163, position, 0.0f, 1.0f);
    m_nLastEntryExitDoorEventTimeMs = now;
}

// 0x470704. Only the moving-door loops (m_AudioEvent 159/161)
// are serviced, and only while playing (playPosition >= 1;
// finished sounds are not forgotten, there is no slot to
// forget). The loop is stopped with StopSoundAndForget in
// almost every path: once the matching stopped event (160/162)
// is playing, or — more than 10000 ms after the last garage
// event (unsigned compare, wraps) — unconditionally, playing
// the stopped sound first (after cancelling owned sounds) if
// the loop itself is still registered as playing. That late
// path also stamps m_nLastGarageDoorEventTimeMs. The one
// surviving path is within 10000 ms with no stopped sound
// playing yet.
void CAEDoorAudioEntity::UpdateParameters(CAESound* sound,
                                          int16 playPosition) {
    if (playPosition < 1)
        return;
    int32 nextEvent;
    float nextFrequency;
    if (sound->m_AudioEvent == 159) {
        nextEvent = 160;
        nextFrequency = 1.0f;
    } else if (sound->m_AudioEvent == 161) {
        nextEvent = 162;
        nextFrequency = 0.79f;
    } else {
        return;
    }
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now <= m_nLastGarageDoorEventTimeMs + 10000) {
        if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                static_cast<int16>(nextEvent), this))
            sound->StopSoundAndForget();
        return;
    }
    if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
            static_cast<int16>(nextEvent), this) &&
        AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
            static_cast<int16>(sound->m_AudioEvent), this)) {
        AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
        PlayDoorSound(2, nextEvent, sound->m_Position, 0.0f,
                      nextFrequency);
    }
    m_nLastGarageDoorEventTimeMs = now;
    sound->StopSoundAndForget();
}

// 0x470504. One door sound from bank slot 31; if bank 51 is
// not loaded there, the load is requested and nothing plays.
// Volume is the event volume plus the caller's offset (the
// event indexes m_pAudioEventVolumes unchecked, quirk).
// A position of exactly (-1000,-1000,-1000) or (0,0,0) is
// replaced by (0,1,0) and flagged front-end (environment bit
// 0) via SetIndividualEnvironment after Initialise, which
// resets it; m_AudioEvent is likewise patched after Initialise.
// The requested sound's pointer is discarded (quirk).
void CAEDoorAudioEntity::PlayDoorSound(int16 sound, int32 event,
                                       CVector& position, float volume,
                                       float frequency) {
    CAESound doorSound;
    doorSound.m_pPhysicalEntity = nullptr;
    if (!AEAudioHardware.IsSoundBankLoaded(51, 31)) {
        AEAudioHardware.LoadSoundBank(51, 31);
        return;
    }
    const float emittedVolume =
        static_cast<float>(m_pAudioEventVolumes[event]) + volume;
    CVector soundPosition = position;
    uint16 frontEnd = 0;
    if ((position.x == -1000.0f && position.y == -1000.0f &&
         position.z == -1000.0f) ||
        (position.x == 0.0f && position.y == 0.0f &&
         position.z == 0.0f)) {
        soundPosition = CVector(0.0f, 1.0f, 0.0f);
        frontEnd = 1;
    }
    doorSound.Initialise(31, sound, this, soundPosition, emittedVolume,
                         2.0f, frequency, 1.0f, 0, 4, 0.0f, 0);
    doorSound.SetIndividualEnvironment(1, frontEnd);
    doorSound.m_AudioEvent = event;
    AESoundManager.RequestNewSound(&doorSound);
}
