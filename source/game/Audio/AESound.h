#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CAESound — original Audio/AESoundManager.cpp (decl
// Audio/AESoundManager.h:86, size 0x80). All 37 ledger symbols
// (34 unique addresses; C1/C2 alias pairs for the two ctors and
// the dtor) are reimplemented in AESound.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x4831FC..0x483D54. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
// gta-reversed PC was used as a logic/name reference only.
//
// DWARF Bool16 is unsigned short, spelled uint16 here (same ABI
// and mangling); Int16/UInt8/UInt16/UInt32 likewise. The many
// trivial DWARF accessors (GetSoundID, SetEmittedVolume,
// GetCurrentlyInUse, ... AESoundManager.h:120-275) have no
// out-of-line symbol in the locked build (inlined at call
// sites), so they are not declared here. The default ctor
// (AESoundManager.h:93) also has no symbol; it is inlined and
// zeroes m_pPhysicalEntity only (see the ctor below). Note
// the repo CVector zero-initialises its members,
// so a default-constructed CAESound has zeroed positions where
// the original leaves them uninitialised (deviation, inherited
// from Core/Vector.h; BELUM TERBUKTI whether any caller reads
// them before Initialise).
//
// m_Environment is a bitfield (TERAMATI from the getters):
//   0x0001 front-end        0x0010 unpausable
//   0x0002 uncancellable    0x0020 start-percentage
//   0x0004 request-updates  0x0040 music-mastered
//   0x0008 play-physically  0x0080 lifespan tied to physical
//   0x0100 unduckable       0x1000 forced-front
//   0x0200 uncompressable
//   0x0400 rolled-off
//   0x0800 smooth-ducking
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEVehicleAudioEntity.h defines a partial CAESound
//   (layout agrees; its Bool16 fields are spelled int16) plus
//   CAEAudioEntity with a CAESound member. This header cannot
//   be included together with it. Dedupe: delete the partial
//   CAESound there and include this header before its
//   CAEAudioEntity definition (CAEAudioEntity itself is only
//   forward-declared here; its 2 ledger symbols belong to that
//   class's batch).
// - Audio/AEAudioHardware.h names GetSoundHeadroom's parameters
//   (bank, slot), but NewVPSLentry passes (m_SoundID,
//   m_BankSlotID) in that order (TERAMATI); one of the two
//   namings is wrong — BELUM TERBUKTI which.
// - tests/collision_stubs.cpp weak-stubs several symbols below;
//   tests/test_ae_vehicle_audio.cpp, test_ae_ped_speech.cpp and
//   test_fx_system.cpp define some of them strong. The strong
//   definitions in AESound.cpp win / must replace those.

class CAEAudioEntity;
class CEntity;

class CAESound {
public:
    // AESoundManager.h:93, no symbol; inlined in the original
    // and NOT trivial (TERAMATI disasm batch64): it zeroes
    // m_pPhysicalEntity (+0x10) only -- StartVehicleEngineSound
    // 0x491964 / PlayReverseSound 0x491A64 `str xzr,[sp,#0x10]`
    // on the stack scratch at entry. A trivial/defaulted ctor
    // left stack garbage there and ~CAESound dereferenced it
    // on non-Initialise paths (device crash batch62+63).
    CAESound() : m_pPhysicalEntity(nullptr) {}
    CAESound(int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
             CVector position, float volume, float rollOff,
             float frequency, float doppler, uint8 frameDelay,
             uint16 environment, float frequencyVariance); // 0x4831FC
    CAESound(CAESound& other);                              // 0x483418
    ~CAESound();                                            // 0x483524
    CAESound& operator=(CAESound& other);                   // 0x483584

    void Initialise(int16 bankSlot, int16 sound,
                    CAEAudioEntity* audioEntity, CVector position,
                    float volume, float rollOff, float frequency,
                    float doppler, uint8 frameDelay,
                    uint16 environment, float frequencyVariance,
                    int16 playTime);                        // 0x4836D4
    void NewVPSLentry();                                    // 0x4837D8
    void UpdateParameters(int16 playPosition);              // 0x483890
    void StopSound();                                       // 0x483938
    void StopSoundAndForget();                              // 0x4839E4
    void RegisterWithPhysicalEntity(CEntity* entity);       // 0x483994
    void UnregisterWithPhysicalEntity();                    // 0x483554
    void SetPosition(CVector position);                     // 0x4832B0
    float GetRelativePlaybackFrequencyWithDoppler();        // 0x483CBC
    float GetSlowMoFrequencyScalingFactor();                // 0x483CFC
    uint16 GetUncancellable();                              // 0x483A4C
    uint16 GetFrontEnd();                                   // 0x483A58
    uint16 GetRequestUpdates();                             // 0x483970
    uint16 GetUnpausable();                                 // 0x483A64
    uint16 GetPlayPhysically();                             // 0x483A70
    uint16 GetStartPercentage();                            // 0x483A7C
    uint16 GetMusicMastered();                              // 0x483A88
    uint16 GetLifespanTiedToPhysicalEntity();               // 0x48392C
    uint16 GetUnduckable();                                 // 0x483A94
    uint16 GetUncompressable();                             // 0x483AA0
    uint16 GetRolledOff();                                  // 0x483AAC
    uint16 GetSmoothDucking();                              // 0x483AB8
    uint16 GetForcedFront();                                // 0x483AC4
    void SetIndividualEnvironment(uint16 environment,
                                  uint16 on);               // 0x483A30
    void SoundHasFinished();                                // 0x483AD0
    void CalculateVolume();                                 // 0x483C08
    void CalculateFrequency();                              // 0x483848
    void UpdateFrequency();                                 // 0x48397C
    // Parameter names INFERENSI from use (length / loop-start /
    // time-step); types and behaviour TERAMATI.
    void UpdatePlayTime(int16 length, int16 loopStart,
                        int16 timeStep);                    // 0x483B88
    void GetRelativePosition(CVector* out);                 // 0x483C90

