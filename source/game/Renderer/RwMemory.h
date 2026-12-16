#pragma once

#include "RwWorldObj.h"   // RwFreeList / RwLinkList / RwLLLink /
                          // RwBool / RwEngineInstance (canonical)
#include "../Core/Osw.h"  // RwMemoryFunctions (canonical, DWARF)

// RwMemory — original RWMBR/SDK/src/plcore/bamemory.cpp
// (bamemory.h). All 16 ledger symbols of that TU
// (0x27F2C0..0x280050) are reimplemented in RwMemory.cpp from
// the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test). Claims
// are TERAMATI (DWARF/disassembly/nm/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts reused, not duplicated: RwFreeList (bamemory.h:493,
// size 0x38: entrySize RwUInt32 0x00, entriesPerBlock 0x04,
// heapSize 0x08, alignment 0x0C, blockList RwLinkList 0x10,
// flags 0x20, link RwLLLink 0x28; DWARF members TERAMATI)
// from RwWorldObj.h, RwMemoryFunctions (bamemory.h:458, size
// 0x20) from Core/Osw.h. Engine state is reached through
// RwEngineInstance (plain symbol 0x89A358) at the TERAMATI
// RwGlobals offsets +0x248 memoryFuncs, +0x268 memoryAlloc
// (void* (*)(RwFreeList*)), +0x270 memoryFree
// (RwFreeList* (*)(RwFreeList*, void*)); the full RwGlobals
// layout lives in RwDevice.h, which cannot be included next
// to RwWorldObj.h (RwError/RwBool/RwLLLink redefinitions via
// RwTexture.h) — dedupe at integration.
//
// TU statics (TERAMATI via nm, defined in RwMemory.cpp):
// FreeListsEnabled (0x85AC60, .data init 1), _freeListList
// (0x89A880, RwLinkList of every live RwFreeList via its
// link), _masterFreeListPtr (0x89A890) and _masterFreeList
// (0x89A898, the 0x38 static storage the master list itself
// lives in; entrySize 0x38, entriesPerBlock 0x10, alignment
// 4, no preallocated blocks).
//
// Block layout (TERAMATI): RwLLLink at +0x00, occupancy
// bitmap at +0x10 (heapSize bytes, bit 0x80>>j = entry
// byte*8+j), entries at align_up(block+0x10+heapSize,
// alignment), entrySize apart. heapSize =
// ((entriesPerBlock+15)>>3) & 0x1FFFFFFE.
//
// Quirks preserved (TERAMATI, details in RwMemory.cpp):
// - flags bit0 = in-place storage (never freed), bit1 =
//   free a block from _rwFreeListFreeReal once it empties
//   (unless it is the only block). Create writes flags 3
//   (storage) or 2 (heap); RwFreeListSetFlags ORs in
//   flags & ~1, so bit0 can never be set through it and no
//   bit can ever be cleared through it.
// - _rwFreeListEnable(0) makes FreeListCreate ignore the
//   preallocate count (blocks still grow on demand).
// - Alignment 0 becomes 4; entrySize is rounded up to a
//   multiple of alignment; negative int32 create arguments
//   are reinterpreted as huge RwUInt32 values.
// - RwFreeListPurge keeps occupied blocks (reinserted at
//   the head, reversing their order) and always keeps one
//   block; it returns entrySize * blocksFreed.
//   RwFreeListPurgeAllFreeLists adds max(that, 0) per list.
// - _rwFreeListFreeReal finds the block by the UNaligned
//   entries base and returns nullptr for a foreign entry;
//   RwFreeListForAllUsed copies the bitmap first (callbacks
//   may free entries) and returns nullptr if that copy
//   cannot be allocated, mid-iteration.
// - _rwMemoryOpen unlinks the master list from
//   _freeListList; _rwMemoryClose destroys every registered
//   list, then the master (unlinking its stale link), and
//   nulls _masterFreeListPtr. Closing twice dereferences
//   the null master pointer in the original.
// - FakeCalloc (file-static, the default rwcalloc) is
//   malloc+memset with an unchecked numObj*sizeObj product.
// - The master list uses alignment 4, so heap RwFreeList
//   structs handed out by it can sit at 4-mod-8 addresses;
//   the original accesses them unaligned (UBSan flags this
//   in the host test, ASan is clean).
//
// Integration conflicts (do not edit those files here):
// - Renderer/RpMatFx.h carries its own minimal RwFreeList
//   (int32 fields, void* blockList); do not include it next
//   to this header. RwWorldObj.h spells entriesPerBlock
//   int32 where DWARF says RwUInt32 (same offset/size).
// - Animation/RtAnim.cpp, RpHAnim.cpp, RpUvAnim.cpp and
//   Renderer/RwTexture.cpp, RpMatFx.cpp declare
//   RwFreeListCreateAndPreallocateSpace/RwFreeListDestroy
//   locally; replace with an include of this header.
// - tests/collision_stubs.cpp weak-stubs
//   RwFreeListCreateAndPreallocateSpace; the strong
//   definition here wins where linked.
//
// BELUM TERBUKTI: enumerator names for the flags bits
// (deliberately not invented); RwGlobals member names past
// the offsets above (INFERENSI from RwDevice.h).

