#pragma once

#include "RwTexture.h" // RwPluginRegistry / RwError / RwBool /
                       // RwFreeList (fwd) / RwEngineInstance /
                       // plugin object callback typedefs
                       // (canonical, batextur.cpp)

// RwTkReg — original RWMBR/SDK/src/plcore/batkreg.cpp
// (batkreg.h). All 13 ledger symbols of that TU
// (0x281360..0x28196C) are reimplemented in RwTkReg.cpp from
// the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test). Claims
// are TERAMATI (DWARF/disassembly/nm/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts reused, not duplicated: RwPluginRegistry (size
// 0x20) and RwError (0x08) from RwTexture.h. RwPluginRegEntry
// below is the first complete copy (fwd-declared in
// RwTexture.h; batkreg.h:222, size 0x70, DWARF members
// TERAMATI). The chunk callback typedefs repeat the spellings
// in Renderer/RwClump.h / RwGeometry.h (same DWARF types);
// including either next to this header is a redefinition
// until deduped at integration. RwStream is only named by
// those typedefs.
//
// TU statics (TERAMATI via nm, defined in RwTkReg.cpp):
// _rwPluginRegFreeListBlockSize (0x85AC6C, .data init 64),
// _rwPluginRegListPreallocBlocks (0x85AC70, init 1),
// toolkitRegEntriesSpace (0x89A920, 0x38 in-place RwFreeList
// storage), toolkitRegEntries (0x89A958, RwFreeList*),
// numRegToolkits (0x89A960, int32), toolkitNonFLRegList
// (0x89A968, RwPluginRegistry**). Engine state is reached
// through RwEngineInstance at the TERAMATI RwGlobals offsets
// +0x248 malloc, +0x250 free, +0x268 freeListAlloc
// (void* (*)(RwFreeList*)), +0x270 freeListFree
// (RwFreeList* (*)(RwFreeList*, void*)); member names are
// INFERENSI from RwDevice.h/RwMemory.h. Whether the
// freeListAlloc slot equals _rwFreeListAllocReal selects the
// free-list path vs the toolkitNonFLRegList tracking path
// (TERAMATI comparison in AddPlugin/Close).
//
// Quirks preserved (TERAMATI, details in RwTkReg.cpp):
// - AddPlugin with toolkitRegEntries null returns -1 with no
//   error set; with engine instances open it sets error
//   {0, _rwerror(0x80000017)} and returns -1; a duplicate
//   pluginID sets the same error but returns the EXISTING
//   offset. Exceeding maxSizeOfStruct returns -1 silently.
// - Non-FL registry tracking (array grow via engine malloc,
//   unchecked result) happens before the duplicate/size
//   checks, so failed adds still register the registry.
// - Entry pad +0x0C is never written; size is stored
//   unaligned while sizeOfStruct grows by (size+7)&~7.
// - InitObject returns the registry on success and nullptr
//   after unwinding (destructors of the entries before the
//   failing one, in reverse; the failing entry's own
//   destructor is not called). DeInit/Copy return the
//   registry. PluginDefault* return the object untouched.
// - SetStaticPluginsSize only works while sizeOfStruct ==
//   origSizeOfStruct; maxSizeOfStruct is raised to
//   sizeOfStruct+size only when it is < 1 or > size.
// - Close always returns 1, even when never opened (then
//   nothing is cleaned). It does not reset numRegToolkits;
//   Open resets it to 0 only on success and never clears
//   toolkitNonFLRegList. In FL mode Close relies on
//   RwFreeListForAllUsed + rwDestroyEntry to reset each
//   registry (sizeOfStruct = origSizeOfStruct, first/last =
//   null, once per registry); in non-FL mode it walks the
//   tracked registries' entry chains itself and frees the
//   tracking array.
// - GetPluginOffset's DWARF return type is RwBool; it is
//   spelled int32 here like every existing declaration (it
//   returns an offset or -1).
//
// Integration conflicts (do not edit those files from here):
// - Many TUs declare these functions locally with void /
//   void* returns (RwTexture.cpp, RwClump.cpp, RwFrame.cpp,
//   RwGeometry.cpp, RwImage.cpp, RwRaster.cpp, RwCamera.cpp
//   void Init/DeInit/Copy; RwWorld.cpp/RwDevice.cpp void*
//   Init; RwDevice.cpp void _rwPluginRegistryClose and
//   RwBool _rwPluginRegistryOpen). Mangling is identical;
//   replace with an include of this header (DWARF: Open/
//   Close/SetStaticPluginsSize RwBool, Init/DeInit/Copy
//   const RwPluginRegistry*).
// - tests/collision_stubs.cpp may weak-stub functions here;
//   the strong definitions in RwTkReg.cpp win.
//
// BELUM TERBUKTI: the exact semantics of staticAlloc beyond
// being set to 1, and why maxSizeOfStruct compares against
// the size argument rather than the new total.

