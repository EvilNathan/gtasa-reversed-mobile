#pragma once

#include "RpMaterial.h" // canonical RpMaterialList (0x10) /
                        // RpMaterial (0x28) / RwStream / RwError
                        // layouts via RwWorldObj.h, reused

// RwMatList — original RWMBR/SDK/world/bamatlst.cpp
// (bamatlst.h). All 11 ledger symbols of that TU
// (0x2BECC0..0x2BF67C) reimplemented in RwMatList.cpp from
// the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// PLT relocations of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout: RpMaterialList is defined in RwWorldObj.h
// (materials 0x00, numMaterials 0x08, space 0x0C, size 0x10).
// Allocation goes through the RwMemoryFuncs table at
// RwEngineInstance+0x248: +0x248 malloc(size), +0x250
// free(ptr), +0x258 realloc(ptr, size) (offsets TERAMATI;
// single/two-argument stdlib spellings, no hint is set at
// any call site in this TU).
//
// Quirks preserved (TERAMATI, details in RwMatList.cpp):
// - Initialize/Deinitialize/Copy/SetSize/StreamRead return
//   the list pointer (nullptr on the failure paths noted);
//   Deinitialize zeroes numMaterials AND space with one
//   8-byte store even when materials is already null, and
//   destroys every entry including null ones (no check).
// - Copy copies numMaterials/space first; a null source
//   array returns dst with those counts but no array, and
//   an allocation failure returns nullptr leaving the counts
//   set. Entries [numMaterials, space) are zeroed (from 0
//   when numMaterials < 1); copied materials get refCount++
//   (uint16 wrap, no null check).
// - Alloc/SetSize/Append/StreamRead byte sizes wrap exactly
//   as the original shifts: Alloc/Copy/Append-malloc are
//   32-bit (count << 3), SetSize/StreamRead sign-extend
//   (int64)count << 3 (indices (int64)num << 2), Append's
//   realloc/error size is (uint64)(uint32)(space + 20) << 3.
// - Append grows by exactly 20 when space <= numMaterials,
//   returns the old numMaterials, -1 on allocation failure
//   (list untouched); refCount++ is uint16.
// - FindMaterialIndex scans backwards (last match wins) and
//   returns numMaterials - 1 when numMaterials <= 0.
// - StreamGetSize/StreamWrite count/write each distinct
//   material once (first occurrence); the wire index array
//   holds the previous index of a duplicate or -1.
//   StreamWrite chunk type 8, inner struct chunk type 1 of
//   numMaterials*4 + 4 bytes, version 0x36003/0xFFFF.
// - StreamRead: version gate ((v - 0x34000) >> 2) > 0x800
//   reports _rwerror(0x80000004); the list is only
//   initialized after the count is read, so early failures
//   leave it untouched. numMaterials == 0 returns the zeroed
//   list; a negative count skips the array allocation but
//   still allocates/reads the index array (unchecked malloc)
//   and returns the zeroed list. Non-negative wire indices
//   reuse materials[idx] (refCount++), negative ones read a
//   chunk-7 material; either way AppendMaterial then
//   RpMaterialDestroy run (net +1 ref). Later failures free
//   the index array and deinitialize the list.
// - Allocation failures report _rwerror(0x80000013, byteSize)
//   via RwErrorSet with pluginID 0.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RwGeometry.cpp / RwBinWorld.cpp declare these functions
//   compatibly except _rpMaterialListDeinitialize as void
//   (also RwWorld.cpp; return type differs, mangling
//   identical). Handy.cpp / RwMesh.cpp declare
//   FindMaterialIndex/GetMaterial compatibly;
//   VehicleModelInfo.cpp asm-aliases Append/Deinitialize.
// - tests/collision_stubs.cpp weak-stubs Deinitialize and
//   AppendMaterial; the strong definitions here win where
//   linked.
//
// Return types are DWARF (TERAMATI, decl lines 59..496);
// StreamGetSize is RwUInt32 there, spelled int32 here to
// match RwGeometry.cpp/RwBinWorld.cpp (same mangling).
// BELUM TERBUKTI: the exact source spelling of the shared
// deinitialize sequence inlined into StreamRead.

// ---- bamatlst.cpp API (addresses TERAMATI) ------------------
RpMaterialList* _rpMaterialListDeinitialize(
    RpMaterialList* matList);                       // 0x2BECC0
RpMaterialList* _rpMaterialListInitialize(
    RpMaterialList* matList);                       // 0x2BED34
RpMaterial** _rpMaterialListAlloc(uint32 numMaterials); // 0x2BED3C
RpMaterialList* _rpMaterialListCopy(
    RpMaterialList* dstMatList,
    const RpMaterialList* srcMatList);              // 0x2BED54
RpMaterial* _rpMaterialListGetMaterial(
    const RpMaterialList* matList, int32 matIndex); // 0x2BEE94
RpMaterialList* _rpMaterialListSetSize(
    RpMaterialList* matList, int32 size);           // 0x2BEEA0
int32 _rpMaterialListAppendMaterial(
    RpMaterialList* matList, RpMaterial* material); // 0x2BEF40
int32 _rpMaterialListFindMaterialIndex(
    const RpMaterialList* matList,
    const RpMaterial* material);                    // 0x2BF024
int32 _rpMaterialListStreamGetSize(
    const RpMaterialList* matList);                 // 0x2BF05C
const RpMaterialList* _rpMaterialListStreamWrite(
    const RpMaterialList* matList, RwStream* stream); // 0x2BF100
RpMaterialList* _rpMaterialListStreamRead(
    RwStream* stream, RpMaterialList* matList);     // 0x2BF32C
