#pragma once

#include "RwTkReg.h"  // RwPluginRegistry / RwPluginRegEntry /
                      // chunk callback typedefs (canonical,
                      // batkreg.cpp)
#include "RwBinary.h" // RwStreamFindChunk /
                      // _rwStreamReadChunkHeader /
                      // _rwStreamWriteVersionedChunkHeader /
                      // RwError (canonical, babinary.cpp)

// RwTkBin — original RWMBR/SDK/src/plcore/batkbin.cpp.
// All 8 ledger symbols of that TU (0x280ED8..0x281360) are
// reimplemented in RwTkBin.cpp from the arm64 disassembly +
// DWARF of the locked target (libGTASA.so; ledger addresses
// and DWARF decl lines 64/110/157/199/312/351/407/477
// TERAMATI). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test). Claims
// are TERAMATI (DWARF/disassembly/nm/relocations) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layouts reused, not duplicated: RwPluginRegistry (0x20)
// and RwPluginRegEntry (0x70; readCB +0x10, writeCB +0x18,
// getSizeCB +0x20, alwaysCB +0x28, rightsCB +0x30,
// nextRegEntry +0x58) from RwTkReg.h, RwError (0x08) from
// RwTexture.h via RwBinary.h. RwStream stays incomplete;
// RwStreamSkip (bastream.cpp, RwStreamFree.h) is declared
// in the .cpp only, because RwStreamFree.h cannot be
// included next to RwTkReg.h (RwRGBA/RwLLLink/RwRaster/
// RwError redefinitions via RwWorldObj.h — dedupe at
// integration).
//
// TU global (TERAMATI via nm/DWARF/relocation): ChunkError
// (0x89A918, plain symbol, int, batkbin.cpp:196), defined
// in RwTkBin.cpp. ReadDataChunks sets it to 1 when the
// extension chunk (type 3) is not found; nothing in this
// TU ever clears it (quirk).
//
// Quirks preserved (TERAMATI, details in RwTkBin.cpp):
// - The three Add* functions only attach callbacks to an
//   EXISTING entry (first pluginID match wins), overwrite
//   unconditionally (nullptr included), and return the
//   entry offset, or -1 when no entry matches. DWARF return
//   type is RwInt32, not RwBool.
// - ReadDataChunks rejects versions outside
//   ((version - 0x34000) >> 2) <= 0x800 (unsigned) with
//   RwError{0, _rwerror(0x80000004)}; a missing type-3
//   chunk sets ChunkError = 1 instead of an RwError. The
//   remaining-length counter is uint32 and only stops at
//   exactly 0, so an overshooting chunk length wraps and
//   the loop keeps reading. Unknown pluginIDs and entries
//   without a readCB are skipped via RwStreamSkip. The
//   alwaysCB pass runs only after the whole chunk list was
//   consumed (also for a zero-length extension chunk), in
//   entry order; any failure returns nullptr and later
//   alwaysCBs do not run.
// - InvokeRights returns nullptr for unknown pluginID, a
//   missing rightsCB, or a rightsCB returning 0; otherwise
//   the registry. DWARF return type is
//   const RwPluginRegistry*, not void.
// - GetSize sums getSizeCB results >= 1 plus 12 bytes of
//   chunk header each; results < 1 (incl. negative) and
//   entries without getSizeCB contribute nothing.
// - WriteDataChunks calls getSizeCB twice per written
//   entry (once for the outer type-3 header size, once
//   before writing); the outer size uses the first result,
//   the inner header the second, so a changing getSizeCB
//   desyncs them (quirk). Entries with getSizeCB but no
//   writeCB still count toward the outer size but write
//   nothing. Headers use version 0x36003, buildNum 0xFFFF.
// - SkipDataChunks never touches ChunkError, even when the
//   type-3 chunk is missing (unlike ReadDataChunks); the
//   registry is only returned, never inspected. Same
//   uint32 remaining-length wrap as ReadDataChunks.
//
// Integration conflicts (do not edit those files from here):
// - RwClump.cpp declares the Add* functions returning
//   RwBool and InvokeRights returning void; RwGeometry.cpp
//   / RwBinTex.cpp declare Add* returning RwBool (same
//   mangling; DWARF says RwInt32 / const RwPluginRegistry*
//   — replace with an include of this header). RwWorld.cpp
//   already spells Add* as int32. GetSize/Read/Write/Skip
//   declarations elsewhere match this header.
// - tests/collision_stubs.cpp may weak-stub functions here;
//   the strong definitions in RwTkBin.cpp win.
//
// BELUM TERBUKTI: who reads/clears ChunkError outside this
// TU, and the exact RW version range the 0x34000/0x800
// check was meant to accept beyond the formula above.

// Plain (unmangled) symbol in the target (TERAMATI via nm).
extern "C" int ChunkError; // 0x89A918

// ---- batkbin.cpp API (addresses TERAMATI) --------------------
// Attach stream callbacks to the entry with pluginID;
// returns its offset, or -1 if there is no such entry.
int32 _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB); // 0x280ED8
int32 _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB);   // 0x280F14
int32 _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkRightsCallBack rightsCB);   // 0x280F4C
// Reads the type-3 extension chunk and dispatches each
// sub-chunk to the matching entry's readCB (skipping the
// rest), then runs every alwaysCB. Registry on success,
// nullptr on any failure.
const RwPluginRegistry* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    void* object);                               // 0x280F84
// Calls the entry's rightsCB(object, offset, size,
// extraData); registry iff it exists and returns non-zero.
const RwPluginRegistry* _rwPluginRegistryInvokeRights(
    const RwPluginRegistry* registry, uint32 pluginID,
    void* object, uint32 extraData);             // 0x2810F8
// Total extension-chunk payload size (sum of getSizeCB
// results >= 1, +12 header bytes each).
int32 _rwPluginRegistryGetSize(
    const RwPluginRegistry* registry,
    const void* object);                         // 0x28115C
// Writes the type-3 header plus one sub-chunk per entry
// with getSizeCB+writeCB and size >= 1. Registry on
// success, nullptr on any failure.
const RwPluginRegistry* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object);                         // 0x2811BC
// Skips the whole type-3 extension chunk sub-chunk by
// sub-chunk. Registry on success, nullptr on failure.
const RwPluginRegistry* _rwPluginRegistrySkipDataChunks(
    const RwPluginRegistry* registry,
    RwStream* stream);                           // 0x2812C8
