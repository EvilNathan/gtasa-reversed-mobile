#pragma once

#include "../../core/Types.h"

#include <cstddef>

// CAEDataStream — original Audio/AEDataStream.cpp (class
// decl Audio/AEDataStream.h:12, size 0x38, no base, no
// virtuals). All 9 ledger symbols (7 unique addresses;
// C1/C2 ctor alias 0x4700C0, D1/D2 dtor alias 0x4700E8)
// are reimplemented in AEDataStream.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x4700C0..0x4702EC. Status:
// reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - AEStreamingChannel.h defines its own layout-identical
//   CAEDataStream placeholder (m_File as uint8[8], no
//   methods); this definition supersedes it. Never
//   include both headers in one TU. AEMP3Decoder.h /
//   AEWaveDecoder.h include AEStreamingChannel.h and bind
//   FillBuffer/Seek/GetCurrentPosition as free asm-label
//   functions (return spelled long; the original returns
//   are size_t/int/long per DWARF, same symbols).
// - DWARF also declares GetID, SetHeader, GetHeader,
//   SetStartOffset, SetSize, GetSize (AEDataStream.h:
//   28..55) but no out-of-line symbols exist in the
//   binary/ledger (presumably inline in the original
//   header); they are not declared here. BELUM TERBUKTI.

// CAEStreamTransformer (size 0x10, DWARF
// AEStreamTransformer.h:6). Not reversed yet; only
// TransformBuffer (called here on the global
// AEStreamTransformer object @ 0xBAAF88) is declared.
class CAEStreamTransformer {
public:
    void TransformBuffer(void* buffer, unsigned long size,
                         unsigned long position); // 0x487108

    uint8 key[16]; // 0x00
};
VALIDATE_SIZE(CAEStreamTransformer, 0x10);
VALIDATE_OFFSET(CAEStreamTransformer, key, 0x00);

extern CAEStreamTransformer AEStreamTransformer; // 0xBAAF88

struct tTrackHeader;

class CAEDataStream {
public:
    CAEDataStream(int ID, char* file, int start, int size,
                  bool encrypted); // 0x4700C0
    ~CAEDataStream();              // 0x4700E8

    std::size_t FillBuffer(void* buffer,
                           std::size_t size); // 0x47014C
    long GetCurrentPosition();                // 0x4701C4
    int Seek(long offset, int whence);        // 0x4701F0
    int Close();                              // 0x470128
    bool Initialise();                        // 0x470264

    tTrackHeader* m_pHeader; // 0x00
    void* m_File;            // 0x08 (OSFile = void*, DWARF)
    char* m_pFileName;       // 0x10
    bool m_bInitialised;     // 0x18
    uint8 m_pad19[0x3];      // 0x19
    uint32 m_cur;            // 0x1C
    uint32 m_start;          // 0x20
    uint32 m_size;           // 0x24
    int32 m_ID;              // 0x28
    bool m_bEncrypted;       // 0x2C
    uint8 m_pad2D[0x3];      // 0x2D
    long m_cRefs;            // 0x30
};
VALIDATE_SIZE(CAEDataStream, 0x38);
VALIDATE_OFFSET(CAEDataStream, m_pHeader, 0x00);
VALIDATE_OFFSET(CAEDataStream, m_File, 0x08);
VALIDATE_OFFSET(CAEDataStream, m_pFileName, 0x10);
VALIDATE_OFFSET(CAEDataStream, m_bInitialised, 0x18);
VALIDATE_OFFSET(CAEDataStream, m_cur, 0x1C);
VALIDATE_OFFSET(CAEDataStream, m_start, 0x20);
VALIDATE_OFFSET(CAEDataStream, m_size, 0x24);
VALIDATE_OFFSET(CAEDataStream, m_ID, 0x28);
VALIDATE_OFFSET(CAEDataStream, m_bEncrypted, 0x2C);
VALIDATE_OFFSET(CAEDataStream, m_cRefs, 0x30);
