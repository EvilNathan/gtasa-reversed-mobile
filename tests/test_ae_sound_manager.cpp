// Host tests for CAESoundManager. Externals already reversed
// elsewhere (CAESound, CAEAudioHardware, CEntity, CTimer) are
// stubbed weak here; CAEAudioUtility is not reversed yet and is
// stubbed strong. No libc/std::/new/delete or vtable/typeinfo
// stubs. The manager is ~39 KB, so fixtures are heap-allocated
// and fully initialised (the original ctor only zeroes the
// embedded sounds' physical-entity pointers).
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

#include "../source/game/Audio/AESoundManager.h"
#include "../source/game/Audio/AEAudioHardware.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#include "../source/game/Core/Camera.h" // CEntity, CPhysical
#pragma GCC diagnostic pop
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK((a) > (b) - 1e-5f && (a) < (b) + 1e-5f)

// --- recording / control state --------------------------------
static uint16 hwNumChannels = 20;
static int16 hwAllocateResult = 3;
static int hwServiceCalls = 0;
static int16 fixtureChannelPos[300];
static int fixtureChannelPosCount = 0;
static int16 fixtureLengths[300];
static int16 fixtureLoopStarts[300];
struct PlayCall {
    int16 handle;
    uint16 channel, soundID, bankSlot;
    int16 start, flags;
    float freq;
};
static std::vector<PlayCall> playCalls;
static std::vector<std::pair<int16, uint16>> stopCalls;
static std::vector<std::pair<uint16, float>> volumeCalls;
static std::vector<std::pair<uint16, float>> freqCalls;
static std::vector<uint16> positionCalls;
static float headroomValue = 1.5f;
static uint16 headroomArg0 = 0;
static int16 headroomArg1 = 0;
static std::vector<std::pair<uint16, std::pair<uint16, uint16>>>
    requestInfoCalls;
static float randomValue = 0.25f;
static float randomMin = 0.0f, randomMax = 0.0f;
static int randomCalls = 0;
static float slowMoFactor = 0.5f;
static std::vector<std::pair<CAESound*, int16>> playTimeSteps;
static std::vector<CAESound*> finishedSounds;
static std::vector<std::pair<CAESound*, int16>> updateParamsCalls;
static int calculateVolumeCalls = 0;
static std::vector<std::pair<CEntity*, CEntity**>> cleanUpCalls;

static void ResetRecording() {
    hwServiceCalls = 0;
    playCalls.clear();
    stopCalls.clear();
    volumeCalls.clear();
    freqCalls.clear();
    positionCalls.clear();
    requestInfoCalls.clear();
    randomCalls = 0;
    playTimeSteps.clear();
    finishedSounds.clear();
    updateParamsCalls.clear();
    calculateVolumeCalls = 0;
    cleanUpCalls.clear();
    for (int i = 0; i < 300; ++i) {
        fixtureChannelPos[i] = -1;
        fixtureLengths[i] = 1000;
        fixtureLoopStarts[i] = -1;
    }
    fixtureChannelPosCount = 0;
}

// --- global storage (raw, no ctor runs) ------------------------
// AEAudioHardware is already reversed elsewhere, so its storage
// here is weak.
asm(".weak AEAudioHardware\n.data\n"
    "AEAudioHardware:\n.zero 4096\n"
    ".text");

// --- weak stubs: already reversed ------------------------------
__attribute__((weak)) bool CTimer::m_UserPause = false;
__attribute__((weak)) bool CTimer::m_CodePause = false;
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) uint32
    CTimer::m_snTimeInMillisecondsPauseMode = 0;

__attribute__((weak)) void
CEntity::CleanUpOldReference(CEntity** ref) {
    cleanUpCalls.emplace_back(this, ref);
}

