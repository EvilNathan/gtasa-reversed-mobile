#pragma once

#include "../../core/Types.h"
#include "AEVehicleAudioEntity.h" // CAEAudioEntity, CAESound, CVector

// CAEWeaponAudioEntity — original Audio/AEWeaponAudioEntity.cpp
// (decl Audio/AEWeaponAudioEntity.h:42, size 0xB8). All 18 ledger
// symbols are reimplemented in AEWeaponAudioEntity.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x497534..0x49949C. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI. gta-reversed PC was not used for layout.
//
// Base CAEAudioEntity (size 0x90, vtable slot 0 UpdateParameters)
// comes from AEVehicleAudioEntity.h; it is not reversed yet.
// CAEWeaponAudioEntity vtable _ZTV20CAEWeaponAudioEntity @
// 0x82F8D8 (size 0x18), same single slot overridden. Ctor/dtor
// have no out-of-line symbol (inlined; DWARF decl lines 47/52),
// so both are defaulted here. DWARF Bool8/Int8/Int16/UInt32 are
// spelled uint8/int8/int16/uint32 here (same ABI and mangling);
// the tAudioEvent parameters are spelled int32.
//
// eWeaponType is only forward-declared (full DWARF enum in
// Weapons/Weapon.h / Peds/Ped.h; values used here: KNIFE=4,
// CHAINSAW=9, PISTOL=22 .. INFRARED=45, TERAMATI from DWARF).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque CAEWeaponAudioEntity
//   (Initialise/Reset only, no layout; CAEGlobalWeaponAudioEntity
//   derives from it there) plus CAEAudioHardware/CAESoundManager/
//   CAudioEngine; it cannot be included together with this
//   header. Signatures match; the .cpp reaches those globals by
//   asm label instead. CAEGlobalWeaponAudioEntity (0xC8) is a
//   separate, not-yet-reversed subclass in the original.
// - Audio/AESound.h defines the reversed CAESound; it cannot be
//   included together with AEVehicleAudioEntity.h (partial
//   CAESound there). Layouts agree.
// - Audio/AEAudioHardware.h defines the reversed
//   CAEAudioHardware; the .cpp asm-declares only the two methods
//   used here instead of including it.
// - tests/collision_stubs.cpp weak-stubs Initialise/Reset and
//   tests/test_audio_engine.cpp defines them; the strong
//   definitions here must replace those.

class CPhysical;
enum eWeaponType : int32;

class CAEWeaponAudioEntity : public CAEAudioEntity {
public:
    CAEWeaponAudioEntity() = default;  // inlined in original
    ~CAEWeaponAudioEntity() = default; // inlined in original

    virtual void UpdateParameters(CAESound* sound,
                                  int16 playPosition); // 0x497534
    void Initialise();                                 // 0x497B00
    void Terminate();                                  // 0x497B44
    void Reset();                                      // 0x497B60
    void WeaponFire(eWeaponType weapon, CPhysical* physical,
                    int32 event); // 0x497BA4
    void WeaponReload(eWeaponType weapon, CPhysical* physical,
                      int32 event); // 0x498D90
    void PlayFlameThrowerIdleGasLoop(
        CPhysical* physical);            // 0x498F38
    void StopFlameThrowerIdleGasLoop();  // 0x498FF0
    void ReportChainsawEvent(CPhysical* physical,
                             int32 event); // 0x49901C
    void ReportStealthKill(eWeaponType weapon,
                           CPhysical* physical,
                           int32 event); // 0x49928C

    // The five int16 are sound ids in bank slot 5; -1 skips that
    // sound. volumeOffset/frequency/frequency2 semantics are
    // INFERENSI names; behaviour is TERAMATI.
    void PlayGunSounds(CPhysical* physical, int16 soundA,
                       int16 soundB, int16 soundC, int16 soundD,
                       int16 soundE, int32 event,
                       float volumeOffset, float frequency,
                       float frequency2); // 0x497E98
    void PlayFlameThrowerSounds(CPhysical* physical, int16 soundA,
                                int16 soundB, int32 event,
                                float volumeOffset,
                                float frequency); // 0x4985B0
    void PlayWeaponLoopSound(CPhysical* physical, int16 sound,
                             int32 event, float volumeOffset,
                             float frequency,
                             int32 loopEvent); // 0x4987C8
    void PlayCameraSound(CPhysical* physical, int32 event,
                         float volumeOffset); // 0x498908
    void PlayMiniGunFireSounds(CPhysical* physical,
                               int32 event); // 0x498A2C
    void PlayMiniGunStopSound(CPhysical* physical);  // 0x4978B0
    void PlayChainsawStopSound(CPhysical* physical); // 0x497A10
    void PlayGoggleSound(int16 sound, int32 event);  // 0x498BF0

    uint8 m_bMiniGunSpinActive; // 0x90 (Bool8)
    uint8 m_bMiniGunFireActive; // 0x91 (Bool8)
    int8 m_nLastWeaponPlaneFrequencyIndex; // 0x92
    int8 m_nMiniGunState;                  // 0x93
    int8 m_nChainsawState;                 // 0x94
    uint8 m_pad95[0x3];
    uint32 m_nLastFlameThrowerFireTimeMs; // 0x98
    uint32 m_nLastSprayCanFireTimeMs;     // 0x9C
    uint32 m_nLastFireExtFireTimeMs;      // 0xA0
    uint32 m_nLastMiniGunFireTimeMs;      // 0xA4
    uint32 m_nLastChainsawEventTimeMs;    // 0xA8
    uint32 m_nLastGunFireTimeMs;          // 0xAC
    CAESound* m_pFlameThrowerIdleGasLoopSound; // 0xB0
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEWeaponAudioEntity, 0xB8);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_bMiniGunSpinActive, 0x90);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_bMiniGunFireActive, 0x91);
VALIDATE_OFFSET(CAEWeaponAudioEntity,
                m_nLastWeaponPlaneFrequencyIndex, 0x92);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_nMiniGunState, 0x93);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_nChainsawState, 0x94);
VALIDATE_OFFSET(CAEWeaponAudioEntity,
                m_nLastFlameThrowerFireTimeMs, 0x98);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_nLastSprayCanFireTimeMs,
                0x9C);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_nLastFireExtFireTimeMs,
                0xA0);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_nLastMiniGunFireTimeMs,
                0xA4);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_nLastChainsawEventTimeMs,
                0xA8);
VALIDATE_OFFSET(CAEWeaponAudioEntity, m_nLastGunFireTimeMs, 0xAC);
VALIDATE_OFFSET(CAEWeaponAudioEntity,
                m_pFlameThrowerIdleGasLoopSound, 0xB0);
#pragma GCC diagnostic pop
