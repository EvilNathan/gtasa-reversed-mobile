#pragma once

#include "RwWorldObj.h"   // RwBool / RwError / RwEngineInstance
                          // (canonical)
#include "../Core/Osw.h"  // RwMemoryFunctions (canonical, DWARF)

// P2Heap — original RWMBR/SDK/src/pipe/p2/p2heap.cpp
// (p2heap.h). All 7 ledger symbols of that TU
// (0x27B4E0..0x27BF14) reimplemented in P2Heap.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical home of the p2heap.h layouts
// below. Renderer/P2Core.h (in flight) carries its own copy
// of RxHeap plus forward declarations of the rxHeap* types —
// do not include the two headers together; dedupe at
// integration.
//
// Layouts (DWARF, p2heap.h): a user block is preceded by a
// 0x30 rxHeapBlockHeader; headers form a doubly-linked list
// across every superblock (sentinel size-0 headers at both
// ends of each superblock, freeEntry == nullptr when in
// use). Free blocks are also indexed by the heap->freeBlocks
// array (entriesUsed live entries, unordered: removal swaps
// the last entry in). Sizes are the usable byte counts,
// always 32-aligned after RxHeapAlloc/Realloc rounding.
//
// Quirks preserved (TERAMATI, details in P2Heap.cpp):
// - Allocation scans freeBlocks from the LAST entry down and
//   takes the first fit; there is no entriesUsed == 0 check
//   (the scan reads freeBlocks[-1] and keeps walking down).
// - A free block is split only when the remainder exceeds
//   0xFF bytes; otherwise the whole block (size unchanged,
//   slack included) is handed out / absorbed.
// - RxHeapRealloc ignores allowCopy entirely; shrinking by
//   <= 0xFF (or growing into the next free block leaving
//   <= 0xFF) keeps the old size. Grow-copy copies the OLD
//   block size, and on alloc failure the old block is kept.
// - RxHeapCreate leaves headBlock and the pads
//   uninitialized (Reset fills headBlock); malloc failure
//   there sets no RwError. Heap growth in RxHeapAlloc
//   sprintf()s "Heap resized from %d to %d bytes" into a
//   dead stack buffer through the engine string funcs.
// - _rxHeapReset rebuilds superblocks in the order
//   head->next .. tail, then head last, so headBlock is the
//   second-newest superblock (or head when there is one);
//   it clears dirty only on success and returns 0 when a
//   freeBlocks entry cannot be created.
// - HeapFreeBlocksNewEntry grows freeBlocks by 32 entries;
//   if the realloc fails but an old array exists it still
//   returns the (out-of-capacity) next entry.
// - RxHeapFree of a block that merges with neither
//   neighbour leaks silently when no freeBlocks entry can
//   be created. Neither RxHeapFree nor RxHeapRealloc
//   null-checks heap/block; RxHeapDestroy does.
//
// BELUM TERBUKTI: original spellings of the inlined helpers
// (superblock init / free-entry removal) — only their
// observable behaviour is reproduced.

struct rxHeapSuperBlockDescriptor;
struct rxHeapBlockHeader;
struct rxHeapFreeBlock;

// p2heap.h:26 rxHeapFreeBlock (DWARF size 0x10).
struct rxHeapFreeBlock {
    uint32 size;            // 0x00
    uint32 pad04;           // 0x04
    rxHeapBlockHeader* ptr; // 0x08
};
VALIDATE_SIZE(rxHeapFreeBlock, 0x10);
VALIDATE_OFFSET(rxHeapFreeBlock, ptr, 0x8);

// p2heap.h:32 rxHeapSuperBlockDescriptor (DWARF size 0x18).
// The descriptor sits at the rwmalloc base; start is the
// 128-aligned payload inside the same allocation.
struct rxHeapSuperBlockDescriptor {
    void* start;                       // 0x00
    uint32 size;                       // 0x08
    uint32 pad0C;                      // 0x0C
    rxHeapSuperBlockDescriptor* next;  // 0x10
};
VALIDATE_SIZE(rxHeapSuperBlockDescriptor, 0x18);
VALIDATE_OFFSET(rxHeapSuperBlockDescriptor, size, 0x8);
VALIDATE_OFFSET(rxHeapSuperBlockDescriptor, next, 0x10);

// p2heap.h:45 RxHeap (DWARF size 0x30).
struct RxHeap {
    uint32 superBlockSize;              // 0x00
    uint32 pad04;                       // 0x04
    rxHeapSuperBlockDescriptor* head;   // 0x08 newest first
    rxHeapBlockHeader* headBlock;       // 0x10
    rxHeapFreeBlock* freeBlocks;        // 0x18
    uint32 entriesAlloced;              // 0x20
    uint32 entriesUsed;                 // 0x24
    RwBool dirty;                       // 0x28
    uint32 pad2C;                       // 0x2C
};
VALIDATE_SIZE(RxHeap, 0x30);
VALIDATE_OFFSET(RxHeap, head, 0x8);
VALIDATE_OFFSET(RxHeap, headBlock, 0x10);
VALIDATE_OFFSET(RxHeap, freeBlocks, 0x18);
VALIDATE_OFFSET(RxHeap, entriesAlloced, 0x20);
VALIDATE_OFFSET(RxHeap, entriesUsed, 0x24);
VALIDATE_OFFSET(RxHeap, dirty, 0x28);

// p2heap.h:61 rxHeapBlockHeader (DWARF size 0x30), directly
// before the user pointer it describes.
struct rxHeapBlockHeader {
    rxHeapBlockHeader* prev;    // 0x00
    rxHeapBlockHeader* next;    // 0x08
    uint32 size;                // 0x10 usable bytes after hdr
    uint32 pad14;               // 0x14
    rxHeapFreeBlock* freeEntry; // 0x18 non-null iff free
    uint32 pad[4];              // 0x20
};
VALIDATE_SIZE(rxHeapBlockHeader, 0x30);
VALIDATE_OFFSET(rxHeapBlockHeader, next, 0x8);
VALIDATE_OFFSET(rxHeapBlockHeader, size, 0x10);
VALIDATE_OFFSET(rxHeapBlockHeader, freeEntry, 0x18);
VALIDATE_OFFSET(rxHeapBlockHeader, pad, 0x20);

// The 6 external p2heap.cpp functions (mangling TERAMATI);
// the 7th, static HeapFreeBlocksNewEntry, lives in
// P2Heap.cpp.
void RxHeapFree(RxHeap* heap, void* block);               // 0x27B4E0
void* RxHeapAlloc(RxHeap* heap, uint32 size);             // 0x27B74C
void* RxHeapRealloc(RxHeap* heap, void* block,
                    uint32 newSize, RwBool allowCopy);    // 0x27BA5C
RwBool _rxHeapReset(RxHeap* heap);                        // 0x27BC24
void RxHeapDestroy(RxHeap* heap);                         // 0x27BDA8
RxHeap* RxHeapCreate(uint32 size);                        // 0x27BE3C
