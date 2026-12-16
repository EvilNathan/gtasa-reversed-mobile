// CAEWaterCannonAudioEntity — see AEWaterCannonAudioEntity.h.
// Reimplemented from the arm64 disassembly of the locked target
// build, 0x496DD4..0x497338 plus 0x559544. Status: reversed,
// NOT verified.
#include "AEWaterCannonAudioEntity.h"

#include "AEAudioHardware.h" // CAEAudioHardware, AEAudioHardware

// Not-yet-reversed external, bound by its original mangled name
// (TERAMATI via PLT/GOT relocations in the locked build).
// CAESoundManager::RequestNewSound(CAESound*) 0x484A2C, called
// on the global AESoundManager object at 0xBAC900.
CAESound* RequestNewSound(void* self, CAESound* sound)
    asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
extern uint8 AESoundManager[] asm("AESoundManager"); // 0xBAC900

// 0x559544. Empty in the original.
void CAEWaterCannonAudioEntity::StaticInitialise() {}

// 0x496DD4. Sound pointers are not cleared (quirk).
void CAEWaterCannonAudioEntity::Initialise(CWaterCannon* cannon) {
    m_pGameEntity = reinterpret_cast<CEntity*>(cannon);
    m_vSplashPosition = CVector();
    m_fSplashStrength = 0.0f;
    m_bInitialised = 1;
    m_bCurrentlySplashing = 0;
}

// 0x496DFC. Stops each live sound but neither nulls the
// pointers nor clears m_bInitialised (quirks).
void CAEWaterCannonAudioEntity::Terminate() {
    for (auto& sound : m_WaterCannonSounds)
        if (sound.SoundPtr)
            sound.SoundPtr->StopSound();
}

// 0x496F5C. Empty in the original; arguments unused.
void CAEWaterCannonAudioEntity::AddAudioEvent(int32, CVector&) {}

// 0x496F60. playPosition == -1 means the sound has finished:
// forget every slot pointing at it.
void CAEWaterCannonAudioEntity::UpdateParameters(
    CAESound* sound, int16 playPosition) {
    if (playPosition != -1)
        return;
    for (auto& slot : m_WaterCannonSounds)
        if (slot.SoundPtr == sound)
            slot.SoundPtr = nullptr;
}

// 0x496E50. Active with a live sound only retunes it; active
// without one requests it through ScratchSound (roll-off,
// frequency and doppler are passed as 1.0f to Initialise and
// patched afterwards, environment overwritten with 0x4 =
// request-updates, cf. AESound.h). Inactive stops the sound
// without nulling the pointer (quirk).
void CAEWaterCannonAudioEntity::UpdateGenericWaterCannonSound(
    uint8 active, int16 soundIndex, int16 bankSlot, int16 soundId,
    float frequency, float volume, CVector position, float rollOff) {
    tWaterCannonSound& slot = m_WaterCannonSounds[soundIndex];
    if (!active) {
        if (slot.SoundPtr)
            slot.SoundPtr->StopSound();
        return;
    }
    if (slot.SoundPtr) {
        slot.SoundPtr->m_EmittedVolume = volume;
        slot.SoundPtr->m_RelativeFrequency = frequency;
        slot.SoundPtr->SetPosition(position);
        return;
    }
    ScratchSound.Initialise(bankSlot, soundId, this, position, volume,
                            1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
    ScratchSound.m_EmittedVolume = volume;
    ScratchSound.m_RollOffFactor = rollOff;
    ScratchSound.m_RelativeFrequency = frequency;
    ScratchSound.m_Environment = 0x4;
    slot.SoundPtr = RequestNewSound(AESoundManager, &ScratchSound);
}

// 0x496FB4. The four UpdateGenericWaterCannonSound calls are
// inlined in the original. Cannon sounds (slots 0/1) play only
// while the closest point is used and the cannon ID is
// non-zero, so cannon 0 never plays them (quirk); splash
// sounds (slots 2/3) follow m_bCurrentlySplashing. Volumes are
// constant: m_fSplashStrength is never read (quirk).
// PointClosestToOrigin indexes aPointsUsed/aPoints unchecked.
void CAEWaterCannonAudioEntity::Service() {
    if (!m_bInitialised)
        return;
    if (!AEAudioHardware.IsSoundBankLoaded(59, 0))
        return;
    if (!AEAudioHardware.IsSoundBankLoaded(39, 2))
        return;
    CWaterCannon* cannon =
        reinterpret_cast<CWaterCannon*>(m_pGameEntity);
    const int16 index = cannon->PointClosestToOrigin;
    const uint8 cannonActive =
        (cannon->aPointsUsed[index] && cannon->ID != 0) ? 1 : 0;
    UpdateGenericWaterCannonSound(
        cannonActive, 0, 0, 0, 1.78f, 6.0f,
        cannonActive ? cannon->aPoints[index] : CVector(), 2.0f);
    UpdateGenericWaterCannonSound(
        cannonActive, 1, 2, 3, 0.5f, -9.0f,
        cannonActive ? cannon->aPoints[index] : CVector(), 2.0f);
    UpdateGenericWaterCannonSound(m_bCurrentlySplashing, 2, 2, 3,
                                  1.0f, -3.0f, m_vSplashPosition,
                                  2.0f);
    UpdateGenericWaterCannonSound(m_bCurrentlySplashing, 3, 2, 3,
                                  0.5f, -9.0f, m_vSplashPosition,
                                  2.0f);
}

// 0x497324.
void CAEWaterCannonAudioEntity::SetSplashInfo(CVector position,
                                              float strength) {
    m_bCurrentlySplashing = 1;
    m_vSplashPosition = position;
    m_fSplashStrength = strength;
}

// 0x496DEC. Also zeroes the splash position and strength.
void CAEWaterCannonAudioEntity::ClearSplashInfo() {
    m_bCurrentlySplashing = 0;
    m_vSplashPosition = CVector();
    m_fSplashStrength = 0.0f;
}