struct RwStream; // incomplete here, only named by typedefs

using RwPluginDataChunkReadCallBack =
    RwStream* (*)(RwStream*, int32, void*, int32, int32);
using RwPluginDataChunkWriteCallBack =
    RwStream* (*)(RwStream*, int32, const void*, int32, int32);
using RwPluginDataChunkGetSizeCallBack =
    int32 (*)(const void*, int32, int32);
using RwPluginDataChunkAlwaysCallBack = int32 (*)(void*, int32, int32);
using RwPluginDataChunkRightsCallBack =
    int32 (*)(void*, int32, int32, uint32);
using RwPluginErrorStrCallBack = void* (*)(void*);

// RwPluginRegEntry (batkreg.h:222, size 0x70, DWARF).
struct RwPluginRegEntry {
    int32 offset;    // 0x00
    int32 size;      // 0x04
    uint32 pluginID; // 0x08
    uint32 pad0C;    // 0x0C, never written by AddPlugin
    RwPluginDataChunkReadCallBack readCB;       // 0x10
    RwPluginDataChunkWriteCallBack writeCB;     // 0x18
    RwPluginDataChunkGetSizeCallBack getSizeCB; // 0x20
    RwPluginDataChunkAlwaysCallBack alwaysCB;   // 0x28
    RwPluginDataChunkRightsCallBack rightsCB;   // 0x30
    RwPluginObjectConstructor constructCB;      // 0x38
    RwPluginObjectDestructor destructCB;        // 0x40
    RwPluginObjectCopy copyCB;                  // 0x48
    RwPluginErrorStrCallBack errStrCB;          // 0x50
    RwPluginRegEntry* nextRegEntry;             // 0x58
    RwPluginRegEntry* prevRegEntry;             // 0x60
    RwPluginRegistry* parentRegistry;           // 0x68
};
VALIDATE_SIZE(RwPluginRegEntry, 0x70);
VALIDATE_OFFSET(RwPluginRegEntry, pluginID, 0x8);
VALIDATE_OFFSET(RwPluginRegEntry, readCB, 0x10);
VALIDATE_OFFSET(RwPluginRegEntry, constructCB, 0x38);
VALIDATE_OFFSET(RwPluginRegEntry, destructCB, 0x40);
VALIDATE_OFFSET(RwPluginRegEntry, copyCB, 0x48);
VALIDATE_OFFSET(RwPluginRegEntry, nextRegEntry, 0x58);
VALIDATE_OFFSET(RwPluginRegEntry, prevRegEntry, 0x60);
VALIDATE_OFFSET(RwPluginRegEntry, parentRegistry, 0x68);

// ---- batkreg.cpp API (addresses TERAMATI) --------------------
// Stores both values verbatim into the TU statics.
void RwPluginRegistrySetFreeListCreateParams(
    int32 blockSize, int32 preallocBlocks);          // 0x281360
// Creates the entry free list (entry 0x70, alignment 8, in
// place); on success numRegToolkits = 0, returns 1, else 0.
RwBool _rwPluginRegistryOpen();                      // 0x281374
// Destroys every entry + the free list; always returns 1.
RwBool _rwPluginRegistryClose();                     // 0x2813C0
// rwDestroyEntry (0x2814C4, file-static): resets the parent
// registry once, then engine freeListFree(data, entry).
RwBool _rwPluginRegistrySetStaticPluginsSize(
    RwPluginRegistry* registry, int32 size);         // 0x281508
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry,
    uint32 pluginID);                                // 0x28154C
// Appends an entry at the tail; null callbacks become the
// PluginDefault* no-ops. Returns the new offset, the
// existing offset on duplicate pluginID, else -1.
int32 _rwPluginRegistryAddPlugin(
    RwPluginRegistry* registry, int32 size, uint32 pluginID,
    RwPluginObjectConstructor constructCB,
    RwPluginObjectDestructor destructCB,
    RwPluginObjectCopy copyCB);                      // 0x281578
// PluginDefaultConstructor 0x28184C / PluginDefaultDestructor
// 0x281850 / PluginDefaultCopy 0x281854 (file-static): return
// the object untouched.
const RwPluginRegistry* _rwPluginRegistryInitObject(
    const RwPluginRegistry* registry, void* object); // 0x281858
const RwPluginRegistry* _rwPluginRegistryDeInitObject(
    const RwPluginRegistry* registry, void* object); // 0x2818CC
const RwPluginRegistry* _rwPluginRegistryCopyObject(
    const RwPluginRegistry* registry, void* dst,
    const void* src);                                // 0x281918