__attribute__((weak)) CAESound& CAESound::operator=(
    CAESound& other) {
    if (this != &other)
        std::memcpy(static_cast<void*>(this), &other, sizeof(CAESound));
    return *this;
}
__attribute__((weak)) CAESound::~CAESound() {
    if (m_pPhysicalEntity) {
        m_pPhysicalEntity->CleanUpOldReference(&m_pPhysicalEntity);
        m_pPhysicalEntity = nullptr;
    }
}
__attribute__((weak)) void CAESound::UpdatePlayTime(
    int16 length, int16, int16 timeStep) {
    playTimeSteps.emplace_back(this, timeStep);
    m_nLength = length;
    if (m_bPhysicallyPlaying)
        return;
    if (m_bRequestedStopped) {
        m_nPlayTime = -1;
        return;
    }
    m_nPlayTime = static_cast<int16>(m_nPlayTime + timeStep);
}
__attribute__((weak)) void CAESound::SoundHasFinished() {
    finishedSounds.push_back(this);
    m_bCurrentlyInUse = 0;
}
__attribute__((weak)) void CAESound::UpdateParameters(
    int16 playPosition) {
    updateParamsCalls.emplace_back(this, playPosition);
}
__attribute__((weak)) void CAESound::CalculateVolume() {
    ++calculateVolumeCalls; // listener volume preset by fixture
}
__attribute__((weak)) void CAESound::GetRelativePosition(
    CVector* out) {
    *out = m_Position;
}
__attribute__((weak)) float
CAESound::GetRelativePlaybackFrequencyWithDoppler() {
    return m_RelativePlaybackFrequency;
}
__attribute__((weak)) float
CAESound::GetSlowMoFrequencyScalingFactor() {
    return slowMoFactor;
}

__attribute__((weak)) uint16
CAEAudioHardware::GetNumAvailableChannels() {
    return hwNumChannels;
}
__attribute__((weak)) int16 CAEAudioHardware::AllocateChannels(
    uint16) {
    return hwAllocateResult;
}
__attribute__((weak)) void CAEAudioHardware::GetChannelPlayTimes(
    int16, int16* times) {
    for (int i = 0; i < fixtureChannelPosCount; ++i)
        times[i] = fixtureChannelPos[i];
}
__attribute__((weak)) void
CAEAudioHardware::GetVirtualChannelSoundLengths(int16* lengths) {
    std::memcpy(lengths, fixtureLengths, sizeof(fixtureLengths));
}
__attribute__((weak)) void
CAEAudioHardware::GetVirtualChannelSoundLoopStartTimes(
    int16* loopTimes) {
    std::memcpy(loopTimes, fixtureLoopStarts,
                sizeof(fixtureLoopStarts));
}
__attribute__((weak)) void CAEAudioHardware::StopSound(
    int16 handle, uint16 channel) {
    stopCalls.emplace_back(handle, channel);
}
__attribute__((weak)) void CAEAudioHardware::PlaySound(
    int16 handle, uint16 channel, uint16 soundID, uint16 bankSlot,
    int16 start, int16 flags, float freq) {
    playCalls.push_back(
        {handle, channel, soundID, bankSlot, start, flags, freq});
}
__attribute__((weak)) void CAEAudioHardware::SetChannelVolume(
    int16, uint16 channel, float volume, uint8) {
    volumeCalls.emplace_back(channel, volume);
}
__attribute__((weak)) void CAEAudioHardware::SetChannelPosition(
    int16, uint16 channel, CVector*, uint8) {
    positionCalls.push_back(channel);
}
__attribute__((weak)) void
CAEAudioHardware::SetChannelFrequencyScalingFactor(
    int16, uint16 channel, float factor) {
    freqCalls.emplace_back(channel, factor);
}
__attribute__((weak)) void CAEAudioHardware::Service() {
    ++hwServiceCalls;
}
__attribute__((weak)) float CAEAudioHardware::GetSoundHeadroom(
    uint16 a, int16 b) {
    headroomArg0 = a;
    headroomArg1 = b;
    return headroomValue;
}
__attribute__((weak)) void
CAEAudioHardware::RequestVirtualChannelSoundInfo(uint16 channel,
                                                 uint16 soundID,
                                                 uint16 bankSlot) {
    requestInfoCalls.emplace_back(
        channel, std::make_pair(soundID, bankSlot));
}

// --- strong stub: not reversed yet -----------------------------
class CAEAudioUtility {
public:
    static float GetRandomNumberInRange(float min, float max);
};
float CAEAudioUtility::GetRandomNumberInRange(float min, float max) {
    ++randomCalls;
    randomMin = min;
    randomMax = max;
    return randomValue;
}

