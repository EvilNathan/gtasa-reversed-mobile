// CAESoundManager — see AESoundManager.h for layout, provenance
// and integration conflicts. Reimplemented from the arm64
// disassembly of the locked target build; address of each
// function is noted at its definition. Status: reversed, NOT
// yet verified on device.
//
// Service is one shared body for the paused and unpaused cases
// in the original: only the time-step computation differs, and
// the pause flags are re-read at the points noted below. The
// CAESound helpers it inlines (UpdatePlayTime, UpdateParameters,
// CalculateVolume, GetRelativePosition,
// GetRelativePlaybackFrequencyWithDoppler,
// GetSlowMoFrequencyScalingFactor) are called out-of-line here;
// they are already reversed in AESound.cpp with identical
// semantics (TERAMATI against the inlined code).

#include "AESoundManager.h"
#include "AEAudioHardware.h" // AEAudioHardware (0xBA9640)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#include "../Core/Camera.h" // CEntity (CleanUpOldReference)
#pragma GCC diagnostic pop
#include "../Core/Timer.h" // CTimer pause flags / times

CAESoundManager AESoundManager; // 0xBAC900

// --- Externals (original mangled names; not reversed yet) ---
// CAEAudioUtility (11 ledger symbols, unmapped) is declared
// minimally here, as in AESound.cpp; dedupe when it lands.
class CAEAudioUtility {
public:
    static float GetRandomNumberInRange(float min, float max);
    // 0x46DC24
};

namespace {

// CTimer::m_UserPause || m_CodePause, read as bytes in the
// original at each site noted in Service.
bool GamePaused() {
    return CTimer::m_UserPause || CTimer::m_CodePause;
}

// Shared tail of the Cancel* functions (inlined in each in the
// original): request stop, optionally drop the owner and the
// request-updates bit, unregister the physical entity.
void CancelSound(CAESound& sound, bool clearOwner) {
    sound.m_bRequestedStopped = 1;
    if (clearOwner) {
        sound.m_pAudioEntity = nullptr;
        sound.m_Environment &= ~0x0004; // request-updates
    }
    if (sound.m_pPhysicalEntity) {
        sound.m_pPhysicalEntity->CleanUpOldReference(
            &sound.m_pPhysicalEntity);
        sound.m_pPhysicalEntity = nullptr;
    }
}

// Shared scan of the AreSounds* functions: 2 if a matching
// sound is physically playing, else 1 if any matches, else 0.
template <typename Match>
int16 AreSoundsPlaying(CAESoundManager& self, Match match) {
    int16 result = 0;
    for (CAESound& sound : self.m_VirtuallyPlayingSoundList) {
        if (sound.m_bCurrentlyInUse && match(sound)) {
            if (sound.m_bPhysicallyPlaying)
                return 2;
            result = 1;
        }
    }
    return result;
}

} // namespace

// 0x484EF4. Member destruction only: each embedded CAESound
// unregisters its physical entity, last to first (TERAMATI).
CAESoundManager::~CAESoundManager() = default;

// 0x558F70 (AudioEngineInit_overlay.cpp). Quirks (TERAMATI):
// fewer than 11 hardware channels fails without touching
// m_AllocatedPhysicalChannels; m_ChannelPosition and
// m_PrioritisedSoundList are left uninitialised; the
// AllocateChannels call is inlined in the original (the
// reversed out-of-line version is called here, same semantics).
uint8 CAESoundManager::Initialise() {
    const uint16 numChannels =
        AEAudioHardware.GetNumAvailableChannels();
    if (numChannels < 11)
        return 0;
    m_AllocatedPhysicalChannels = numChannels < 300 ? numChannels : 300;
    m_AudioHardwareHandle =
        AEAudioHardware.AllocateChannels(m_AllocatedPhysicalChannels);
    if (m_AudioHardwareHandle == -1)
        return 0;
    m_PhysicallyPlayingSoundList =
        new CAEPhysicallyPlayingSound[m_AllocatedPhysicalChannels];
    m_ChannelPosition = new int16[m_AllocatedPhysicalChannels];
    m_PrioritisedSoundList =
        new tSoundReference[m_AllocatedPhysicalChannels];
    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        sound.m_bCurrentlyInUse = 0;
        sound.m_bPhysicallyPlaying = 0;
    }
    for (int32 i = 0; i < m_AllocatedPhysicalChannels; ++i)
        m_PhysicallyPlayingSoundList[i].m_SoundReference = -1;
    m_TimeLastCalled = CTimer::m_snTimeInMilliseconds;
    m_GamePausedLastFrame = 0;
    m_bManualPause = 0;
    m_TimeLastCalledUnpaused = 0;
    return 1;
}

