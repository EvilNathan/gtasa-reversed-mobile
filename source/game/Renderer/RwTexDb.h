#pragma once

#include "../../core/Types.h"
#include "../Core/CdStreamOsw.h" // OSFileDataArea / OSFileAccessType /
                                // OSFileError (canonical, OSFile.h)

// RwTexDb free functions — original RWMBR/SDK/src/texdb/
// batexdb.cpp (declared in batexdb.h). All 7 ledger free
// functions of that TU (0x282E60..0x2831B8) are reimplemented
// in RwTexDb.cpp; the TextureListing/TextureDatabase members
// of the same TU already live in TextureListing.cpp /
// TextureDatabase.cpp / TextureDatabaseRuntime.cpp and are
// not redefined here. No struct is defined by these 7
// functions, so there is no layout/VALIDATE to pin (the only
// state is HashStringNoCase's static char buffer[128] at
// 0x89A978, size 0x80 TERAMATI via nm -S).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly/relocations) unless marked
// INFERENSI / BELUM TERBUKTI. Ledger addresses/sizes are for
// the locked target (libGTASA.so SHA-256 12527bfd...c6af11);
// the local samptest copy read for this batch hashes
// differently (ab39a4ce..., 1024 bytes smaller) but carries
// all 7 symbols at the ledger addresses with ledger sizes —
// coordinator to re-check against a pristine locked copy.
// Parameter names are INFERENSI (DWARF children not dumped);
// types/return types are TERAMATI from mangling + DWARF
// (HashMem/HashString/HashStringNoCase/HashFile return
// unsigned int; MakeUpper/RLEDecompress/FileWriteEndian
// return void).
//
// Quirks preserved (TERAMATI):
// - Hash is h = h*33 + byte over unsigned bytes, final
//   h + (h >> 5); HashString truncates strlen to uint32
//   before hashing (inlined HashMem, batexdb.cpp:51).
// - MakeUpper only maps 'a'..'z' (adds 0xE0); every other
//   byte, including >= 0x80, is left alone.
// - HashStringNoCase strcpy's into a static char[128]
//   (overflow past 127 chars, not thread-safe, buffer
//   persists between calls), upper-cases it in place
//   (inlined MakeUpper) and hashes it (inlined HashString).
// - HashFile ignores every OS_File* result: a failed open
//   still feeds the (uninitialised) handle to OS_FileSize,
//   a negative size sign-extends into malloc, the read
//   result is unchecked, and the file is closed before
//   hashing. Empty file hashes to 0.
// - RLEDecompress has no source bound and only tests
//   dst < dst+dstSize after each segment, so a segment/run
//   can overshoot dstSize; dstSize 0 is a no-op; a run
//   count of 0 still consumes segSize+2 source bytes and
//   writes nothing; marker > 0xFF never matches a segment
//   byte, so every segment is copied literally. The 5th
//   argument is named segCount in the existing callers
//   (TextureDatabase.cpp / TextureDatabaseRuntime.cpp,
//   same type/mangling) but is compared against the first
//   byte of each segment, i.e. it is the run marker value
//   stored in the file header.
// - FileWriteEndian byte-swaps per element only for
//   elementSize 2 or 4 (any other value, incl. 1 and 8,
//   writes nothing), one OS_FileWrite(..., 1) per byte,
//   most-significant byte first; size 0 writes nothing,
//   and a size that is not a multiple of elementSize
//   underflows the uint32 counter and keeps writing out
//   of bounds (kept by construction, not exercised).
//
// Integration conflicts (coordinator, outside this worker's
// 3 files): OS_FileClose/OS_FileRead/OS_FileWrite are
// declared void in TextureDatabase.cpp /
// TextureDatabaseRuntime.cpp and int32 in
// HUD/TelemetryFree.h / HUD/CloudSavesFree.h; DWARF says
// they return OSFileError (ANDFile.cpp), as declared here
// (return type does not affect mangling). Including
// CdStreamOsw.h together with TextureDatabaseRuntime.h
// also redefines the OSFile alias (pre-existing, noted in
// CdStreamOsw.h). tests/collision_stubs.cpp weak-stubs
// HashString/RLEDecompress; the strong definitions in
// RwTexDb.cpp win.

// OS platform externals used by this TU (TERAMATI PLT/GOT;
// return types OSFileError/int per DWARF ANDFile.cpp).
OSFileError OS_FileOpen(OSFileDataArea area, void** file,
                        const char* name,
                        OSFileAccessType access); // 0x31B7CC
int32 OS_FileSize(void* file);                    // 0x31C680
OSFileError OS_FileRead(void* file, void* data,
                        int32 size);              // 0x31C190
OSFileError OS_FileClose(void* file);             // 0x31C04C
OSFileError OS_FileWrite(void* file, const void* data,
                         int32 size);             // 0x31C548

// --- batexdb.cpp free API (addresses TERAMATI) -------------------
uint32 HashMem(const uint8* data, uint32 size);        // 0x282E60, batexdb.cpp:34
uint32 HashString(const char* str);                    // 0x282E88, batexdb.cpp:50
void MakeUpper(char* str);                             // 0x282ECC, batexdb.cpp:54
uint32 HashStringNoCase(const char* str);              // 0x282EFC, batexdb.cpp:64
uint32 HashFile(const char* filename);                 // 0x282F90, batexdb.cpp:73
void RLEDecompress(uint8* dst, uint32 dstSize,
                   const uint8* src, uint32 segSize,
                   uint32 marker);                     // 0x283030, batexdb.cpp:92
void FileWriteEndian(void* file, uint8* data,
                     uint32 size,
                     uint32 elementSize);              // 0x2830F8, batexdb.cpp:113
