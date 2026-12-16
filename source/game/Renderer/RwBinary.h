#pragma once

#include "../../core/Types.h"
#include "RwTexture.h" // RwError / RwBool (canonical, batextur.cpp)

// RwBinary free functions — original in
// RWMBR/SDK/src/plcore/babinary.cpp. All 16 ledger symbols of
// that TU (0x27C8D0..0x27CDC8) are reimplemented in
// RwBinary.cpp from the arm64 disassembly of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// RwError/RwBool are reused from RwTexture.h; no struct is
// redefined here. RwStream stays incomplete (bastream.h).
//
// Integration conflicts (do not edit those files from here):
// - AnimManager.h declares RwStreamReadInt32 returning bool;
//   DWARF/disassembly say RwStream* (same mangling, dedupe).
// - Streaming.cpp declares RwStreamReadChunkHeaderInfo
//   returning void* via asm alias; DWARF says RwStream*.
// - Several .cpp files locally redeclare the functions below
//   (RwBinTex/RwBinWorld/RtAnim/RpHAnim/...); identical
//   signatures, dedupe at integration.
// - tests/collision_stubs.cpp may weak-stub functions here;
//   the strong definitions in RwBinary.cpp win.

struct RwStream; // incomplete here (bastream.h)

// RwChunkHeaderInfo (plcore/babinary.h:54, size 0x14, DWARF).
struct RwChunkHeaderInfo {
    uint32 type;     // 0x00
    uint32 length;   // 0x04
    uint32 version;  // 0x08
    uint32 buildNum; // 0x0C
    RwBool isComplex; // 0x10
};
VALIDATE_SIZE(RwChunkHeaderInfo, 0x14);
VALIDATE_OFFSET(RwChunkHeaderInfo, length, 0x4);
VALIDATE_OFFSET(RwChunkHeaderInfo, version, 0x8);
VALIDATE_OFFSET(RwChunkHeaderInfo, buildNum, 0xC);
VALIDATE_OFFSET(RwChunkHeaderInfo, isComplex, 0x10);

// ---- babinary.cpp API (addresses TERAMATI) -----------------------
// Reads the 12-byte chunk header. Any non-null out-pointer is
// filled (type/length raw; version/buildNum decoded from the
// library ID, or version = raw << 8 and buildNum = 0 for the
// pre-library-ID format). Short read: RwError{1,
// _rwerror(0x8000001A)} and 0, out-pointers untouched.
RwBool _rwStreamReadChunkHeader(RwStream* stream, uint32* type,
                                uint32* length, uint32* version,
                                uint32* buildNum); // 0x27C8D0
// All six RwMem* conversions are a bare `ret` on this
// little-endian build: mem returned unchanged, size ignored
// (nullptr is fine). TERAMATI.
void* RwMemNative32(void* mem, uint32 size);       // 0x27C9A8
void* RwMemLittleEndian32(void* mem, uint32 size); // 0x27C9F0
void* RwMemLittleEndian16(void* mem, uint32 size); // 0x27CB24
void* RwMemNative16(void* mem, uint32 size);       // 0x27CB28
void* RwMemRealToFloat32(void* mem, uint32 size);  // 0x27CB2C
void* RwMemFloat32ToReal(void* mem, uint32 size);  // 0x27CB30
// Writes {type, size, libraryID(version, buildNum)} (12 bytes);
// returns RwStreamWrite's result verbatim.
RwStream* _rwStreamWriteVersionedChunkHeader(
    RwStream* stream, int32 type, int32 size, uint32 version,
    uint32 buildNum); // 0x27C9AC
// Scans headers for `type`, skipping payloads of other chunks.
// Quirks (TERAMATI): a chunk whose type is > 0x14, != 0x2B and
// != the wanted type aborts the scan with 0 (no skip, no
// error); a failed skip also returns 0 silently; short header
// read reports RwError{1, _rwerror(0x8000001A)}; a found chunk
// with (version >> 14) <= 0xC reports RwError{0,
// _rwerror(0x80000004)} and 0. On success *length/*version are
// filled when non-null, version capped at 0x36003.
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length,
                         uint32* version); // 0x27C9F4
// Writes `length` bytes in <= 0x100-byte pieces through a stack
// copy (no conversion on this build). Length 0 writes nothing
// and returns the stream; a failed piece returns nullptr.
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals,
                            uint32 length); // 0x27CB34
// Both ignore RwStreamWrite's result and always return the
// stream, even when the write failed (quirk, TERAMATI).
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 length); // 0x27CBE4
RwStream* RwStreamWriteInt16(RwStream* stream, const int16* ints,
                             uint32 length); // 0x27CC08
// All three return the stream when RwStreamRead returned any
// non-zero count (short reads pass — quirk); a zero read
// reports RwError{0, _rwerror(0x8000001A)} and returns nullptr.
RwStream* RwStreamReadInt16(RwStream* stream, int16* ints,
                            uint32 length); // 0x27CC2C
RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 length); // 0x27CC74
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 length); // 0x27CCBC
// Fills *info from the next header (isComplex from a fixed
// table for types 5..0x1A, 0 otherwise) and returns the
// stream. Short read: RwError{1, _rwerror(0x8000001A)},
// nullptr, *info untouched.
RwStream* RwStreamReadChunkHeaderInfo(
    RwStream* stream, RwChunkHeaderInfo* info); // 0x27CD04
