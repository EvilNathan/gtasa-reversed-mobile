#pragma once

#include "../../core/Types.h"
#include "../Core/FileMgr.h" // CFileMgr (reversed)
#include "OALSource.h"       // OSArray<T>, OALBase/OALBuffer

// CAEMP3BankLoader — original Audio/AEMP3BankLoader.cpp
// (class decl Audio/AEMP3BankLoader.h:36, size 0x50,
// derives CAEBankLoader at +0x08, virtual destructor only —
// _ZTV16CAEMP3BankLoader @ 0x824DC0). All 18 ledger symbols
// (16 unique addresses; C1/C2 ctor alias 0x3379A4, D1/D2
// dtor alias 0x337A40, plus D0 0x337BAC) are reimplemented
// in AEMP3BankLoader.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x3379A4..0x338878. Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The same TU's file-scope helpers (BankLoadingThread
// 0x3377D8, AddLoaderTask 0x33764C, LoadTask::Load etc.)
// are NOT part of this class ledger and stay external;
// the TU globals below are defined in the .cpp.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEAudioHardware.h defines an opaque CAEMP3BankLoader
//   (size 0x50, agrees) plus tVirtualChannelSettings; the
//   layout-true definitions below supersede them. Do not
//   include both headers together. Its parameter names for
//   GetSoundBuffer/GetSoundHeadroom/GetLoopOffset say "bank"
//   where the value is really a sound index (TERAMATI).
// - HUD/HID.h and HUD/MobileMenu.h define minimal OSArray<T>;
//   OALSource.h's (included here) is the layout-true one.
//
// DWARF Bool8/Int16/UInt16 etc. are spelled uint8/int16/
// uint16 here (same ABI and mangling). Member access levels
// are kept public; layout unaffected.

// tSound (DWARF Audio/AEBankLoader.h:32, size 0xC).
struct tSound {
    int32 BankOffset;      // 0x00
    int32 LoopStartOffset; // 0x04
    uint16 Frequency;      // 0x08
    int16 Headroom;        // 0x0A
};
VALIDATE_SIZE(tSound, 0xC);
VALIDATE_OFFSET(tSound, LoopStartOffset, 0x4);
VALIDATE_OFFSET(tSound, Frequency, 0x8);
VALIDATE_OFFSET(tSound, Headroom, 0xA);

// tBankSlot (DWARF Audio/AEBankLoader.h:49, size 0x12D4).
struct tBankSlot {
    uint32 SRAMAddress;  // 0x00
    uint32 NumBytes;     // 0x04
    int32 LoadSemaID;    // 0x08
    int32 PlaySemaID;    // 0x0C
    int16 Bank;          // 0x10
    int16 NumSounds;     // 0x12
    tSound Sounds[400];  // 0x14
};
VALIDATE_SIZE(tBankSlot, 0x12D4);
VALIDATE_OFFSET(tBankSlot, Bank, 0x10);
VALIDATE_OFFSET(tBankSlot, Sounds, 0x14);

// tBankLookup (DWARF Audio/AEBankLoader.h:72, size 0xC).
struct tBankLookup {
    uint8 PackFile;      // 0x00
    uint8 m_pad01[0x3];  // 0x01
    uint32 FileOffset;   // 0x04
    uint32 NumBytes;     // 0x08
};
VALIDATE_SIZE(tBankLookup, 0xC);
VALIDATE_OFFSET(tBankLookup, FileOffset, 0x4);

// tSfxPackFile (DWARF Audio/AEBankLoader.h:86, size 0x34).
struct tSfxPackFile {
    char BaseFilename[9];   // 0x00
    uint8 m_pad09[0x3];     // 0x09
    uint32 FileCopyLSNs[10]; // 0x0C
};
VALIDATE_SIZE(tSfxPackFile, 0x34);
VALIDATE_OFFSET(tSfxPackFile, FileCopyLSNs, 0xC);

