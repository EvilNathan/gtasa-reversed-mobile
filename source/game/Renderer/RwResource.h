#pragma once

#include "RwDevice.h" // RwGlobals / RwBool / RwError / RwLLLink /
                      // RwEngineInstance (canonical)

// RwResource free functions — original in
// RWMBR/SDK/src/plcore/baresour.cpp (baresour.h). All 9 ledger
// symbols of that TU (0x280050..0x2806B8) are reimplemented in
// RwResource.cpp from the arm64 disassembly + DWARF of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The arena state lives in the rwResourcesGlobals block at
// RwEngineInstance + resourcesModule.globalsOffset (the plugin
// offset handed to _rwResourcesOpen). Two entry lists, entriesA
// and entriesB, are pointed to by freeEntries / usedEntries:
// allocation inserts at the head of usedEntries and, when
// currentSize + size would exceed maxSize (signed compare),
// evicts from the tail of freeEntries first, then from the tail
// of usedEntries (those evictions add to reusageSize).
// _rwResourcesPurge splices freeEntries onto usedEntries and
// swaps the two pointers, so everything allocated so far becomes
// evictable-first; it also zeroes reusageSize. Engine allocation
// goes through RwGlobals.memoryFuncs (+0x248 rwmalloc(size),
// +0x250 rwfree(ptr); offsets TERAMATI).
//
// Integration conflicts (do not edit those files from here):
// - OpenGLPipe.h also defines RwResEntry (identical layout);
//   it cannot be included next to RwTexture.h (ClothesBuilder.h
//   duplicates RwRaster/RwTexture/RwLLLink/...), so the
//   canonical baresour.h definition lives here and the
//   OpenGLPipe.h copy should be dropped at integration.
// - RwClump.cpp / RwGeometry.cpp declare RwResourcesFreeResEntry
//   returning void and RwWorldObj.cpp / RwWorld.cpp returning
//   RwBool; DWARF says RwBool (same mangling, dedupe).
// - RwDevice.cpp declares _rwResourcesOpen/Close locally with
//   the same signatures; RwRaster.cpp declares _rwResourcesPurge
//   locally. Replace with an include of this header.
// - tests/collision_stubs.cpp may weak-stub functions here; the
//   strong definitions in RwResource.cpp win.

// RwLinkList (batypes.h:597, size 0x10, DWARF): a list head is
// just an RwLLLink whose next/prev point at the first/last
// entry's link, or at itself when empty.
struct RwLinkList {
    RwLLLink link; // 0x00
};
VALIDATE_SIZE(RwLinkList, 0x10);
VALIDATE_OFFSET(RwLinkList, link, 0x0);

struct RwResEntry;
// RwResEntryDestroyNotify (baresour.h, DWARF typedef name).
using RwResEntryDestroyNotify = void (*)(RwResEntry* entry);

// RwResEntry (baresour.h:61, size 0x30, DWARF members TERAMATI).
// The payload the caller asked for sits right after the header
// (entry + 0x30); allocation size is size + 0x30.
struct RwResEntry {
    RwLLLink link;                       // 0x00
    int32 size;                          // 0x10 RwInt32
    uint32 pad14;                        // 0x14
    void* owner;                         // 0x18
    RwResEntry** ownerRef;               // 0x20
    RwResEntryDestroyNotify destroyNotify; // 0x28
};
VALIDATE_SIZE(RwResEntry, 0x30);
VALIDATE_OFFSET(RwResEntry, link, 0x0);
VALIDATE_OFFSET(RwResEntry, size, 0x10);
VALIDATE_OFFSET(RwResEntry, owner, 0x18);
VALIDATE_OFFSET(RwResEntry, ownerRef, 0x20);
VALIDATE_OFFSET(RwResEntry, destroyNotify, 0x28);

// rwResources (baresour.h:74, size 0x48, DWARF members
// TERAMATI). memHeap is never touched by this TU (BELUM
// TERBUKTI what, if anything, uses it in this build).
struct rwResources {
    int32 maxSize;              // 0x00 RwInt32
    int32 currentSize;          // 0x04 RwInt32
    int32 reusageSize;          // 0x08 RwInt32
    uint32 pad0C;               // 0x0C
    void* memHeap;              // 0x10
    RwLinkList entriesA;        // 0x18
    RwLinkList entriesB;        // 0x28
    RwLinkList* freeEntries;    // 0x38
    RwLinkList* usedEntries;    // 0x40
};
VALIDATE_SIZE(rwResources, 0x48);
VALIDATE_OFFSET(rwResources, maxSize, 0x0);
VALIDATE_OFFSET(rwResources, currentSize, 0x4);
VALIDATE_OFFSET(rwResources, reusageSize, 0x8);
VALIDATE_OFFSET(rwResources, memHeap, 0x10);
VALIDATE_OFFSET(rwResources, entriesA, 0x18);
VALIDATE_OFFSET(rwResources, entriesB, 0x28);
VALIDATE_OFFSET(rwResources, freeEntries, 0x38);
VALIDATE_OFFSET(rwResources, usedEntries, 0x40);

