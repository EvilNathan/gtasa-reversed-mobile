// CAEScriptAudioEntity — see AEScriptAudioEntity.h for layout,
// provenance and integration conflicts. Reimplemented from the
// arm64 disassembly of the locked target build; address of each
// function is noted at its definition. Status: reversed, NOT yet
// verified on device.
//
// Quirks kept as observed (TERAMATI):
// - Reset/ClearMissionAudio do not clear the slots'
//   AudioEvent/BankID/SoundID; Reset also leaves the mesh-gate
//   count, crane volume/frequency and last-trigger time alone.
// - Initialise only initialises the four mission slots.
// - Get/SetMissionAudioPosition, GetMissionAudioEvent and
//   AttachMissionAudioToPhysical have no slot bounds check.
// - PlayLoadedMissionAudio indexes m_pAudioEventVolumes with
//   the unmasked signed AudioEvent (only 0xFFFF is special).
// - PlayMissionBankSound silently does nothing for slots 0/1.
// - UpdateParameters keeps scanning the remaining slots after
//   handling a match (unless playPosition is -1, which clears
//   that slot's pSound and stops), and its event switch runs
//   once per non-matching slot, so e.g. the envelope step can
//   apply up to four times per call.
// - ProcessMissionAudioEvent case 0x440 cancels event 0x441,
//   case 0x469 cancels 0x468, case 0x467 cancels 0x466, case
//   0x455 cancels 0x454, case 0x43A cancels 0x439, case 0x48A
//   cancels 0x489 (start/stop pairs).

#include "AEScriptAudioEntity.h"
#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds

namespace {

template <typename T>
T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// CPlaceable position: matrix at +0x18, translation at
// matrix+0x30, or the inline vector at +0x08 when there is no
// matrix (TERAMATI, inlined at every use site).
CVector* PositionPtrOf(const void* entity) {
    const void* matrix =
        Field<const void*>(const_cast<void*>(entity), 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x08;
    return const_cast<CVector*>(
        reinterpret_cast<const CVector*>(base));
}

CVector PositionOf(const void* entity) {
    return *PositionPtrOf(entity);
}

float EventVolume(int32 event) {
    return static_cast<float>(
        CAEAudioEntity::m_pAudioEventVolumes[event]);
}

bool IsFrontEndMarker(const CVector& v) {
    return (v.x == -1000.0f && v.y == -1000.0f &&
            v.z == -1000.0f) ||
           (v.x == 0.0f && v.y == 0.0f && v.z == 0.0f);
}

// Shared position/front-end resolution of the two Play*
// functions: a physical entity wins; the (-1000,-1000,-1000)
// and (0,0,0) markers become front-end (0,1,0). PlayMission-
// BankSound additionally treats (-1,0,0)/(1,0,0) as front-end
// with the position left unchanged.
void ResolvePosition(CVector& position, CPhysical* physical,
                     bool missionBank, CVector& outPos,
                     uint16& outFrontEnd) {
    if (physical) {
        outPos = PositionOf(physical);
        outFrontEnd = 0;
    } else if (IsFrontEndMarker(position)) {
        outPos = CVector(0.0f, 1.0f, 0.0f);
        outFrontEnd = 1;
    } else if (missionBank && position.y == 0.0f &&
               position.z == 0.0f &&
               (position.x == -1.0f || position.x == 1.0f)) {
        outPos = position;
        outFrontEnd = 1;
    } else {
        outPos = position;
        outFrontEnd = 0;
    }
}

} // namespace

// --- Externals (original mangled names; not reversed yet) ---

class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max);
    static uint8 GetBankAndSoundFromScriptSlotAudioEvent(
        int32* event, int32* bank, int32* sound, int32 slot);
};

class CAEAudioHardware {
public:
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot);
    void LoadSoundBank(uint16 bank, int16 slot);
    void LoadSound(uint16 bank, uint16 sound, int16 slot);
    uint8 GetSoundLoadingStatus(uint16 bank, uint16 sound,
                                int16 slot);
    uint8 GetSoundBankLoadingStatus(uint16 bank, int16 slot);
};
extern CAEAudioHardware AEAudioHardware asm("AEAudioHardware");

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
    int16 AreSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* entity);
    int16 AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* entity, CPhysical* physical);
    int16 AreSoundsPlayingInBankSlot(int16 slot);
    void CancelSoundsInBankSlot(int16 slot, uint8 a);
    void CancelSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* entity);
    void CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* entity, CPhysical* physical);
};
extern CAESoundManager AESoundManager asm("AESoundManager");

class CAEAmbienceTrackManager {
public:
    void PlaySpecialMissionAmbienceTrack(int32 track);
    void StopSpecialMissionAmbienceTrack();
};
extern CAEAmbienceTrackManager AEAmbienceTrackManager
    asm("AEAmbienceTrackManager"); // 0x86797C

enum eWeaponType : int32;