using RwFreeListCallBack = void (*)(void* entry, void* data);

// ---- bamemory.cpp API (addresses TERAMATI) -------------------
// Stores enabled into FreeListsEnabled verbatim.
void _rwFreeListEnable(RwBool enabled);                 // 0x27F2C0
// FreeListCreate(entrySize, entriesPerBlock, alignment, 1,
// nullptr): one preallocated block.
RwFreeList* RwFreeListCreate(int32 entrySize,
                             int32 entriesPerBlock,
                             int32 alignment);          // 0x27F2CC
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPreallocate,
    RwFreeList* inPlaceSpaceForFreeListStruct);         // 0x27F4A8
// Unlinks, frees every block, frees the struct unless flags
// bit0; always returns 1, no null check.
RwBool RwFreeListDestroy(RwFreeList* freeList);         // 0x27F4AC
void RwFreeListSetFlags(RwFreeList* freeList,
                        uint32 flags);                  // 0x27F568
uint32 RwFreeListGetFlags(RwFreeList* freeList);        // 0x27F57C
// First free entry in the first block that has one, else a
// fresh block (entry 0 taken); nullptr if that allocation
// fails.
void* _rwFreeListAllocReal(RwFreeList* freeList);       // 0x27F584
// Clears the entry's bitmap bit; frees the block if it
// emptied, flags bit1 is set and it is not the only block.
// Returns freeList, or nullptr if no block contains entry.
RwFreeList* _rwFreeListFreeReal(RwFreeList* freeList,
                                void* entry);           // 0x27F6F8
// Frees empty blocks except one kept block; returns
// entrySize * blocksFreed.
int32 RwFreeListPurge(RwFreeList* freeList);            // 0x27F848
// Calls fpCallBack(entry, pData) for every used entry, in
// block/bitmap order; returns freeList or nullptr (bitmap
// copy allocation failure).
RwFreeList* RwFreeListForAllUsed(RwFreeList* freeList,
                                 RwFreeListCallBack fpCallBack,
                                 void* pData);          // 0x27F99C
int32 RwFreeListPurgeAllFreeLists();                    // 0x27FC38
// Inits _freeListList + master list, installs memFuncs (or
// malloc/free/realloc/FakeCalloc when null) into
// RwEngineInstance+0x248; 0 only if the master list could
// not be created.
RwBool _rwMemoryOpen(const RwMemoryFunctions* memFuncs); // 0x27FDC8
void _rwMemoryClose();                                  // 0x27FECC
// &RwEngineInstance memoryFuncs (+0x248).
RwMemoryFunctions* RwOsGetMemoryInterface();            // 0x28003C
