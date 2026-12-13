// Host tests for CAESound. Externals not yet reversed are
// stubbed strong here only; symbols already reversed elsewhere
// are stubbed weak. No libc/std::/new/delete or
// vtable/typeinfo stubs.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Audio/AESound.h"
#include "../source/game/Audio/AEAudioHardware.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#include "../source/game/Core/Camera.h" // TheCamera, CEntity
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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

// --- recording / control state --------------------------------
static int registerCalls = 0, cleanUpCalls = 0;
static CEntity* lastRegisterThis = nullptr;
static CEntity** lastRegisterRef = nullptr;
static bool slowMotion = false;
static float headroomValue = 2.5f;
static uint16 headroomArg0 = 0;
static int16 headroomArg1 = 0;
static float randomValue = 0.25f;
static float randomMin = 0.0f, randomMax = 0.0f;
static int randomCalls = 0;
static float dopplerArgs[3];
static uint32 dopplerTimes[2];
static float attenuationArg = 0.0f;
static int audioUpdateCalls = 0;
static CAESound* audioUpdateSound = nullptr;
static int16 audioUpdatePos = 0;

// --- global storage (raw, no ctor runs) ------------------------
// TheCamera / AEAudioHardware are already reversed elsewhere,
// so their storage here is weak.
asm(".weak TheCamera\n.data\n"
    "TheCamera:\n.zero 8192\n"
    ".weak AEAudioHardware\n"
    "AEAudioHardware:\n.zero 8192\n"
    ".text");

// --- weak stubs: already reversed ------------------------------
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) bool CTimer::GetIsSlowMotionActive() {
    return slowMotion;
}
__attribute__((weak)) void CEntity::RegisterReference(CEntity** ref) {
    ++registerCalls;
    lastRegisterThis = this;
    lastRegisterRef = ref;
}
__attribute__((weak)) void CEntity::CleanUpOldReference(CEntity**) {
    ++cleanUpCalls;
}
__attribute__((weak)) float CAEAudioHardware::GetSoundHeadroom(
    uint16 a, int16 b) {
    headroomArg0 = a;
    headroomArg1 = b;
    return headroomValue;
}

// --- strong stubs: not reversed yet ----------------------------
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

class CAEAudioEnvironment {
public:
    static float GetDopplerRelativeFrequency(float, float, uint32,
                                             uint32, float);
    static void GetPositionRelativeToCamera(CVector* out,
                                            CVector* position);
    static float GetDistanceAttenuation(float distance);
    static float GetDirectionalMikeAttenuation(const CVector& rel);
};
float CAEAudioEnvironment::GetDopplerRelativeFrequency(
    float distLast, float dist, uint32 timeLast, uint32 time,
    float doppler) {
    dopplerArgs[0] = distLast;
    dopplerArgs[1] = dist;
    dopplerArgs[2] = doppler;
    dopplerTimes[0] = timeLast;
    dopplerTimes[1] = time;
    return 2.0f;
}
void CAEAudioEnvironment::GetPositionRelativeToCamera(
    CVector* out, CVector* position) {
    *out = CVector(position->x - 1.0f, position->y - 2.0f,
                   position->z - 3.0f);
}
float CAEAudioEnvironment::GetDistanceAttenuation(float distance) {
    attenuationArg = distance;
    return -distance;
}
float CAEAudioEnvironment::GetDirectionalMikeAttenuation(
    const CVector& rel) {
    return rel.x;
}

// --- fakes ------------------------------------------------------
// CAEAudioEntity fake: just a vptr whose slot 0 records calls.
static void FakeAudioUpdate(void*, CAESound* sound, int16 pos) {
    ++audioUpdateCalls;
    audioUpdateSound = sound;
    audioUpdatePos = pos;
}
static void* fakeAudioVtable[1] = {
    reinterpret_cast<void*>(&FakeAudioUpdate)};
struct FakeAudioEntity {
    void** vtable = fakeAudioVtable;
};