class CAudioEngine {
public:
    void ReportFrontendAudioEvent(int32 event, float a, float b);
    void ReportWeaponEvent(int32 event, eWeaponType weapon,
                           CPhysical* physical);
    void ReportWaterSplash(CPhysical* physical, float volume,
                           uint8 a);
    void ReportWaterSplash(CVector position, float volume);
};
extern CAudioEngine AudioEngine asm("AudioEngine");

class CLocalisation {
public:
    // Vehicles/Automobile.h declares this as returning bool;
    // mangling is the same either way.
    static uint8 Blood();
};

class CAEPedAudioEntity {
public:
    void AddAudioEvent(int32 event, float a, float b,
                       CPhysical* physical, uint8 c, int32 d,
                       uint32 e);
};

// --- CAEScriptAudioEntity ---

// 0x559594
void CAEScriptAudioEntity::Initialise() {
    for (auto& slot : m_MissionSlotSettings) {
        slot.vAudioPosition = CVector(-1000.0f, -1000.0f, -1000.0f);
        slot.pAttachedPhysical = nullptr;
        slot.pSound = nullptr;
        slot.AudioEvent = -1;
        slot.BankID = -1;
        slot.SoundID = -1;
    }
}

// 0x480888
void CAEScriptAudioEntity::Reset() {
    for (int32 i = 0; i < 4; ++i) {
        AESoundManager.CancelSoundsInBankSlot(
            static_cast<int16>(0x1A + i), 1);
        auto& slot = m_MissionSlotSettings[i];
        slot.vAudioPosition = CVector(-1000.0f, -1000.0f, -1000.0f);
        slot.pAttachedPhysical = nullptr;
        slot.pSound = nullptr;
    }
    m_bMiniGameOneShotTriggered = 0;
    m_bInACrane = 0;
    m_pCrane = nullptr;
    m_fMissionSoundEnvelopePhase = 2.0f;
}

// 0x480948
void CAEScriptAudioEntity::ClearMissionAudio(uint8 slot) {
    if (slot > 3)
        return;
    AESoundManager.CancelSoundsInBankSlot(
        static_cast<int16>(0x1A + slot), 1);
    auto& settings = m_MissionSlotSettings[slot];
    settings.vAudioPosition =
        CVector(-1000.0f, -1000.0f, -1000.0f);
    settings.pAttachedPhysical = nullptr;
    settings.pSound = nullptr;
}

// 0x4809A4
void CAEScriptAudioEntity::Service() {
    if (!m_pCrane)
        return;
    if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
            0x3FB, this))
        return;
    CVector position(-1000.0f, -1000.0f, -1000.0f);
    PlayResidentSoundEvent(0x28, 0x2C, 0, 0x3FB, position, m_pCrane,
                           0.0f, 1.0f, 0, 2.5f);
}

// 0x480C10 — empty in the original (single ret).
void CAEScriptAudioEntity::AddAudioEvent(int32) {}

// 0x480A30
void CAEScriptAudioEntity::PlayResidentSoundEvent(
    int16 bankSlot, int16 bank, int16 sound, uint16 event,
    CVector& position, CPhysical* physical, float volumeOffset,
    float frequency, int16 playTime, float rollOff) {
    if (!AEAudioHardware.IsSoundBankLoaded(
            static_cast<uint16>(bank), bankSlot))
        return;
    const float volume = EventVolume(event) + volumeOffset;
    CVector pos;
    uint16 frontEnd;
    ResolvePosition(position, physical, false, pos, frontEnd);
    ScratchSound.Initialise(bankSlot, sound, this, pos, volume,
                            rollOff, frequency, 1.0f, 0, 0, 0.0f, 0);
    ScratchSound.m_nPlayTime = playTime;
    ScratchSound.m_Environment = 0x26;
    ScratchSound.SetIndividualEnvironment(1, frontEnd);
    if (physical) {
        ScratchSound.SetIndividualEnvironment(0x80, 1);
        ScratchSound.RegisterWithPhysicalEntity(
            reinterpret_cast<CEntity*>(physical));
    }
    ScratchSound.m_AudioEvent = event;
    AESoundManager.RequestNewSound(&ScratchSound);
}

// 0x480F64
void CAEScriptAudioEntity::PlayMissionBankSound(
    uint16 event, CVector& position, CPhysical* physical,
    int16 sound, uint8 slot, uint8 checkPlaying,
    float volumeOffset, float rollOff, float frequency) {
    if ((slot & 0xFE) != 2)
        return;
    if (checkPlaying &&
        AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
            static_cast<int16>(event), this))
        return;
    if (!AEAudioHardware.IsSoundBankLoaded(
            static_cast<uint16>(
                m_MissionSlotSettings[slot].BankID),
            static_cast<int16>(0x1A + slot)))
        return;
    const float volume = EventVolume(event) + volumeOffset;
    CVector pos;
    uint16 frontEnd;
    ResolvePosition(position, physical, true, pos, frontEnd);
    ScratchSound.Initialise(static_cast<int16>(0x1A + slot), sound,
                            this, pos, volume, rollOff, frequency,
                            1.0f, 0, 0, 0.0f, 0);
    ScratchSound.m_Environment = 6;
    ScratchSound.SetIndividualEnvironment(1, frontEnd);
    if (physical) {
        ScratchSound.SetIndividualEnvironment(0x80, 1);
        ScratchSound.RegisterWithPhysicalEntity(
            reinterpret_cast<CEntity*>(physical));
    }
    ScratchSound.m_AudioEvent = event;
    AESoundManager.RequestNewSound(&ScratchSound);
}

