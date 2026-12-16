// CAEExplosionAudioEntity — see AEExplosionAudioEntity.h.
// Reimplemented from the arm64 disassembly of the locked target
// build, 0x47087C..0x470B70 plus 0x5594F4. Status: reversed,
// NOT verified.
#include "AEExplosionAudioEntity.h"

#include <algorithm> // std::max (fmaxnm in the original)
#include <cmath>     // std::sqrt (fsqrt in the original)

#include "AEAudioEnvironment.h" // CAEAudioEnvironment
#include "AEAudioHardware.h"    // CAEAudioHardware, AEAudioHardware
#include "AEAudioUtility.h"     // CAEAudioUtility
#include "AESoundManager.h"     // CAESoundManager, AESoundManager

// 0x8688CC (AEExplosionAudioEntity.cpp:36, TERAMATI values).
float gfExplosionFrequencyVariations[3] = {1.12f, 1.0f, 0.88f};

// 0x5594F4. Same bank/slot AddAudioEvent checks (52/4).
void CAEExplosionAudioEntity::StaticInitialise() {
    AEAudioHardware.LoadSoundBank(52, 4);
}

// 0x47087C. Only event 129 plays; every other event is ignored
// outright (quirk). If bank slot 4/52 is not loaded yet the
// load is requested and nothing plays (no retry). Otherwise
// five sounds are requested through one local CAESound and
// every returned pointer is discarded (quirk): three at the
// explosion position (bank slot 4, sounds 4/3/2, roll-off
// 2/4/7.5, environment 4 = request-updates, cf. AESound.h),
// then a front-end stereo pair (sound 1, positions (-1,0,0)
// and (1,0,0), environment 0x1405, roll-off 0.06f — the same
// constant the first three pass as frequency variance, quirk).
// The frequency index cycles 0..2 per explosion; the stereo
// pair gets the cycled frequency and that frequency scaled by
// 1.18921f, swapped left/right on a coin flip. The stereo
// volume adds the distance attenuation at distance/12 and
// subtracts 3. m_pAudioEventVolumes[129] is read unchecked.
void CAEExplosionAudioEntity::AddAudioEvent(int32 event,
                                            CVector& position,
                                            float volume) {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    if (event != 129)
        return;
    if (!AEAudioHardware.IsSoundBankLoaded(52, 4)) {
        AEAudioHardware.LoadSoundBank(52, 4);
        return;
    }
    m_nLastExplosionFrequencyIndex = static_cast<int8>(
        (m_nLastExplosionFrequencyIndex + 1) % 3);
    const float frequency =
        gfExplosionFrequencyVariations[m_nLastExplosionFrequencyIndex];
    const float eventVolume =
        static_cast<float>(m_pAudioEventVolumes[129]) + volume;

    sound.Initialise(4, 4, this, position, eventVolume, 2.0f,
                     frequency, 1.0f, 0, 4, 0.06f, 0);
    AESoundManager.RequestNewSound(&sound);
    sound.Initialise(4, 3, this, position, eventVolume, 4.0f,
                     frequency, 1.0f, 0, 4, 0.06f, 0);
    AESoundManager.RequestNewSound(&sound);
    sound.Initialise(4, 2, this, position, eventVolume, 7.5f,
                     frequency, 1.0f, 0, 4, 0.06f, 0);
    AESoundManager.RequestNewSound(&sound);

    CVector relative;
    CAEAudioEnvironment::GetPositionRelativeToCamera(&relative,
                                                     &position);
    const float distance = std::sqrt(relative.y * relative.y +
                                     relative.x * relative.x +
                                     relative.z * relative.z);
    const float stereoVolume =
        eventVolume +
        CAEAudioEnvironment::GetDistanceAttenuation(distance / 12.0f) -
        3.0f;
    const float scaledFrequency = frequency * 1.18921f;
    const bool flip = CAEAudioUtility::ResolveProbability(0.5f) != 0;

    sound.Initialise(4, 1, this, CVector(-1.0f, 0.0f, 0.0f),
                     stereoVolume, 0.06f,
                     flip ? scaledFrequency : frequency, 1.0f, 0,
                     0x1405, 0.0f, 0);
    AESoundManager.RequestNewSound(&sound);
    sound.Initialise(4, 1, this, CVector(1.0f, 0.0f, 0.0f),
                     stereoVolume, 0.06f,
                     flip ? frequency : scaledFrequency, 1.0f, 0,
                     0x1405, 0.0f, 0);
    AESoundManager.RequestNewSound(&sound);
}

// 0x470B40. While playing (playPosition >= 1) a positive
// emitted volume decays by 1 per update, clamped at 0; a
// non-positive volume and playPosition < 1 (including the -1
// finished marker) are left alone (quirk: no slot to forget,
// the requested pointers were discarded).
void CAEExplosionAudioEntity::UpdateParameters(CAESound* sound,
                                               int16 playPosition) {
    if (playPosition >= 1 && sound->m_EmittedVolume > 0.0f)
        sound->m_EmittedVolume =
            std::max(sound->m_EmittedVolume - 1.0f, 0.0f);
}
