// CAEFrontendAudioEntity — see AEFrontendAudioEntity.h.
// Reimplemented from the arm64 disassembly of the locked target
// build, 0x47101C..0x47262C plus 0x5590F8. Status: reversed,
// NOT verified.
#include "AEFrontendAudioEntity.h"

#include "../Core/Timer.h"     // CTimer statics
#include "AEAudioHardware.h"   // CAEAudioHardware, AEAudioHardware
#include "AEAudioUtility.h"    // CAEAudioUtility
#include "AESoundManager.h"    // CAESoundManager, AESoundManager

// 0x5590F8 (AudioEngineInit_overlay.cpp in the original).
// m_nLastRetuneSoundID is set to -1 here and in Reset but is
// never read anywhere in this class (quirk, TERAMATI).
void CAEFrontendAudioEntity::Initialise() {
    m_LastPickupEventFrame = 0;
    m_LastPartMissionCompleteEventFrame = 0;
    m_LastBulletPassEventFrame = 0;
    m_nResprayStartTimeMs = 0;
    m_nLastFrontendTimerCountTimeMs = 0;
    m_bWakeupAmplifierEventTriggered = 0;
    m_BulletPassBank = 28;
    m_nLastRetuneSoundID = -1;
    m_BulletPassCount = -1;
    m_pWakeupAmplifierSound = nullptr;
    AEAudioHardware.LoadSoundBank(60, 1);
    AEAudioHardware.LoadSoundBank(59, 0);
    AEAudioHardware.LoadSoundBank(28, 42);
    m_nLoadingTrackIndex =
        static_cast<int8>(CAEAudioUtility::GetRandomNumberInRange(0, 3));
    AEAudioHardware.LoadSound(
        82, static_cast<uint16>(m_nLoadingTrackIndex * 2), 2);
    AEAudioHardware.LoadSound(
        82, static_cast<uint16>(1 | (m_nLoadingTrackIndex << 1)), 5);
}

// 0x47101C. Does not clear m_pWakeupAmplifierSound or the
// triggered flag (quirk).
void CAEFrontendAudioEntity::Terminate() {
    AESoundManager.CancelSoundsOwnedByAudioEntity(this, 0);
}

// 0x471038. m_BulletPassBank, the wakeup fields and the
// respray/timer stamps are left alone (quirk); event 47 is
// cancelled (cf. AddAudioEvent case 48).
void CAEFrontendAudioEntity::Reset() {
    m_LastPickupEventFrame = 0;
    m_LastPartMissionCompleteEventFrame = 0;
    m_LastBulletPassEventFrame = 0;
    m_nLastRetuneSoundID = -1;
    m_BulletPassCount = -1;
    AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(47,
                                                               this);
}

// 0x471060. The int16 count is returned as Bool8.
uint8 CAEFrontendAudioEntity::IsLoadingTuneActive() {
    return static_cast<uint8>(
        AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(50,
                                                                this));
}

// 0x4725F8. Reads the low byte of the selected twin loop's
// Bool16 m_bCurrentlyInUse.
uint8 CAEFrontendAudioEntity::IsRadioTuneSoundActive() {
    CAETwinLoopSoundEntity& tune =
        (CTimer::m_UserPause || CTimer::m_CodePause)
            ? m_RadioTuneSoundInPause
            : m_RadioTuneSound;
    return static_cast<uint8>(tune.m_bCurrentlyInUse);
}