// 0x4811C4
void CAEScriptAudioEntity::PreloadMissionAudio(uint8 slot,
                                               int32 event) {
    if (slot > 3)
        return;
    if (slot >= 2) {
        if (AESoundManager.AreSoundsPlayingInBankSlot(
                static_cast<int16>(0x1A + slot)))
            return;
    } else if (m_MissionSlotSettings[slot].pSound) {
        return;
    }
    auto& settings = m_MissionSlotSettings[slot];
    if (!CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
            &event, &settings.BankID, &settings.SoundID, slot))
        return;
    if (settings.SoundID >= 0)
        AEAudioHardware.LoadSound(
            static_cast<uint16>(settings.BankID),
            static_cast<uint16>(settings.SoundID),
            static_cast<int16>(0x1A + slot));
    else
        AEAudioHardware.LoadSoundBank(
            static_cast<uint16>(settings.BankID),
            static_cast<int16>(0x1A + slot));
    settings.pAttachedPhysical = nullptr;
    settings.vAudioPosition =
        CVector(-1000.0f, -1000.0f, -1000.0f);
    settings.AudioEvent = event;
}

// 0x4812C4
uint8 CAEScriptAudioEntity::IsMissionAudioSampleFinished(
    uint8 slot) {
    if (slot > 3)
        return 1;
    if (slot >= 2)
        return AESoundManager.AreSoundsPlayingInBankSlot(
                   static_cast<int16>(0x1A + slot)) == 0;
    return m_MissionSlotSettings[slot].pSound == nullptr;
}

// 0x481324
uint8 CAEScriptAudioEntity::GetMissionAudioLoadingStatus(
    uint8 slot) {
    if (slot > 3)
        return 1;
    const auto& settings = m_MissionSlotSettings[slot];
    if (settings.BankID < 0)
        return 1;
    if (settings.SoundID < 0)
        return AEAudioHardware.GetSoundBankLoadingStatus(
            static_cast<uint16>(settings.BankID),
            static_cast<int16>(0x1A + slot));
    return AEAudioHardware.GetSoundLoadingStatus(
        static_cast<uint16>(settings.BankID),
        static_cast<uint16>(settings.SoundID),
        static_cast<int16>(0x1A + slot));
}

