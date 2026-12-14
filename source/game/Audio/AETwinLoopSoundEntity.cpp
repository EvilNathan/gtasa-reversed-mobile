// CAETwinLoopSoundEntity — see AETwinLoopSoundEntity.h.
// Reimplemented from the arm64 disassembly of the locked target
// build, 0x487130..0x4876F8. Status: reversed, NOT verified.
#include "AETwinLoopSoundEntity.h"

#include "../Core/Timer.h" // CTimer::m_snTimeInMillisecondsPauseMode

// Not-yet-reversed externals, bound by their original mangled
// names (TERAMATI via PLT/GOT relocations in the locked build).
// CAEAudioUtility::GetRandomNumberInRange(int, int) 0x46DBD0
int32 GetRandomNumberInRange(int32 min, int32 max)
    asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
// CAESoundManager::RequestNewSound(CAESound*) 0x484A2C, called
// on the global AESoundManager object at 0xBAC900.
CAESound* RequestNewSound(void* self, CAESound* sound)
    asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
extern uint8 AESoundManager[] asm("AESoundManager"); // 0xBAC900

namespace {
// Shared tail of UpdateParameters/SwapSounds (inlined in both
// in the original): hand the active sound's emitted volume to
// the inactive one, silence the previously active one with
// -100.0f, flip m_bPlayingFirst and schedule the next swap.
// Callers guarantee both pointers are non-null.
void SwapActiveSound(CAETwinLoopSoundEntity& self) {
    CAESound* const active = self.m_bPlayingFirst
                                 ? self.m_pFirstSoundPtr
                                 : self.m_pSecondSoundPtr;
    CAESound* const inactive = self.m_bPlayingFirst
                                   ? self.m_pSecondSoundPtr
                                   : self.m_pFirstSoundPtr;
    inactive->m_EmittedVolume = active->m_EmittedVolume;
    active->m_EmittedVolume = -100.0f;
    self.m_bPlayingFirst = self.m_bPlayingFirst ? 0 : 1;
    self.m_SwapTime =
        static_cast<uint32>(GetRandomNumberInRange(
            self.m_MinSwapTime, self.m_MaxSwapTime)) +
        CTimer::m_snTimeInMillisecondsPauseMode;
}
} // namespace

// 0x487130. m_pGameEntity and m_SwapTime are left
// uninitialised; m_bCurrentlyInUse starts at 1 (quirks).
CAETwinLoopSoundEntity::CAETwinLoopSoundEntity(
    int16 bankSlot, int16 firstSound, int16 secondSound,
    CAEAudioEntity* audioEntity, uint16 minSwapTime,
    uint16 maxSwapTime, int16 startPercentFirst,
    int16 startPercentSecond) {
    ScratchSound.m_pPhysicalEntity = nullptr;
    Initialise(bankSlot, firstSound, secondSound, audioEntity,
               minSwapTime, maxSwapTime, startPercentFirst,
               startPercentSecond);
}

// 0x487184. Only stops the sounds when m_bCurrentlyInUse is
// set; otherwise the pointers are left as-is (quirk). The base
// destructor (inlined in the original) destroys ScratchSound.
CAETwinLoopSoundEntity::~CAETwinLoopSoundEntity() {
    if (m_bCurrentlyInUse) {
        if (m_pFirstSoundPtr) {
            m_pFirstSoundPtr->StopSoundAndForget();
            m_pFirstSoundPtr = nullptr;
        }
        if (m_pSecondSoundPtr) {
            m_pSecondSoundPtr->StopSoundAndForget();
            m_pSecondSoundPtr = nullptr;
        }
        m_bCurrentlyInUse = 0;
    }
}

// 0x4871F0. Unlike the destructor, no m_bCurrentlyInUse check.
void CAETwinLoopSoundEntity::StopSoundAndForget() {
    if (m_pFirstSoundPtr) {
        m_pFirstSoundPtr->StopSoundAndForget();
        m_pFirstSoundPtr = nullptr;
    }
    if (m_pSecondSoundPtr) {
        m_pSecondSoundPtr->StopSoundAndForget();
        m_pSecondSoundPtr = nullptr;
    }
    m_bCurrentlyInUse = 0;
}

// 0x487230. Previous sound pointers are overwritten without
// being stopped (quirk); m_SwapTime is not touched.
void CAETwinLoopSoundEntity::Initialise(
    int16 bankSlot, int16 firstSound, int16 secondSound,
    CAEAudioEntity* audioEntity, uint16 minSwapTime,
    uint16 maxSwapTime, int16 startPercentFirst,
    int16 startPercentSecond) {
    m_BankSlotID = bankSlot;
    m_FirstSoundID = firstSound;
    m_SecondSoundID = secondSound;
    m_pAudioEntity = audioEntity;
    m_MinSwapTime = minSwapTime;
    m_MaxSwapTime = maxSwapTime;
    m_pFirstSoundPtr = nullptr;
    m_pSecondSoundPtr = nullptr;
    m_StartPercentFirst = startPercentFirst;
    m_bPlayingFirst = 1;
    m_nFirstLength = -1;
    m_nSecondLength = -1;
    m_StartPercentSecond = startPercentSecond;
    m_bCurrentlyInUse = 1;
}