// --- fixtures ---------------------------------------------------
static CAESoundManager* MakeManager(int allocated) {
    CAESoundManager* m = new CAESoundManager();
    std::memset(static_cast<void*>(m), 0, sizeof(*m));
    m->m_AllocatedPhysicalChannels = static_cast<uint16>(allocated);
    m->m_AudioHardwareHandle = 5;
    if (allocated > 0) {
        m->m_PhysicallyPlayingSoundList =
            new CAEPhysicallyPlayingSound[allocated];
        m->m_ChannelPosition = new int16[allocated];
        m->m_PrioritisedSoundList = new tSoundReference[allocated];
        for (int i = 0; i < allocated; ++i) {
            m->m_PhysicallyPlayingSoundList[i].m_SoundReference = -1;
            m->m_ChannelPosition[i] = -1;
            m->m_PrioritisedSoundList[i] = -1;
        }
    }
    fixtureChannelPosCount = allocated;
    return m;
}
static void DestroyManager(CAESoundManager* m) {
    m->Terminate();
    delete m;
}
static CAESound& SetupSound(CAESoundManager* m, int i, float volume) {
    CAESound& s = m->m_VirtuallyPlayingSoundList[i];
    s.m_bCurrentlyInUse = 1;
    s.m_bAudioHardwareAware = 1;
    s.m_ListenerVolume = volume;
    s.m_RelativeFrequency = 1.5f;
    s.m_RelativePlaybackFrequency = 2.0f;
    return s;
}
static int16 StepFor(CAESound* s) {
    for (auto& p : playTimeSteps)
        if (p.first == s)
            return p.second;
    return 0x7FFF; // not called
}
static int audioEntityStorage[2];
static int physicalStorage[2];
static CAEAudioEntity* FakeAudio(int i) {
    return reinterpret_cast<CAEAudioEntity*>(&audioEntityStorage[i]);
}
static CEntity* FakePhysical(int i) {
    return reinterpret_cast<CEntity*>(&physicalStorage[i]);
}

