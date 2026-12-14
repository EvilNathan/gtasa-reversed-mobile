#pragma once

#include "AESound.h" // CAESound (canonical, size 0x80)

// CAESoundManager + CAEPhysicallyPlayingSound — original
// Audio/AESoundManager.cpp (decl Audio/AESoundManager.h:346/371,
// sizes 0x02 / 0x9AE0), Initialise in
// Audio/AudioEngineInit_overlay.cpp. All 15 ledger
// CAESoundManager symbols are reimplemented in AESoundManager.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x483D54..0x484F34 and
// 0x558F70. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. gta-reversed PC was
// used as a logic/name reference only.
//
// DWARF Bool8/Int16/UInt16/UInt32 are spelled uint8/int16/
// uint16/uint32 here (same ABI and mangling). tSoundReference is
// a DWARF typedef for short (AEBasicDefinitions.h:23).
//
// The ctor (AESoundManager.h:378) has no out-of-line symbol; it
// is inlined into _GLOBAL__sub_I_AESoundManager.cpp (0x234694),
// where it only zeroes m_pPhysicalEntity of the 300 embedded
// CAESounds (TERAMATI). It is therefore inline here doing
// exactly that; every other member is left uninitialised, as in
// the original (the AESoundManager global is BSS, so zero),
// except the embedded sounds' CVector positions, which the repo
// CVector zero-initialises (deviation inherited from AESound.h).
// CAEPhysicallyPlayingSound's ctor/dtor/getter/setter likewise
// have no symbols (inlined/empty); they are inline here. The
// user-declared dtor is what makes new[]/delete[] of the
// physically-playing list use an array cookie in the original
// (TERAMATI: Initialise stores the count at ptr-8, Terminate
// frees ptr-8).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque stand-in
//   CAESoundManager (size 0x9AE0, agrees) plus extern
//   AESoundManager. This header cannot be included together
//   with it; the definition below supersedes the stand-in.
// - AEPedAudioEntity.cpp, AEPedSpeechAudioEntity.cpp,
//   AEScriptAudioEntity.cpp and AEWeaponAudioEntity.cpp define
//   local partial CAESoundManager classes / asm externs, and
//   AECollisionAudioEntity.cpp / AEVehicleAudioEntity.cpp
//   asm-declare methods; all use the same mangled names as the
//   real declarations below.
// - tests/collision_stubs.cpp weak-stubs several symbols below
//   and the AESoundManager global; the strong definitions in
//   AESoundManager.cpp win / must replace those.
// - AEAudioHardware.h names GetSoundHeadroom's parameters
//   (bank, slot) and PlaySound's (bankSlotID, soundID, volume),
//   but RequestNewSound/Service pass (m_SoundID, m_BankSlotID)
//   and (m_SoundID, m_BankSlotID, m_RelativeFrequency) in those
//   positions (TERAMATI). INFERENSI: the hardware parameter
//   names are swapped/misnamed; calls here are positional.

class CPhysical;

using tSoundReference = int16;

// Audio/AESoundManager.h:346, size 0x02.
class CAEPhysicallyPlayingSound {
public:
    CAEPhysicallyPlayingSound() {}
    ~CAEPhysicallyPlayingSound() {}
    tSoundReference GetSoundReference() { return m_SoundReference; }
    void SetSoundReference(tSoundReference ref) {
        m_SoundReference = ref;
    }

    tSoundReference m_SoundReference; // 0x00
};
VALIDATE_SIZE(CAEPhysicallyPlayingSound, 0x02);
VALIDATE_OFFSET(CAEPhysicallyPlayingSound, m_SoundReference, 0x00);

// Audio/AESoundManager.h:371, size 0x9AE0.
class CAESoundManager {
public:
    CAESoundManager() { // inlined in original, see above
        for (CAESound& sound : m_VirtuallyPlayingSoundList)
            sound.m_pPhysicalEntity = nullptr;
    }
    ~CAESoundManager(); // 0x484EF4 (only D2 in original)

    uint8 Initialise();              // 0x558F70
    void Terminate();                // 0x483D54
    void Service();                  // 0x483E18
    void Reset();                    // 0x483DB0
    void PauseManually(uint8 pause); // 0x483E0C

    CAESound* RequestNewSound(CAESound* sound); // 0x484A2C
    int16 AreSoundsPlayingInBankSlot(int16 bankSlot); // 0x484B2C
    int16 AreSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* audioEntity); // 0x484B7C
    int16 AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* audioEntity,
        CPhysical* physical); // 0x484BDC
    void CancelSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* audioEntity); // 0x484C48
    void CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* audioEntity,
        CPhysical* physical); // 0x484CDC
    void CancelSoundsInBankSlot(int16 bankSlot,
                                uint8 clearOwner); // 0x484D8C
    void CancelSoundsOwnedByAudioEntity(
        CAEAudioEntity* audioEntity, uint8 clearOwner); // 0x484E18
    tSoundReference GetVirtualChannelForPhysicalChannel(
        tSoundReference physicalChannel); // 0x484EA4

    uint16 m_AllocatedPhysicalChannels; // 0x0000
    int16 m_AudioHardwareHandle;        // 0x0002
    uint8 m_pad04[0x4];
    CAESound m_VirtuallyPlayingSoundList[300]; // 0x0008
    CAEPhysicallyPlayingSound* m_PhysicallyPlayingSoundList; // 0x9608
    int16* m_ChannelPosition;            // 0x9610
    tSoundReference* m_PrioritisedSoundList; // 0x9618
    int16 m_VirtualChannelSoundLengths[300]; // 0x9620
    int16 m_VirtualChannelSoundLoopStartTimes[300]; // 0x9878
    uint32 m_TimeLastCalled;        // 0x9AD0
    uint8 m_GamePausedLastFrame;    // 0x9AD4 (Bool8)
    uint8 m_bManualPause;           // 0x9AD5 (Bool8)
    uint8 m_pad9AD6[0x2];
    uint32 m_TimeLastCalledUnpaused; // 0x9AD8
    uint8 m_pad9ADC[0x4];
};
VALIDATE_SIZE(CAESoundManager, 0x9AE0);
VALIDATE_OFFSET(CAESoundManager, m_AllocatedPhysicalChannels, 0x0000);
VALIDATE_OFFSET(CAESoundManager, m_AudioHardwareHandle, 0x0002);
VALIDATE_OFFSET(CAESoundManager, m_VirtuallyPlayingSoundList, 0x0008);
VALIDATE_OFFSET(CAESoundManager, m_PhysicallyPlayingSoundList, 0x9608);
VALIDATE_OFFSET(CAESoundManager, m_ChannelPosition, 0x9610);
VALIDATE_OFFSET(CAESoundManager, m_PrioritisedSoundList, 0x9618);
VALIDATE_OFFSET(CAESoundManager, m_VirtualChannelSoundLengths, 0x9620);
VALIDATE_OFFSET(CAESoundManager,
                m_VirtualChannelSoundLoopStartTimes, 0x9878);
VALIDATE_OFFSET(CAESoundManager, m_TimeLastCalled, 0x9AD0);
VALIDATE_OFFSET(CAESoundManager, m_GamePausedLastFrame, 0x9AD4);
VALIDATE_OFFSET(CAESoundManager, m_bManualPause, 0x9AD5);
VALIDATE_OFFSET(CAESoundManager, m_TimeLastCalledUnpaused, 0x9AD8);

extern CAESoundManager AESoundManager; // 0xBAC900