// 0x487270. playPosition == -1 means the sound has finished:
// forget whichever pointer(s) match it, never swap. Otherwise
// only the first sound drives the swap, and only once the
// pause-mode clock has passed m_SwapTime (unsigned compare).
void CAETwinLoopSoundEntity::UpdateParameters(CAESound* sound,
                                              int16 playPosition) {
    if (playPosition == -1) {
        if (m_pFirstSoundPtr == sound)
            m_pFirstSoundPtr = nullptr;
        if (m_pSecondSoundPtr == sound)
            m_pSecondSoundPtr = nullptr;
        return;
    }
    if (m_pFirstSoundPtr != sound || !sound)
        return;
    if (CTimer::m_snTimeInMillisecondsPauseMode <= m_SwapTime)
        return;
    if (!m_pSecondSoundPtr)
        return;
    SwapActiveSound(*this);
}

// 0x487340. No time check here; callers gate on
// DoSoundsSwitchThisFrame.
void CAETwinLoopSoundEntity::SwapSounds() {
    if (!m_pFirstSoundPtr || !m_pSecondSoundPtr)
        return;
    SwapActiveSound(*this);
}

// 0x4873C4. Unsigned strictly-greater, matching the
// UpdateParameters gate.
uint8 CAETwinLoopSoundEntity::DoSoundsSwitchThisFrame() {
    return CTimer::m_snTimeInMillisecondsPauseMode > m_SwapTime
               ? 1
               : 0;
}

// 0x4873E0. Pointers and m_bCurrentlyInUse are left as-is.
void CAETwinLoopSoundEntity::StopSound() {
    if (m_pFirstSoundPtr)
        m_pFirstSoundPtr->StopSound();
    if (m_pSecondSoundPtr)
        m_pSecondSoundPtr->StopSound();
}

// 0x48741C. Stops any previous pair (without nulling the
// pointers first), then requests both sounds: the first at the
// given volume, the second silenced at -100.0f. A start
// percent of -1 picks a random 0..99. The environment always
// gains 0x24 (request-updates | unpausable, cf. AESound.h).
// m_bCurrentlyInUse is NOT set here (quirk: a default-
// constructed entity that was never Initialise()d stays 0).
void CAETwinLoopSoundEntity::PlayTwinLoopSound(
    CVector position, float volume, float frequency, float rollOff,
    float doppler, uint16 environment) {
    if (m_pFirstSoundPtr)
        m_pFirstSoundPtr->StopSoundAndForget();
    if (m_pSecondSoundPtr)
        m_pSecondSoundPtr->StopSoundAndForget();

    environment = static_cast<uint16>(environment | 0x24);

    int16 startPercent = m_StartPercentFirst;
    if (startPercent == -1)
        startPercent = static_cast<int16>(
            GetRandomNumberInRange(0, 99));
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    // playTime 0 is overwritten with startPercent right after,
    // exactly as in the original.
    sound.Initialise(m_BankSlotID, m_FirstSoundID, this, position,
                     volume, rollOff, frequency, doppler, 0,
                     environment, 0.0f, 0);
    sound.m_nPlayTime = startPercent;
    m_pFirstSoundPtr = RequestNewSound(AESoundManager, &sound);

    startPercent = m_StartPercentSecond;
    if (startPercent == -1)
        startPercent = static_cast<int16>(
            GetRandomNumberInRange(0, 99));
    sound.Initialise(m_BankSlotID, m_SecondSoundID, this, position,
                     -100.0f, rollOff, frequency, doppler, 0,
                     environment, 0.0f, 0);
    sound.m_nPlayTime = startPercent;
    m_pSecondSoundPtr = RequestNewSound(AESoundManager, &sound);

    m_SwapTime = static_cast<uint32>(GetRandomNumberInRange(
                     m_MinSwapTime, m_MaxSwapTime)) +
                 CTimer::m_snTimeInMillisecondsPauseMode;
    m_bPlayingFirst = 1;
}

// 0x4875CC. Both sounds follow the position and frequency;
// only the active one takes the volume. The pointers are
// reloaded after SetPosition and dereferenced unchecked, as
// in the original.
void CAETwinLoopSoundEntity::UpdateTwinLoopSound(CVector position,
                                                 float volume,
                                                 float frequency) {
    if (m_pFirstSoundPtr) {
        m_pFirstSoundPtr->SetPosition(position);
        if (m_bPlayingFirst)
            m_pFirstSoundPtr->m_EmittedVolume = volume;
        m_pFirstSoundPtr->m_RelativeFrequency = frequency;
    }
    if (m_pSecondSoundPtr) {
        m_pSecondSoundPtr->SetPosition(position);
        if (!m_bPlayingFirst)
            m_pSecondSoundPtr->m_EmittedVolume = volume;
        m_pSecondSoundPtr->m_RelativeFrequency = frequency;
    }
}

// 0x487674.
void CAETwinLoopSoundEntity::SetEmittedVolume(float volume) {
    if (m_pFirstSoundPtr && m_bPlayingFirst)
        m_pFirstSoundPtr->m_EmittedVolume = volume;
    if (m_pSecondSoundPtr && !m_bPlayingFirst)
        m_pSecondSoundPtr->m_EmittedVolume = volume;
}

// 0x4876A4. -100.0f when there is no active sound.
float CAETwinLoopSoundEntity::GetEmittedVolume() {
    if (m_pFirstSoundPtr && m_bPlayingFirst)
        return m_pFirstSoundPtr->m_EmittedVolume;
    if (m_pSecondSoundPtr && !m_bPlayingFirst)
        return m_pSecondSoundPtr->m_EmittedVolume;
    return -100.0f;
}

// 0x4876D8.
uint8 CAETwinLoopSoundEntity::IsTwinLoopPlaying() {
    return (m_pFirstSoundPtr || m_pSecondSoundPtr) ? 1 : 0;
}
