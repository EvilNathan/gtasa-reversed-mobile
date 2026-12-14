#pragma once

#include "../../core/Types.h"
#include "AEVehicleAudioEntity.h" // CAEAudioEntity, CAESound, CVector

// CAEPoliceScannerAudioEntity — original
// Audio/AEPoliceScannerAudioEntity.cpp (+ StaticInitialise in
// Audio/AudioEngineInit_overlay.cpp, decl
// Audio/AEPoliceScannerAudioEntity.h:45, size 0x90). All 17
// ledger symbols are reimplemented in
// AEPoliceScannerAudioEntity.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x4799C8..0x47B0EC plus StaticInitialise 0x559548. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was not needed.
//
// The class adds no instance members: size equals the base
// CAEAudioEntity (0x90, from AEVehicleAudioEntity.h, not
// reversed yet); all scanner state is static (DWARF decl lines
// 76-92). Vtable _ZTV27CAEPoliceScannerAudioEntity @ 0x82F6E0
// (size 0x18): one slot, UpdateParameters; the destructor is
// NOT virtual. The constructor has no out-of-line symbol
// (inlined; the CWanted allocation site only stores the vptr
// into memset-zeroed memory, TERAMATI), so it is defaulted
// here and leaves the base fields untouched.
//
// Playback states (TERAMATI from Service/LoadSlots/
// PlayLoadedDialogue): 0 idle, 2 loading slots, 4 loaded
// (waiting to start), 5 starting (frontend events sent),
// 7 playing a section. Slot states: 0 needs load, 1 skip
// (invalid/preloaded), 2 load requested, 3 loaded,
// 5 currently playing. The exact original enum names are
// BELUM TERBUKTI; plain int16 is used as in DWARF.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines a static-only
//   CAEPoliceScannerAudioEntity (size 1) plus CAudioEngine /
//   CAEAudioHardware / CAESoundManager; it cannot be included
//   together with this header. Its static signatures match
//   below; AudioEngine.cpp asm-declares six of the statics
//   (correct mangling) and CAEAudioEntity::m_pAudioEventVolumes
//   with a wrong length prefix (13 instead of 14).
// - Core/Wanted.h defines an opaque CAEPoliceScannerAudioEntity
//   (size 0x90, agrees) and its own eCrimeType definition;
//   neither can coexist with this header. Replace both with
//   this header (CWanted embeds the entity at +0x308).
// - Audio/AESound.h defines the reversed CAESound; it cannot be
//   included together with AEVehicleAudioEntity.h (partial
//   CAESound there). Layouts agree.
// - tests/test_audio_engine.cpp stubs Service/Reset/
//   DisableScanner/EnableScanner/StopScanner and six statics;
//   the strong definitions here must replace those.

// eCrimeType — DWARF Core/Crime.h:12 (TERAMATI values; same
// definition as Core/Wanted.h, see conflict note above).
enum eCrimeType : int32 {
    CRIME_NONE = 0,
    CRIME_POSSESSION_GUN = 1,
    CRIME_HIT_PED = 2,
    CRIME_HIT_COP = 3,
    CRIME_SHOOT_PED = 4,
    CRIME_SHOOT_COP = 5,
    CRIME_STEAL_CAR = 6,
    CRIME_RUN_REDLIGHT = 7,
    CRIME_RECKLESS_DRIVING = 8,
    CRIME_SPEEDING = 9,
    CRIME_RUNOVER_PED = 10,
    CRIME_RUNOVER_COP = 11,
    CRIME_DESTROY_HELI = 12,
    CRIME_PED_SET_ON_FIRE = 13,
    CRIME_COP_SET_ON_FIRE = 14,
    CRIME_CAR_SET_ON_FIRE = 15,
    CRIME_DESTROY_PLANE = 16,
    CRIME_CAUSE_EXPLOSION = 17,
    CRIME_STAB_PED = 18,
    CRIME_STAB_COP = 19,
    CRIME_DESTROY_VEHICLE = 20,
    CRIME_DAMAGE_TO_PROPERTY = 21,
    CRIME_TARGET_COP = 22,
    MAX_CRIMES = 23,
};

// tScannerSlot (AEPoliceScannerAudioEntity.h:34, size 0x04).
struct tScannerSlot {
    int16 BankID;  // 0x00
    int16 SoundID; // 0x02
};
VALIDATE_SIZE(tScannerSlot, 0x04);
VALIDATE_OFFSET(tScannerSlot, BankID, 0x00);
VALIDATE_OFFSET(tScannerSlot, SoundID, 0x02);

class CAEPoliceScannerAudioEntity : public CAEAudioEntity {
public:
    CAEPoliceScannerAudioEntity() = default; // inlined in original
    ~CAEPoliceScannerAudioEntity();          // 0x4799C8

    static void StaticInitialise(); // 0x559548
    static void Service();          // 0x47A974
    static void Reset();            // 0x479C00
    // a != 0 also stops playback; b != 0 stops it immediately
    // instead of only flagging s_bStoppingScanner (TERAMATI
    // behaviour; parameter names BELUM TERBUKTI).
    static void DisableScanner(uint8 a, uint8 b); // 0x47AFB8
    static void EnableScanner();                  // 0x47B0DC
    // a != 0 stops immediately; a == 0 only flags stopping.
    static void StopScanner(uint8 a); // 0x479AFC

    void AddAudioEvent(int32 event, eCrimeType crime,
                       const CVector& position); // 0x479E68
    virtual void UpdateParameters(CAESound* sound,
                                  int16 playPosition); // 0x47A490
    void PlayPoliceScannerDialogue(tScannerSlot* first,
                                   tScannerSlot* second); // 0x47A31C
    void PlayLoadedDialogue();                            // 0x47A618
    void PrepSlots();                                     // 0x47AF10

    static uint8 CanWePlayNewScannerDialogue(); // 0x47AE34
    static void LoadSlots();                    // 0x47AD0C
    static void FinishedPlayingScannerDialogue(); // 0x479DA4
    static void PopulateScannerDialogueLists(
        tScannerSlot* first, tScannerSlot* second); // 0x47AE98

    static uint32 s_NextNewScannerDialogueTime;      // 0xBAB990
    static uint8 s_bScannerDisabled;                 // 0xBAB994 (Bool8)
    static int16 s_nScannerPlaybackState;            // 0xBAB996
    static CAEPoliceScannerAudioEntity* s_pPSControlling; // 0xBAB998
    static tScannerSlot s_ScannerSlotFirst[5];       // 0xBAB9A0
    static tScannerSlot s_ScannerSlotSecond[5];      // 0xBAB9B4
    static int16 s_SlotState[5];                     // 0xBAB9C8
    static tScannerSlot* s_pCurrentSlots;            // 0xBAB9D8
    static uint32 s_nPlaybackStartTime;              // 0xBAB9E0
    static uint32 s_nAbortPlaybackTime;              // 0xBAB9E4
    static int16 s_nSectionPlaying;                  // 0xBAB9E8
    static CAESound* s_pSound;                       // 0xBAB9F0
    static uint8 s_bStoppingScanner;                 // 0xBAB9F8 (Bool8)
    static float s_fVolumeOffset;                    // 0xBAB9FC
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEPoliceScannerAudioEntity, 0x90);
VALIDATE_OFFSET(CAEPoliceScannerAudioEntity, m_pGameEntity, 0x08);
VALIDATE_OFFSET(CAEPoliceScannerAudioEntity, ScratchSound, 0x10);
#pragma GCC diagnostic pop