// CAEBankLoader (DWARF Audio/AEBankLoader.h:108, size 0x28,
// non-virtual). Not reversed yet; only the layout and the
// methods CAEMP3BankLoader calls are declared.
class CAEBankLoader {
public:
    CAEBankLoader();           // 0x337290
    ~CAEBankLoader();          // 0x337298
    uint8 Initialise();        // 0x3372DC
    tBankLookup* GetBankLookup(uint16 bank); // 0x337610

    tBankSlot* m_pBankSlotData;       // 0x00
    tBankLookup* m_pBankLookupData;   // 0x08
    tSfxPackFile* m_pSfxPakLookupData; // 0x10
    int16 m_nBankSlotCount;           // 0x18
    int16 m_nBankCount;               // 0x1A
    int16 m_nSfxPakCount;             // 0x1C
    int16 m_lastBankSlotLoaded;       // 0x1E
    uint8 m_bInitialised;             // 0x20
    // 0x21..0x27 tail padding, reused by the derived class.
};
VALIDATE_SIZE(CAEBankLoader, 0x28);
VALIDATE_OFFSET(CAEBankLoader, m_pSfxPakLookupData, 0x10);
VALIDATE_OFFSET(CAEBankLoader, m_nBankSlotCount, 0x18);
VALIDATE_OFFSET(CAEBankLoader, m_bInitialised, 0x20);

// SoundData (DWARF AEMP3BankLoader.cpp:19, size 0x20).
struct SoundData {
    OALBuffer* buffer;   // 0x00
    uint32 frequency;    // 0x08
    uint32 channels;     // 0x0C
    uint32 length;       // 0x10
    tSound info;         // 0x14
};
VALIDATE_SIZE(SoundData, 0x20);
VALIDATE_OFFSET(SoundData, frequency, 0x8);
VALIDATE_OFFSET(SoundData, length, 0x10);
VALIDATE_OFFSET(SoundData, info, 0x14);

// BankData (DWARF AEMP3BankLoader.cpp:28, size 0x8).
struct BankData {
    int32 numSounds;       // 0x00
    int32 soundInfoOffset; // 0x04
};
VALIDATE_SIZE(BankData, 0x8);
VALIDATE_OFFSET(BankData, soundInfoOffset, 0x4);

// ZIPFile: only the (non-virtual, TERAMATI) destructor is
// used here; the real size/layout is BELUM TERBUKTI and
// nothing in this TU allocates one directly.
class ZIPFile {
public:
    ~ZIPFile(); // 0x3261B8
};

// LoadTask (DWARF AEMP3BankLoader.cpp:53, size 0x28).
// Load/GetBankOffset/TryLoadSound are same-TU helpers, not
// in this class ledger; they stay external and undeclared
// here because nothing below calls them.
struct LoadTask {
    static ZIPFile* lastZIP;  // 0x8BE338
    static void* lastHandle;  // 0x8BE340 (OSFile)

    OSArray<SoundData> result; // 0x00
    ZIPFile* fromZIP;          // 0x10
    int32 bankId;              // 0x18
    int32 soundId;             // 0x1C
    int32 intoSlotId;          // 0x20
    uint8 m_pad24[0x4];        // 0x24
};
VALIDATE_SIZE(LoadTask, 0x28);
VALIDATE_OFFSET(LoadTask, fromZIP, 0x10);
VALIDATE_OFFSET(LoadTask, bankId, 0x18);
VALIDATE_OFFSET(LoadTask, intoSlotId, 0x20);

// tVirtualChannelSettings (DWARF Audio/IOPAudioRPC.h:72).
struct tVirtualChannelSettings {
    int16 BankSlotIDs[300]; // 0x00
    int16 SoundIDs[300];    // 0x258
};
VALIDATE_SIZE(tVirtualChannelSettings, 0x4B0);
VALIDATE_OFFSET(tVirtualChannelSettings, SoundIDs, 0x258);