// rwResourcesGlobals (baresour.h:91, size 0x48, DWARF).
struct rwResourcesGlobals {
    rwResources res; // 0x00
};
VALIDATE_SIZE(rwResourcesGlobals, 0x48);
VALIDATE_OFFSET(rwResourcesGlobals, res, 0x0);

// RwModuleInfo (baresour.cpp:56 resourcesModule, DWARF type;
// layout identical to the copies in RpUvAnim.h/RwWorldObj.h).
// Plain (unmangled) symbol in the target at 0x89A8D0 (TERAMATI
// via relocation/nm), defined in RwResource.cpp.
struct ResourcesModuleInfo {
    int32 globalsOffset; // 0x00
    int32 numInstances;  // 0x04
};
VALIDATE_SIZE(ResourcesModuleInfo, 0x8);
VALIDATE_OFFSET(ResourcesModuleInfo, numInstances, 0x4);
extern "C" ResourcesModuleInfo resourcesModule; // 0x89A8D0

// ---- baresour.cpp API (addresses TERAMATI) ----------------------
// Plugin open: stores offset as globalsOffset, initialises the
// globals block at RwEngineInstance + offset (entriesA/B empty,
// freeEntries=&entriesB, usedEntries=&entriesA, maxSize =
// engine resArenaInitSize, currentSize = reusageSize = 0;
// memHeap and pad0C untouched — TERAMATI quirk), bumps
// numInstances and returns instance. Quirks (TERAMATI): the
// instance argument is otherwise ignored (the block is located
// through the RwEngineInstance global, not the argument), the
// size argument is ignored, and the null check on the globals
// pointer happens after it has been dereferenced, so a null
// RwEngineInstance+offset still faults before returning nullptr
// (and numInstances is not bumped on that path).
void* _rwResourcesOpen(void* instance, int32 offset,
                       int32 size); // 0x280050
// Plugin close: RwResourcesEmptyArena(), numInstances--, returns
// instance. offset/size ignored.
void* _rwResourcesClose(void* instance, int32 offset,
                        int32 size); // 0x2800A8
// Destroys every entry in both lists (destroyNotify, *ownerRef
// cleared, unlink, currentSize -= size, engine free), resets
// both lists to empty and reusageSize to 0, returns TRUE.
// Quirks (TERAMATI): the two lists are spliced by writing
// entriesB's head into entriesA's tail link and iterating until
// &entriesB.link, without fixing prev pointers; freeEntries /
// usedEntries pointers are NOT reset, so after a purge they keep
// pointing at whichever physical list they had; an entry whose
// link.next is null is freed without unlinking and without the
// currentSize decrement.
RwBool RwResourcesEmptyArena(); // 0x2800E0
// Destroys one entry the same way and returns TRUE. No null
// check on entry (TERAMATI).
RwBool RwResourcesFreeResEntry(RwResEntry* entry); // 0x28021C
// Splices freeEntries onto the tail of usedEntries, swaps the
// free/used pointers and zeroes reusageSize. No entry is freed.
void _rwResourcesPurge(); // 0x2802BC
// Allocates size + 0x30 through the engine malloc and inserts
// the entry at the head of usedEntries; *resEntryPtr (when
// non-null) and ownerRef both point at it. While currentSize +
// size > maxSize (signed), tail entries are evicted (destroyed)
// from freeEntries, then from usedEntries; evictions from
// usedEntries add the victim's size to reusageSize. Quirks
// (TERAMATI): when nothing is left to evict it reports
// RwError{0, _rwerror(0xC, size)}, clears *resEntryPtr and
// returns nullptr; on engine-malloc failure it reports
// RwError{0, _rwerror(0x80000013, size + 0x30)} and returns
// nullptr WITHOUT clearing *resEntryPtr. The malloc call passes
// only the byte size (no hint argument is set up).
RwResEntry* RwResourcesAllocateResEntry(
    void* owner, RwResEntry** resEntryPtr, int32 size,
    RwResEntryDestroyNotify destroyNotify); // 0x28035C
// Before the module is open (numInstances == 0) this only sets
// the engine resArenaInitSize and returns TRUE. Otherwise sets
// maxSize and, while currentSize > maxSize (signed; the uint32
// argument is compared as int32), evicts tail entries from
// freeEntries then usedEntries (without touching reusageSize).
// Returns FALSE when both lists are empty but currentSize is
// still over the new maxSize.
RwBool RwResourcesSetArenaSize(uint32 size); // 0x280550
// maxSize verbatim (RwInt32, DWARF). No open check.
int32 RwResourcesGetArenaSize(); // 0x280650
// reusageSize + sum of the sizes of the entries currently in
// usedEntries (RwInt32, DWARF). Entries in freeEntries are not
// counted.
int32 RwResourcesGetArenaUsage(); // 0x280670
