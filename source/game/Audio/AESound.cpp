// CAESound — see AESound.h for layout, provenance and
// integration conflicts. Reimplemented from the arm64
// disassembly of the locked target build; address of each
// function is noted at its definition. Status: reversed, NOT
// yet verified on device.

#include "AESound.h"
#include "AEAudioHardware.h"   // AEAudioHardware (0xBA9640)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#include "../Core/Camera.h" // TheCamera (includes Entity.h)
#pragma GCC diagnostic pop
#include "../Core/Timer.h"     // CTimer

#include <cmath>

namespace {

// CPlaceable position, inlined in the original at every use:
// matrix translation (+0x30) when a matrix is allocated, else
// the simple-transform translation (+0x08) (TERAMATI).
CVector PlaceablePosition(const CPlaceable& placeable) {
    return placeable.m_pMat
               ? CVector(placeable.m_pMat->tx, placeable.m_pMat->ty,
                         placeable.m_pMat->tz)
               : placeable.m_transform.m_translate;
}

float Distance(CVector a, CVector b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// Field-by-field copy shared by the copy ctor and operator=
// (inlined in both in the original). Quirk (TERAMATI):
// m_bAudioHardwareAware and the padding bytes are NOT copied,
// so the destination keeps whatever it had there. The physical
// entity reference is re-registered, not just copied.
void CopyFields(CAESound& dst, CAESound& src) {
    dst.m_BankSlotID = src.m_BankSlotID;
    dst.m_SoundID = src.m_SoundID;
    dst.m_pAudioEntity = src.m_pAudioEntity;
    dst.m_AudioEvent = src.m_AudioEvent;
    dst.m_ClientVariable = src.m_ClientVariable;
    dst.m_EmittedVolume = src.m_EmittedVolume;
    dst.m_RollOffFactor = src.m_RollOffFactor;
    dst.m_RelativeFrequency = src.m_RelativeFrequency;
    dst.m_FrequencyVariance = src.m_FrequencyVariance;
    dst.m_Position = src.m_Position;
    dst.m_PositionLastFrame = src.m_PositionLastFrame;
    dst.m_FramePositionLastUpdated = src.m_FramePositionLastUpdated;
    dst.m_TimePositionUpdated = src.m_TimePositionUpdated;
    dst.m_TimeLastPositionUpdated = src.m_TimeLastPositionUpdated;
    dst.m_fDistanceFromCamera = src.m_fDistanceFromCamera;
    dst.m_fDistanceFromCameraLastFrame =
        src.m_fDistanceFromCameraLastFrame;
    dst.m_Doppler = src.m_Doppler;
    dst.m_FrameDelay = src.m_FrameDelay;
    dst.m_Environment = src.m_Environment;
    dst.m_bCurrentlyInUse = src.m_bCurrentlyInUse;
    dst.m_nPlayTime = src.m_nPlayTime;
    dst.m_bPhysicallyPlaying = src.m_bPhysicallyPlaying;
    dst.m_ListenerVolume = src.m_ListenerVolume;
    dst.m_RelativePlaybackFrequency = src.m_RelativePlaybackFrequency;
    dst.m_bRequestedStopped = src.m_bRequestedStopped;
    dst.m_fHeadroom = src.m_fHeadroom;
    dst.m_nLength = src.m_nLength;
    dst.m_pPhysicalEntity = nullptr;
    if (src.m_pPhysicalEntity) {
        dst.m_pPhysicalEntity = src.m_pPhysicalEntity;
        dst.m_pPhysicalEntity->RegisterReference(
            &dst.m_pPhysicalEntity);
    }
}

// Shared body of UpdateParameters / SoundHasFinished (inlined
// in both in the original, with playPosition = -1 for the
// latter).
void UpdateCommon(CAESound& self, int16 playPosition) {
    uint16 environment = self.m_Environment;
    if (environment & 0x80) { // lifespan tied to physical entity
        if (self.m_pPhysicalEntity) {
            self.SetPosition(self.m_pPhysicalEntity->GetPosition());
            environment = self.m_Environment; // reloaded (TERAMATI)
        } else {
            self.m_bRequestedStopped = 1;
        }
    }
    if (environment & 0x04) { // request updates
        if (self.m_pAudioEntity) {
            // CAEAudioEntity vtable slot 0, UpdateParameters
            // (TERAMATI). CAEAudioEntity is not reversed yet and
            // its partial definition in AEVehicleAudioEntity.h
            // conflicts with AESound.h, so the slot is called
            // directly; dedupe to a normal virtual call once
            // that header includes this one.
            using UpdateFn = void (*)(CAEAudioEntity*, CAESound*,
                                      int16);
            void** vtable =
                *reinterpret_cast<void***>(self.m_pAudioEntity);
            reinterpret_cast<UpdateFn>(vtable[0])(
                self.m_pAudioEntity, &self, playPosition);
            self.UpdateFrequency(); // inlined in the original
        }
    }
}

} // namespace

// --- Externals (original mangled names; not reversed yet) ---
// CAEAudioEnvironment (6 ledger symbols, unmapped) and
// CAEAudioUtility (11, unmapped) are declared minimally here,
// as in AEVehicleAudioEntity.cpp; dedupe when they land.

class CAEAudioEnvironment {
public:
    static float GetDopplerRelativeFrequency(
        float distanceLastFrame, float distance,
        uint32 timeLastUpdated, uint32 timeUpdated,
        float doppler);                                    // 0x46C208
    static void GetPositionRelativeToCamera(CVector* out,
                                            CVector* position);
    // 0x46C2E0
    static float GetDistanceAttenuation(float distance);   // 0x46C4D8
    static float GetDirectionalMikeAttenuation(
        const CVector& relativePosition);                  // 0x46C510
};

class CAEAudioUtility {
public:
    static float GetRandomNumberInRange(float min, float max);
    // 0x46DC24
};

// 0x4831FC. Quirk (TERAMATI): m_bAudioHardwareAware and
// m_bRequestedStopped are left uninitialised.
CAESound::CAESound(int16 bankSlot, int16 sound,
                   CAEAudioEntity* audioEntity, CVector position,
                   float volume, float rollOff, float frequency,
                   float doppler, uint8 frameDelay,
                   uint16 environment, float frequencyVariance) {
    m_BankSlotID = bankSlot;
    m_SoundID = sound;
    m_pAudioEntity = audioEntity;
    m_pPhysicalEntity = nullptr;
    m_AudioEvent = -1;
    m_ClientVariable = -1.0f;
    m_PositionLastFrame = CVector(0.0f, 0.0f, 0.0f);
    m_FramePositionLastUpdated = 0;
    SetPosition(position);
    m_bCurrentlyInUse = 1;
    m_EmittedVolume = volume;
    m_RollOffFactor = rollOff;
    m_Doppler = doppler;
    m_FrameDelay = frameDelay;
    m_Environment = environment;
    m_RelativeFrequency = frequency;
    m_FrequencyVariance = frequencyVariance;
    m_nPlayTime = 0;
    m_bPhysicallyPlaying = 0;
    m_fHeadroom = 0.0f;
    m_ListenerVolume = -100.0f;
    m_RelativePlaybackFrequency = 1.0f;
    m_nLength = -1;
}

// 0x4832B0. Three cases on m_FramePositionLastUpdated: never
// set (0), set this frame, or set in an earlier frame (the
// previous position/time/distance roll into the LastFrame
// fields). Distance is always to TheCamera's position.
void CAESound::SetPosition(CVector position) {
    const float distance =
        Distance(position, PlaceablePosition(TheCamera));
    if (m_FramePositionLastUpdated == 0) {
        m_Position = position;
        m_PositionLastFrame = position;
        m_fDistanceFromCamera = distance;
        m_fDistanceFromCameraLastFrame = distance;
        m_FramePositionLastUpdated = CTimer::m_FrameCounter;
        m_TimePositionUpdated = CTimer::m_snTimeInMilliseconds;
        m_TimeLastPositionUpdated = CTimer::m_snTimeInMilliseconds;
    } else if (CTimer::m_FrameCounter ==
               m_FramePositionLastUpdated) {
        m_Position = position;
        m_fDistanceFromCamera = distance;
        m_TimePositionUpdated = CTimer::m_snTimeInMilliseconds;
    } else {
        m_TimeLastPositionUpdated = m_TimePositionUpdated;
        m_PositionLastFrame = m_Position;
        m_fDistanceFromCameraLastFrame = m_fDistanceFromCamera;
        m_Position = position;
        m_FramePositionLastUpdated = CTimer::m_FrameCounter;
        m_fDistanceFromCamera = distance;
        m_TimePositionUpdated = CTimer::m_snTimeInMilliseconds;
    }
}

// 0x483418
CAESound::CAESound(CAESound& other) { CopyFields(*this, other); }

// 0x483524. Identical body to UnregisterWithPhysicalEntity.
CAESound::~CAESound() { UnregisterWithPhysicalEntity(); }

// 0x483554
void CAESound::UnregisterWithPhysicalEntity() {
    if (m_pPhysicalEntity) {
        m_pPhysicalEntity->CleanUpOldReference(&m_pPhysicalEntity);
        m_pPhysicalEntity = nullptr;
    }
}

// 0x483584. Self-assignment is a no-op (TERAMATI).
CAESound& CAESound::operator=(CAESound& other) {
    if (this != &other) {
        UnregisterWithPhysicalEntity();
        CopyFields(*this, other);
    }
    return *this;
}

// 0x4836D4. Like the ctor, plus playTime, and it unregisters
// from any previous physical entity first; unlike the ctor it
// clears m_bRequestedStopped. m_bAudioHardwareAware is still
// left untouched (TERAMATI).
void CAESound::Initialise(int16 bankSlot, int16 sound,
                         CAEAudioEntity* audioEntity,
                         CVector position, float volume,
                         float rollOff, float frequency,
                         float doppler, uint8 frameDelay,
                         uint16 environment,
                         float frequencyVariance, int16 playTime) {
    m_BankSlotID = bankSlot;
    m_SoundID = sound;
    m_pAudioEntity = audioEntity;
    UnregisterWithPhysicalEntity();
    m_EmittedVolume = volume;
    m_RollOffFactor = rollOff;
    m_RelativeFrequency = frequency;
    m_FrequencyVariance = frequencyVariance;
    m_PositionLastFrame = CVector(0.0f, 0.0f, 0.0f);
    m_FramePositionLastUpdated = 0;
    m_AudioEvent = -1;
    m_ClientVariable = -1.0f;
    SetPosition(position);
    m_Doppler = doppler;
    m_FrameDelay = frameDelay;
    m_Environment = environment;
    m_nPlayTime = playTime;
    m_bPhysicallyPlaying = 0;
    m_bRequestedStopped = 0;
    m_fHeadroom = 0.0f;
    m_bCurrentlyInUse = 1;
    m_ListenerVolume = -100.0f;
    m_RelativePlaybackFrequency = 1.0f;
    m_nLength = -1;
}

// 0x4837D8. The 32-bit store at +0x64 clears
// m_bAudioHardwareAware together with setting
// m_bCurrentlyInUse (TERAMATI). Argument order to
// GetSoundHeadroom is (m_SoundID, m_BankSlotID) as written in
// the binary; see the naming note in AESound.h.
void CAESound::NewVPSLentry() {
    m_bCurrentlyInUse = 1;
    m_bAudioHardwareAware = 0;
    m_bPhysicallyPlaying = 0;
    m_bRequestedStopped = 0;
    m_fHeadroom = AEAudioHardware.GetSoundHeadroom(
        static_cast<uint16>(m_SoundID), m_BankSlotID);
    CalculateFrequency(); // inlined in the original
}

// 0x483848. Random detune only when 0 < variance < frequency
// (TERAMATI bounds, both strict).
void CAESound::CalculateFrequency() {
    float frequency = m_RelativeFrequency;
    if (m_FrequencyVariance > 0.0f &&
        m_FrequencyVariance < frequency) {
        frequency += CAEAudioUtility::GetRandomNumberInRange(
            -m_FrequencyVariance, m_FrequencyVariance);
    }
    m_RelativePlaybackFrequency = frequency;
}

// 0x483890
void CAESound::UpdateParameters(int16 playPosition) {
    UpdateCommon(*this, playPosition);
}

// 0x48392C
uint16 CAESound::GetLifespanTiedToPhysicalEntity() {
    return (m_Environment >> 7) & 1;
}

// 0x483938
void CAESound::StopSound() {
    m_bRequestedStopped = 1;
    UnregisterWithPhysicalEntity();
}

// 0x483970
uint16 CAESound::GetRequestUpdates() {
    return (m_Environment >> 2) & 1;
}

// 0x48397C. Only snaps back when there is no variance; with
// variance the detuned frequency is left alone (TERAMATI).
void CAESound::UpdateFrequency() {
    if (m_FrequencyVariance == 0.0f) {
        m_RelativePlaybackFrequency = m_RelativeFrequency;
    }
}

// 0x483994
void CAESound::RegisterWithPhysicalEntity(CEntity* entity) {
    UnregisterWithPhysicalEntity();
    if (entity) {
        m_pPhysicalEntity = entity;
        entity->RegisterReference(&m_pPhysicalEntity);
    }
}

// 0x4839E4. Also drops the audio entity and the
// request-updates bit, unlike StopSound (TERAMATI).
void CAESound::StopSoundAndForget() {
    m_bRequestedStopped = 1;
    m_pAudioEntity = nullptr;
    m_Environment &= static_cast<uint16>(~0x04);
    UnregisterWithPhysicalEntity();
}

// 0x483A30
void CAESound::SetIndividualEnvironment(uint16 environment,
                                       uint16 on) {
    if (on) {
        m_Environment |= environment;
    } else {
        m_Environment &= static_cast<uint16>(~environment);
    }
}

// 0x483A4C
uint16 CAESound::GetUncancellable() {
    return (m_Environment >> 1) & 1;
}

// 0x483A58
uint16 CAESound::GetFrontEnd() { return m_Environment & 1; }

// 0x483A64
uint16 CAESound::GetUnpausable() {
    return (m_Environment >> 4) & 1;
}

// 0x483A70
uint16 CAESound::GetPlayPhysically() {
    return (m_Environment >> 3) & 1;
}

// 0x483A7C
uint16 CAESound::GetStartPercentage() {
    return (m_Environment >> 5) & 1;
}

// 0x483A88
uint16 CAESound::GetMusicMastered() {
    return (m_Environment >> 6) & 1;
}

// 0x483A94
uint16 CAESound::GetUnduckable() {
    return (m_Environment >> 8) & 1;
}

// 0x483AA0
uint16 CAESound::GetUncompressable() {
    return (m_Environment >> 9) & 1;
}

// 0x483AAC
uint16 CAESound::GetRolledOff() {
    return (m_Environment >> 10) & 1;
}

// 0x483AB8
uint16 CAESound::GetSmoothDucking() {
    return (m_Environment >> 11) & 1;
}

// 0x483AC4
uint16 CAESound::GetForcedFront() {
    return (m_Environment >> 12) & 1;
}

// 0x483AD0
void CAESound::SoundHasFinished() {
    UpdateCommon(*this, -1);
    m_bCurrentlyInUse = 0;
    UnregisterWithPhysicalEntity();
    m_nPlayTime = 0;
    m_bPhysicallyPlaying = 0;
}

// 0x483B88. m_nLength is always updated first, even when the
// play time itself is not (TERAMATI). The wrap uses signed
// modulo by length plus the unsigned loop-start; length 0 or
// loop-start -1 means no loop and the play time becomes -1.
// The float-to-int conversion truncates (fcvtzs); overflow
// behaviour differs from C++ (BELUM TERBUKTI, unreachable for
// sane play times).
void CAESound::UpdatePlayTime(int16 length, int16 loopStart,
                              int16 timeStep) {
    m_nLength = length;
    if (m_bPhysicallyPlaying) {
        return;
    }
    if (m_bRequestedStopped) {
        m_nPlayTime = -1;
        return;
    }
    const int32 newTime = static_cast<int32>(
        static_cast<float>(m_nPlayTime) +
        m_RelativePlaybackFrequency * static_cast<float>(timeStep));
    m_nPlayTime = static_cast<int16>(newTime);
    if (newTime < length) {
        return;
    }
    if (length == 0 || loopStart == -1) {
        m_nPlayTime = -1;
        return;
    }
    m_nPlayTime = static_cast<int16>(
        newTime % length + static_cast<uint16>(loopStart));
}

// 0x483C08. Front-end sounds skip attenuation entirely
// (TERAMATI); headroom is always subtracted.
void CAESound::CalculateVolume() {
    float volume = m_EmittedVolume;
    if (!(m_Environment & 0x01)) {
        CVector relative;
        CAEAudioEnvironment::GetPositionRelativeToCamera(
            &relative, &m_Position);
        const float distance =
            std::sqrt(relative.x * relative.x +
                      relative.y * relative.y +
                      relative.z * relative.z);
        volume += CAEAudioEnvironment::GetDistanceAttenuation(
            distance / m_RollOffFactor);
        volume += CAEAudioEnvironment::GetDirectionalMikeAttenuation(
            relative);
    }
    m_ListenerVolume = volume - m_fHeadroom;
}

// 0x483C90
void CAESound::GetRelativePosition(CVector* out) {
    if (m_Environment & 0x01) {
        *out = m_Position;
    } else {
        CAEAudioEnvironment::GetPositionRelativeToCamera(out,
                                                        &m_Position);
    }
}

// 0x483CBC. Front-end sounds get no doppler (TERAMATI).
float CAESound::GetRelativePlaybackFrequencyWithDoppler() {
    float frequency = m_RelativePlaybackFrequency;
    if (!(m_Environment & 0x01)) {
        frequency *= CAEAudioEnvironment::GetDopplerRelativeFrequency(
            m_fDistanceFromCameraLastFrame, m_fDistanceFromCamera,
            m_TimeLastPositionUpdated, m_TimePositionUpdated,
            m_Doppler);
    }
    return frequency;
}

// 0x483CFC. Half speed in slow motion, except for unpausable
// sounds and while the active camera is in MODE_CAMERA (46,
// the photo camera) (TERAMATI).
float CAESound::GetSlowMoFrequencyScalingFactor() {
    if (m_Environment & 0x10) {
        return 1.0f;
    }
    if (!CTimer::GetIsSlowMotionActive()) {
        return 1.0f;
    }
    if (TheCamera.Cams[TheCamera.ActiveCam].Mode == 46) {
        return 1.0f;
    }
    return 0.5f;
}