// 0x483D54
void CAESoundManager::Terminate() {
    delete[] m_PhysicallyPlayingSoundList;
    delete[] m_ChannelPosition;
    delete[] m_PrioritisedSoundList;
    m_PhysicallyPlayingSoundList = nullptr;
    m_ChannelPosition = nullptr;
    m_PrioritisedSoundList = nullptr;
}

// 0x483DB0. Only flags in-use sounds requested-stopped and
// unregisters their physical entities; nothing else is cleared
// (quirk, TERAMATI).
void CAESoundManager::Reset() {
    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (!sound.m_bCurrentlyInUse)
            continue;
        sound.m_bRequestedStopped = 1;
        if (sound.m_pPhysicalEntity) {
            sound.m_pPhysicalEntity->CleanUpOldReference(
                &sound.m_pPhysicalEntity);
            sound.m_pPhysicalEntity = nullptr;
        }
    }
}

// 0x483E0C
void CAESoundManager::PauseManually(uint8 pause) {
    m_bManualPause = pause;
}

// 0x483E18
void CAESoundManager::Service() {
    for (int32 i = 0; i < m_AllocatedPhysicalChannels; ++i)
        m_PrioritisedSoundList[i] = -1;

    int32 timeStep;
    if (!GamePaused() && !m_bManualPause) {
        const uint32 now = CTimer::m_snTimeInMilliseconds;
        const uint32 base = m_GamePausedLastFrame
                                ? m_TimeLastCalledUnpaused
                                : m_TimeLastCalled;
        m_TimeLastCalled = now;
        timeStep = static_cast<int32>(now - base);
        m_GamePausedLastFrame = 0;
    } else {
        const uint32 now =
            CTimer::m_snTimeInMillisecondsPauseMode;
        if (m_GamePausedLastFrame) {
            timeStep = static_cast<int32>(now - m_TimeLastCalled);
        } else {
            timeStep = 0;
            m_TimeLastCalledUnpaused = m_TimeLastCalled;
        }
        m_TimeLastCalled = now;
        m_GamePausedLastFrame = 1;
    }

    AEAudioHardware.GetChannelPlayTimes(m_AudioHardwareHandle,
                                        m_ChannelPosition);
    AEAudioHardware.GetVirtualChannelSoundLengths(
        m_VirtualChannelSoundLengths);
    AEAudioHardware.GetVirtualChannelSoundLoopStartTimes(
        m_VirtualChannelSoundLoopStartTimes);

    // Convert start-percentage play times to absolute times
    // once the hardware knows the sound length.
    for (int32 i = 0; i < 300; ++i) {
        CAESound& sound = m_VirtuallyPlayingSoundList[i];
        if (!sound.m_bCurrentlyInUse || !sound.m_bAudioHardwareAware)
            continue;
        if (!(sound.m_Environment & 0x0020)) // start-percentage
            continue;
        sound.m_Environment &= ~0x0020;
        if (!sound.m_bPhysicallyPlaying) {
            sound.m_nPlayTime = static_cast<int16>(
                static_cast<float>(m_VirtualChannelSoundLengths[i] *
                                   sound.m_nPlayTime) /
                100.0f);
        }
    }

    // Physically playing sounds take their channel position;
    // requested-stopped ones are stopped in hardware.
    // (Sound references are trusted unchecked, as in the
    // original.)
    for (int32 i = 0; i < m_AllocatedPhysicalChannels; ++i) {
        const tSoundReference ref =
            m_PhysicallyPlayingSoundList[i].m_SoundReference;
        if (ref == -1)
            continue;
        CAESound& sound = m_VirtuallyPlayingSoundList[ref];
        sound.m_nPlayTime = m_ChannelPosition[i];
        if (sound.m_bRequestedStopped)
            AEAudioHardware.StopSound(m_AudioHardwareHandle,
                                      static_cast<uint16>(i));
    }

    // Advance virtual play times. Paused sounds only advance
    // if unpausable; the game-pause flags are read once here,
    // the manual flag per sound (TERAMATI).
    const bool gamePaused = GamePaused();
    for (int32 i = 0; i < 300; ++i) {
        CAESound& sound = m_VirtuallyPlayingSoundList[i];
        if (!sound.m_bCurrentlyInUse || !sound.m_bAudioHardwareAware)
            continue;
        if (sound.m_FrameDelay != 0)
            continue;
        const bool advance = (!gamePaused && !m_bManualPause) ||
                             (sound.m_Environment & 0x0010);
        sound.UpdatePlayTime(
            m_VirtualChannelSoundLengths[i],
            m_VirtualChannelSoundLoopStartTimes[i],
            advance ? static_cast<int16>(timeStep) : int16(0));
    }

    // A channel that finished frees its physical slot.
    for (int32 i = 0; i < m_AllocatedPhysicalChannels; ++i) {
        if (m_ChannelPosition[i] == -1)
            m_PhysicallyPlayingSoundList[i].m_SoundReference = -1;
    }

    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (sound.m_bCurrentlyInUse && sound.m_FrameDelay == 0 &&
            sound.m_nPlayTime == -1)
            sound.SoundHasFinished();
    }

    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (sound.m_bCurrentlyInUse)
            sound.UpdateParameters(sound.m_nPlayTime);
    }

    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (sound.m_bCurrentlyInUse)
            sound.CalculateVolume();
    }

    // Prioritise: uncancellable physically-playing sounds are
    // pinned at the front; the rest are insertion-sorted by
    // descending listener volume into the remaining slots,
    // with play-physically sounds jumping ahead of louder
    // non-play-physically ones (TERAMATI). The pinned count is
    // the insertion lower bound and does not grow.
    int32 numPinned = 0;
    for (int32 i = 0; i < m_AllocatedPhysicalChannels; ++i) {
        const tSoundReference ref =
            m_PhysicallyPlayingSoundList[i].m_SoundReference;
        if (ref != -1 &&
            (m_VirtuallyPlayingSoundList[ref].m_Environment &
             0x0002)) // uncancellable
            m_PrioritisedSoundList[numPinned++] = ref;
    }
    for (int32 i = 0; i < 300; ++i) {
        CAESound& sound = m_VirtuallyPlayingSoundList[i];
        if (!sound.m_bCurrentlyInUse)
            continue;
        if (sound.m_bPhysicallyPlaying &&
            (sound.m_Environment & 0x0002))
            continue; // already pinned
        if (sound.m_FrameDelay != 0)
            continue;
        const float volume = sound.m_ListenerVolume;
        const uint16 environment = sound.m_Environment;
        int32 k = m_AllocatedPhysicalChannels - 1;
        if (numPinned <= k) {
            while (m_PrioritisedSoundList[k] == -1) {
                if (--k < numPinned)
                    break;
            }
        }
        if (k >= numPinned) {
            while (true) {
                const CAESound& other = m_VirtuallyPlayingSoundList
                    [m_PrioritisedSoundList[k]];
                if (volume < other.m_ListenerVolume &&
                    ((environment >> 3) & 1) <=
                        ((other.m_Environment >> 3) & 1))
                    break;
                if (--k < numPinned)
                    break;
            }
        }
        if (k == m_AllocatedPhysicalChannels - 1)
            continue; // full, and this is the lowest priority
        for (int32 pos = m_AllocatedPhysicalChannels - 1;
             pos > k + 1; --pos)
            m_PrioritisedSoundList[pos] =
                m_PrioritisedSoundList[pos - 1];
        m_PrioritisedSoundList[k + 1] =
            static_cast<tSoundReference>(i);
    }

    // Stop physically-playing sounds that did not make the
    // prioritised list; consume the ones that did.
    for (int32 i = 0; i < m_AllocatedPhysicalChannels; ++i) {
        const tSoundReference ref =
            m_PhysicallyPlayingSoundList[i].m_SoundReference;
        if (ref == -1)
            continue;
        int32 k = 0;
        while (k < m_AllocatedPhysicalChannels &&
               m_PrioritisedSoundList[k] != ref)
            ++k;
        if (k == m_AllocatedPhysicalChannels) {
            m_VirtuallyPlayingSoundList[ref].m_bPhysicallyPlaying =
                0;
            m_PhysicallyPlayingSoundList[i].m_SoundReference = -1;
            AEAudioHardware.StopSound(m_AudioHardwareHandle,
                                      static_cast<uint16>(i));
        } else {
            m_PrioritisedSoundList[k] = -1;
        }
    }

    // Start prioritised sounds on free physical channels.
    int32 channel = 0;
    for (int32 i = 0; i < m_AllocatedPhysicalChannels; ++i) {
        const tSoundReference ref = m_PrioritisedSoundList[i];
        if (ref == -1 || channel >= m_AllocatedPhysicalChannels)
            continue;
        while (channel < m_AllocatedPhysicalChannels &&
               m_PhysicallyPlayingSoundList[channel]
                       .m_SoundReference != -1)
            ++channel;
        if (channel >= m_AllocatedPhysicalChannels)
            continue;
        m_PhysicallyPlayingSoundList[channel].m_SoundReference = ref;
        CAESound& sound = m_VirtuallyPlayingSoundList[ref];
        sound.m_bPhysicallyPlaying = 1;
        float frequency =
            sound.GetRelativePlaybackFrequencyWithDoppler();
        frequency *= sound.GetSlowMoFrequencyScalingFactor();
        const uint16 env = sound.m_Environment;
        // Environment bits remapped to hardware sound flags
        // (TERAMATI); bit 9 set only for front-end+unpausable.
        const int16 flags = static_cast<int16>(
            (env & 0x0001) | ((env >> 8) & 0x0002) |
            ((env >> 6) & 0x0004) | ((env >> 2) & 0x0008) |
            ((env >> 2) & 0x0010) | ((env >> 4) & 0x0040) |
            ((env >> 4) & 0x0080) | ((env >> 4) & 0x0100) |
            ((env & 0x0011) == 0x0011 ? 0x0200 : 0));
        AEAudioHardware.PlaySound(
            m_AudioHardwareHandle, static_cast<uint16>(channel),
            static_cast<uint16>(sound.m_SoundID),
            static_cast<uint16>(sound.m_BankSlotID),
            sound.m_nPlayTime, flags, sound.m_RelativeFrequency);
        AEAudioHardware.SetChannelVolume(
            m_AudioHardwareHandle, static_cast<uint16>(channel),
            sound.m_ListenerVolume, 0);
        CVector relative;
        sound.GetRelativePosition(&relative);
        AEAudioHardware.SetChannelPosition(
            m_AudioHardwareHandle, static_cast<uint16>(channel),
            &relative, 0);
        AEAudioHardware.SetChannelFrequencyScalingFactor(
            m_AudioHardwareHandle, static_cast<uint16>(channel),
            frequency);
        ++channel;
    }

    // Update every physically-playing channel. Pause flags are
    // re-read per channel (TERAMATI); paused non-unpausable
    // sounds are silenced (-100 dB, frequency 0) but still get
    // a position update.
    for (int32 i = 0; i < m_AllocatedPhysicalChannels; ++i) {
        const tSoundReference ref =
            m_PhysicallyPlayingSoundList[i].m_SoundReference;
        if (ref == -1)
            continue;
        CAESound& sound = m_VirtuallyPlayingSoundList[ref];
        if (!sound.m_bCurrentlyInUse)
            continue;
        if ((GamePaused() || m_bManualPause) &&
            !(sound.m_Environment & 0x0010)) { // unpausable
            AEAudioHardware.SetChannelVolume(
                m_AudioHardwareHandle, static_cast<uint16>(i),
                -100.0f, 0);
            AEAudioHardware.SetChannelFrequencyScalingFactor(
                m_AudioHardwareHandle, static_cast<uint16>(i),
                0.0f);
        } else {
            AEAudioHardware.SetChannelVolume(
                m_AudioHardwareHandle, static_cast<uint16>(i),
                sound.m_ListenerVolume, 0);
            float frequency =
                sound.GetRelativePlaybackFrequencyWithDoppler();
            frequency *= sound.GetSlowMoFrequencyScalingFactor();
            AEAudioHardware.SetChannelFrequencyScalingFactor(
                m_AudioHardwareHandle, static_cast<uint16>(i),
                frequency);
        }
        CVector relative;
        sound.GetRelativePosition(&relative);
        AEAudioHardware.SetChannelPosition(
            m_AudioHardwareHandle, static_cast<uint16>(i),
            &relative, 0);
    }

    AEAudioHardware.Service();

    // Mark in-use sounds hardware-aware and count frame delays
    // down (paused: only unpausable sounds; game-pause flags
    // read once, manual flag per sound, TERAMATI).
    const bool paused = GamePaused();
    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (!sound.m_bCurrentlyInUse)
            continue;
        const int8 frameDelay =
            static_cast<int8>(sound.m_FrameDelay);
        sound.m_bAudioHardwareAware = 1;
        if (frameDelay < 1)
            continue;
        if (!paused && !m_bManualPause)
            sound.m_FrameDelay =
                static_cast<uint8>(sound.m_FrameDelay - 1);
        else if (sound.m_Environment & 0x0010) // unpausable
            sound.m_FrameDelay =
                static_cast<uint8>(sound.m_FrameDelay - 1);
    }
}

