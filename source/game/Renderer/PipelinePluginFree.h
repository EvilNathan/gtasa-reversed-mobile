#pragma once

#include "../../core/Types.h"
#include "RwClump.h" // canonical RpAtomic / RwBool / RwStream (fwd) /
                     // RwPluginObject* + RwPluginDataChunk* callback
                     // aliases and RpAtomicRegisterPlugin(Stream)
                     // declarations (baclump.cpp)

// PipelinePlugin free functions — original in
// RwStuff/PipelinePlugin.cpp. All 8 ledger symbols of that TU
// (0x574230..0x5743A4) are reimplemented in
// PipelinePluginFree.cpp from the arm64 disassembly/DWARF of
// the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (disassembly/DWARF/symbols of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The plugin data is a single uint32 pipeline ID appended to
// every RpAtomic (TERAMATI: RegisterPlugin size 4, every access
// is a 32-bit load/store at object + gPluginOffset). Its field
// name is INFERENSI; only the size/offset behaviour is
// observed. The slot offset returned by RpAtomicRegisterPlugin
// is kept in the file-static gPluginOffset (RwInt32, DWARF
// PipelinePlugin.cpp:22, 0x88BDB8, .data initialised to -1 —
// unlike NodeNamePlugin's .bss 0). Plugin ID 0x0253F2F3
// (TERAMATI immediate in Attach).
//
// Integration conflicts (do not edit those files from here):
// - Core/MainFree.h already declares PipelinePluginAttach with
//   the identical signature; dedupe.
// - Renderer/CarFXRenderer.cpp and CustomBuildingRenderer.cpp
//   declare GetPipelineID as returning int32, and
//   CustomBuildingPipeline.cpp / CustomBuildingDNPipeline.cpp /
//   CustomCarEnvMapPipeline.cpp declare SetPipelineID as
//   returning void (same manglings _Z13GetPipelineIDP8RpAtomic /
//   _Z13SetPipelineIDP8RpAtomicj, cannot be declared next to the
//   DWARF forms below: const uint32 / uint32; the top-level
//   const on GetPipelineID is dropped here, see its decl).
// - tests/collision_stubs.cpp weak-stubs PipelinePluginAttach,
//   GetPipelineID and SetPipelineID; the strong definitions
//   here win.

// Plugin payload appended to RpAtomic (size TERAMATI, see above).
struct PipelinePluginData {
    uint32 pipelineID; // 0x00 (name INFERENSI)
};
VALIDATE_SIZE(PipelinePluginData, 0x4);
VALIDATE_OFFSET(PipelinePluginData, pipelineID, 0x0);

// ---- PipelinePlugin.cpp API (addresses TERAMATI) ----------------
// Registers the 4-byte plugin (ID 0x0253F2F3) on RpAtomic with
// a null destructor, stores the returned offset in
// gPluginOffset, and — only when that offset is not -1 —
// registers the stream callbacks. A negative stream-
// registration result resets gPluginOffset to -1 and returns
// 0; a zero result counts as success (sign-bit test, quirk).
// Otherwise returns gPluginOffset != -1 (reloaded).
RwBool PipelinePluginAttach(); // 0x574230 (DWARF line 96)
// *(uint32*)(atomic + gPluginOffset); no offset guard, so
// before Attach (offset -1) it reads one byte before the
// atomic (quirk, TERAMATI).
// DWARF return type is const uint32; top-level const dropped
// (ignored-qualifier, no ABI/codegen effect).
uint32 GetPipelineID(RpAtomic* atomic); // 0x574380 (line 120)
// Stores id at atomic + gPluginOffset (no guard, same quirk)
// and returns id itself (DWARF uint32, not void).
uint32 SetPipelineID(RpAtomic* atomic, uint32 id); // 0x574390 (line 132)

// ---- file-static plugin callbacks (internal linkage in the
// original, _ZL... symbols; defined in PipelinePluginFree.cpp,
// exercised in tests through the registered pointers) ----------
// PipelineConstructor 0x5742C8 (line 28): zeroes the ID slot
// when gPluginOffset >= 1, else leaves the object untouched;
// returns the object either way. The offset/size parameters
// are ignored; the global is used instead (TERAMATI).
// PipelineCopy 0x5742E0 (line 42): copies the uint32 slot with
// NO offset guard (before Attach it copies at object-1,
// quirk); returns dst.
// PipelineStreamRead 0x5742F4 (line 52): RwStreamRead(stream,
// object + gPluginOffset, length), no guard; read result
// ignored, stream returned.
// PipelineStreamWrite 0x57432C (line 64): RwStreamWrite(stream,
// object + gPluginOffset, length), no guard; write result
// ignored, stream returned.
// PipelineStreamGetSize 0x574364 (line 79): 0 when the stored
// ID is 0, else 4 — so a zero ID is not streamed at all. No
// offset guard.