// 0x4724A0. Only events 16, 27-30 and 33 (stamped into
// m_AudioEvent by AddAudioEvent) do anything while playing;
// everything else, a null sound aside, only forgets the
// wakeup-amplifier sound once it finishes (playPosition -1).
// The respray (16) and frontend-timer (33) sounds stop
// themselves once their stamp is old enough; the bullet-pass
// sounds (27-30) pan across the front as they play. Failed
// playPosition checks fall through to the wakeup forget
// (quirk).
void CAEFrontendAudioEntity::UpdateParameters(CAESound* sound,
                                              int16 playPosition) {
    if (!sound)
        return;
    switch (sound->m_AudioEvent) {
    case 16:
        if (playPosition >= 1 &&
            CTimer::m_snTimeInMilliseconds >
                m_nResprayStartTimeMs + 1900) {
            sound->StopSoundAndForget();
            return;
        }
        break;
    case 27:
    case 28:
    case 29:
    case 30: {
        if (static_cast<uint16>(playPosition) > 350)
            break;
        const float x = (sound->m_AudioEvent <= 28) ? -0.1f : 0.1f;
        const float z = (sound->m_AudioEvent == 27 ||
                         sound->m_AudioEvent == 29)
                            ? (playPosition / 350.0f) * 2.0f - 1.0f
                            : (playPosition / -350.0f) * 2.0f + 1.0f;
        sound->SetPosition(CVector(x, 0.0f, z));
        return;
    }
    case 33:
        if (playPosition >= 1 &&
            CTimer::m_snTimeInMilliseconds >
                m_nLastFrontendTimerCountTimeMs + 100) {
            sound->StopSoundAndForget();
            return;
        }
        break;
    default:
        break;
    }
    if (playPosition == -1 && m_pWakeupAmplifierSound == sound) {
        m_pWakeupAmplifierSound = nullptr;
        m_bWakeupAmplifierEventTriggered = 0;
    }
}