// 0x484A2C. Copies the scratch sound into the first free
// virtual slot, then unregisters the scratch's physical entity
// (the copy re-registered it in operator=). Frequency variance
// randomises the playback frequency only when
// 0 < variance < relative frequency (TERAMATI).
CAESound* CAESoundManager::RequestNewSound(CAESound* sound) {
    for (int32 i = 0; i < 300; ++i) {
        CAESound& slot = m_VirtuallyPlayingSoundList[i];
        if (slot.m_bCurrentlyInUse)
            continue;
        slot = *sound;
        if (sound->m_pPhysicalEntity) {
            sound->m_pPhysicalEntity->CleanUpOldReference(
                &sound->m_pPhysicalEntity);
            sound->m_pPhysicalEntity = nullptr;
        }
        slot.m_bCurrentlyInUse = 1;
        slot.m_bPhysicallyPlaying = 0;
        slot.m_bRequestedStopped = 0;
        slot.m_bAudioHardwareAware = 0;
        slot.m_fHeadroom = AEAudioHardware.GetSoundHeadroom(
            static_cast<uint16>(slot.m_SoundID),
            slot.m_BankSlotID);
        float frequency = slot.m_RelativeFrequency;
        const float variance = slot.m_FrequencyVariance;
        if (variance > 0.0f && variance < frequency)
            frequency += CAEAudioUtility::GetRandomNumberInRange(
                -variance, variance);
        slot.m_RelativePlaybackFrequency = frequency;
        AEAudioHardware.RequestVirtualChannelSoundInfo(
            static_cast<uint16>(i),
            static_cast<uint16>(slot.m_SoundID),
            static_cast<uint16>(slot.m_BankSlotID));
        return &slot;
    }
    return nullptr;
}

