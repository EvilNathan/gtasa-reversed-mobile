#pragma once

#include "RwClump.h" // canonical rwFrameList (babinfrm.h) / RwFrame /
                     // RwObject / RwV3d layouts and the
                     // RwPluginDataChunk*CallBack aliases, reused
                     // as-is; RwStream / RwPluginRegistry / RwError /
                     // RwMatrixTag stay forward-declared there

// RwBinFrame — original RWMBR/SDK/src/babinfrm.cpp (babinfrm.h).
// All 9 ledger symbols of that TU (0x26B888..0x26BF94)
// reimplemented in RwBinFrame.cpp from the arm64 disassembly of
// the locked target (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device (verified only by Farhan
// after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI): rwFrameList (babinfrm.h:31, size 0x10,
// DWARF) is reused from RwClump.h; RwFrame (baframe.h, size
// 0xC8) is opaque padding in ClothesBuilder.h, so the fields
// this TU touches are reached by byte offset in RwBinFrame.cpp
// (same pattern as RwFrame.cpp): object.parent 0x08,
// modelling 0x20 (RwMatrixTag; right/up/at/pos RwV3d at
// +0x00/+0x10/+0x20/+0x30, flags word +0x0C), child 0xB0,
// next 0xB8. Do not include RwTexture.h next to this header: it
// redefines RwRaster/RwTexture/RwRGBA/RwLLLink (dedupe at
// integration), which is also why RwPluginRegistry/RwError stay
// incomplete here.
//
// Module state (TERAMATI): frameTKList is a global (unmangled
// symbol, 0x85A628, .data; RwPluginRegistry size 0x20,
// sizeOfStruct = origSizeOfStruct = 0xC8 per RwFrame.h) owned
// by baframe.cpp. Engine function pointers (TERAMATI offsets,
// INFERENSI names): RwEngineInstance +0x248 malloc, +0x250 free.
//
// Stream format (TERAMATI): outer chunk type 0x0E, then a type-1
// struct chunk of (numFrames * 0x38) | 4 bytes holding the
// numFrames word followed by one 0x38 rwFrameChunkInfo per
// frame, then one plugin data chunk set per frame. Chunk
// headers carry version 0x36003 / build 0xFFFF; the reader
// accepts the struct chunk version v iff ((v - 0x34000) >> 2)
// <= 0x800 unsigned, else _rwerror(0x80000004). Stream size is
// ((numFrames * 0x38) | 4) + 0xC + sum over frames of
// (plugin size + 0xC).
//
// Quirks preserved (TERAMATI): the breadth-first walk emits a
// frame, recurses into its next sibling, then descends to its
// child (order root, siblings..., then children); Deinitialize
// frees only when numFrames != 0 and never clears numFrames (a
// second call frees nullptr); StreamWrite fails whole when a
// parent frame is not in the list; StreamRead stores numFrames
// and frames before the malloc check, ignores the streamed
// matrixFlags word and recomputes the modelling flags mask
// (clear 0x20003, or only 0x20000 when normalError <= 0.01,
// orthogonalError <= 0.01 and determinant >= 0.99, evaluated in
// that short-circuit order), does no parent-index bounds check,
// leaks already-created frames on a short read / failed
// RwFrameCreate (only the frames array is freed, its pointer
// left dangling), and leaks everything when a plugin read
// fails. Initialize leaves the frameList untouched on malloc
// failure.
//
// Integration conflicts (do not edit those files from here):
// - RwFrame.cpp defines frameTKList as a TU-static
//   PluginRegistryStorage; the binary symbol is global, so at
//   integration that definition must become the extern "C"
//   global declared below (one definition, in RwFrame.cpp).
// - RwClump.cpp declares _rwFrameListDeinitialize as void;
//   TERAMATI it returns rwFrameList* here — fix there.
// - RpHAnim.cpp declares RwFrameRegisterPluginStream returning
//   int32 (same mangling/ABI as RwBool here).
// - tests/collision_stubs.cpp may weak-stub functions here; the
//   strong definitions in RwBinFrame.cpp win.
//
// BELUM TERBUKTI: the DWARF name of the 0x38 chunk struct (no
// rwFrameChunkInfo/RwFrameChunkInfo type found in targeted
// lookups; the name and field spellings below are INFERENSI,
// layout TERAMATI) and the RwGlobals field names at
// +0x248/+0x250.

extern "C" RwPluginRegistry frameTKList; // 0x85A628 (baframe.cpp)
extern "C" void* RwEngineInstance;       // 0x89A358

// Per-frame stream record (size 0x38; name/field spellings
// INFERENSI, layout TERAMATI). matrixFlags is the modelling
// flags word (frame + 0x2C); written but ignored on read.
struct rwFrameChunkInfo {
    RwV3d right;         // 0x00
    RwV3d up;            // 0x0C
    RwV3d at;            // 0x18
    RwV3d pos;           // 0x24
    int32 parentIndex;   // 0x30 (-1 = no parent)
    int32 matrixFlags;   // 0x34
};
VALIDATE_SIZE(rwFrameChunkInfo, 0x38);
VALIDATE_OFFSET(rwFrameChunkInfo, up, 0xC);
VALIDATE_OFFSET(rwFrameChunkInfo, at, 0x18);
VALIDATE_OFFSET(rwFrameChunkInfo, pos, 0x24);
VALIDATE_OFFSET(rwFrameChunkInfo, parentIndex, 0x30);
VALIDATE_OFFSET(rwFrameChunkInfo, matrixFlags, 0x34);

// --- babinfrm.cpp ----------------------------------------------------
// Tail calls into the plugin registry on frameTKList.
RwBool RwFrameRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB); // 0x26B888
RwBool RwFrameSetStreamAlwaysCallBack(
    uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB); // 0x26B8B8
// Counts the hierarchy (RwFrameCount), mallocs the frames array
// (engine +0x248), fills it breadth-first. nullptr + error
// 0x80000013 on malloc failure, frameList untouched then.
rwFrameList* _rwFrameListInitialize(rwFrameList* frameList,
                                    RwFrame* frame); // 0x26B8D8
static void rwFrameListMakeBreadthFirst(RwFrame*** frameList,
                                        RwFrame* frame); // 0x26B97C
// 1 and *index set when found; 0 with *index untouched otherwise.
RwBool _rwFrameListFindFrame(const rwFrameList* frameList,
                             const RwFrame* frame,
                             int32* index); // 0x26B9C8
// Frees frames (engine +0x250) only when numFrames != 0, nulls
// frames, keeps numFrames; returns frameList.
rwFrameList* _rwFrameListDeinitialize(
    rwFrameList* frameList); // 0x26BA08
int32 _rwFrameListStreamGetSize(
    const rwFrameList* frameList); // 0x26BA4C
// Type-0x0E chunk as described above; nullptr on any failed
// write or a parent outside the list.
const rwFrameList* _rwFrameListStreamWrite(
    const rwFrameList* frameList, RwStream* stream); // 0x26BAC4
// Reads the type-1 struct chunk, creates each frame
// (RwFrameCreate), links parents (RwFrameAddChild), then reads
// plugin chunks per frame; nullptr on failure (see quirks).
rwFrameList* _rwFrameListStreamRead(RwStream* stream,
                                    rwFrameList* frameList); // 0x26BD1C
