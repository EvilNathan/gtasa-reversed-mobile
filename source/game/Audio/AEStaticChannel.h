#pragma once

#include "AEAudioChannel.h"

// CAEStaticChannel -- original Audio/AEStaticChannel_PC.cpp
// (class decl Audio/AEStaticChannel.h:6, size 0x68). All 14
// ledger symbols are reimplemented in AEStaticChannel.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x484F34..0x4857AC.
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Audio/AEAudioHardware.h defines
// its own opaque CAEStaticChannel (size 0x68, agrees) on top
// of its own CAEAudioChannel stand-in whose tail pad at 0x33
// would block the member packing below; the strong
// CAEStaticChannel stubs in tests/test_ae_audio_hardware.cpp
// and the weak ones in tests/collision_stubs.cpp will
// duplicate AEStaticChannel.cpp once it joins the library
// target. Do not include this header together with
// AEAudioHardware.h until its stand-ins are replaced.
//
// Member names/offsets are DWARF (AEStaticChannel.h:38-53);
// access widened to public (DWARF: only m_bankSlotID marked
// public; the rest presumably private, INFERENSI). Access
// does not affect layout or mangling. Note the derived
// m_bShouldPlay at 0x35 hides the base member of the same
// name at 0x32 (DWARF names both), and SetAudioData /
// SetAudioBuffer store their bankSlotID argument into
// m_soundID (0x60) and their soundID argument into
// m_bankSlotID (0x64) -- swapped relative to the member
// names, TERAMATI; preserved as-is.
//
// Virtual order TERAMATI from _ZTV16CAEStaticChannel
// @ 0x82F710 (address point +0x10, no RTTI): destructor
// (D2/D0), Service, IsSoundPlaying, GetPlayTime, GetLength,
// Play, SynchPlayback, Stop, then the inherited
// CAEAudioChannel::SetFrequencyScalingFactor.
class CAEStaticChannel : public CAEAudioChannel {
public:
    CAEStaticChannel(uint16 channelID, uint32 samplesPerSec,
                     uint16 bitsPerSample); // 0x484F34
    ~CAEStaticChannel() override;           // 0x484F6C
    void Service() override;                // 0x485558
    uint8 IsSoundPlaying() override;        // 0x4855EC
    long GetPlayTime() override;            // 0x485664
    long GetLength() override;              // 0x4856B4
    void Play(int16 startTime, int8 flags,
              float volume) override;       // 0x48501C
    void SynchPlayback() override;          // 0x485494
    void Stop() override;                   // 0x4856D0

    // Parameter names INFERENSI from the CAEAudioHardware
    // caller; loopOffset is in samples (doubled to bytes),
    // 0xFFFF means "do not loop".
    uint8 SetAudioData(void* data, uint32 size,
                       uint16 bankSlotID, int16 soundID,
                       int16 loopOffset,
                       uint16 frequency);   // 0x4850C0
    uint8 SetAudioBuffer(OALBuffer* buffer, uint16 bankSlotID,
                         int16 soundID, int16 loopOffset,
                         uint16 frequency); // 0x485360

    uint8 m_bNeedData;        // 0x33 (Bool8)
    uint8 m_bNeedFade;        // 0x34 (Bool8)
    uint8 m_bShouldPlay;      // 0x35 (Bool8, hides base 0x32)
    uint8 m_pad36[0x2];       // 0x36
    uint32 m_dwLoopStart;     // 0x38 (bytes)
    uint32 m_dwLoopEnd;       // 0x3C (bytes)
    uint32 m_dwLoopSlots;     // 0x40
    uint32 m_dwPlayStartTime; // 0x44
    uint32 m_dwPreLoopTime;   // 0x48
    uint32 m_plOffset;        // 0x4C
    uint32 m_dwLoopLength;    // 0x50 (bytes)
    uint16 m_preLoopSlots;    // 0x54
    uint8 m_pad56[0x2];       // 0x56
    void* m_pAudioData;       // 0x58 (data, or OALBuffer*)
    uint16 m_soundID;         // 0x60 (holds bankSlotID arg)
    uint8 m_bHardwareMixing;  // 0x62 (Bool8; untouched here)
    uint8 m_pad63;            // 0x63
    int16 m_bankSlotID;       // 0x64 (holds soundID arg)
    uint8 m_pad66[0x2];       // 0x66
};
VALIDATE_SIZE(CAEStaticChannel, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEStaticChannel, m_bNeedData, 0x33);
VALIDATE_OFFSET(CAEStaticChannel, m_bNeedFade, 0x34);
VALIDATE_OFFSET(CAEStaticChannel, m_bShouldPlay, 0x35);
VALIDATE_OFFSET(CAEStaticChannel, m_dwLoopStart, 0x38);
VALIDATE_OFFSET(CAEStaticChannel, m_dwLoopEnd, 0x3C);
VALIDATE_OFFSET(CAEStaticChannel, m_dwLoopSlots, 0x40);
VALIDATE_OFFSET(CAEStaticChannel, m_dwPlayStartTime, 0x44);
VALIDATE_OFFSET(CAEStaticChannel, m_dwPreLoopTime, 0x48);
VALIDATE_OFFSET(CAEStaticChannel, m_plOffset, 0x4C);
VALIDATE_OFFSET(CAEStaticChannel, m_dwLoopLength, 0x50);
VALIDATE_OFFSET(CAEStaticChannel, m_preLoopSlots, 0x54);
VALIDATE_OFFSET(CAEStaticChannel, m_pAudioData, 0x58);
VALIDATE_OFFSET(CAEStaticChannel, m_soundID, 0x60);
VALIDATE_OFFSET(CAEStaticChannel, m_bHardwareMixing, 0x62);
VALIDATE_OFFSET(CAEStaticChannel, m_bankSlotID, 0x64);
#pragma GCC diagnostic pop
