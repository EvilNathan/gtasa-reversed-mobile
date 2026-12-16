// CAEFireAudioEntity — see AEFireAudioEntity.h.
// Reimplemented from the arm64 disassembly of the locked target
// build, 0x470B70..0x471018 plus 0x559530. Status: reversed,
// NOT verified.
#include "AEFireAudioEntity.h"

#include <algorithm> // std::min (fminnm in the original)

#include "../Maths/Quaternion.h" // RwMatrixTag
#include "AEAudioHardware.h"     // CAEAudioHardware, AEAudioHardware
#include "AESoundManager.h"      // CAESoundManager, AESoundManager

// FxSystem_c (Effects/fxSystem.h) is reversed in Fx/FxSystem.h,
// but that header defines its own CAEFireAudioEntity and cannot
// be included here (see the header note); only the two methods
// called below are declared, with the original mangled names
// (TERAMATI via PLT relocations in the locked build).
class FxSystem_c {
public:
    void GetCompositeMatrix(RwMatrixTag* matrix); // 0x43FEE4
    int32 GetPlayStatus();                        // 0x4402BC
};

// 0x8688D8, 5 floats {1.16, 1.08, 1.0, 0.92, 0.84} (TERAMATI).
// Owning TU BELUM TERBUKTI; declared extern, not defined here.
extern float gfFireFrequencyVariations[];

int8 CAEFireAudioEntity::m_snLastFireFrequencyIndex; // 0xBAAF98

// 0x559530.
void CAEFireAudioEntity::StaticInitialise() {
    AEAudioHardware.LoadSoundBank(52, 4);
}

// 0x470B70.
void CAEFireAudioEntity::Initialise(FxSystem_c* parentEffectSystem) {
    m_pFireSound2 = nullptr;
    m_pParentEffectSystem = parentEffectSystem;
    m_pFireSound = nullptr;
}

// 0x470B7C. Sound pointers are not nulled (quirk).
void CAEFireAudioEntity::Terminate() {
    AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
    m_pParentEffectSystem = nullptr;
}

// 0x470BB0. Events 138..140 are ignored outright. Event 137 is
// water and needs both sound slots free; every other event is
// fire and only checks m_pFireSound (quirks). Without a parent
// effect system nothing plays. The event is not otherwise
// range-checked, so PlayFireSounds indexes m_pAudioEventVolumes
// unchecked (quirk).
void CAEFireAudioEntity::AddAudioEvent(int32 event, CVector& position) {
    if (static_cast<uint32>(event - 138) < 3)
        return;
    if (!m_pParentEffectSystem || m_pFireSound)
        return;
    if (event == 137) {
        if (m_pFireSound2)
            return;
        PlayWaterSounds(event, position);
    } else {
        PlayFireSounds(event, position);
    }
}

// 0x470BFC. Two looping sounds (environment 4 = request
// updates, cf. AESound.h) tagged m_AudioEvent 3 and 4 for
// UpdateParameters; the second is 20 volume units louder.
// m_AudioEvent/m_FrequencyVariance are patched after
// Initialise, which resets them to -1/0.
void CAEFireAudioEntity::PlayWaterSounds(int32 event, CVector& position) {
    const float volume =
        static_cast<float>(m_pAudioEventVolumes[event]);

    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    sound.Initialise(2, 3, this, position, volume, 2.0f, 0.75f, 0.6f,
                     0, 4, 0.0f, 0);
    sound.m_AudioEvent = 3;
    sound.m_FrequencyVariance = 0.06f;
    m_pFireSound = AESoundManager.RequestNewSound(&sound);

    sound.Initialise(0, 0, this, position, volume + 20.0f, 2.0f, 1.78f,
                     0.6f, 0, 4, 0.0f, 0);
    sound.m_AudioEvent = 4;
    sound.m_FrequencyVariance = 0.06f;
    m_pFireSound2 = AESoundManager.RequestNewSound(&sound);
}

// 0x470D38. The frequency index cycles 0..4 across all fire
// entities. The second sound (bank 19, only once bank slot
// 138/19 is loaded, otherwise the load is requested instead)
// is requested but its pointer is discarded, never stored in
// m_pFireSound2 (quirk); it fades in via m_AudioEvent 1
// towards m_ClientVariable.
void CAEFireAudioEntity::PlayFireSounds(int32 event, CVector& position) {
    m_snLastFireFrequencyIndex =
        static_cast<int8>((m_snLastFireFrequencyIndex + 1) % 5);
    const float volume =
        static_cast<float>(m_pAudioEventVolumes[event]);
    const float frequency =
        gfFireFrequencyVariations[m_snLastFireFrequencyIndex];

    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    sound.Initialise(4, 0, this, position, volume, 2.0f, frequency,
                     1.0f, 0, 4, 0.0f, 0);
    m_pFireSound = AESoundManager.RequestNewSound(&sound);

    if (!AEAudioHardware.IsSoundBankLoaded(138, 19)) {
        AEAudioHardware.LoadSoundBank(138, 19);
        return;
    }
    sound.Initialise(19, 26, this, position, volume + 3.0f - 20.0f,
                     2.0f, frequency * 0.6f, 1.0f, 0, 4, 0.0f, 0);
    sound.m_AudioEvent = 1;
    sound.m_ClientVariable = volume + 3.0f;
    AESoundManager.RequestNewSound(&sound);
}

// 0x470ECC. playPosition == -1 means the sound has finished:
// forget the slot pointing at it (m_pFireSound wins if both
// match, quirk). playPosition < -1 does nothing. Otherwise the
// sound follows the parent effect system and its volume is
// stepped by m_AudioEvent: 1 fades in by 2 towards
// m_ClientVariable, then becomes 2; 2 fades out by 0.75 and
// stops at -30; 3 (water) fades out by 1 to -100 once the
// parent has stopped (play status 1); 4 (water) is silenced
// to -100 once the parent has stopped. Other events only
// follow the parent.
void CAEFireAudioEntity::UpdateParameters(CAESound* sound,
                                          int16 playPosition) {
    if (playPosition < 1) {
        if (playPosition != -1)
            return;
        if (m_pFireSound == sound)
            m_pFireSound = nullptr;
        else if (m_pFireSound2 == sound)
            m_pFireSound2 = nullptr;
        return;
    }
    if (m_pParentEffectSystem) {
        RwMatrixTag matrix;
        m_pParentEffectSystem->GetCompositeMatrix(&matrix);
        sound->SetPosition(CVector(matrix.pos.x, matrix.pos.y,
                                   matrix.pos.z));
    }
    switch (sound->m_AudioEvent) {
    case 1:
        if (sound->m_EmittedVolume >= sound->m_ClientVariable)
            sound->m_AudioEvent = 2;
        else
            sound->m_EmittedVolume =
                std::min(sound->m_EmittedVolume + 2.0f,
                         sound->m_ClientVariable);
        break;
    case 2:
        if (sound->m_EmittedVolume <= -30.0f)
            sound->StopSoundAndForget();
        else
            sound->m_EmittedVolume -= 0.75f;
        break;
    case 3:
        if (m_pParentEffectSystem &&
            m_pParentEffectSystem->GetPlayStatus() == 1 &&
            sound->m_EmittedVolume > -100.0f)
            sound->m_EmittedVolume -= 1.0f;
        break;
    case 4:
        if (m_pParentEffectSystem &&
            m_pParentEffectSystem->GetPlayStatus() == 1)
            sound->m_EmittedVolume = -100.0f;
        break;
    default:
        break;
    }
}