    int16 m_BankSlotID;                    // 0x00
    int16 m_SoundID;                       // 0x02
    uint8 m_pad04[0x4];
    CAEAudioEntity* m_pAudioEntity;        // 0x08
    CEntity* m_pPhysicalEntity;            // 0x10
    int32 m_AudioEvent;                    // 0x18 (tAudioEvent)
    float m_ClientVariable;                // 0x1C
    float m_EmittedVolume;                 // 0x20
    float m_RollOffFactor;                 // 0x24
    float m_RelativeFrequency;             // 0x28
    float m_FrequencyVariance;             // 0x2C
    CVector m_Position;                    // 0x30
    CVector m_PositionLastFrame;           // 0x3C
    uint32 m_FramePositionLastUpdated;     // 0x48
    uint32 m_TimePositionUpdated;          // 0x4C
    uint32 m_TimeLastPositionUpdated;      // 0x50
    float m_fDistanceFromCamera;           // 0x54
    float m_fDistanceFromCameraLastFrame;  // 0x58
    float m_Doppler;                       // 0x5C
    uint8 m_FrameDelay;                    // 0x60
    uint8 m_pad61;
    uint16 m_Environment;                  // 0x62
    uint16 m_bCurrentlyInUse;              // 0x64 (Bool16)
    uint16 m_bAudioHardwareAware;          // 0x66 (Bool16)
    int16 m_nPlayTime;                     // 0x68
    uint16 m_bPhysicallyPlaying;           // 0x6A (Bool16)
    float m_ListenerVolume;                // 0x6C
    float m_RelativePlaybackFrequency;      // 0x70
    uint16 m_bRequestedStopped;            // 0x74 (Bool16)
    uint8 m_pad76[0x2];
    float m_fHeadroom;                     // 0x78
    int16 m_nLength;                       // 0x7C
    uint8 m_pad7E[0x2];
};
VALIDATE_SIZE(CAESound, 0x80);
VALIDATE_OFFSET(CAESound, m_BankSlotID, 0x00);
VALIDATE_OFFSET(CAESound, m_SoundID, 0x02);
VALIDATE_OFFSET(CAESound, m_pAudioEntity, 0x08);
VALIDATE_OFFSET(CAESound, m_pPhysicalEntity, 0x10);
VALIDATE_OFFSET(CAESound, m_AudioEvent, 0x18);
VALIDATE_OFFSET(CAESound, m_ClientVariable, 0x1C);
VALIDATE_OFFSET(CAESound, m_EmittedVolume, 0x20);
VALIDATE_OFFSET(CAESound, m_RollOffFactor, 0x24);
VALIDATE_OFFSET(CAESound, m_RelativeFrequency, 0x28);
VALIDATE_OFFSET(CAESound, m_FrequencyVariance, 0x2C);
VALIDATE_OFFSET(CAESound, m_Position, 0x30);
VALIDATE_OFFSET(CAESound, m_PositionLastFrame, 0x3C);
VALIDATE_OFFSET(CAESound, m_FramePositionLastUpdated, 0x48);
VALIDATE_OFFSET(CAESound, m_TimePositionUpdated, 0x4C);
VALIDATE_OFFSET(CAESound, m_TimeLastPositionUpdated, 0x50);
VALIDATE_OFFSET(CAESound, m_fDistanceFromCamera, 0x54);
VALIDATE_OFFSET(CAESound, m_fDistanceFromCameraLastFrame, 0x58);
VALIDATE_OFFSET(CAESound, m_Doppler, 0x5C);
VALIDATE_OFFSET(CAESound, m_FrameDelay, 0x60);
VALIDATE_OFFSET(CAESound, m_Environment, 0x62);
VALIDATE_OFFSET(CAESound, m_bCurrentlyInUse, 0x64);
VALIDATE_OFFSET(CAESound, m_bAudioHardwareAware, 0x66);
VALIDATE_OFFSET(CAESound, m_nPlayTime, 0x68);
VALIDATE_OFFSET(CAESound, m_bPhysicallyPlaying, 0x6A);
VALIDATE_OFFSET(CAESound, m_ListenerVolume, 0x6C);
VALIDATE_OFFSET(CAESound, m_RelativePlaybackFrequency, 0x70);
VALIDATE_OFFSET(CAESound, m_bRequestedStopped, 0x74);
VALIDATE_OFFSET(CAESound, m_fHeadroom, 0x78);
VALIDATE_OFFSET(CAESound, m_nLength, 0x7C);
