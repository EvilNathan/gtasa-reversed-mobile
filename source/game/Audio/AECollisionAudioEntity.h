#pragma once

#include "../../core/Types.h"
#include "AEVehicleAudioEntity.h" // CAEAudioEntity, CAESound, CVector

// CAECollisionAudioEntity — original Audio/AECollisionAudioEntity.cpp
// (+ Initialise in Audio/AudioEngineInit_overlay.cpp, decl
// Audio/AECollisionAudioEntity.h:52, size 0x27A0). All 20 ledger
// symbols are reimplemented in AECollisionAudioEntity.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x46DEF8..0x46FD2C plus Initialise
// 0x559604. Status: reversed, NOT yet verified on device. Claims
// are TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Base CAEAudioEntity (size 0x90, vtable slot 0 UpdateParameters)
// comes from AEVehicleAudioEntity.h; it is not reversed yet.
// CAECollisionAudioEntity vtable @ 0x82F598 (size 0x18), same
// single slot overridden. Ctor/dtor have no out-of-line symbol
// (inlined), so they are defaulted here. DWARF Bool8/UInt8/Int16/
// UInt32 are spelled uint8/int16/uint32 (same ABI/mangling).
//
// Surface ids 63/62/188/192/193/194 and the negative replacement
// surfaces (-81..-62, stored truncated to uint8 at call sites) are
// TERAMATI values; their names are BELUM TERBUKTI. Sound status
// in tCollisionSound: 0 free, 1 one-shot, 2 looping (TERAMATI
// from AddCollisionSoundToList callers / Service).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque CAECollisionAudioEntity
//   (size 0x27A0, agrees) plus CAEAudioHardware/CAESoundManager/
//   CAudioEngine; it cannot be included together with this
//   header. Signatures match; the .cpp reaches those globals by
//   asm label instead.
// - Audio/AESound.h defines the reversed CAESound; it cannot be
//   included together with AEVehicleAudioEntity.h (partial
//   CAESound there). Layouts agree.
// - Core/Physical.h defines a minimal CAudioEngine; signatures
//   used there match ReportCollision below.
// - tests/collision_stubs.cpp and tests/test_audio_engine.cpp
//   stub several symbols below; the strong definitions here win /
//   must replace those.

class CEntity;
class CPhysical;

// tCollisionSound (AECollisionAudioEntity.h:38, size 0x20).
struct tCollisionSound {
    CEntity* pEntityA;    // 0x00
    CEntity* pEntityB;    // 0x08
    CAESound* pSound;     // 0x10
    uint32 LoopStopTimeMs; // 0x18
    int8 SoundStatus;     // 0x1C
    uint8 SurfaceA;       // 0x1D
    uint8 SurfaceB;       // 0x1E
    uint8 m_pad1F;
};
VALIDATE_SIZE(tCollisionSound, 0x20);
VALIDATE_OFFSET(tCollisionSound, pEntityA, 0x00);
VALIDATE_OFFSET(tCollisionSound, pEntityB, 0x08);
VALIDATE_OFFSET(tCollisionSound, pSound, 0x10);
VALIDATE_OFFSET(tCollisionSound, LoopStopTimeMs, 0x18);
VALIDATE_OFFSET(tCollisionSound, SoundStatus, 0x1C);
VALIDATE_OFFSET(tCollisionSound, SurfaceA, 0x1D);
VALIDATE_OFFSET(tCollisionSound, SurfaceB, 0x1E);

class CAECollisionAudioEntity : public CAEAudioEntity {
public:
    CAECollisionAudioEntity() = default;  // inlined in original
    ~CAECollisionAudioEntity() = default; // inlined in original

    void Initialise();            // 0x559604
    void InitialisePostLoading(); // 0x46DEF8
    // a != 0 forces one-shot; b != 0 forces looping (INFERENSI
    // names; behaviour TERAMATI). factor <= 0 drops the report.
    void ReportCollision(CEntity* entityA, CEntity* entityB,
                         uint8 surfaceA, uint8 surfaceB,
                         CVector& position, CVector* normal,
                         float volume, float factor, uint8 a,
                         uint8 b); // 0x46DF34
    void ReportBulletHit(CEntity* entity, uint8 surface,
                         CVector& position,
                         float volume); // 0x46EDB8
    void ReportObjectDestruction(CEntity* entity); // 0x46F0FC
    void ReportGlassCollisionEvent(int32 event, CVector& position,
                                   uint32 durationMs); // 0x46F3A4
    void ReportWaterSplash(CPhysical* physical, float volume,
                           uint8 a); // 0x46F4E0
    void ReportWaterSplash(CVector position,
                           float volume); // 0x46F818
    void Service();                       // 0x46F9C8
    void Reset();                         // 0x46FA5C
    virtual void UpdateParameters(CAESound* sound,
                                  int16 playPosition); // 0x46FAD8

    static float GetSurfaceHardnessVolumeOffset(
        uint8 surface); // 0x46FBFC

    // The float argument of the two looping functions is unused
    // in the original (TERAMATI); volume derives from speeds.
    void PlayOneShotCollisionSound(CEntity* entityA,
                                   CEntity* entityB, uint8 surfaceA,
                                   uint8 surfaceB, float volume,
                                   CVector& position); // 0x46E370
    void PlayLoopingCollisionSound(CEntity* entityA,
                                   CEntity* entityB, uint8 surfaceA,
                                   uint8 surfaceB, float volume,
                                   CVector& position,
                                   uint8 a); // 0x46E9E4
    void PlayBulletHitCollisionSound(uint8 surface,
                                     CVector& position,
                                     float volume); // 0x46EE5C
    void UpdateLoopingCollisionSound(CAESound* sound,
                                     CEntity* entityA,
                                     CEntity* entityB,
                                     uint8 surfaceA, uint8 surfaceB,
                                     float volume, CVector& position,
                                     uint8 a); // 0x46E764
    // Surfaces are ignored by the original search (quirk,
    // TERAMATI); *index is the found slot or 300.
    int8 GetCollisionSoundStatus(CEntity* entityA, CEntity* entityB,
                                 uint8 surfaceA, uint8 surfaceB,
                                 int32* index); // 0x46E700
    int16 ChooseCollisionSoundID(uint8 surface); // 0x46FC3C
    void AddCollisionSoundIDToHistory(uint8 surface,
                                      int16 soundId); // 0x46FCB8
    void AddCollisionSoundToList(CEntity* entityA, CEntity* entityB,
                                 uint8 surfaceA, uint8 surfaceB,
                                 CAESound* sound,
                                 int32 status); // 0x46FCC8

    int16 m_CollisionSoundIDHistory[195]; // 0x90
    int16 m_nLastBulletHitSoundID;        // 0x216
    int32 m_nActiveCollisionSounds;       // 0x218
    // 0x21C..0x21F padding
    tCollisionSound m_CollisionSoundList[300]; // 0x220
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAECollisionAudioEntity, 0x27A0);
VALIDATE_OFFSET(CAECollisionAudioEntity, m_CollisionSoundIDHistory,
                0x90);
VALIDATE_OFFSET(CAECollisionAudioEntity, m_nLastBulletHitSoundID,
                0x216);
VALIDATE_OFFSET(CAECollisionAudioEntity, m_nActiveCollisionSounds,
                0x218);
VALIDATE_OFFSET(CAECollisionAudioEntity, m_CollisionSoundList, 0x220);
#pragma GCC diagnostic pop
