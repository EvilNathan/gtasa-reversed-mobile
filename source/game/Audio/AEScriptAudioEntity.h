#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "AEVehicleAudioEntity.h" // CAEAudioEntity base (0x90), CAESound

// CAEScriptAudioEntity — original Audio/AEScriptAudioEntity.cpp
// (decl Audio/AEScriptAudioEntity.h:61, size 0x2A8). All 19
// ledger symbols are reimplemented in AEScriptAudioEntity.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), main body
// 0x480888..0x482C74 plus Initialise 0x559594 (originally in
// Audio/AudioEngineInit_overlay.cpp). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
// gta-reversed PC was used as a logic/name reference only.
//
// Base CAEAudioEntity (Audio/AEAudioEntity.h:64, size 0x90) is
// NOT reversed yet; the layout-true declaration in
// AEVehicleAudioEntity.h is reused here. UpdateParameters is
// the single vtable slot (slot 0, TERAMATI DWARF); the
// destructor is NOT virtual and has no out-of-line symbol
// (inlined), so it is defaulted. The constructor likewise has
// no symbol (inlined into CAudioEngine's); defaulted here,
// which zero-initialises the CVector members where the
// original leaves them uninitialised (deviation inherited
// from Core/Vector.h).
//
// DWARF Bool8/Int8/UInt32 are spelled uint8/int8/uint32 here
// (same ABI and mangling). tAudioEvent is int32 (INFERENSI,
// cf. AudioEngine.h; mangling unaffected).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque CAEScriptAudioEntity
//   (size 0x2A8, agrees) plus opaque CAEDoorAudioEntity /
//   CAEExplosionAudioEntity-sized members; this header cannot
//   be included together with it. Replace the opaque copies
//   with this header (CAudioEngine embeds this class at
//   +0x300). Its door AddAudioEvent(int, CPhysical*) decl is a
//   different overload from the one used here.
// - Audio/AESound.h defines the full CAESound; the partial
//   copy in AEVehicleAudioEntity.h (used here via that header)
//   must be deduped against it, as noted there.
// - Objects/Garage.h has its own CGarageDoorAudioEntity copy
//   of CAEDoorAudioEntity (0xA0, agrees).

class CPhysical;

using tAudioEvent = int32;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// tMissionSlotSettings (AEScriptAudioEntity.h:36, size 0x30).
struct tMissionSlotSettings {
    CVector vAudioPosition;        // 0x00
    uint8 m_pad0C[0x4];
    CPhysical* pAttachedPhysical;  // 0x10
    CAESound* pSound;              // 0x18
    tAudioEvent AudioEvent;        // 0x20
    int32 BankID;                  // 0x24
    int32 SoundID;                 // 0x28
    uint8 m_pad2C[0x4];
};
VALIDATE_SIZE(tMissionSlotSettings, 0x30);
VALIDATE_OFFSET(tMissionSlotSettings, pAttachedPhysical, 0x10);
VALIDATE_OFFSET(tMissionSlotSettings, pSound, 0x18);
VALIDATE_OFFSET(tMissionSlotSettings, AudioEvent, 0x20);
VALIDATE_OFFSET(tMissionSlotSettings, BankID, 0x24);
VALIDATE_OFFSET(tMissionSlotSettings, SoundID, 0x28);

// CAEDoorAudioEntity (size 0xA0). Not reversed yet; layout-true
// declaration with only the method this class calls. No
// out-of-line ctor/dtor symbol is used here (both defaulted).
class CAEDoorAudioEntity : public CAEAudioEntity {
public:
    CAEDoorAudioEntity() = default;
    ~CAEDoorAudioEntity() = default;
    void AddAudioEvent(int32 event, CVector& position, float a,
                       float b);

    uint32 m_nLastGarageDoorEventTimeMs;     // 0x90
    uint32 m_nLastEntryExitDoorEventTimeMs;  // 0x94
    float m_fDoorTurnSpeedLastFrame;         // 0x98
    uint8 m_pad9C[0x4];
};
VALIDATE_SIZE(CAEDoorAudioEntity, 0xA0);
VALIDATE_OFFSET(CAEDoorAudioEntity, m_nLastGarageDoorEventTimeMs,
                0x90);
VALIDATE_OFFSET(CAEDoorAudioEntity, m_fDoorTurnSpeedLastFrame,
                0x98);

// CAEExplosionAudioEntity (size 0x98). Not reversed yet; same
// treatment as the door entity above.
class CAEExplosionAudioEntity : public CAEAudioEntity {
public:
    CAEExplosionAudioEntity() = default;
    ~CAEExplosionAudioEntity() = default;
    void AddAudioEvent(int32 event, CVector& position, float a);