// 0x481378
void CAEScriptAudioEntity::PlayLoadedMissionAudio(uint8 slot) {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    if (slot > 3)
        return;
    auto& settings = m_MissionSlotSettings[slot];
    if (settings.BankID < 0 || settings.SoundID < 0)
        return;
    if (AEAudioHardware.GetSoundLoadingStatus(
            static_cast<uint16>(settings.BankID),
            static_cast<uint16>(settings.SoundID),
            static_cast<int16>(0x1A + slot)) != 1)
        return;
    float volume;
    uint16 flag;
    if (settings.AudioEvent == 0xFFFF) {
        volume = -100.0f;
        flag = 0;
    } else {
        const uint8 raw = reinterpret_cast<const uint8*>(
            CAEAudioEntity::m_pAudioEventVolumes)
            [settings.AudioEvent];
        volume = static_cast<float>(static_cast<int8>(raw));
        if (slot <= 1) {
            if (raw == 0x80)
                volume = 6.0f;
            flag = 1;
        } else {
            flag = 0;
        }
    }
    CVector pos;
    uint16 frontEnd;
    if (settings.pAttachedPhysical) {
        pos = PositionOf(settings.pAttachedPhysical);
        frontEnd = 0;
    } else {
        ResolvePosition(settings.vAudioPosition, nullptr, false,
                        pos, frontEnd);
    }
    sound.Initialise(static_cast<int16>(0x1A + slot),
                     static_cast<int16>(settings.SoundID), this, pos,
                     volume, 2.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
    sound.m_Environment = 0xE;
    sound.SetIndividualEnvironment(1, frontEnd);
    sound.SetIndividualEnvironment(0x100, flag);
    sound.SetIndividualEnvironment(0x200, flag);
    sound.SetIndividualEnvironment(0x800, flag);
    settings.pSound = AESoundManager.RequestNewSound(&sound);
}

// 0x4815D4 — no bounds check in the original.
tAudioEvent CAEScriptAudioEntity::GetMissionAudioEvent(uint8 slot) {
    return m_MissionSlotSettings[slot].AudioEvent;
}

// 0x4815E8 — no bounds check in the original.
CVector* CAEScriptAudioEntity::GetMissionAudioPosition(uint8 slot) {
    auto& settings = m_MissionSlotSettings[slot];
    if (settings.pAttachedPhysical)
        return PositionPtrOf(settings.pAttachedPhysical);
    if (IsFrontEndMarker(settings.vAudioPosition))
        return nullptr;
    return &settings.vAudioPosition;
}

// 0x481694 — no bounds check in the original.
void CAEScriptAudioEntity::SetMissionAudioPosition(
    uint8 slot, CVector& position) {
    auto& settings = m_MissionSlotSettings[slot];
    settings.vAudioPosition = position;
    settings.pAttachedPhysical = nullptr;
}

// 0x4816B8 — no bounds check in the original.
void CAEScriptAudioEntity::AttachMissionAudioToPhysical(
    uint8 slot, CPhysical* physical) {
    auto& settings = m_MissionSlotSettings[slot];
    settings.pAttachedPhysical = physical;
    settings.vAudioPosition =
        CVector(-1000.0f, -1000.0f, -1000.0f);
}

// 0x4816E0
void CAEScriptAudioEntity::ReportMissionAudioEvent(
    uint16 event, CVector& position) {
    ProcessMissionAudioEvent(event, position, nullptr, 0.0f, 1.0f);
}

// 0x482C38
void CAEScriptAudioEntity::ReportMissionAudioEvent(
    uint16 event, CPhysical* physical, float a, float b) {
    CVector position(-1000.0f, -1000.0f, -1000.0f);
    ProcessMissionAudioEvent(event, position, physical, a, b);
}

// 0x480C14
void CAEScriptAudioEntity::UpdateParameters(CAESound* sound,
                                            int16 playPosition) {
    if (!sound)
        return;
    CVector frontEndPos(-1000.0f, -1000.0f, -1000.0f);
    for (auto& slot : m_MissionSlotSettings) {
        if (slot.pSound == sound) {
            if (playPosition == -1) {
                slot.pSound = nullptr;
                break;
            }
            if (slot.pAttachedPhysical)
                sound->SetPosition(
                    PositionOf(slot.pAttachedPhysical));
            continue;
        }
        const uint32 now = CTimer::m_snTimeInMilliseconds;
        switch (sound->m_AudioEvent) {
        case 0x68: // crane loop
            if (now > m_nLastMiniGameLoopTriggerTimeMs + 300) {
                sound->StopSoundAndForget();
                m_nLastMiniGameLoopTriggerTimeMs = 0;
                PlayResidentSoundEvent(
                    0x28, 0x2C, 2, 0x3FD, sound->m_Position,
                    reinterpret_cast<CPhysical*>(
                        sound->m_pPhysicalEntity),
                    -12.0f, 1.0f, 0, 2.5f);
            } else {
                sound->m_EmittedVolume = m_fCraneVolume;
                sound->m_RelativeFrequency =
                    m_fCraneFrequencyScaling;
            }
            break;
        case 0x412:
        case 0x48F:
        case 0x499:
            if (now > m_nLastMiniGameLoopTriggerTimeMs + 300) {
                sound->StopSoundAndForget();
                m_nLastMiniGameLoopTriggerTimeMs = 0;
            }
            break;
        case 0x47B:
            if (now > m_nLastMiniGameLoopTriggerTimeMs + 500) {
                sound->StopSoundAndForget();
                m_nLastMiniGameLoopTriggerTimeMs = 0;
            }
            break;
        case 0x459:
        case 0x45E: { // mission sound envelope
            const float target =
                EventVolume(sound->m_AudioEvent);
            if (m_fMissionSoundEnvelopePhase == 1.0f) {
                if (sound->m_EmittedVolume < target) {
                    const float raised =
                        sound->m_EmittedVolume + 0.1f;
                    sound->m_EmittedVolume =
                        raised < target ? raised : target;
                }
            } else if (m_fMissionSoundEnvelopePhase == 2.0f) {
                const float floor = target - 18.0f;
                if (sound->m_EmittedVolume > floor) {
                    const float lowered =
                        sound->m_EmittedVolume - 0.1f;
                    sound->m_EmittedVolume =
                        lowered > floor ? lowered : floor;
                } else {
                    sound->StopSoundAndForget();
                }
            }
            break;
        }
        case 0x43E: { // mini-game loop
            if (now > m_nLastMiniGameLoopTriggerTimeMs + 4500) {
                if (sound->m_EmittedVolume > -40.0f) {
                    sound->m_EmittedVolume -= 0.1f;
                } else {
                    sound->StopSoundAndForget();
                    m_nLastMiniGameLoopTriggerTimeMs = 0;
                }
                if (sound->m_RelativeFrequency > 0.0f) {
                    const float lowered =
                        sound->m_RelativeFrequency - 0.001f;
                    sound->m_RelativeFrequency =
                        lowered > 0.0f ? lowered : 0.0f;
                }
            }
            if (now > m_nLastMiniGameLoopTriggerTimeMs + 4800 &&
                !m_bMiniGameOneShotTriggered) {
                PlayMissionBankSound(
                    0x488, frontEndPos, nullptr,
                    static_cast<int16>(
                        CAEAudioUtility::GetRandomNumberInRange(
                            1, 3)),
                    3, 0, 0.0f, 2.0f, 1.0f);
                m_bMiniGameOneShotTriggered = 1;
            }
            break;
        }
        default:
            break;
        }
    }
}

// 0x4816F0 — switch on event (0x68 and 0x3E8..0x4A6 handled,
// everything else is a no-op). a/b are only used by the crane
// loop case 0x68 (volume offset / frequency).
void CAEScriptAudioEntity::ProcessMissionAudioEvent(
    uint16 event, CVector& position, CPhysical* physical, float a,
    float b) {
    auto pmbs = [&](uint16 ev, int16 sound, uint8 slot,
                    uint8 check, float volumeOffset, float rollOff,
                    float frequency) {
        PlayMissionBankSound(ev, position, physical, sound, slot,
                             check, volumeOffset, rollOff, frequency);
    };
    // Mission-bank sound on slot 3, unchecked, (0, 2, 1).
    auto bank3 = [&](uint16 ev, int16 sound) {
        pmbs(ev, sound, 3, 0, 0.0f, 2.0f, 1.0f);
    };
    auto resident = [&](int16 bankSlot, int16 bank, int16 sound,
                        uint16 ev, float volumeOffset,
                        float frequency, int16 playTime,
                        float rollOff) {
        PlayResidentSoundEvent(bankSlot, bank, sound, ev, position,
                               physical, volumeOffset, frequency,
                               playTime, rollOff);
    };
    auto cancel = [&](int16 ev) {
        AESoundManager
            .CancelSoundsOfThisEventPlayingForThisEntity(ev, this);
    };
    auto cancelPhysical = [&](int16 ev) {
        if (physical)
            AESoundManager
                .CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(
                    ev, this, physical);
        else
            cancel(ev);
    };
    auto frontend = [&](int32 ev, float freq) {
        AudioEngine.ReportFrontendAudioEvent(ev, 0.0f, freq);
    };
    auto ambience = [&](int32 track) {
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(
            track);
    };
    auto door = [&](int32 ev, float freq) {
        CVector pos =
            physical ? PositionOf(physical) : position;
        m_DoorAudioEntity.AddAudioEvent(ev, pos, 0.0f, freq);
    };
    auto stamp = [&]() {
        m_nLastMiniGameLoopTriggerTimeMs =
            CTimer::m_snTimeInMilliseconds;
    };

    switch (event) {
    case 0x68: // crane loop
        if (!m_bInACrane)
            break;
        if (!AESoundManager
                 .AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
                     0x68, this, physical))
            resident(0x28, 0x2C, 1, 0x68, a, b, 0, 2.5f);
        m_fCraneVolume = EventVolume(0x68) + a;
        m_fCraneFrequencyScaling = b;
        stamp();
        break;
    case 0x3E8:
        CAEVehicleAudioEntity::DisableHelicoptors();
        break;
    case 0x3E9:
        CAEVehicleAudioEntity::EnableHelicoptors();
        break;
    case 0x3EA:
        resident(2, 0x27, 0x40, 0x3EA, 0.0f, 0.79f, 0x23, 1.0f);
        break;
    case 0x3ED:
        pmbs(0x3ED, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x3EE:
        cancel(0x3ED);
        break;
    case 0x3EF:
        pmbs(0x3EF, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x3F0:
        cancel(0x3EF);
        break;
    case 0x3F1:
    case 0x47C:
        resident(2, 0x27,
                 static_cast<int16>(
                     CAEAudioUtility::GetRandomNumberInRange(
                         0x14, 0x1C)),
                 event, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 0x3F2:
        bank3(0x3F2, static_cast<int16>(
                         CAEAudioUtility::GetRandomNumberInRange(
                             0, 2)));
        break;
    case 0x3F3:
        bank3(0x3F3, 3);
        break;
    case 0x3F4:
        if (!AESoundManager
                 .AreSoundsOfThisEventPlayingForThisEntity(0x3F4,
                                                           this))
            bank3(0x3F4, 4);
        break;
    case 0x3F6:
        bank3(0x3F6, 10);
        break;
    case 0x3F8:
        bank3(0x3F8, 8);
        break;
    case 0x3F9:
        bank3(0x3F9, static_cast<int16>(
                         CAEAudioUtility::GetRandomNumberInRange(
                             3, 5)));
        break;
    case 0x3FA:
        bank3(0x3FA, 7);
        break;
    case 0x3FB: // enter crane
        if (!AEAudioHardware.IsSoundBankLoaded(0x2C, 0x28)) {
            if (AESoundManager.AreSoundsPlayingInBankSlot(0x28))
                AESoundManager.CancelSoundsInBankSlot(0x28, 0);
            AEAudioHardware.LoadSoundBank(0x2C, 0x28);
        }
        m_pCrane = physical;
        m_bInACrane = 1;
        break;
    case 0x3FC:
        if (!m_bInACrane)
            break;
        if (!AESoundManager
                 .AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
                     0x3FC, this, physical))
            resident(0x28, 0x2C, 1, 0x3FC, 0.0f, 1.0f, 0, 2.5f);
        break;
    case 0x3FD:
        if (!m_bInACrane)
            break;
        cancelPhysical(0x3FC);
        resident(0x28, 0x2C, 2, 0x3FD, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 0x3FE: // leave crane
        if (!m_bInACrane)
            break;
        AESoundManager.CancelSoundsInBankSlot(0x28, 1);
        resident(0x28, 0x2C, 3, 0x3FE, 0.0f, 1.0f, 0, 2.5f);
        m_pCrane = nullptr;
        m_bInACrane = 0;
        break;
    case 0x401:
        bank3(0x401, 1);
        break;
    case 0x402:
        bank3(0x402, 0);
        break;
    case 0x403:
        resident(2, 0x27, 0x13, 0x403, 0.0f, 1.0f, 0x46, 1.0f);
        break;
    case 0x404:
        if (AEAudioHardware.IsSoundBankLoaded(0xF2, 0x1C))
            pmbs(0x404, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        else if (AEAudioHardware.IsSoundBankLoaded(0x159, 0x1C))
            pmbs(0x404, 3, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x405:
        pmbs(0x405, 2, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x406:
        pmbs(0x406, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x407:
        bank3(0x407, static_cast<int16>(
                         CAEAudioUtility::GetRandomNumberInRange(
                             2, 6)));
        break;
    case 0x408:
        bank3(0x408, 1);
        break;
    case 0x409:
        cancelPhysical(0x409);
        break;
    case 0x40B:
    case 0x481:
        door(0x9F, 1.0f);
        break;
    case 0x40C:
    case 0x482:
    case 0x48E:
        door(0xA0, 1.0f);
        break;
    case 0x40F:
        resident(5, 0x8F, 0x41, 0x40F, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 0x411:
        bank3(0x411, 8);
        break;
    case 0x412:
        pmbs(0x412, 0, 3, 1, 0.0f, 2.0f, 1.0f);
        stamp();
        break;
    case 0x413:
        pmbs(0x413, 2, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x414:
        pmbs(0x414, 1, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x415:
        bank3(0x415, 5);
        break;
    case 0x416:
        bank3(0x416, 4);
        break;
    case 0x417:
        pmbs(0x417, 3, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x418:
        pmbs(0x418, 7, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x419:
        pmbs(0x419, 6, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x41A:
        pmbs(0x41A, 9, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x41B:
        pmbs(0x41B, 10, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x41C:
    case 0x41E:
        frontend(0x28, 1.0f);
        break;
    case 0x41D:
    case 0x41F:
        frontend(0xE, 1.0f);
        break;
    case 0x420:
        frontend(0x2C, 1.0f);
        break;
    case 0x421:
        frontend(0x2D, 1.0f);
        break;
    case 0x422:
    case 0x472:
    case 0x47D:
        frontend(0x2B, 1.0f);
        break;
    case 0x423:
        bank3(0x423, 5);
        break;
    case 0x424:
        bank3(0x424, 2);
        break;
    case 0x425:
        bank3(0x425, 3);
        break;
    case 0x426:
        ambience(0x99);
        break;
    case 0x427:
    case 0x42D:
    case 0x435:
    case 0x44A:
    case 0x477:
    case 0x49E:
    case 0x4A0:
    case 0x4A2:
    case 0x4A4:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 0x428:
        bank3(0x428, 6);
        break;
    case 0x429:
        bank3(0x429, 0);
        break;
    case 0x42A:
        bank3(0x42A, 1);
        break;
    case 0x42B:
        pmbs(0x42B, 4, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x42C:
        ambience(0x96);
        break;
    case 0x42E:
        bank3(0x42E, 6);
        break;
    case 0x42F:
        bank3(0x42F, 4);
        break;
    case 0x430:
        bank3(0x430, 2);
        break;
    case 0x431:
        bank3(0x431, 5);
        break;
    case 0x432:
        bank3(0x432, 1);
        break;
    case 0x433:
        pmbs(0x433, 1, 3, 0, 0.0f, 2.0f, 0.79f);
        break;
    case 0x434:
        ambience(0x8D);
        break;
    case 0x436:
        pmbs(0x436, 3, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x437:
        pmbs(0x437, 2, 2, 1, 0.0f, 3.0f, 1.0f);
        break;
    case 0x438:
        pmbs(0x438, 1, 2, 1, 0.0f, 3.0f, 1.0f);
        break;
    case 0x439:
        pmbs(0x439, 3, 2, 1, 0.0f, 3.0f, 1.0f);
        pmbs(0x439, 0, 2, 0, 0.0f, 3.0f, 1.0f);
        break;
    case 0x43A:
        cancel(0x439);
        pmbs(0x43A, 4, 2, 1, 0.0f, 3.0f, 1.0f);
        break;
    case 0x43B:
        frontend(1, 1.0f);
        break;
    case 0x43C:
        frontend(2, 1.0f);
        break;
    case 0x43D:
        frontend(4, 1.0f);
        break;
    case 0x43E:
        bank3(0x43E, 0);
        m_bMiniGameOneShotTriggered = 0;
        stamp();
        break;
    case 0x43F:
        bank3(0x43F, 3);
        break;
    case 0x440:
        cancelPhysical(0x441);
        bank3(0x440, 2);
        break;
    case 0x441:
        bank3(0x441, 0);
        break;
    case 0x442:
        bank3(0x442, 1);
        break;
    case 0x447:
        resident(2, 0x27, 0x41, 0x447, 0.0f, 1.0f, 0x10, 1.0f);
        break;
    case 0x449:
        ambience(0x91);
        break;
    case 0x44C: // mesh gate, alternating sounds
        if (m_nMeshGateTriggerCount != 0)
            resident(2, 0x27, 0x45, 0x44C, 0.0f, 1.0f, 0x3F,
                     1.0f);
        else
            resident(2, 0x27, 0x46, 0x44C, 0.0f, 1.0f, 0x3E,
                     1.0f);
        m_nMeshGateTriggerCount = static_cast<int8>(
            (m_nMeshGateTriggerCount + 1) % 2);
        break;
    case 0x44D:
        if (m_nMeshGateTriggerCount != 0)
            resident(2, 0x27, 0x45, 0x44D, 0.0f, 0.94f, 0x21,
                     1.0f);
        else
            resident(2, 0x27, 0x46, 0x44D, 0.0f, 1.0f, 0x19,
                     1.0f);
        m_nMeshGateTriggerCount = static_cast<int8>(
            (m_nMeshGateTriggerCount + 1) % 2);
        break;
    case 0x44E:
        pmbs(0x44E, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x44F:
        pmbs(0x44F, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x450:
        pmbs(0x450, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x451:
        pmbs(0x451, 2, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x453:
        if (AEAudioHardware.IsSoundBankLoaded(0xA7, 0x1C))
            pmbs(0x453, 3, 2, 0, 0.0f, 2.0f, 1.0f);
        else if (AEAudioHardware.IsSoundBankLoaded(0x159, 0x1C))
            pmbs(0x453, 4, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x454:
        pmbs(0x454, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        pmbs(0x454, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x455:
        cancel(0x454);
        pmbs(0x455, 2, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x456:
        pmbs(0x456, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x457:
        pmbs(0x457, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x459:
        pmbs(0x459, 0, 3, 1, -18.0f, 2.0f, 1.0f);
        m_fMissionSoundEnvelopePhase = 1.0f;
        break;
    case 0x45A:
    case 0x45F:
        m_fMissionSoundEnvelopePhase = 2.0f;
        break;
    case 0x45B:
        bank3(0x45B, 2);
        break;
    case 0x45C:
        bank3(0x45C, 3);
        break;
    case 0x45D:
        bank3(0x45D, 7);
        break;
    case 0x45E:
        pmbs(0x45E, 1, 3, 1, -18.0f, 2.0f, 1.0f);
        m_fMissionSoundEnvelopePhase = 1.0f;
        break;
    case 0x460:
        bank3(0x460, 0);
        break;
    case 0x461:
        bank3(0x461, 1);
        break;
    case 0x462:
        pmbs(0x462, 2, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x463:
        bank3(0x463, 4);
        break;
    case 0x464:
        pmbs(0x464, 5, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x465:
        pmbs(0x465, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x466:
        pmbs(0x466, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        pmbs(0x466, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x467:
        cancel(0x466);
        pmbs(0x467, 2, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x468:
        pmbs(0x468, 2, 2, 0, 0.0f, 2.0f, 1.0f);
        pmbs(0x468, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x469:
        cancelPhysical(0x468);
        pmbs(0x469, 3, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x46A:
        resident(5, 0x8F, 0x3A, 0x46A, 0.0f, 1.0f, 0, 1.0f);
        resident(5, 0x8F, 0x28, 0x46A, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 0x46B:
        resident(2, 0x27, 0x21, 0x46B, 0.0f, 1.0f, 0, 1.0f);
        resident(2, 0x27, 0x32, 0x46B, 0.0f, 0.79f, 0x16, 1.0f);
        break;
    case 0x46C:
        if (physical)
            AudioEngine.ReportWeaponEvent(
                0x91, static_cast<eWeaponType>(0x2B), physical);
        else {
            CVector pos = position;
            PlayResidentSoundEvent(5, 0x8F, 0x2D, 0x46C, pos,
                                   nullptr, 0.0f, 1.0f, 0, 1.0f);
        }
        break;
    case 0x46D:
        frontend(0x2E, 1.0f);
        break;
    case 0x46E:
        frontend(0x10, 1.0f);
        break;
    case 0x46F:
        resident(5, 0x8F, 0x22, 0x46F, 5.0f, 1.0f, 0, 1.0f);
        resident(5, 0x8F, 0x28, 0x46F, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 0x470:
        resident(5, 0x8F, 0x52, 0x470, -3.0f, 1.0f, 0, 1.0f);
        break;
    case 0x471:
        frontend(0x2B, 1.12f);
        break;
    case 0x473:
        frontend(0x2B, 1.26f);
        break;
    case 0x474:
        resident(2, 0x27,
                 static_cast<int16>(
                     CAEAudioUtility::GetRandomNumberInRange(
                         0x14, 0x1C)),
                 0x474, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 0x475:
        resident(2, 0x27,
                 static_cast<int16>(
                     CAEAudioUtility::GetRandomNumberInRange(
                         0x14, 0x1C)),
                 0x475, 0.0f, 1.0f, 0, 1.0f);
        resident(2, 0x27, 0x41, 0x475, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 0x476:
        ambience(0xA0);
        break;
    case 0x478:
        if (physical)
            AudioEngine.ReportWaterSplash(physical, -6.0f, 0);
        else
            AudioEngine.ReportWaterSplash(position, -6.0f);
        break;
    case 0x479:
        resident(2, 0x27, 0x13, 0x479, 0.0f, 1.0f, 0x41, 1.0f);
        break;
    case 0x47B:
        if (AESoundManager
                .AreSoundsOfThisEventPlayingForThisEntity(0x47B,
                                                          this))
            break;
        resident(0x11, 0x4A, 7, 0x47B, 0.0f, 1.0f, 0, 1.0f);
        stamp();
        break;
    case 0x47E:
        frontend(7, 1.0f);
        break;
    case 0x47F:
        pmbs(0x47F, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x480:
        pmbs(0x480, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x483:
        pmbs(0x483, 0, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x484:
        pmbs(0x484, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x485:
        if (physical)
            AudioEngine.ReportWeaponEvent(
                0x91, static_cast<eWeaponType>(0x1F), physical);
        break;
    case 0x486:
        bank3(0x486, 3);
        break;
    case 0x487: {
        CVector pos =
            physical ? PositionOf(physical) : position;
        m_ExplosionAudioEntity.AddAudioEvent(0x81, pos, 0.0f);
        break;
    }
    case 0x489:
        pmbs(0x489, 1, 2, 0, 0.0f, 2.0f, 1.0f);
        break;
    case 0x48A:
        cancelPhysical(0x489);
        break;
    case 0x48B:
        resident(0x29, 0, 0, 0x48B, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 0x48C: {
        CVector left(-1.0f, 0.0f, 0.0f);
        CVector right(1.0f, 0.0f, 0.0f);
        PlayMissionBankSound(0x48C, left, nullptr, 0, 3, 0, 0.0f,
                             2.0f, 1.0f);
        PlayMissionBankSound(0x48C, right, nullptr, 1, 3, 0, 0.0f,
                             2.0f, 1.0f);
        break;
    }
    case 0x48D:
        door(0x9F, 0.79f);
        break;
    case 0x48F:
        pmbs(0x48F, 0, 3, 1, 0.0f, 2.0f, 1.0f);
        stamp();
        break;
    case 0x490:
        bank3(0x490, 0);
        break;
    case 0x491:
        bank3(0x491, 1);
        break;
    case 0x492:
        bank3(0x492, 6);
        break;
    case 0x493:
        bank3(0x493, 1);
        break;
    case 0x494:
        bank3(0x494, 2);
        break;
    case 0x495:
        pmbs(0x495, 5, 3, 0, 0.0f, 2.0f, 0.67f);
        break;
    case 0x496:
        pmbs(0x496, 5, 3, 0, 0.0f, 2.0f, 0.79f);
        break;
    case 0x497:
        bank3(0x497, 5);
        break;
    case 0x498:
        pmbs(0x498, 8, 3, 1, 0.0f, 2.0f, 0.38f);
        break;
    case 0x499:
        pmbs(0x499, 0, 3, 1, 0.0f, 2.0f, 1.0f);
        stamp();
        break;
    case 0x49A:
        pmbs(0x49A, 3, 3, 1, 0.0f, 2.0f, 1.0f);
        break;
    case 0x49B:
        bank3(0x49B, 4);
        break;
    case 0x49C:
        bank3(0x49C, 7);
        break;
    case 0x49D:
        ambience(0xAC);
        break;
    case 0x49F:
        ambience(0x95);
        break;
    case 0x4A1:
        ambience(0x8E);
        break;
    case 0x4A3:
        ambience(0xA1);
        break;
    case 0x4A5:
        // Ped audio entity lives at physical+0x198; the type
        // bits at physical+0x5A must be 3 (TERAMATI offsets,
        // names BELUM TERBUKTI).
        if (CLocalisation::Blood() && physical &&
            (Field<uint8>(physical, 0x5A) & 7) == 3)
            Field<CAEPedAudioEntity>(physical, 0x198)
                .AddAudioEvent(0x77, 0.0f, 1.0f, physical, 0, 0, 0);
        break;
    case 0x4A6:
        resident(5, 0x8F,
                 static_cast<int16>(
                     CAEAudioUtility::GetRandomNumberInRange(
                         0x4E, 0x50)),
                 0x4A6, 0.0f, 1.0f, 0, 1.0f);
        break;
    default:
        break;
    }
}
