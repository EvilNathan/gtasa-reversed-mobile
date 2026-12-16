#pragma once

#include "../../core/Types.h"
#include "AETwinLoopSoundEntity.h" // CAEAudioEntity, CAESound, CVector

// CAEWaterCannonAudioEntity — original
// Audio/AEWaterCannonAudioEntity.cpp (decl
// Audio/AEWaterCannonAudioEntity.h:59, size 0xC8; StaticInitialise
// in Audio/AudioEngineInit_overlay.cpp). All 9 ledger symbols are
// reimplemented in AEWaterCannonAudioEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x496DD4..0x497338 plus 0x559544. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was not used.
//
// Base CAEAudioEntity (size 0x90) comes from
// AETwinLoopSoundEntity.h; it is not reversed yet. Vtable
// _ZTV25CAEWaterCannonAudioEntity @ 0x82F860 (size 0x18): one
// slot, UpdateParameters; the destructor is NOT virtual.
// Ctor/dtor have no out-of-line symbol (inlined, e.g. the three
// CWaterCannon globals in _GLOBAL__sub_I_watercannon.cpp
// 0x239C50): the ctor only sets the vtable pointer,
// ScratchSound.m_pPhysicalEntity = nullptr and m_bInitialised
// = 0, leaving m_bCurrentlySplashing, the splash fields and
// all four sound pointers uninitialised (quirk, TERAMATI).
// It is spelled inline below to match. Note the repo CVector
// zero-initialises its members, so ScratchSound's positions
// are zeroed where the original leaves them uninitialised
// (deviation inherited from Core/Vector.h).
//
// DWARF Bool8/Int16/UInt32 are spelled uint8/int16/uint32
// here (same ABI and mangling). Member/method access levels
// are INFERENSI private in the original (no DWARF
// accessibility); kept public here, layout unaffected.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - No other file defines CAEWaterCannonAudioEntity or
//   CWaterCannon yet (TERAMATI by grep). Vehicles/Automobile.h
//   defines the separate CWaterCannons (plural); when
//   Renderer/watercannon.cpp is reversed, its CWaterCannon
//   definition must replace the layout-true one below.
// - Audio/AEVehicleAudioEntity.h defines its own partial
//   CAEAudioEntity/CAESound; it cannot be included together
//   with this header (via AETwinLoopSoundEntity.h).

class CAEWaterCannonAudioEntity;
class CWaterCannon;

// tWaterCannonSound (AEWaterCannonAudioEntity.h:47, size 0x8).
struct tWaterCannonSound {
    CAESound* SoundPtr; // 0x00
};
VALIDATE_SIZE(tWaterCannonSound, 0x8);
VALIDATE_OFFSET(tWaterCannonSound, SoundPtr, 0x00);

class CAEWaterCannonAudioEntity : public CAEAudioEntity {
public:
    // AEWaterCannonAudioEntity.h:63, inlined in the original.
    CAEWaterCannonAudioEntity() {
        ScratchSound.m_pPhysicalEntity = nullptr;
        m_bInitialised = 0;
    }
    ~CAEWaterCannonAudioEntity() = default; // inlined

    static void StaticInitialise();           // 0x559544 (empty)
    void Initialise(CWaterCannon* cannon);    // 0x496DD4
    void Terminate();                         // 0x496DFC
    void AddAudioEvent(int32 event,
                       CVector& position);    // 0x496F5C (empty)
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x496F60
    void Service();                           // 0x496FB4
    void SetSplashInfo(CVector position,
                       float strength);       // 0x497324
    void ClearSplashInfo();                   // 0x496DEC
    // Parameter names INFERENSI from use; types and behaviour
    // TERAMATI. soundIndex is not bounds-checked (quirk).
    void UpdateGenericWaterCannonSound(uint8 active,
                                       int16 soundIndex,
                                       int16 bankSlot,
                                       int16 soundId,
                                       float frequency,
                                       float volume,
                                       CVector position,
                                       float rollOff); // 0x496E50

    uint8 m_bInitialised;        // 0x90 (Bool8)
    uint8 m_bCurrentlySplashing; // 0x91 (Bool8)
    uint8 m_pad92[0x2];
    CVector m_vSplashPosition;   // 0x94
    float m_fSplashStrength;     // 0xA0 (never read, quirk)
    uint8 m_padA4[0x4];
    tWaterCannonSound m_WaterCannonSounds[4]; // 0xA8
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEWaterCannonAudioEntity, 0xC8);
VALIDATE_OFFSET(CAEWaterCannonAudioEntity, m_bInitialised, 0x90);
VALIDATE_OFFSET(CAEWaterCannonAudioEntity, m_bCurrentlySplashing,
                0x91);
VALIDATE_OFFSET(CAEWaterCannonAudioEntity, m_vSplashPosition, 0x94);
VALIDATE_OFFSET(CAEWaterCannonAudioEntity, m_fSplashStrength, 0xA0);
VALIDATE_OFFSET(CAEWaterCannonAudioEntity, m_WaterCannonSounds, 0xA8);
#pragma GCC diagnostic pop

// CWaterCannon (Renderer/watercannon.h:26, size 0x3F8) — not
// reversed yet; layout-true declaration with only the fields
// Service reads named after DWARF. Its audio entity is embedded
// at 0x330 (TERAMATI), which is why Initialise stores the
// cannon itself in m_pGameEntity.
class CWaterCannon {
public:
    uint32 ID;                       // 0x00
    int16 PointClosestToOrigin;      // 0x04
    uint8 m_pad06[0x2];
    uint32 LastTimeElementStored;    // 0x08
    CVector aPoints[32];             // 0x0C
    CVector aSpeed[32];              // 0x18C
    bool aPointsUsed[32];            // 0x30C
    uint8 m_pad32C[0x4];
    CAEWaterCannonAudioEntity m_AEWaterCannonAudioEntity; // 0x330
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CWaterCannon, 0x3F8);
VALIDATE_OFFSET(CWaterCannon, ID, 0x00);
VALIDATE_OFFSET(CWaterCannon, PointClosestToOrigin, 0x04);
VALIDATE_OFFSET(CWaterCannon, LastTimeElementStored, 0x08);
VALIDATE_OFFSET(CWaterCannon, aPoints, 0x0C);
VALIDATE_OFFSET(CWaterCannon, aSpeed, 0x18C);
VALIDATE_OFFSET(CWaterCannon, aPointsUsed, 0x30C);
VALIDATE_OFFSET(CWaterCannon, m_AEWaterCannonAudioEntity, 0x330);
#pragma GCC diagnostic pop