// 0x484B2C
int16 CAESoundManager::AreSoundsPlayingInBankSlot(int16 bankSlot) {
    return AreSoundsPlaying(*this, [bankSlot](const CAESound& s) {
        return static_cast<uint16>(s.m_BankSlotID) ==
               static_cast<uint16>(bankSlot);
    });
}

// 0x484B7C
int16 CAESoundManager::
    AreSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* audioEntity) {
    return AreSoundsPlaying(
        *this, [event, audioEntity](const CAESound& s) {
            return s.m_AudioEvent == event &&
                   s.m_pAudioEntity == audioEntity;
        });
}

// 0x484BDC
int16 CAESoundManager::
    AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* audioEntity,
        CPhysical* physical) {
    return AreSoundsPlaying(
        *this, [event, audioEntity, physical](const CAESound& s) {
            return s.m_AudioEvent == event &&
                   s.m_pAudioEntity == audioEntity &&
                   s.m_pPhysicalEntity ==
                       reinterpret_cast<CEntity*>(physical);
        });
}

// 0x484C48
void CAESoundManager::CancelSoundsOfThisEventPlayingForThisEntity(
    int16 event, CAEAudioEntity* audioEntity) {
    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (sound.m_bCurrentlyInUse &&
            sound.m_AudioEvent == event &&
            sound.m_pAudioEntity == audioEntity)
            CancelSound(sound, true);
    }
}

