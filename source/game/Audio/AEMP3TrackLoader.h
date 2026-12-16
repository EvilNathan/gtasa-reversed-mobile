#pragma once

#include "../../core/Types.h"
#include "AEDataStream.h"     // CAEDataStream, tTrackHeader fwd
#include "AEMP3BankLoader.h" // ZIPFile, OSArray<T>, CFileMgr

// CAEMP3TrackLoader — original Audio/AEMP3TrackLoader.cpp
// (class decl Audio/AEMP3TrackLoader.h:71, size 0x38,
// non-virtual destructor). All 9 ledger symbols (7 unique
// addresses; C1/C2 ctor alias 0x3395EC, D1/D2 dtor alias
// 0x3395F8, plus SwapEndianness<tTrackLookup> 0x3395E8)
// are reimplemented in AEMP3TrackLoader.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x3395E8..0x339C5C. Status:
// reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEAudioHardware.h and Audio/AEStreamThread.h
//   define opaque CAEMP3TrackLoader (size 0x38, agrees);
//   the layout-true definition below supersedes them. Do
//   not include those headers together with this one.
//   AEAudioHardware.h also defines tBeatInfoBeat with the
//   same Time/Type fields, AudioEngine.h a pad-only one;
//   the field-true definition below supersedes both.
// - AEMP3BankLoader.h (included) defines ZIPFile as an
//   opaque class with only a non-virtual destructor, but
//   DWARF ZIPFile (LIBZipFile.h:10, size 0x128) has a
//   virtual Find at vtable slot 0 and entries at +0x08;
//   GetDataStream uses that layout through a local cast
//   in the .cpp until ZIPFile gets a layout-true header.
// - Core/PathFind.h and Animation/AnimManager.h also
//   declare/define the SwapEndianness<T> template.
//
// Member access is kept public; layout unaffected
// (methods are public in DWARF, members presumably
// private, INFERENSI).

// tStreamPackFile (DWARF AEMP3TrackLoader.h:30, size 0x10).
// FileLSN is not read by this TU (TERAMATI).
struct tStreamPackFile {
    char BaseFilename[9]; // 0x00
    uint8 m_pad09[0x3];   // 0x09
    uint32 FileLSN;       // 0x0C
};
VALIDATE_SIZE(tStreamPackFile, 0x10);
VALIDATE_OFFSET(tStreamPackFile, FileLSN, 0xC);

// tTrackLookup (DWARF AEMP3TrackLoader.h:36, size 0xC).
// NumBytes is not read by this TU (TERAMATI); the stream
// size comes from the ZIP entry instead.
struct tTrackLookup {
    uint8 PackFile;    // 0x00
    uint8 m_pad01[0x3]; // 0x01
    uint32 FileOffset; // 0x04
    uint32 NumBytes;   // 0x08
};
VALIDATE_SIZE(tTrackLookup, 0xC);
VALIDATE_OFFSET(tTrackLookup, FileOffset, 0x4);
VALIDATE_OFFSET(tTrackLookup, NumBytes, 0x8);

// tStream (DWARF AEMP3TrackLoader.h:43, size 0x8).
struct tStream {
    uint32 NumBytes;   // 0x00
    uint16 Frequency;  // 0x04
    int16 Headroom;    // 0x06
};
VALIDATE_SIZE(tStream, 0x8);
VALIDATE_OFFSET(tStream, Frequency, 0x4);
VALIDATE_OFFSET(tStream, Headroom, 0x6);

// tBeatInfoBeat (DWARF IOPAudioRPC.h:78, size 0x8).
struct tBeatInfoBeat {
    int32 Time; // 0x00
    int32 Type; // 0x04
};
VALIDATE_SIZE(tBeatInfoBeat, 0x8);
VALIDATE_OFFSET(tBeatInfoBeat, Type, 0x4);

// tTrackHeader (DWARF AEMP3TrackLoader.h:57, size 0x1F84).
// One per track in TRKHEAD.DAT, read by GetDataStream.
struct tTrackHeader {
    tBeatInfoBeat BeatInfoList[1000]; // 0x0000
    tStream Streams[8];               // 0x1F40
    int16 NumStreams;                 // 0x1F80
    uint8 m_pad1F82[0x2];             // 0x1F82
};
VALIDATE_SIZE(tTrackHeader, 0x1F84);
VALIDATE_OFFSET(tTrackHeader, Streams, 0x1F40);
VALIDATE_OFFSET(tTrackHeader, NumStreams, 0x1F80);

// Empty on little-endian (0x3395E8 is a plain ret);
// explicit instantiation in the .cpp.
template <typename T>
void SwapEndianness(T* p);

class CAEMP3TrackLoader {
public:
    CAEMP3TrackLoader();  // 0x3395EC (C1/C2 alias)
    ~CAEMP3TrackLoader(); // 0x3395F8 (D1/D2 alias)

    CAEDataStream* GetDataStream(uint32 trackID); // 0x33990C
    bool Initialise();                            // 0x339650
    bool LoadTrackLookupTable();                  // 0x339874
    bool LoadStreamPackTable();                   // 0x339710

    bool m_bInitialised;                  // 0x00
    uint8 m_pad01[0x3];                   // 0x01
    uint32 m_numTracks;                   // 0x04
    uint32 m_numPacks;                    // 0x08
    uint8 m_pad0C[0x4];                   // 0x0C
    tTrackLookup* m_pTrackLookupTable;    // 0x10
    tStreamPackFile* m_pStreamPackTable;  // 0x18
    unsigned long long headerFile;        // 0x20 (u_native)
    OSArray<ZIPFile*> zipFiles;           // 0x28
};
VALIDATE_SIZE(CAEMP3TrackLoader, 0x38);
VALIDATE_OFFSET(CAEMP3TrackLoader, m_bInitialised, 0x00);
VALIDATE_OFFSET(CAEMP3TrackLoader, m_numTracks, 0x04);
VALIDATE_OFFSET(CAEMP3TrackLoader, m_numPacks, 0x08);
VALIDATE_OFFSET(CAEMP3TrackLoader, m_pTrackLookupTable, 0x10);
VALIDATE_OFFSET(CAEMP3TrackLoader, m_pStreamPackTable, 0x18);
VALIDATE_OFFSET(CAEMP3TrackLoader, headerFile, 0x20);
VALIDATE_OFFSET(CAEMP3TrackLoader, zipFiles, 0x28);
