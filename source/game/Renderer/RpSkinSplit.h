#pragma once

#include "RpSkin.h" // canonical RpSkin / SkinSplitData layouts

// RpSkin split-data helpers — original
// RWMBR/SDK/plugin/skin2/bsplit.cpp (8 ledger functions,
// 0x25B790..0x25BACC), reimplemented in RpSkinSplit.cpp from
// the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF skin.h:58 via RpSkin.h):
// SkinSplitData is 0x28 inside RpSkin at 0x38 — boneLimit
// 0x38, numMeshes 0x3C, numRLE 0x40, matrixRemapIndices
// 0x48, meshRLECount 0x50, meshRLE 0x58. The three arrays
// share one allocation: matrixRemapIndices[numBones],
// meshRLECount[2*numMeshes], meshRLE[2*numRLE] (TERAMATI
// from _rpSkinSplitDataCreate's pointer arithmetic; the
// remap length is boneData.numBones at RpSkin+0x00 in the
// stream read/write/get-size paths).
//
// Quirks (TERAMATI, kept as-is):
// - _rpSkinSplitDataCreate first destroys any existing
//   split data (inlined _rpSkinSplitDataDestroy at
//   0x25B7C4), so a failed allocation leaves the split
//   data zeroed and returns nullptr.
// - _rpSkinSplitDataDestroy always returns true (1).
// - StreamRead with numMeshes < 1 (signed compare) returns
//   the stream immediately, leaving the skin untouched.
// - StreamRead, when the trailing RwStreamRead returns 0,
//   passes &skin->skinSplitData itself (RpSkin+0x38, an
//   interior pointer, not the allocation) to the engine
//   free function, then returns nullptr. The split-data
//   fields are already filled at that point.
// - StreamWrite/GetSize skip the array payload entirely
//   when numMeshes == 0 (GetSize then returns just 12).
//
// INFERENSI: parameter names/types of the unmangled entry
// points (DWARF abstract DIEs carry no formal parameters);
// the stream functions' signatures are exact from mangling.
// BELUM TERBUKTI: original source spelling of the size
// expressions (uint32 wrap-around arithmetic is TERAMATI).
//
// CONFLICTS / DEDUPE for the coordinator:
// - RpSkin.cpp declares the three stream functions locally
//   with identical signatures; it can include this header
//   instead. tests/collision_stubs.cpp weak-stubs the same
//   mangled names; the strong definitions here win where
//   linked.

extern "C" {
uint8* _rpSkinGetMeshBoneRemapIndices(RpSkin* skin); // 0x25B790
uint8* _rpSkinGetMeshBoneRLECount(RpSkin* skin);     // 0x25B798
uint8* _rpSkinGetMeshBoneRLE(RpSkin* skin);          // 0x25B7A0
RpSkin* _rpSkinSplitDataCreate(RpSkin* skin, uint32 boneLimit,
                               uint32 numBones, uint32 numMeshes,
                               uint32 numRLE);       // 0x25B7A8
RwBool _rpSkinSplitDataDestroy(RpSkin* skin);        // 0x25B878
} // extern "C"

RwStream* _rpSkinSplitDataStreamWrite(RwStream* stream,
                                      const RpSkin* skin);
                                                        // 0x25B8C8
RwStream* _rpSkinSplitDataStreamRead(RwStream* stream,
                                     RpSkin* skin);    // 0x25B95C
int32 _rpSkinSplitDataStreamGetSize(const RpSkin* skin);
                                                        // 0x25BAA4
