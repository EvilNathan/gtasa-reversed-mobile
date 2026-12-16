#pragma once

#include "../../core/Types.h"

// CAEBankLoader — original Audio/AEBankLoader.cpp
// (class decl Audio/AEBankLoader.h:108, size 0x28,
// non-virtual). All 9 ledger symbols (7 unique addresses;
// C1/C2 ctor alias 0x337290, D1/D2 dtor alias 0x337298)
// are reimplemented in AEBankLoader.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x337290..0x337648. Status:
// reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflict (do not edit that file from here;
// dedupe when integrating): Audio/AEMP3BankLoader.h
// carries its own copies of tSound/tBankSlot/tBankLookup/
// tSfxPackFile/CAEBankLoader (layout agrees, TERAMATI)
// because this header did not exist yet. This header is
// the canonical one; AEMP3BankLoader.h should include it
// and drop its copies. Do not include both headers
// together until then.
//
// DWARF Bool8/Int16/UInt16 etc. are spelled uint8/int16/
// uint16 here (same ABI and mangling). Member access
// levels are kept public (DWARF: protected); layout
// unaffected.

// tSound (DWARF Audio/AEBankLoader.h:32, size 0xC).
struct tSound {
    int32 BankOffset;      // 0x00
    int32 LoopStartOffset; // 0x04
    uint16 Frequency;      // 0x08
    int16 Headroom;        // 0x0A
};
VALIDATE_SIZE(tSound, 0xC);
VALIDATE_OFFSET(tSound, BankOffset, 0x0);
VALIDATE_OFFSET(tSound, LoopStartOffset, 0x4);
VALIDATE_OFFSET(tSound, Frequency, 0x8);
VALIDATE_OFFSET(tSound, Headroom, 0xA);

// tBankSlot (DWARF Audio/AEBankLoader.h:49, size 0x12D4;
// element size also TERAMATI in LoadBankSlotFile).
struct tBankSlot {
    uint32 SRAMAddress; // 0x00
    uint32 NumBytes;    // 0x04
    int32 LoadSemaID;   // 0x08
    int32 PlaySemaID;   // 0x0C
    int16 Bank;         // 0x10
    int16 NumSounds;    // 0x12
    tSound Sounds[400]; // 0x14
};
VALIDATE_SIZE(tBankSlot, 0x12D4);
VALIDATE_OFFSET(tBankSlot, SRAMAddress, 0x0);
VALIDATE_OFFSET(tBankSlot, NumBytes, 0x4);
VALIDATE_OFFSET(tBankSlot, LoadSemaID, 0x8);
VALIDATE_OFFSET(tBankSlot, PlaySemaID, 0xC);
VALIDATE_OFFSET(tBankSlot, Bank, 0x10);
VALIDATE_OFFSET(tBankSlot, NumSounds, 0x12);
VALIDATE_OFFSET(tBankSlot, Sounds, 0x14);

// tBankLookup (DWARF Audio/AEBankLoader.h:72, size 0xC;
// element size also TERAMATI in LoadBankLookupFile and
// GetBankLookup).
struct tBankLookup {
    uint8 PackFile;     // 0x00
    uint8 m_pad01[0x3]; // 0x01
    uint32 FileOffset;  // 0x04
    uint32 NumBytes;    // 0x08
};
VALIDATE_SIZE(tBankLookup, 0xC);
VALIDATE_OFFSET(tBankLookup, PackFile, 0x0);
VALIDATE_OFFSET(tBankLookup, FileOffset, 0x4);
VALIDATE_OFFSET(tBankLookup, NumBytes, 0x8);

// tSfxPackFile (DWARF Audio/AEBankLoader.h:86, size 0x34;
// element size also TERAMATI in LoadSFXPakLookupFile).
struct tSfxPackFile {
    char BaseFilename[9];   // 0x00
    uint8 m_pad09[0x3];     // 0x09
    uint32 FileCopyLSNs[10]; // 0x0C
};
VALIDATE_SIZE(tSfxPackFile, 0x34);
VALIDATE_OFFSET(tSfxPackFile, BaseFilename, 0x0);
VALIDATE_OFFSET(tSfxPackFile, FileCopyLSNs, 0xC);

class CAEBankLoader {
public:
    CAEBankLoader();  // 0x337290 (C1/C2 alias)
    ~CAEBankLoader(); // 0x337298 (D1/D2 alias)
    uint8 Initialise();           // 0x3372DC
    uint8 LoadBankSlotFile();     // 0x337334
    uint8 LoadBankLookupFile();   // 0x337440
    uint8 LoadSFXPakLookupFile(); // 0x337528
    tBankLookup* GetBankLookup(uint16 bank); // 0x337610

    tBankSlot* m_pBankSlotData;        // 0x00
    tBankLookup* m_pBankLookupData;    // 0x08
    tSfxPackFile* m_pSfxPakLookupData; // 0x10
    int16 m_nBankSlotCount;            // 0x18
    int16 m_nBankCount;                // 0x1A
    int16 m_nSfxPakCount;              // 0x1C
    int16 m_lastBankSlotLoaded;        // 0x1E
    uint8 m_bInitialised;              // 0x20
    // 0x21..0x27 tail padding, reused by the derived class
    // (CAEMP3BankLoader::bankIsLoading at 0x29 absolute).
};
VALIDATE_SIZE(CAEBankLoader, 0x28);
VALIDATE_OFFSET(CAEBankLoader, m_pBankSlotData, 0x0);
VALIDATE_OFFSET(CAEBankLoader, m_pBankLookupData, 0x8);
VALIDATE_OFFSET(CAEBankLoader, m_pSfxPakLookupData, 0x10);
VALIDATE_OFFSET(CAEBankLoader, m_nBankSlotCount, 0x18);
VALIDATE_OFFSET(CAEBankLoader, m_nBankCount, 0x1A);
VALIDATE_OFFSET(CAEBankLoader, m_nSfxPakCount, 0x1C);
VALIDATE_OFFSET(CAEBankLoader, m_lastBankSlotLoaded, 0x1E);
VALIDATE_OFFSET(CAEBankLoader, m_bInitialised, 0x20);