// 0x484CDC
void CAESoundManager::
    CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* audioEntity,
        CPhysical* physical) {
    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (sound.m_bCurrentlyInUse &&
            sound.m_AudioEvent == event &&
            sound.m_pAudioEntity == audioEntity &&
            sound.m_pPhysicalEntity ==
                reinterpret_cast<CEntity*>(physical))
            CancelSound(sound, true);
    }
}

// 0x484D8C
void CAESoundManager::CancelSoundsInBankSlot(int16 bankSlot,
                                             uint8 clearOwner) {
    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (sound.m_bCurrentlyInUse &&
            static_cast<uint16>(sound.m_BankSlotID) ==
                static_cast<uint16>(bankSlot))
            CancelSound(sound, clearOwner != 0);
    }
}

// 0x484E18
void CAESoundManager::CancelSoundsOwnedByAudioEntity(
    CAEAudioEntity* audioEntity, uint8 clearOwner) {
    for (CAESound& sound : m_VirtuallyPlayingSoundList) {
        if (sound.m_bCurrentlyInUse &&
            sound.m_pAudioEntity == audioEntity)
            CancelSound(sound, clearOwner != 0);
    }
}

// 0x484EA4
tSoundReference CAESoundManager::GetVirtualChannelForPhysicalChannel(
    tSoundReference physicalChannel) {
    const int16 offset = static_cast<int16>(physicalChannel -
                                            m_AudioHardwareHandle);
    if (offset < 0 || offset >= m_AllocatedPhysicalChannels)
        return -1;
    return m_PhysicallyPlayingSoundList[offset].m_SoundReference;
}