int main() {
    // --- Initialise / Terminate ---
    ResetRecording();
    {
        CAESoundManager* m = MakeManager(0);
        m->m_AllocatedPhysicalChannels = 77;
        hwNumChannels = 10;
        CHECK(m->Initialise() == 0);
        CHECK(m->m_AllocatedPhysicalChannels == 77); // untouched
        hwNumChannels = 400;
        hwAllocateResult = -1;
        CHECK(m->Initialise() == 0);
        CHECK(m->m_AllocatedPhysicalChannels == 300); // clamped
        CHECK(m->m_AudioHardwareHandle == -1);
        CHECK(m->m_PhysicallyPlayingSoundList == nullptr);
        hwNumChannels = 20;
        hwAllocateResult = 3;
        m->m_VirtuallyPlayingSoundList[0].m_bCurrentlyInUse = 1;
        m->m_VirtuallyPlayingSoundList[0].m_bPhysicallyPlaying = 1;
        m->m_GamePausedLastFrame = 1;
        m->m_bManualPause = 1;
        m->m_TimeLastCalledUnpaused = 9;
        CTimer::m_snTimeInMilliseconds = 1234;
        CHECK(m->Initialise() == 1);
        CHECK(m->m_AllocatedPhysicalChannels == 20);
        CHECK(m->m_AudioHardwareHandle == 3);
        CHECK(m->m_PhysicallyPlayingSoundList != nullptr);
        CHECK(m->m_PhysicallyPlayingSoundList[19].m_SoundReference ==
              -1);
        CHECK(m->m_VirtuallyPlayingSoundList[0].m_bCurrentlyInUse ==
              0);
        CHECK(m->m_VirtuallyPlayingSoundList[0].m_bPhysicallyPlaying ==
              0);
        CHECK(m->m_TimeLastCalled == 1234);
        CHECK(m->m_GamePausedLastFrame == 0);
        CHECK(m->m_bManualPause == 0);
        CHECK(m->m_TimeLastCalledUnpaused == 0);
        m->Terminate();
        CHECK(m->m_PhysicallyPlayingSoundList == nullptr);
        CHECK(m->m_ChannelPosition == nullptr);
        CHECK(m->m_PrioritisedSoundList == nullptr);
        delete m;
    }

    // --- Reset / PauseManually ---
    ResetRecording();
    {
        CAESoundManager* m = MakeManager(2);
        CAESound& s0 = SetupSound(m, 0, -10.0f);
        s0.m_pPhysicalEntity = FakePhysical(0);
        CAESound& s1 = m->m_VirtuallyPlayingSoundList[1];
        s1.m_pPhysicalEntity = FakePhysical(1); // not in use
        m->Reset();
        CHECK(s0.m_bRequestedStopped == 1);
        CHECK(s0.m_pPhysicalEntity == nullptr);
        CHECK(cleanUpCalls.size() == 1);
        CHECK(s1.m_bRequestedStopped == 0);
        CHECK(s1.m_pPhysicalEntity == FakePhysical(1));
        s1.m_pPhysicalEntity = nullptr;
        m->PauseManually(1);
        CHECK(m->m_bManualPause == 1);
        m->PauseManually(0);
        CHECK(m->m_bManualPause == 0);
        DestroyManager(m);
    }

    // --- RequestNewSound ---
    ResetRecording();
    {
        CAESoundManager* m = MakeManager(2);
        SetupSound(m, 0, -10.0f); // slot 0 busy
        CAESound scratch;
        std::memset(static_cast<void*>(&scratch), 0, sizeof(scratch));
        scratch.m_BankSlotID = 7;
        scratch.m_SoundID = 9;
        scratch.m_RelativeFrequency = 2.0f;
        scratch.m_FrequencyVariance = 0.5f;
        scratch.m_pPhysicalEntity = FakePhysical(0);
        CAESound* slot = m->RequestNewSound(&scratch);
        CHECK(slot == &m->m_VirtuallyPlayingSoundList[1]);
        CHECK(slot->m_bCurrentlyInUse == 1);
        CHECK(slot->m_bPhysicallyPlaying == 0);
        CHECK(slot->m_bRequestedStopped == 0);
        CHECK(slot->m_bAudioHardwareAware == 0);
        CHECK_F(slot->m_fHeadroom, 1.5f);
        CHECK(headroomArg0 == 9 && headroomArg1 == 7);
        CHECK(randomCalls == 1);
        CHECK_F(randomMin, -0.5f);
        CHECK_F(randomMax, 0.5f);
        CHECK_F(slot->m_RelativePlaybackFrequency, 2.25f);
        CHECK(requestInfoCalls.size() == 1);
        CHECK(requestInfoCalls[0].first == 1);
        CHECK(requestInfoCalls[0].second.first == 9);
        CHECK(requestInfoCalls[0].second.second == 7);
        CHECK(scratch.m_pPhysicalEntity == nullptr);
        CHECK(cleanUpCalls.size() == 1);
        slot->m_pPhysicalEntity = nullptr;
        // variance >= frequency: no randomisation
        scratch.m_FrequencyVariance = 2.0f;
        slot = m->RequestNewSound(&scratch);
        CHECK(slot == &m->m_VirtuallyPlayingSoundList[2]);
        CHECK(randomCalls == 1);
        CHECK_F(slot->m_RelativePlaybackFrequency, 2.0f);
        // full list
        for (CAESound& s : m->m_VirtuallyPlayingSoundList)
            s.m_bCurrentlyInUse = 1;
        CHECK(m->RequestNewSound(&scratch) == nullptr);
        DestroyManager(m);
    }

    // --- AreSounds* / Cancel* ---
    ResetRecording();
    {
        CAESoundManager* m = MakeManager(2);
        CAESound& s0 = SetupSound(m, 0, -10.0f);
        s0.m_BankSlotID = 7;
        s0.m_AudioEvent = 42;
        s0.m_pAudioEntity = FakeAudio(0);
        s0.m_pPhysicalEntity = FakePhysical(0);
        s0.m_Environment = 0x0004 | 0x0010;
        CAESound& s1 = SetupSound(m, 1, -10.0f);
        s1.m_BankSlotID = 7;
        s1.m_AudioEvent = 42;
        s1.m_pAudioEntity = FakeAudio(0);
        s1.m_bPhysicallyPlaying = 1;
        CAESound& s2 = SetupSound(m, 2, -10.0f);
        s2.m_BankSlotID = 8;
        s2.m_bCurrentlyInUse = 0;
        CHECK(m->AreSoundsPlayingInBankSlot(7) == 2);
        CHECK(m->AreSoundsPlayingInBankSlot(8) == 0);
        s1.m_bPhysicallyPlaying = 0;
        CHECK(m->AreSoundsPlayingInBankSlot(7) == 1);
        CHECK(m->AreSoundsOfThisEventPlayingForThisEntity(
                  42, FakeAudio(0)) == 1);
        CHECK(m->AreSoundsOfThisEventPlayingForThisEntity(
                  43, FakeAudio(0)) == 0);
        CHECK(m->AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
                  42, FakeAudio(0),
                  reinterpret_cast<CPhysical*>(FakePhysical(0))) ==
              1);
        CHECK(m->AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
                  42, FakeAudio(0),
                  reinterpret_cast<CPhysical*>(FakePhysical(1))) ==
              0);
        m->CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(
            42, FakeAudio(0),
            reinterpret_cast<CPhysical*>(FakePhysical(1)));
        CHECK(s0.m_bRequestedStopped == 0); // no match
        m->CancelSoundsOfThisEventPlayingForThisEntity(42,
                                                       FakeAudio(0));
        CHECK(s0.m_bRequestedStopped == 1);
        CHECK(s1.m_bRequestedStopped == 1);
        CHECK(s0.m_pAudioEntity == nullptr);
        CHECK(s0.m_Environment == 0x0010); // request-updates cleared
        CHECK(s0.m_pPhysicalEntity == nullptr);
        CHECK(cleanUpCalls.size() == 1);
        // bank-slot cancel without clearing owner
        s1.m_bRequestedStopped = 0;
        s1.m_pAudioEntity = FakeAudio(1);
        s1.m_Environment = 0x0004;
        m->CancelSoundsInBankSlot(7, 0);
        CHECK(s1.m_bRequestedStopped == 1);
        CHECK(s1.m_pAudioEntity == FakeAudio(1));
        CHECK(s1.m_Environment == 0x0004);
        // owned-by cancel with clearing
        s1.m_bRequestedStopped = 0;
        m->CancelSoundsOwnedByAudioEntity(FakeAudio(1), 1);
        CHECK(s1.m_bRequestedStopped == 1);
        CHECK(s1.m_pAudioEntity == nullptr);
        CHECK(s1.m_Environment == 0);
        DestroyManager(m);
    }

    // --- GetVirtualChannelForPhysicalChannel ---
    {
        CAESoundManager* m = MakeManager(3);
        m->m_PhysicallyPlayingSoundList[0].m_SoundReference = 10;
        m->m_PhysicallyPlayingSoundList[1].m_SoundReference = 11;
        CHECK(m->GetVirtualChannelForPhysicalChannel(5) == 10);
        CHECK(m->GetVirtualChannelForPhysicalChannel(6) == 11);
        CHECK(m->GetVirtualChannelForPhysicalChannel(7) == -1);
        CHECK(m->GetVirtualChannelForPhysicalChannel(4) == -1);
        CHECK(m->GetVirtualChannelForPhysicalChannel(8) == -1);
        m->m_AudioHardwareHandle = -1;
        CHECK(m->GetVirtualChannelForPhysicalChannel(0) == 11);
        DestroyManager(m);
    }

    // --- Service, unpaused ---
    ResetRecording();
    CTimer::m_UserPause = false;
    CTimer::m_CodePause = false;
    {
        CAESoundManager* m = MakeManager(2);
        CAESound& s0 = SetupSound(m, 0, -10.0f);
        s0.m_BankSlotID = 7;
        s0.m_SoundID = 9;
        s0.m_nPlayTime = 100;
        CAESound& s1 = SetupSound(m, 1, -20.0f);
        s1.m_nPlayTime = 50;
        CAESound& s2 = SetupSound(m, 2, -5.0f);
        s2.m_FrameDelay = 2;
        s2.m_bAudioHardwareAware = 0;
        m->m_TimeLastCalled = 1000;
        CTimer::m_snTimeInMilliseconds = 1100;
        m->Service();
        CHECK(m->m_TimeLastCalled == 1100);
        CHECK(m->m_GamePausedLastFrame == 0);
        CHECK(StepFor(&s0) == 100);
        CHECK(StepFor(&s1) == 100);
        CHECK(StepFor(&s2) == 0x7FFF); // frame delay: skipped
        CHECK(s0.m_nPlayTime == 200);
        CHECK(playCalls.size() == 2);
        CHECK(playCalls[0].handle == 5 && playCalls[0].channel == 0);
        CHECK(playCalls[0].soundID == 9 && playCalls[0].bankSlot == 7);
        CHECK(playCalls[0].start == 200);
        CHECK(playCalls[0].flags == 0);
        CHECK_F(playCalls[0].freq, 1.5f); // relative frequency
        CHECK(playCalls[1].channel == 1);
        CHECK(m->m_PhysicallyPlayingSoundList[0].m_SoundReference ==
              0);
        CHECK(m->m_PhysicallyPlayingSoundList[1].m_SoundReference ==
              1);
        CHECK(s0.m_bPhysicallyPlaying == 1);
        CHECK(s1.m_bPhysicallyPlaying == 1);
        CHECK(s2.m_bPhysicallyPlaying == 0);
        CHECK(s2.m_FrameDelay == 1);
        CHECK(s2.m_bAudioHardwareAware == 1);
        CHECK(hwServiceCalls == 1);
        CHECK(stopCalls.empty());
        // assign + per-channel update both set volume/freq/pos
        CHECK(volumeCalls.size() == 4);
        CHECK_F(volumeCalls[0].second, -10.0f);
        CHECK_F(freqCalls[0].second, 1.0f); // 2.0 doppler * 0.5 slowmo
        CHECK(positionCalls.size() == 4);
        DestroyManager(m);
    }

    // --- Service, paused ---
    ResetRecording();
    CTimer::m_UserPause = true;
    {
        CAESoundManager* m = MakeManager(1);
        CAESound& s0 = SetupSound(m, 0, -10.0f);
        s0.m_bPhysicallyPlaying = 1;
        s0.m_nPlayTime = 100;
        CAESound& s1 = SetupSound(m, 1, -20.0f);
        s1.m_Environment = 0x0010; // unpausable
        s1.m_nPlayTime = 100;
        CAESound& s2 = SetupSound(m, 2, -30.0f);
        s2.m_FrameDelay = 2;
        CAESound& s3 = SetupSound(m, 3, -30.0f);
        s3.m_FrameDelay = 2;
        s3.m_Environment = 0x0010;
        CAESound& s4 = SetupSound(m, 4, -30.0f);
        s4.m_FrameDelay = 5;
        s4.m_Environment = 0x0020; // start-percentage
        s4.m_nPlayTime = 10;
        fixtureLengths[4] = 200;
        CAESound& s5 = SetupSound(m, 5, -90.0f);
        s5.m_nPlayTime = -1;
        m->m_PhysicallyPlayingSoundList[0].m_SoundReference = 0;
        fixtureChannelPos[0] = 100;
        m->m_GamePausedLastFrame = 1;
        m->m_TimeLastCalled = 4900;
        CTimer::m_snTimeInMillisecondsPauseMode = 5000;
        m->Service();
        CHECK(m->m_TimeLastCalled == 5000);
        CHECK(m->m_GamePausedLastFrame == 1);
        CHECK(StepFor(&s0) == 0);   // paused, not unpausable
        CHECK(StepFor(&s1) == 100); // unpausable advances
        CHECK(s1.m_nPlayTime == 200);
        CHECK(s4.m_nPlayTime == 20); // 10% of 200
        CHECK((s4.m_Environment & 0x0020) == 0);
        CHECK(finishedSounds.size() == 1);
        CHECK(finishedSounds[0] == &s5);
        CHECK(s5.m_bCurrentlyInUse == 0);
        CHECK(playCalls.empty()); // s0 already playing, s1 no slot
        CHECK(stopCalls.empty());
        CHECK(volumeCalls.size() == 1);
        CHECK_F(volumeCalls[0].second, -100.0f); // silenced
        CHECK(freqCalls.size() == 1);
        CHECK_F(freqCalls[0].second, 0.0f);
        CHECK(positionCalls.size() == 1);
        CHECK(s2.m_FrameDelay == 2); // paused: no countdown
        CHECK(s3.m_FrameDelay == 1); // unpausable counts down
        CHECK(hwServiceCalls == 1);
        DestroyManager(m);
    }
    CTimer::m_UserPause = false;

    // --- Service pause entry / resume time-step ---
    ResetRecording();
    {
        CAESoundManager* m = MakeManager(0);
        CAESound& s0 = SetupSound(m, 0, -10.0f);
        m->m_TimeLastCalled = 700;
        CTimer::m_UserPause = true;
        CTimer::m_snTimeInMillisecondsPauseMode = 900;
        m->Service(); // first paused frame
        CHECK(StepFor(&s0) == 0);
        CHECK(m->m_TimeLastCalledUnpaused == 700);
        CHECK(m->m_GamePausedLastFrame == 1);
        ResetRecording();
        fixtureChannelPosCount = 0;
        CTimer::m_UserPause = false;
        CTimer::m_snTimeInMilliseconds = 1300;
        m->Service(); // resume: step from unpaused base
        CHECK(StepFor(&s0) == 600);
        CHECK(m->m_GamePausedLastFrame == 0);
        DestroyManager(m);
    }

    // --- Prioritisation: pinned + play-physically jump ---
    ResetRecording();
    {
        CAESoundManager* m = MakeManager(3);
        CAESound& s0 = SetupSound(m, 0, -50.0f);
        s0.m_bPhysicallyPlaying = 1;
        s0.m_Environment = 0x0002; // uncancellable, pinned
        CAESound& s1 = SetupSound(m, 1, -5.0f);
        CAESound& s2 = SetupSound(m, 2, -10.0f);
        s2.m_Environment = 0x0008; // play-physically
        (void)s1;
        m->m_PhysicallyPlayingSoundList[0].m_SoundReference = 0;
        fixtureChannelPos[0] = 0;
        m->m_TimeLastCalled = 1000;
        CTimer::m_snTimeInMilliseconds = 1010;
        m->Service();
        CHECK(stopCalls.empty());
        CHECK(m->m_PhysicallyPlayingSoundList[0].m_SoundReference ==
              0);
        CHECK(m->m_PhysicallyPlayingSoundList[1].m_SoundReference ==
              2); // jumped ahead of louder s1
        CHECK(m->m_PhysicallyPlayingSoundList[2].m_SoundReference ==
              1);
        CHECK(playCalls.size() == 2);
        CHECK(playCalls[0].channel == 1);
        CHECK(playCalls[0].flags == 0); // env 0x08 not in hw flags
        CHECK(playCalls[1].channel == 2);
        DestroyManager(m);
    }

    // --- Service stops a sound that lost prioritisation ---
    ResetRecording();
    {
        CAESoundManager* m = MakeManager(1);
        CAESound& s0 = SetupSound(m, 0, -50.0f);
        s0.m_bPhysicallyPlaying = 1;
        SetupSound(m, 1, -10.0f);
        m->m_PhysicallyPlayingSoundList[0].m_SoundReference = 0;
        fixtureChannelPos[0] = 0;
        m->m_TimeLastCalled = 1000;
        CTimer::m_snTimeInMilliseconds = 1010;
        m->Service();
        CHECK(s0.m_bPhysicallyPlaying == 0);
        CHECK(stopCalls.size() == 1);
        CHECK(stopCalls[0].first == 5 && stopCalls[0].second == 0);
        CHECK(m->m_PhysicallyPlayingSoundList[0].m_SoundReference ==
              1);
        CHECK(playCalls.size() == 1);
        DestroyManager(m);
    }

    if (failures == 0)
        std::printf("test_ae_sound_manager: all checks passed\n");
    return failures ? 1 : 0;
}
