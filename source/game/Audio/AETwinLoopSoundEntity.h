#pragma once

#include "../../core/Types.h"
#include "AESound.h" // CAESound (canonical, size 0x80), CVector

// CAETwinLoopSoundEntity — original Audio/AETwinLoopSoundManager.cpp
// (decl Audio/AETwinLoopSoundManager.h:52, size 0xC8). All 15
// ledger symbols (13 unique addresses; C1/C2 alias pairs for the
// ctor and dtor) are reimplemented in AETwinLoopSoundEntity.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x487130..0x4876F8. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was not used.
//
// Vtable _ZTV22CAETwinLoopSoundEntity @ 0x82F830 (size 0x18):
// one slot, UpdateParameters; the destructor is NOT virtual.
// The default ctor (AETwinLoopSoundManager.h:61) has no
// out-of-line symbol (inlined at call sites, e.g. the skid
// twin-loop inside CAEVehicleAudioEntity's ctor at 0x487704);
// it only sets the vtable pointer, ScratchSound.m_pPhysicalEntity
// = nullptr, m_bCurrentlyInUse = 0 and both sound pointers =
// nullptr, leaving everything else uninitialised (quirk,
// TERAMATI). It is spelled inline below to match. The parameter
// ctor likewise leaves m_pGameEntity and m_SwapTime
// uninitialised, and sets m_bCurrentlyInUse = 1 (quirk).
// Note the repo CVector zero-initialises its members, so
// ScratchSound's positions are zeroed where the original leaves
// them uninitialised (deviation inherited from Core/Vector.h).
//
// DWARF Bool8/Bool16/Int16/UInt16/UInt32 are spelled
// uint8/uint16/int16/uint16/uint32 here (same ABI and mangling).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEVehicleAudioEntity.h defines a partial CAESound,
//   CAEAudioEntity and a partial CAETwinLoopSoundEntity (layout
//   agrees; its Bool16 field is spelled int16). This header
//   cannot be included together with it. Dedupe: delete the
//   partial CAESound/CAETwinLoopSoundEntity there and include
//   AESound.h + this header; the CAEAudioEntity copy below then
//   also replaces the one there (identical layout).
// - Audio/AudioEngine.cpp asm-declares the dtor with a wrong
//   length prefix (_ZN23CAETwinLoopSoundEntityD2Ev); the real
//   symbol is _ZN22... . Vehicles/Vehicle.cpp and Peds/Ped.cpp
//   asm-declare the dtor/vtable correctly; replace with this
//   header.
// - tests/collision_stubs.cpp weak-stubs several symbols below
//   (plus the same wrong-23 dtor label); tests/test_vehicle.cpp,
//   test_ped.cpp, test_bike.cpp, test_audio_engine.cpp,
//   test_ae_vehicle_audio.cpp and test_ae_ped_audio_entity.cpp
//   stub some of them. The strong definitions in
//   AETwinLoopSoundEntity.cpp must replace those.

class CEntity;

// CAEAudioEntity (Audio/AEAudioEntity.h:64, size 0x90) — base,
// not reversed yet (its 2 ledger symbols are UpdateParameters
// 0x46C204 and ~CAEAudioEntity 0x6F2FA4); layout-true
// declaration only, identical to the copy in
// AEVehicleAudioEntity.h. Vtable _ZTV14CAEAudioEntity @
// 0x82F580 (size 0x18), single slot UpdateParameters.
class CAEAudioEntity {
public:
    virtual void UpdateParameters(CAESound* sound, int16 playPosition);
    ~CAEAudioEntity();

    static int8* m_pAudioEventVolumes; // 0xC55B70

    CEntity* m_pGameEntity;  // 0x08 (not set by twin-loop ctors)
    CAESound ScratchSound;   // 0x10
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEAudioEntity, 0x90);
VALIDATE_OFFSET(CAEAudioEntity, m_pGameEntity, 0x08);
VALIDATE_OFFSET(CAEAudioEntity, ScratchSound, 0x10);

class CAETwinLoopSoundEntity : public CAEAudioEntity {
public:
    // AETwinLoopSoundManager.h:61, inlined in the original.
    CAETwinLoopSoundEntity() {
        ScratchSound.m_pPhysicalEntity = nullptr;
        m_bCurrentlyInUse = 0;
        m_pFirstSoundPtr = nullptr;
        m_pSecondSoundPtr = nullptr;
    }
    CAETwinLoopSoundEntity(int16 bankSlot, int16 firstSound,
                           int16 secondSound,
                           CAEAudioEntity* audioEntity,
                           uint16 minSwapTime, uint16 maxSwapTime,
                           int16 startPercentFirst,
                           int16 startPercentSecond); // 0x487130
    ~CAETwinLoopSoundEntity();                        // 0x487184

    void StopSoundAndForget();                        // 0x4871F0
    void Initialise(int16 bankSlot, int16 firstSound,
                    int16 secondSound, CAEAudioEntity* audioEntity,
                    uint16 minSwapTime, uint16 maxSwapTime,
                    int16 startPercentFirst,
                    int16 startPercentSecond);        // 0x487230
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x487270
    void SwapSounds();                                // 0x487340
    uint8 DoSoundsSwitchThisFrame();                  // 0x4873C4
    void StopSound();                                 // 0x4873E0
    void PlayTwinLoopSound(CVector position, float volume,
                           float frequency, float rollOff,
                           float doppler,
                           uint16 environment);       // 0x48741C
    void UpdateTwinLoopSound(CVector position, float volume,
                             float frequency);        // 0x4875CC
    void SetEmittedVolume(float volume);              // 0x487674
    float GetEmittedVolume();                         // 0x4876A4
    uint8 IsTwinLoopPlaying();                        // 0x4876D8

    int16 m_BankSlotID;             // 0x90
    int16 m_FirstSoundID;           // 0x92
    int16 m_SecondSoundID;          // 0x94
    uint8 m_pad96[0x2];
    CAEAudioEntity* m_pAudioEntity; // 0x98
    uint16 m_bCurrentlyInUse;       // 0xA0 (Bool16)
    int16 m_nFirstLength;           // 0xA2
    int16 m_nSecondLength;          // 0xA4
    uint16 m_MinSwapTime;           // 0xA6
    uint16 m_MaxSwapTime;           // 0xA8
    uint8 m_padAA[0x2];
    uint32 m_SwapTime;              // 0xAC
    uint8 m_bPlayingFirst;          // 0xB0 (Bool8)
    uint8 m_padB1;
    int16 m_StartPercentFirst;      // 0xB2
    int16 m_StartPercentSecond;     // 0xB4
    uint8 m_padB6[0x2];
    CAESound* m_pFirstSoundPtr;     // 0xB8
    CAESound* m_pSecondSoundPtr;    // 0xC0
};
VALIDATE_SIZE(CAETwinLoopSoundEntity, 0xC8);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_BankSlotID, 0x90);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_FirstSoundID, 0x92);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_SecondSoundID, 0x94);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_pAudioEntity, 0x98);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_bCurrentlyInUse, 0xA0);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_nFirstLength, 0xA2);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_nSecondLength, 0xA4);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_MinSwapTime, 0xA6);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_MaxSwapTime, 0xA8);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_SwapTime, 0xAC);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_bPlayingFirst, 0xB0);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_StartPercentFirst, 0xB2);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_StartPercentSecond, 0xB4);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_pFirstSoundPtr, 0xB8);
VALIDATE_OFFSET(CAETwinLoopSoundEntity, m_pSecondSoundPtr, 0xC0);
#pragma GCC diagnostic pop