    int8 m_nLastExplosionFrequencyIndex;  // 0x90
    uint8 m_pad91[0x7];
};
VALIDATE_SIZE(CAEExplosionAudioEntity, 0x98);
VALIDATE_OFFSET(CAEExplosionAudioEntity,
                m_nLastExplosionFrequencyIndex, 0x90);

class CAEScriptAudioEntity : public CAEAudioEntity {
public:
    CAEScriptAudioEntity() = default;   // no symbol (inlined)
    ~CAEScriptAudioEntity() = default;  // no symbol (inlined)

    void Initialise();                  // 0x559594
    void Reset();                       // 0x480888
    void Service();                     // 0x4809A4
    void AddAudioEvent(int32 event);    // 0x480C10 (empty)
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override;  // 0x480C14

    void PreloadMissionAudio(uint8 slot, int32 event);  // 0x4811C4
    uint8 GetMissionAudioLoadingStatus(uint8 slot);     // 0x481324
    void PlayLoadedMissionAudio(uint8 slot);            // 0x481378
    uint8 IsMissionAudioSampleFinished(uint8 slot);     // 0x4812C4
    tAudioEvent GetMissionAudioEvent(uint8 slot);       // 0x4815D4
    CVector* GetMissionAudioPosition(uint8 slot);       // 0x4815E8
    void ClearMissionAudio(uint8 slot);                 // 0x480948
    void SetMissionAudioPosition(uint8 slot,
                                 CVector& position);    // 0x481694
    void AttachMissionAudioToPhysical(
        uint8 slot, CPhysical* physical);               // 0x4816B8
    void ReportMissionAudioEvent(uint16 event,
                                 CVector& position);    // 0x4816E0
    void ReportMissionAudioEvent(uint16 event,
                                 CPhysical* physical, float a,
                                 float b);              // 0x482C38

    // Parameter names INFERENSI from use; types TERAMATI.
    // PlayResidentSoundEvent: bankSlot/sound are the resident
    // bank slot + sound id, bank is only used for the loaded
    // check, volumeOffset is added to the event volume.
    void PlayResidentSoundEvent(int16 bankSlot, int16 bank,
                                int16 sound, uint16 event,
                                CVector& position,
                                CPhysical* physical,
                                float volumeOffset, float frequency,
                                int16 playTime, float rollOff);
    // PlayMissionBankSound: only mission slots 2/3 play;
    // checkPlaying gates on the event already playing.
    void PlayMissionBankSound(uint16 event, CVector& position,
                              CPhysical* physical, int16 sound,
                              uint8 slot, uint8 checkPlaying,
                              float volumeOffset, float rollOff,
                              float frequency);
    void ProcessMissionAudioEvent(uint16 event, CVector& position,
                                  CPhysical* physical, float a,
                                  float b);  // 0x4816F0

    uint8 m_bMiniGameOneShotTriggered;    // 0x90 (Bool8)
    uint8 m_bInACrane;                    // 0x91 (Bool8)
    int8 m_nMeshGateTriggerCount;         // 0x92
    uint8 m_pad93;
    uint32 m_nLastMiniGameLoopTriggerTimeMs;  // 0x94
    float m_fCraneVolume;                     // 0x98
    float m_fCraneFrequencyScaling;           // 0x9C
    float m_fMissionSoundEnvelopePhase;       // 0xA0
    uint8 m_padA4[0x4];
    tMissionSlotSettings m_MissionSlotSettings[4];  // 0xA8
    CPhysical* m_pCrane;                      // 0x168
    CAEDoorAudioEntity m_DoorAudioEntity;     // 0x170
    CAEExplosionAudioEntity m_ExplosionAudioEntity;  // 0x210
};
VALIDATE_SIZE(CAEScriptAudioEntity, 0x2A8);
VALIDATE_OFFSET(CAEScriptAudioEntity, m_bMiniGameOneShotTriggered,
                0x90);
VALIDATE_OFFSET(CAEScriptAudioEntity,
                m_nLastMiniGameLoopTriggerTimeMs, 0x94);
VALIDATE_OFFSET(CAEScriptAudioEntity, m_fCraneVolume, 0x98);
VALIDATE_OFFSET(CAEScriptAudioEntity, m_MissionSlotSettings, 0xA8);
VALIDATE_OFFSET(CAEScriptAudioEntity, m_pCrane, 0x168);
VALIDATE_OFFSET(CAEScriptAudioEntity, m_DoorAudioEntity, 0x170);
VALIDATE_OFFSET(CAEScriptAudioEntity, m_ExplosionAudioEntity,
                0x210);
#pragma GCC diagnostic pop
