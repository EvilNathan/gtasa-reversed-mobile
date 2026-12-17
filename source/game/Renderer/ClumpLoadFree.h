#pragma once

#include "RwBinFrame.h" // canonical rwFrameList / _rwFrameListStreamRead /
                        // _rwFrameListDeinitialize, via RwClump.h:
                        // RpClump / RpAtomic / RpGeometry / RwFrame /
                        // rpGeometryList / RpClumpChunkInfo layouts and
                        // RpClumpCreate/Destroy/AddAtomic,
                        // RpAtomicCreate/Destroy/SetFrame/SetGeometry
#include "RwGeometry.h" // RpGeometryStreamRead / RpGeometryDestroy

// ClumpLoad free functions — original in RwStuff/ClumpLoad.cpp.
// All 6 ledger symbols of that TU (0x6F4648..0x6F4EB4) are
// reimplemented in ClumpLoadFree.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (disassembly/DWARF/nm/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GTA clump stream format (TERAMATI): struct chunk (type 1)
// holding RpClumpChunkInfo (12 bytes, only numAtomics is used;
// numLights/numCameras are read and ignored — no light/camera
// or plugin chunks follow, unlike baclump.cpp), frame list
// chunk 0x0E, geometry list chunk 0x1A holding a struct chunk
// (type 1) with the int32 geometry count then one geometry
// chunk 0x0F per geometry, then one atomic chunk 0x14 per
// atomic. No chunk-version check anywhere (baclump checks).
//
// Split loading (TERAMATI): Read1 reads the header, frame list
// and the first numberGeometrys = numGeoms / 2 geometries
// (C++ truncating division) into the file statics gClumpInfo
// (0xD27E70), gFrameList (0xD27E80), gGeomList (0xD27E90),
// streamPosition (0xD27EA0) and numberGeometrys (0x88F5F0,
// .data), and saves the stream word at +0x10
// (Type.memory.position, RwStreamFree.h) in streamPosition.
// Read2 creates the clump, RwStreamSkips by
// streamPosition - current word (result ignored), reads the
// remaining geometries and the atomics. CancelStream destroys
// the geometries and deinitializes the frame list.
//
// Quirks preserved (TERAMATI): RpClumpStreamReadAtomics is a
// stub returning true, arguments untouched; a failed frame
// list chunk (0x0E) in RpClumpGtaStreamRead leaks the created
// clump; geometry-phase failures there leak the geometries
// array and every geometry already read (only the frame list
// is deinitialized and the clump destroyed); the geometries
// array is not zeroed in RpClumpGtaStreamRead but is memset
// in Read1; numGeoms < 1 means a null array and loading
// proceeds; the geometry destroy loop is null-checked and
// frees through CMemoryMgr::Free, but runs only when
// numGeoms != 0 (a negative count frees the array without
// destroying); frame/geometry indices in an atomic are not
// bounds-checked, and the frame is only set when
// numFrames != 0 (negative included); an atomic with an
// empty geometry list reads its geometry inline and destroys
// it right after RpAtomicSetGeometry; the atomic flags word
// is truncated to the object.flags byte; Read1 failure after
// the geometry count is stored leaves gGeomList/numberGeometrys
// set and the geometries leaked for CancelStream; Read2 with
// a failed RpClumpCreate touches no global state.
//
// Integration conflicts (do not edit those files from here):
// - Core/FileLoader.cpp locally declares Read1/Read2 with the
//   identical signatures; Core/Streaming.cpp declares
//   RpClumpGtaCancelStream via an asm label; dedupe.
// - RwBinary.h (RwStreamFindChunk) and RwStreamFree.h
//   (RwStreamRead/Skip, complete RwStream) cannot be included
//   next to RwClump.h (duplicate RwLinkList/RwObjectHasFrame/
//   RwTexture layouts), so ClumpLoadFree.cpp declares those
//   three functions locally with identical signatures and
//   reaches the stream word by byte offset, like
//   TxdLoadFree.cpp.
// - tests/collision_stubs.cpp weak-stubs Read1/Read2/
//   CancelStream; the strong definitions here win.

// Per-atomic stream record (layout TERAMATI, 0x0C; the chunk
// length is passed to RwStreamRead unchecked, so a longer
// chunk overruns this stack struct in the original too).
// Name/field spellings INFERENSI (no DWARF type found).
struct rpAtomicChunkInfo {
    int32 frameIndex;    // 0x00
    int32 geometryIndex; // 0x04
    int32 flags;         // 0x08 (only the low byte is kept)
};
VALIDATE_SIZE(rpAtomicChunkInfo, 0xC);
VALIDATE_OFFSET(rpAtomicChunkInfo, geometryIndex, 0x4);
VALIDATE_OFFSET(rpAtomicChunkInfo, flags, 0x8);

// ---- ClumpLoad.cpp API (addresses TERAMATI) ----------------------
// Stub: always true, stream/callback ignored.
bool RpClumpStreamReadAtomics(RwStream* stream,
                              RpAtomic* (*callback)(RpAtomic*));
                                                        // 0x6F4648
// Whole-clump read as described above; nullptr on failure
// (see the leak quirks).
RpClump* RpClumpGtaStreamRead(RwStream* stream);        // 0x6F4650
// Split-load phase 1 into the file statics; false on failure.
bool RpClumpGtaStreamRead1(RwStream* stream);           // 0x6F4A10
// Split-load phase 2; nullptr on failure (globals cleaned up
// except when RpClumpCreate itself failed).
RpClump* RpClumpGtaStreamRead2(RwStream* stream);       // 0x6F4BBC
// Destroys pending geometries, deinitializes the frame list
// and zeroes both counts. gClumpInfo/numberGeometrys/
// streamPosition are left untouched.
void RpClumpGtaCancelStream();                          // 0x6F4E38

// ---- file-static helper (internal linkage in the original,
// _ZL... symbol; defined in ClumpLoadFree.cpp) -------------------
// Reads one atomic (struct chunk + rpAtomicChunkInfo), sets
// frame/geometry from the lists (or reads the geometry inline
// when the geometry list is empty); nullptr on failure, with
// the atomic destroyed only on the inline-geometry path.
static RpAtomic* ClumpAtomicGtaStreamRead(
    RwStream* stream, rwFrameList* frameList,
    rpGeometryList* geometryList);                      // 0x6F4904
