#pragma once

#include "RwMatrix.h" // canonical RwMatrixTag (0x40) / RwV3d (0x0C)
                      // layouts, RwBool, RwMatrixOrthoNormalize /
                      // RwMatrixCreate declarations, reused as-is

// RwBinMatrix — original RWMBR/SDK/src/plcore/babinmtx.cpp
// (babinmtx.h). All 4 ledger symbols of that TU
// (0x27CDC8..0x27D1F8) reimplemented in RwBinMatrix.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly/nm of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI): RwMatrixTag from Maths/Quaternion.h via
// RwMatrix.h (right 0x00, flags 0x0C, up 0x10, at 0x20, pos
// 0x30, pads 0x1C/0x2C/0x3C, size 0x40); rwStreamMatrix below
// (babinmtx.h:34, size 0x34, DWARF; RwMatrixChunkInfo is its
// typedef alias, babinmtx.h:31, and is RwMatrixChunkInfoRead's
// DWARF return type). RwStream / RwError stay incomplete here
// (canonical RwError in RwTexture.h, which is not included).
//
// Stream format (TERAMATI): RwMatrixStreamWrite emits an outer
// chunk type 0x0D of size 0x40, then a type-1 struct chunk of
// 0x34 bytes holding one rwStreamMatrix; both headers carry
// version 0x36003 / build 0xFFFF. The streamed type word is
// flags & 3 of the (possibly ortho-normalized) copy. Readers
// look for the type-1 chunk only. RwMatrixStreamGetSize returns
// 0x40 unconditionally (the inner chunk total, not the outer
// 0x4C — quirk, and the matrix pointer is ignored).
//
// Quirks preserved (TERAMATI): Write ortho-normalizes a stack
// copy iff both low flag bits are set ((~flags & 3) == 0), with
// the copy's flags word preset to 0 first; any failed header or
// payload write reports RwError{0, _rwerror(0x8000001C)} and
// returns nullptr. ChunkInfoRead passes no version pointer (no
// version check), zeroes the output before reading, stores
// *size = chunkLength + 0xC only after a full 0x34 read, then
// RwStreamSkip(chunkLength - 0x34) with the result ignored (a
// shorter chunk underflows the skip count); failures report
// RwError{0, _rwerror(0x8000001A)}. StreamRead accepts the
// chunk version v iff ((v - 0x34000) >> 2) <= 0x800 unsigned,
// else RwError{0, _rwerror(0x80000004)}; it reads chunkLength
// bytes into the zeroed 0x34 stack record (a longer chunk
// overruns it in the original; a shorter one leaves the tail
// zero), requires the read count to equal chunkLength exactly,
// creates the matrix via RwMatrixCreate when passed nullptr
// (nullptr back, no error set here, when creation fails),
// copies only the four vectors plus flags = type & 3 (pad words
// untouched), and ortho-normalizes in place iff type & 3 == 3,
// ignoring that call's result.
//
// BELUM TERBUKTI: rwStreamMatrix member spellings (DWARF emits
// no members for it; layout TERAMATI from disassembly, names
// INFERENSI) and the third parameter's source name (an int*
// receiving chunkLength + 0xC, TERAMATI behaviour).

struct RwStream; // incomplete here (bastream.h)

// Per-matrix stream record (babinmtx.h:34, size 0x34; layout
// TERAMATI, member names INFERENSI). type holds flags & 3.
struct rwStreamMatrix {
    RwV3d right; // 0x00
    RwV3d up;    // 0x0C
    RwV3d at;    // 0x18
    RwV3d pos;   // 0x24
    int32 type;  // 0x30 (flags & 3)
};
VALIDATE_SIZE(rwStreamMatrix, 0x34);
VALIDATE_OFFSET(rwStreamMatrix, up, 0xC);
VALIDATE_OFFSET(rwStreamMatrix, at, 0x18);
VALIDATE_OFFSET(rwStreamMatrix, pos, 0x24);
VALIDATE_OFFSET(rwStreamMatrix, type, 0x30);

using RwMatrixChunkInfo = rwStreamMatrix; // babinmtx.h:31

// --- babinmtx.cpp ----------------------------------------------------
// Always 0x40, matrix ignored. // 0x27CDC8
uint32 RwMatrixStreamGetSize(const RwMatrixTag* matrix);
// Type-0x0D + type-1 chunks as described above; matrix on
// success, nullptr + error 0x8000001C on any failed write.
const RwMatrixTag* RwMatrixStreamWrite(const RwMatrixTag* matrix,
                                       RwStream* stream); // 0x27CDD0
// Finds the type-1 chunk, reads one record, skips the rest of
// the chunk, *size = chunkLength + 0xC; nullptr + error
// 0x8000001A on failure.
RwMatrixChunkInfo* RwMatrixChunkInfoRead(RwStream* stream,
                                         rwStreamMatrix* matrix,
                                         int32* size); // 0x27CF74
// Reads the type-1 chunk into matrix (created when nullptr);
// nullptr on failure (errors above).
RwMatrixTag* RwMatrixStreamRead(RwStream* stream,
                                RwMatrixTag* matrix); // 0x27D060