// CEntity fake: raw storage, transform set by hand.
alignas(16) static uint8 fakeEntityStorage[sizeof(CEntity)];
static CEntity* FakeEntity(CVector position) {
    std::memset(fakeEntityStorage, 0, sizeof(fakeEntityStorage));
    CEntity* entity =
        reinterpret_cast<CEntity*>(fakeEntityStorage);
    entity->m_pMat = nullptr;
    entity->m_transform.m_translate = position;
    return entity;
}

static void ResetGlobals() {
    std::memset(static_cast<void*>(&TheCamera), 0, sizeof(TheCamera));
    TheCamera.m_pMat = nullptr;
    TheCamera.m_transform.m_translate = CVector(0.0f, 0.0f, 0.0f);
    CTimer::m_FrameCounter = 10;
    CTimer::m_snTimeInMilliseconds = 1000;
    registerCalls = cleanUpCalls = randomCalls = 0;
    audioUpdateCalls = 0;
    slowMotion = false;
}

int main() {
    ResetGlobals();
    FakeAudioEntity fakeAudio;
    CAEAudioEntity* audioEntity =
        reinterpret_cast<CAEAudioEntity*>(&fakeAudio);

    // Ctor + first SetPosition (camera at origin, 3-4-5).
    {
        CAESound sound(7, 9, audioEntity, CVector(3.0f, 4.0f, 0.0f),
                       -6.0f, 2.0f, 1.5f, 0.5f, 3, 0x1234, 0.25f);
        CHECK(sound.m_BankSlotID == 7 && sound.m_SoundID == 9);
        CHECK(sound.m_pAudioEntity == audioEntity);
        CHECK(sound.m_pPhysicalEntity == nullptr);
        CHECK(sound.m_AudioEvent == -1);
        CHECK_F(sound.m_ClientVariable, -1.0f);
        CHECK_F(sound.m_EmittedVolume, -6.0f);
        CHECK_F(sound.m_RollOffFactor, 2.0f);
        CHECK_F(sound.m_RelativeFrequency, 1.5f);
        CHECK_F(sound.m_FrequencyVariance, 0.25f);
        CHECK_F(sound.m_Doppler, 0.5f);
        CHECK(sound.m_FrameDelay == 3);
        CHECK(sound.m_Environment == 0x1234);
        CHECK(sound.m_bCurrentlyInUse == 1);
        CHECK(sound.m_nPlayTime == 0 && sound.m_bPhysicallyPlaying == 0);
        CHECK_F(sound.m_ListenerVolume, -100.0f);
        CHECK_F(sound.m_RelativePlaybackFrequency, 1.0f);
        CHECK_F(sound.m_fHeadroom, 0.0f);
        CHECK(sound.m_nLength == -1);
        CHECK_F(sound.m_Position.x, 3.0f);
        CHECK_F(sound.m_PositionLastFrame.x, 3.0f);
        CHECK_F(sound.m_fDistanceFromCamera, 5.0f);
        CHECK_F(sound.m_fDistanceFromCameraLastFrame, 5.0f);
        CHECK(sound.m_FramePositionLastUpdated == 10);
        CHECK(sound.m_TimePositionUpdated == 1000);
        CHECK(sound.m_TimeLastPositionUpdated == 1000);
    }

    // SetPosition: same frame keeps LastFrame, later frame rolls.
    {
        CAESound sound;
        sound.m_FramePositionLastUpdated = 0;
        sound.SetPosition(CVector(3.0f, 4.0f, 0.0f));
        CTimer::m_snTimeInMilliseconds = 1010;
        sound.SetPosition(CVector(6.0f, 8.0f, 0.0f)); // same frame
        CHECK_F(sound.m_fDistanceFromCamera, 10.0f);
        CHECK_F(sound.m_fDistanceFromCameraLastFrame, 5.0f);
        CHECK_F(sound.m_PositionLastFrame.x, 3.0f);
        CHECK(sound.m_TimePositionUpdated == 1010);
        CHECK(sound.m_TimeLastPositionUpdated == 1000);
        CTimer::m_FrameCounter = 11;
        CTimer::m_snTimeInMilliseconds = 1020;
        sound.SetPosition(CVector(0.0f, 0.0f, 12.0f)); // next frame
        CHECK_F(sound.m_PositionLastFrame.x, 6.0f);
        CHECK_F(sound.m_fDistanceFromCameraLastFrame, 10.0f);
        CHECK_F(sound.m_fDistanceFromCamera, 12.0f);
        CHECK(sound.m_FramePositionLastUpdated == 11);
        CHECK(sound.m_TimeLastPositionUpdated == 1010);
        CHECK(sound.m_TimePositionUpdated == 1020);
        // Camera through a matrix: translation at +0x30.
        alignas(16) static uint8 matrixStorage[sizeof(CMatrix)];
        CMatrix* matrix =
            reinterpret_cast<CMatrix*>(matrixStorage);
        matrix->tx = 0.0f; matrix->ty = 0.0f; matrix->tz = 12.0f;
        TheCamera.m_pMat = matrix;
        CTimer::m_FrameCounter = 12;
        sound.SetPosition(CVector(0.0f, 0.0f, 12.0f));
        CHECK_F(sound.m_fDistanceFromCamera, 0.0f);
        TheCamera.m_pMat = nullptr;
    }
    ResetGlobals();

    // Copy / assign: physical re-registered, hardware-aware not
    // copied, self-assign is a no-op.
    {
        CEntity* entity = FakeEntity(CVector(1.0f, 0.0f, 0.0f));
        CAESound src(1, 2, audioEntity, CVector(0.0f, 0.0f, 0.0f),
                     -1.0f, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f);
        src.RegisterWithPhysicalEntity(entity);
        CHECK(registerCalls == 1);
        CHECK(lastRegisterThis == entity);
        CHECK(lastRegisterRef == &src.m_pPhysicalEntity);
        src.m_bAudioHardwareAware = 1;
        CAESound copy(src);
        CHECK(copy.m_pPhysicalEntity == entity);
        CHECK(registerCalls == 2);
        CHECK(lastRegisterRef == &copy.m_pPhysicalEntity);
        CAESound assigned;
        assigned.m_bAudioHardwareAware = 7;
        assigned = src;
        CHECK(assigned.m_pPhysicalEntity == entity);
        CHECK(assigned.m_bAudioHardwareAware == 7); // not copied
        CHECK(registerCalls == 3);
        CAESound& selfRef = assigned;
        assigned = selfRef;
        CHECK(registerCalls == 3 && cleanUpCalls == 0);
        assigned.UnregisterWithPhysicalEntity();
        CHECK(cleanUpCalls == 1);
        CHECK(assigned.m_pPhysicalEntity == nullptr);
        assigned.UnregisterWithPhysicalEntity(); // no-op
        CHECK(cleanUpCalls == 1);
        // Re-registering unregisters the old entity first.
        copy.RegisterWithPhysicalEntity(nullptr);
        CHECK(cleanUpCalls == 2);
        CHECK(copy.m_pPhysicalEntity == nullptr);
    }
    ResetGlobals();

    // Initialise unregisters and resets.
    {
        CEntity* entity = FakeEntity(CVector(0.0f, 0.0f, 0.0f));
        CAESound sound;
        sound.m_pPhysicalEntity = entity;
        sound.m_bRequestedStopped = 1;
        sound.Initialise(4, 5, audioEntity, CVector(0.0f, 3.0f, 4.0f),
                         -2.0f, 1.0f, 2.0f, 1.0f, 1, 0x84, 0.0f, 42);
        CHECK(cleanUpCalls == 1);
        CHECK(sound.m_pPhysicalEntity == nullptr);
        CHECK(sound.m_BankSlotID == 4 && sound.m_SoundID == 5);
        CHECK(sound.m_nPlayTime == 42);
        CHECK(sound.m_bRequestedStopped == 0);
        CHECK(sound.m_bCurrentlyInUse == 1);
        CHECK_F(sound.m_fDistanceFromCamera, 5.0f);
        CHECK(sound.m_nLength == -1);
    }
    ResetGlobals();

    // NewVPSLentry + CalculateFrequency bounds.
    {
        CAESound sound(7, 9, audioEntity, CVector(0.0f, 0.0f, 0.0f),
                       -1.0f, 1.0f, 1.5f, 1.0f, 0, 0, 0.25f);
        sound.m_bAudioHardwareAware = 1;
        sound.m_bPhysicallyPlaying = 1;
        sound.m_bRequestedStopped = 1;
        sound.NewVPSLentry();
        CHECK(sound.m_bCurrentlyInUse == 1);
        CHECK(sound.m_bAudioHardwareAware == 0);
        CHECK(sound.m_bPhysicallyPlaying == 0);
        CHECK(sound.m_bRequestedStopped == 0);
        CHECK(headroomArg0 == 9 && headroomArg1 == 7); // sound, bank
        CHECK_F(sound.m_fHeadroom, 2.5f);
        CHECK(randomCalls == 1);
        CHECK_F(randomMin, -0.25f);
        CHECK_F(randomMax, 0.25f);
        CHECK_F(sound.m_RelativePlaybackFrequency, 1.75f);
        // Variance >= frequency: no detune.
        sound.m_FrequencyVariance = 1.5f;
        sound.CalculateFrequency();
        CHECK(randomCalls == 1);
        CHECK_F(sound.m_RelativePlaybackFrequency, 1.5f);
        // Variance 0 / negative: no detune.
        sound.m_FrequencyVariance = 0.0f;
        sound.CalculateFrequency();
        CHECK(randomCalls == 1);
        sound.m_FrequencyVariance = -0.5f;
        sound.CalculateFrequency();
        CHECK(randomCalls == 1);
        // UpdateFrequency only snaps back with zero variance.
        sound.m_RelativePlaybackFrequency = 9.0f;
        sound.UpdateFrequency();
        CHECK_F(sound.m_RelativePlaybackFrequency, 9.0f);
        sound.m_FrequencyVariance = 0.0f;
        sound.UpdateFrequency();
        CHECK_F(sound.m_RelativePlaybackFrequency, 1.5f);
    }
    ResetGlobals();

    // Environment getters + SetIndividualEnvironment.
    {
        CAESound sound;
        sound.m_Environment = 0x1FFF;
        CHECK(sound.GetFrontEnd() == 1);
        CHECK(sound.GetUncancellable() == 1);
        CHECK(sound.GetRequestUpdates() == 1);
        CHECK(sound.GetPlayPhysically() == 1);
        CHECK(sound.GetUnpausable() == 1);
        CHECK(sound.GetStartPercentage() == 1);
        CHECK(sound.GetMusicMastered() == 1);
        CHECK(sound.GetLifespanTiedToPhysicalEntity() == 1);
        CHECK(sound.GetUnduckable() == 1);
        CHECK(sound.GetUncompressable() == 1);
        CHECK(sound.GetRolledOff() == 1);
        CHECK(sound.GetSmoothDucking() == 1);
        CHECK(sound.GetForcedFront() == 1);
        sound.m_Environment = 0;
        CHECK(sound.GetFrontEnd() == 0 && sound.GetForcedFront() == 0);
        sound.SetIndividualEnvironment(0x84, 1);
        CHECK(sound.m_Environment == 0x84);
        sound.SetIndividualEnvironment(0x80, 0);
        CHECK(sound.m_Environment == 0x04);
    }

    // UpdateParameters: lifespan + request-updates.
    {
        CEntity* entity = FakeEntity(CVector(3.0f, 4.0f, 0.0f));
        CAESound sound(1, 2, audioEntity, CVector(0.0f, 0.0f, 0.0f),
                       -1.0f, 1.0f, 2.0f, 1.0f, 0, 0x84, 0.0f);
        sound.m_RelativePlaybackFrequency = 9.0f;
        sound.RegisterWithPhysicalEntity(entity);
        CTimer::m_FrameCounter = 20;
        sound.UpdateParameters(123);
        CHECK_F(sound.m_Position.x, 3.0f); // followed entity
        CHECK(audioUpdateCalls == 1);
        CHECK(audioUpdateSound == &sound);
        CHECK(audioUpdatePos == 123);
        CHECK_F(sound.m_RelativePlaybackFrequency, 2.0f); // snapped
        // Lifespan but no physical entity: requested-stopped,
        // updates still requested.
        sound.UnregisterWithPhysicalEntity();
        sound.UpdateParameters(124);
        CHECK(sound.m_bRequestedStopped == 1);
        CHECK(audioUpdateCalls == 2);
        // No request-updates bit: no callback.
        sound.m_Environment = 0x80;
        sound.UpdateParameters(125);
        CHECK(audioUpdateCalls == 2);
        // Request-updates but no audio entity: no callback, and
        // no frequency snap either.
        sound.m_Environment = 0x04;
        sound.m_pAudioEntity = nullptr;
        sound.m_RelativePlaybackFrequency = 9.0f;
        sound.UpdateParameters(126);
        CHECK(audioUpdateCalls == 2);
        CHECK_F(sound.m_RelativePlaybackFrequency, 9.0f);
    }
    ResetGlobals();

    // SoundHasFinished / StopSound / StopSoundAndForget.
    {
        CEntity* entity = FakeEntity(CVector(0.0f, 0.0f, 0.0f));
        CAESound sound(1, 2, audioEntity, CVector(0.0f, 0.0f, 0.0f),
                       -1.0f, 1.0f, 1.0f, 1.0f, 0, 0x04, 0.0f);
        sound.RegisterWithPhysicalEntity(entity);
        sound.m_nPlayTime = 50;
        sound.m_bPhysicallyPlaying = 1;
        sound.SoundHasFinished();
        CHECK(audioUpdateCalls == 1 && audioUpdatePos == -1);
        CHECK(sound.m_bCurrentlyInUse == 0);
        CHECK(sound.m_pPhysicalEntity == nullptr);
        CHECK(cleanUpCalls == 1);
        CHECK(sound.m_nPlayTime == 0 && sound.m_bPhysicallyPlaying == 0);
        sound.RegisterWithPhysicalEntity(entity);
        sound.StopSound();
        CHECK(sound.m_bRequestedStopped == 1);
        CHECK(sound.m_pPhysicalEntity == nullptr);
        CHECK(sound.m_pAudioEntity == audioEntity); // kept
        sound.m_bRequestedStopped = 0;
        sound.RegisterWithPhysicalEntity(entity);
        sound.StopSoundAndForget();
        CHECK(sound.m_bRequestedStopped == 1);
        CHECK(sound.m_pAudioEntity == nullptr);
        CHECK((sound.m_Environment & 0x04) == 0);
        CHECK(sound.m_pPhysicalEntity == nullptr);
    }
    ResetGlobals();

    // UpdatePlayTime.
    {
        CAESound sound;
        sound.m_bPhysicallyPlaying = 0;
        sound.m_bRequestedStopped = 0;
        sound.m_RelativePlaybackFrequency = 1.5f;
        sound.m_nPlayTime = 10;
        sound.UpdatePlayTime(100, 5, 10); // 10 + 15 = 25 < 100
        CHECK(sound.m_nLength == 100 && sound.m_nPlayTime == 25);
        sound.UpdatePlayTime(100, 5, 60); // 25 + 90 = 115 -> 15+5
        CHECK(sound.m_nPlayTime == 20);
        sound.m_nPlayTime = 90;
        sound.UpdatePlayTime(100, -1, 10); // no loop -> -1
        CHECK(sound.m_nPlayTime == -1);
        sound.m_nPlayTime = 90;
        sound.UpdatePlayTime(0, 5, 10); // length 0 -> -1
        CHECK(sound.m_nPlayTime == -1 && sound.m_nLength == 0);
        sound.m_bPhysicallyPlaying = 1;
        sound.m_nPlayTime = 33;
        sound.UpdatePlayTime(77, 5, 10); // length still updated
        CHECK(sound.m_nLength == 77 && sound.m_nPlayTime == 33);
        sound.m_bPhysicallyPlaying = 0;
        sound.m_bRequestedStopped = 1;
        sound.UpdatePlayTime(77, 5, 10);
        CHECK(sound.m_nPlayTime == -1);
    }

    // CalculateVolume / GetRelativePosition.
    {
        CAESound sound;
        sound.m_EmittedVolume = -6.0f;
        sound.m_RollOffFactor = 2.0f;
        sound.m_fHeadroom = 1.0f;
        sound.m_Position = CVector(4.0f, 6.0f, 3.0f);
        sound.m_Environment = 0; // relative = (3,4,0), dist 5
        sound.CalculateVolume();
        CHECK_F(attenuationArg, 2.5f);
        // -6 + (-2.5) + directional(3) - headroom(1) = -6.5
        CHECK_F(sound.m_ListenerVolume, -6.5f);
        CVector rel;
        sound.GetRelativePosition(&rel);
        CHECK_F(rel.x, 3.0f);
        CHECK_F(rel.y, 4.0f);
        CHECK_F(rel.z, 0.0f);
        sound.m_Environment = 1; // front-end: no attenuation
        sound.CalculateVolume();
        CHECK_F(sound.m_ListenerVolume, -7.0f);
        sound.GetRelativePosition(&rel);
        CHECK_F(rel.x, 4.0f);
    }

    // Doppler + slow-mo.
    {
        CAESound sound;
        sound.m_RelativePlaybackFrequency = 1.5f;
        sound.m_fDistanceFromCamera = 10.0f;
        sound.m_fDistanceFromCameraLastFrame = 8.0f;
        sound.m_TimePositionUpdated = 2000;
        sound.m_TimeLastPositionUpdated = 1900;
        sound.m_Doppler = 0.5f;
        sound.m_Environment = 0;
        CHECK_F(sound.GetRelativePlaybackFrequencyWithDoppler(), 3.0f);
        CHECK_F(dopplerArgs[0], 8.0f);
        CHECK_F(dopplerArgs[1], 10.0f);
        CHECK_F(dopplerArgs[2], 0.5f);
        CHECK(dopplerTimes[0] == 1900 && dopplerTimes[1] == 2000);
        sound.m_Environment = 1; // front-end: no doppler
        CHECK_F(sound.GetRelativePlaybackFrequencyWithDoppler(), 1.5f);

        sound.m_Environment = 0;
        slowMotion = false;
        CHECK_F(sound.GetSlowMoFrequencyScalingFactor(), 1.0f);
        slowMotion = true;
        TheCamera.ActiveCam = 1;
        TheCamera.Cams[1].Mode = 4;
        CHECK_F(sound.GetSlowMoFrequencyScalingFactor(), 0.5f);
        TheCamera.Cams[1].Mode = 46; // MODE_CAMERA
        CHECK_F(sound.GetSlowMoFrequencyScalingFactor(), 1.0f);
        TheCamera.Cams[1].Mode = 4;
        sound.m_Environment = 0x10; // unpausable
        CHECK_F(sound.GetSlowMoFrequencyScalingFactor(), 1.0f);
    }

    if (failures == 0) {
        std::printf("test_ae_sound: all checks passed\n");
    }
    return failures ? 1 : 0;
}