// 0x471088. Events above 101 (unsigned, so negatives too)
// return at once; the per-event volume byte is still read
// for the unhandled events 21-26, 39 and 52-100, which then
// do nothing. Most handled events play a stereo pair through
// one stack CAESound (positions x = -1/+1, or centre
// (0,1,0) for singles) at the event volume, roll-off and
// doppler 1.0f, patching m_RelativeFrequency to
// frequencyScaling and m_Environment after Initialise;
// cases 14/15/17, 16, 27-30, 37, 38 and 46 ignore
// frequencyScaling (quirk). Pickup/part-mission/bullet-pass
// events are throttled to one per 5 frames.
void CAEFrontendAudioEntity::AddAudioEvent(int32 event,
                                           float volumeOffset,
                                           float frequencyScaling) {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    if (static_cast<uint32>(event) > 101)
        return;
    const float volume =
        static_cast<float>(m_pAudioEventVolumes[event]) + volumeOffset;

    auto play = [&](int16 bankSlot, int16 soundId, CVector position,
                    float frequency, uint16 environment,
                    int32 audioEvent, bool patchFrequency,
                    float frequencyVariance) {
        sound.Initialise(bankSlot, soundId, this, position, volume,
                         1.0f, frequency, 1.0f, 0, 0, 0.0f, 0);
        if (patchFrequency)
            sound.m_RelativeFrequency = frequencyScaling;
        sound.m_Environment = environment;
        if (audioEvent >= 0)
            sound.m_AudioEvent = audioEvent;
        if (frequencyVariance != 0.0f)
            sound.m_FrequencyVariance = frequencyVariance;
        return AESoundManager.RequestNewSound(&sound);
    };
    auto playPair = [&](int16 bankSlot, int16 firstId, int16 secondId,
                        uint16 environment) {
        play(bankSlot, firstId, CVector(-1.0f, 0.0f, 0.0f), 1.0f,
             environment, -1, true, 0.0f);
        play(bankSlot, secondId, CVector(1.0f, 0.0f, 0.0f), 1.0f,
             environment, -1, true, 0.0f);
    };
    auto playCentre = [&](int16 bankSlot, int16 soundId,
                          uint16 environment) {
        return play(bankSlot, soundId, CVector(0.0f, 1.0f, 0.0f),
                    1.0f, environment, -1, true, 0.0f);
    };
    auto bankLoaded = [](uint16 bank, int16 slot) {
        return AEAudioHardware.IsSoundBankLoaded(bank, slot) != 0;
    };
    // One event per 5 frames; the stamp is stored before the
    // sounds are requested.
    auto frameGate = [](uint32& lastFrame) {
        const uint32 frame = CTimer::m_FrameCounter;
        if (frame < lastFrame + 5)
            return false;
        lastFrame = frame;
        return true;
    };

    switch (event) {
    case 0:
        if (bankLoaded(59, 0))
            playPair(0, 25, 26, 0x151B);
        break;
    case 1:
        if (bankLoaded(60, 1))
            playPair(1, 6, 7, 0x151B);
        break;
    case 2:
        if (bankLoaded(60, 1))
            playPair(1, 0, 1, 0x151B);
        break;
    case 3:
        if (bankLoaded(60, 1))
            playPair(1, 4, 5, 0x111B);
        break;
    case 4:
        if (bankLoaded(60, 1))
            playPair(1, 2, 3, 0x151B);
        break;
    case 5:
        if (bankLoaded(60, 1))
            playCentre(1, 8, 0x11B);
        break;
    case 6:
    case 18:
    case 19:
    case 20:
    case 40:
        if (bankLoaded(59, 0) && frameGate(m_LastPickupEventFrame))
            playPair(0, 27, 28, 0x111B);
        break;
    case 7:
    case 8:
    case 9:
    case 10:
        if (bankLoaded(59, 0) && frameGate(m_LastPickupEventFrame))
            playPair(0, 16, 17, 0x111B);
        break;
    case 11:
    case 32:
        if (bankLoaded(59, 0))
            playPair(0, 14, 15, 0x151B);
        break;
    case 12:
    case 13:
    case 43:
        if (bankLoaded(59, 0) &&
            frameGate(m_LastPartMissionCompleteEventFrame))
            playPair(0, 18, 19, 0x151B);
        break;
    case 14:
    case 15:
    case 17:
        if (bankLoaded(59, 0) && frameGate(m_LastPickupEventFrame)) {
            play(0, 27, CVector(-1.0f, 0.0f, 0.0f), 0.841f, 0x111B,
                 -1, false, 0.0f);
            play(0, 28, CVector(1.0f, 0.0f, 0.0f), 0.841f, 0x111B,
                 -1, false, 0.0f);
        }
        break;
    case 16:
        // Respray: one side is pitched up by 1.18921, chosen
        // by a coin flip; the stamp lets UpdateParameters
        // stop the pair after 1900 ms.
        if (bankLoaded(143, 5)) {
            const bool pitchedRight =
                CAEAudioUtility::ResolveProbability(0.5f) == 0;
            play(5, 28, CVector(-1.0f, 0.0f, 0.0f),
                 pitchedRight ? 1.0f : 1.18921f, 0x110F, 16, false,
                 0.0f);
            play(5, 28, CVector(1.0f, 0.0f, 0.0f),
                 pitchedRight ? 1.18921f : 1.0f, 0x110F, 16, false,
                 0.0f);
            m_nResprayStartTimeMs = CTimer::m_snTimeInMilliseconds;
        }
        break;
    case 27:
    case 28:
    case 29:
    case 30: {
        // Bullet pass: after 11 sounds the bank advances
        // (28..31, wrapping to 28) once slot 42 is quiet, and
        // that event itself plays nothing.
        if (!bankLoaded(static_cast<uint16>(m_BulletPassBank), 42))
            break;
        const uint32 frame = CTimer::m_FrameCounter;
        if (frame < m_LastBulletPassEventFrame + 5)
            break;
        if (m_BulletPassCount >= 11) {
            if (AESoundManager.AreSoundsPlayingInBankSlot(42) != 0)
                break;
            const int16 next =
                static_cast<int16>(m_BulletPassBank + 1);
            m_BulletPassBank = next > 31 ? 28 : next;
            AEAudioHardware.LoadSoundBank(
                static_cast<uint16>(m_BulletPassBank), 42);
            m_BulletPassCount = 0;
            break;
        }
        m_LastBulletPassEventFrame = frame;
        const int16 soundId = static_cast<int16>(
            CAEAudioUtility::GetRandomNumberInRange(0, 2));
        const CVector position(event <= 28 ? -0.1f : 0.1f,
                               (event == 27 || event == 29) ? -1.0f
                                                            : 1.0f,
                               0.0f);
        play(42, soundId, position, 1.0f, 0x7, event, false,
             0.03125f);
        m_BulletPassCount =
            static_cast<int16>(m_BulletPassCount + 1);
        break;
    }
    case 31:
        // Wakeup amplifier: only one at a time; the flag is
        // set only if the request succeeded.
        if (!m_bWakeupAmplifierEventTriggered && bankLoaded(59, 0)) {
            m_pWakeupAmplifierSound = playCentre(0, 8, 0x11F);
            m_bWakeupAmplifierEventTriggered =
                m_pWakeupAmplifierSound != nullptr ? 1 : 0;
        }
        break;
    case 33:
        // Frontend timer tick. The stamp is refreshed even
        // when a tick is already playing, but not when the
        // bank is missing (quirk).
        if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                33, this) == 0) {
            if (!bankLoaded(59, 0))
                break;
            play(0, 4, CVector(-1.0f, 0.0f, 0.0f), 1.0f, 0x110F, 33,
                 true, 0.0f);
            play(0, 5, CVector(1.0f, 0.0f, 0.0f), 1.0f, 0x110F, 33,
                 true, 0.0f);
        }
        m_nLastFrontendTimerCountTimeMs =
            CTimer::m_snTimeInMilliseconds;
        break;
    case 34: {
        // Radio retune start; the in-pause twin loop gets a
        // different environment (0x15B vs 0x14B).
        if (!bankLoaded(59, 0))
            break;
        const bool paused =
            CTimer::m_UserPause || CTimer::m_CodePause;
        CAETwinLoopSoundEntity& tune =
            paused ? m_RadioTuneSoundInPause : m_RadioTuneSound;
        if (tune.m_bCurrentlyInUse != 0)
            break;
        tune.Initialise(0, 2, 1, this, 200, 650, -1, -1);
        tune.PlayTwinLoopSound(CVector(0.0f, 1.0f, 0.0f), volume,
                               1.0f, 1.0f, 1.0f,
                               paused ? 0x15B : 0x14B);
        break;
    }
    case 35: {
        const bool paused =
            CTimer::m_UserPause || CTimer::m_CodePause;
        CAETwinLoopSoundEntity& tune =
            paused ? m_RadioTuneSoundInPause : m_RadioTuneSound;
        if (tune.m_bCurrentlyInUse != 0)
            tune.StopSoundAndForget();
        break;
    }
    case 37:
        if (bankLoaded(59, 0))
            play(0, 23, CVector(0.0f, 1.0f, 0.0f), 1.0f, 0x11B, -1,
                 false, 0.0f);
        break;
    case 38:
        if (bankLoaded(59, 0))
            play(0, 23, CVector(0.0f, 1.0f, 0.0f), 0.8909f, 0x11B,
                 -1, false, 0.0f);
        break;
    case 41:
        if (bankLoaded(59, 0))
            playCentre(0, 10, 0x3);
        break;
    case 42:
        if (bankLoaded(59, 0))
            playCentre(0, 11, 0x3);
        break;
    case 44:
        if (bankLoaded(59, 0))
            playPair(0, 6, 7, 0x151B);
        break;
    case 45:
        if (bankLoaded(59, 0))
            playPair(0, 12, 13, 0x151B);
        break;
    case 46:
        if (bankLoaded(59, 0))
            play(0, 9, CVector(0.0f, 1.0f, 0.0f), 1.0f, 0x11B, -1,
                 false, 0.0588f);
        break;
    case 47:
        if (bankLoaded(59, 0) &&
            AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                47, this) == 0)
            play(0, 3, CVector(0.0f, 1.0f, 0.0f), 1.0f, 0x103, 47,
                 true, 0.0f);
        break;
    case 48:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(
            47, this);
        break;
    case 49:
        if (bankLoaded(59, 0) &&
            AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                49, this) == 0)
            play(0, 24, CVector(0.0f, 1.0f, 0.0f), 1.0f, 0x103, 49,
                 true, 0.0f);
        break;
    case 50: {
        // Loading tune: both halves must be loaded and no
        // tune already playing.
        const int16 firstId =
            static_cast<int16>(m_nLoadingTrackIndex * 2);
        const int16 secondId =
            static_cast<int16>(1 | (m_nLoadingTrackIndex << 1));
        if (!AEAudioHardware.IsSoundLoaded(
                82, static_cast<uint16>(firstId), 2))
            break;
        if (!AEAudioHardware.IsSoundLoaded(
                82, static_cast<uint16>(secondId), 5))
            break;
        if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                50, this) != 0)
            break;
        play(2, firstId, CVector(-1.0f, 0.0f, 0.0f), 1.0f, 0x111B,
             50, true, 0.0f);
        play(5, secondId, CVector(1.0f, 0.0f, 0.0f), 1.0f, 0x111B,
             50, true, 0.0f);
        break;
    }
    case 51:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(
            50, this);
        break;
    case 101:
        if (bankLoaded(59, 0) &&
            AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                101, this) == 0)
            play(0, 13, CVector(0.0f, 1.0f, 0.0f), 1.0f, 0x101, 101,
                 true, 0.0f);
        break;
    default:
        break;
    }
}
