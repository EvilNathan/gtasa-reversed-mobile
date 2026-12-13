#pragma once

#include "../../core/Types.h"
#include "AEVehicleAudioEntity.h" // CAEAudioEntity, CAESound, CAETwinLoopSoundEntity, CVector

// CAEPedAudioEntity — original Audio/AEPedAudioEntity.cpp
// (decl Audio/AEPedAudioEntity.h:43, size 0x1A8). All 20 ledger
// symbols are reimplemented in AEPedAudioEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x473428..0x475778 plus StaticInitialise
// 0x559228. Status: reversed, NOT yet verified on device. Claims
// are TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. gta-reversed PC was used as
// a logic/name reference only.
//
// Vtable _ZTV17CAEPedAudioEntity @ 0x82F628 (size 0x18): one
// slot, UpdateParameters. Ctor/dtor have no out-of-line symbol
// (inlined; ctor only installs vptrs and constructs the twin-loop
// member), so both are defaulted here. IsInitialised is declared
// in DWARF but has no symbol (inlined at call sites); declared
// only. DWARF Bool8/Int16/UInt32 etc. are spelled
// uint8/int16/uint32 here (same ABI and mangling). AddAudioEvent
// parameters are DWARF tAudioEvent (= int32).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/Ped.h defines an opaque CAEPedAudioEntity (size 0x1A8,
//   agrees, embedded in CPed at +0x198); Ped.cpp/GameLogic.cpp/
//   TaskAttack.cpp asm-declare methods below. Replace with this
//   header.
// - Audio/AECollisionAudioEntity.h (in progress) also defines
//   CAECollisionAudioEntity; this TU only asm-declares its static
//   GetSurfaceHardnessVolumeOffset in the .cpp.
// - tests/collision_stubs.cpp weak-stubs several symbols below.

class CPed;
class CPhysical;

class CAEPedAudioEntity : public CAEAudioEntity {
public:
    CAEPedAudioEntity() = default;  // inlined in original
    ~CAEPedAudioEntity() = default; // inlined in original

    void AddAudioEvent(int32 event, float volume, float frequency,
                       CPhysical* physical, uint8 surface,
                       int32 event2, uint32 delay); // 0x473428
    virtual void UpdateParameters(CAESound* sound,
                                  int16 playPosition); // 0x474D0C
    void Service();          // 0x474FC0
    void TurnOnJetPack();    // 0x47537C
    void TurnOffJetPack();   // 0x47554C
    void UpdateJetPack(float thrust, float time); // 0x47559C
    void StopJetPackSound(); // 0x474F74
    static void StaticInitialise(); // 0x559228
    void Initialise(CEntity* entity); // 0x474EBC
    void Terminate();                 // 0x474EF4
    uint8 IsInitialised();            // decl only, no symbol

    void HandleFootstepEvent(int32 event, float volume,
                             float frequency,
                             uint8 surface); // 0x4736DC
    void HandleSkateEvent(int32 event, float volume,
                          float frequency);  // 0x473C34
    void HandleLandingEvent(int32 event);    // 0x473D78
    void HandlePedSwing(int32 event, int32 weaponEvent,
                        uint32 delay);       // 0x473EF4
    void HandlePedHit(int32 event, CPhysical* physical,
                      uint8 surface, float volume,
                      uint32 delay);         // 0x474114
    void HandlePedJacked(int32 event);       // 0x47477C
    void HandleSwimSplash(int32 event);      // 0x474AC0
    void HandleSwimWake(int32 event);        // 0x474BC8
    void PlayShirtFlap(float volume, float frequency); // 0x475294
    void PlayWindRush(float volume, float frequency);  // 0x475774 (empty)

    uint8 m_bInitialised;              // 0x90 (Bool8)
    uint8 m_pad91;
    int16 m_nLastSwimSplashSoundID;    // 0x92
    uint32 m_nLastSwimWakeTriggerTimeMs; // 0x94
    float m_fCurrentJetPackThrustVolume;  // 0x98
    float m_fCurrentJetPackGasVolume;     // 0x9C
    float m_fCurrentJetPackRoarVolume;    // 0xA0
    float m_fCurrentJetPackRoarFrequency; // 0xA4
    CPed* m_pParentPed;                // 0xA8
    uint8 m_bJetPackOn;                // 0xB0 (Bool8)
    uint8 m_padB1[0x7];
    CAESound* m_pJetPackThrustSound;   // 0xB8
    CAESound* m_pJetPackGasSound;      // 0xC0
    CAESound* m_pJetPackRoarSound;     // 0xC8
    CAETwinLoopSoundEntity m_ShirtFlapTwinLoopSound; // 0xD0
    CAESound* m_pWindRushSound;        // 0x198
    float m_fCurrentWindRushVolume;    // 0x1A0
    float m_fCurrentShirtFlapVolume;   // 0x1A4
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEPedAudioEntity, 0x1A8);
VALIDATE_OFFSET(CAEPedAudioEntity, m_bInitialised, 0x90);
VALIDATE_OFFSET(CAEPedAudioEntity, m_nLastSwimSplashSoundID, 0x92);
VALIDATE_OFFSET(CAEPedAudioEntity, m_nLastSwimWakeTriggerTimeMs, 0x94);
VALIDATE_OFFSET(CAEPedAudioEntity, m_fCurrentJetPackThrustVolume, 0x98);
VALIDATE_OFFSET(CAEPedAudioEntity, m_fCurrentJetPackGasVolume, 0x9C);
VALIDATE_OFFSET(CAEPedAudioEntity, m_fCurrentJetPackRoarVolume, 0xA0);
VALIDATE_OFFSET(CAEPedAudioEntity, m_fCurrentJetPackRoarFrequency, 0xA4);
VALIDATE_OFFSET(CAEPedAudioEntity, m_pParentPed, 0xA8);
VALIDATE_OFFSET(CAEPedAudioEntity, m_bJetPackOn, 0xB0);
VALIDATE_OFFSET(CAEPedAudioEntity, m_pJetPackThrustSound, 0xB8);
VALIDATE_OFFSET(CAEPedAudioEntity, m_pJetPackGasSound, 0xC0);
VALIDATE_OFFSET(CAEPedAudioEntity, m_pJetPackRoarSound, 0xC8);
VALIDATE_OFFSET(CAEPedAudioEntity, m_ShirtFlapTwinLoopSound, 0xD0);
VALIDATE_OFFSET(CAEPedAudioEntity, m_pWindRushSound, 0x198);
VALIDATE_OFFSET(CAEPedAudioEntity, m_fCurrentWindRushVolume, 0x1A0);
VALIDATE_OFFSET(CAEPedAudioEntity, m_fCurrentShirtFlapVolume, 0x1A4);
#pragma GCC diagnostic pop