class CAEMP3BankLoader : public CAEBankLoader {
public:
    // LoadedBankData (DWARF AEMP3BankLoader.h:66, size 0x20).
    // Bank/singleSound hold 0xFFFF for "none"; singleSound
    // is the one sound loaded alone, or 0xFFFF when the
    // whole bank is in sounds[].
    struct LoadedBankData {
        uint16 Bank;                  // 0x00
        uint8 m_pad02[0x6];           // 0x02
        OSArray<SoundData> sounds;    // 0x08
        uint16 singleSound;           // 0x18
        uint8 m_pad1A[0x6];           // 0x1A
    };

    CAEMP3BankLoader();           // 0x3379A4 (C1/C2 alias)
    virtual ~CAEMP3BankLoader(); // 0x337A40 (D1/D2), D0 0x337BAC

    uint8 Initialise();           // 0x337BD0
    void Service();               // 0x337F74
    // First argument is a sound index, not a bank (TERAMATI).
    OALBuffer* GetSoundBuffer(uint16 sound, int16 slot,
                              uint16* frequency); // 0x338270
    void LoadRequest(ZIPFile* zip, int bank, int sound,
                     int slot);   // 0x3382CC
    void LoadSoundBank(uint16 bank, int16 slot); // 0x3383A8
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot); // 0x338454
    void LoadSound(uint16 bank, uint16 sound,
                   int16 slot);   // 0x33849C
    uint8 IsSoundLoaded(uint16 bank, uint16 sound,
                        int16 slot); // 0x33857C
    float GetSoundHeadroom(uint16 sound, int16 slot); // 0x3385E4
    uint8 GetSoundBankLoadingStatus(uint16 bank,
                                    int16 slot); // 0x338638
    int GetLoopOffset(uint16 sound, int16 slot); // 0x338680
    uint8 GetSoundLoadingStatus(uint16 bank, uint16 sound,
                                int16 slot); // 0x3386D8
    void UpdateVirtualChannels(tVirtualChannelSettings* settings,
                               int16* soundLengths,
                               int16* loopTimes); // 0x338740

    // vptr 0x00, CAEBankLoader base 0x08..0x2F (its tail
    // padding is reused by bankIsLoading, TERAMATI).
    bool bankIsLoading;                      // 0x29
    uint8 m_pad2A[0x6];                      // 0x2A
    OSArray<ZIPFile*> zipFiles;              // 0x30
    OSArray<LoadedBankData> bankSlots;       // 0x40
};
VALIDATE_SIZE(CAEMP3BankLoader::LoadedBankData, 0x20);
VALIDATE_OFFSET(CAEMP3BankLoader::LoadedBankData, sounds, 0x8);
VALIDATE_OFFSET(CAEMP3BankLoader::LoadedBankData, singleSound, 0x18);
VALIDATE_SIZE(CAEMP3BankLoader, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEMP3BankLoader, bankIsLoading, 0x29);
VALIDATE_OFFSET(CAEMP3BankLoader, zipFiles, 0x30);
VALIDATE_OFFSET(CAEMP3BankLoader, bankSlots, 0x40);
#pragma GCC diagnostic pop

// TU globals (AEMP3BankLoader.cpp:42..62), defined in the
// .cpp. Handles are void* in DWARF (OSWrapper).
extern OSArray<BankData> bankInfo;        // 0x8BE308
extern unsigned long long soundInfoFile;  // 0x8BE318
extern void* loaderThread;                // 0x8BE320
extern void* loaderSemaphore;             // 0x8BE328
extern bool killLoaderThread;             // 0x8BE330
extern OSArray<LoadTask*> loaderTasks;    // 0x8BE348
extern OSArray<LoadTask*> finishedTasks;  // 0x8BE358
extern void* loaderMutex;                 // 0x8BE368
extern void* trashMutex;                  // 0x8BE390
