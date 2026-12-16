#pragma once

#include "../../core/Types.h"

// RwResMem — original RWMBR/SDK/src/plcore/resmem.cpp.
// All 7 ledger symbols of that TU (0x2826E4..0x282C94) are
// reimplemented in RwResMem.cpp from the arm64 disassembly +
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11;
// note: the samptest copy on disk at work time hashed
// ab39a4ce...3355 and was 1024 bytes smaller, but all 7 symbol
// addresses/sizes and DWARF decl lines matched the ledger
// exactly — flagged for the coordinator, BELUM TERBUKTI that
// the differing bytes touch this TU). Status: reversed, NOT
// yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (ledger/disassembly/
// DWARF/nm of the target) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// This header is the canonical definition of the resmem heap
// and block layouts (offsets TERAMATI from disassembly; member
// names INFERENSI — DWARF children not dumped). The heap is a
// caller-owned arena: RwResHeap (0x10) sits at the arena base
// passed to _rwResHeapInit, blocks (0x30 header + payload)
// form a doubly-linked list in address order, payloads are
// 32-byte rounded and returned at block+0x30.
//
// Quirks preserved (TERAMATI, details in RwResMem.cpp):
// - Init aligns the first block up to 32 and the arena end
//   down to 32 (32-bit arithmetic on the low words), fails
//   (FALSE, heap untouched) when the first block payload
//   would be < 0x20 as a signed comparison.
// - Alloc is best-fit (strictly smallest sufficient free
//   block, scanning from firstFree), splits only when
//   blockSize > need + 0x40 (unsigned), merging the remainder
//   with a free successor; allocating the firstFree block
//   advances firstFree past used blocks. Size 0 allocates a
//   zero-size block; size rounding wraps in 32 bits.
// - Calloc's num*size product wraps in 32 bits, unchecked.
// - Free coalesces both neighbours and lowers firstFree to
//   the freed/merged block if it is earlier (or null).
// - Realloc grows into a free successor (splitting only when
//   delta + 0x40 < available, else consuming it whole and
//   keeping the slack in size), shrinks by splitting only
//   when old > need + 0x40, otherwise copies oldSize bytes to
//   a fresh Alloc and frees the old block in place; failure
//   returns null with the old block untouched. There is no
//   null/zero special case: Realloc(ptr, 0) just shrinks.
// - GetStats sums payload sizes only (headers excluded),
//   seeds both minima to 0xFFFFFFFF, dereferences all six
//   out-pointers unconditionally, returns TRUE always.
// - Close is a no-op returning TRUE.

using RwBool = int32; // bacore.h RenderWare boolean

struct RwResHeapBlock;

// Heap header at the arena base (size 0x10, TERAMATI).
struct RwResHeap {
    RwResHeapBlock* first;     // 0x00 first block (GetStats)
    RwResHeapBlock* firstFree; // 0x08 Alloc scan start
};
VALIDATE_SIZE(RwResHeap, 0x10);
VALIDATE_OFFSET(RwResHeap, first, 0x0);
VALIDATE_OFFSET(RwResHeap, firstFree, 0x8);

// Block header, payload at +0x30 (size 0x30, TERAMATI).
struct RwResHeapBlock {
    RwResHeap* heap;       // 0x00 owning heap
    RwResHeapBlock* next;  // 0x08
    RwResHeapBlock* prev;  // 0x10
    uint32 size;           // 0x18 payload size (32-rounded)
    uint32 used;           // 0x1C 0 free / 1 used (byte tested)
    uint8 reserved[0x10];  // 0x20 untouched by this TU
};
VALIDATE_SIZE(RwResHeapBlock, 0x30);
VALIDATE_OFFSET(RwResHeapBlock, heap, 0x0);
VALIDATE_OFFSET(RwResHeapBlock, next, 0x8);
VALIDATE_OFFSET(RwResHeapBlock, prev, 0x10);
VALIDATE_OFFSET(RwResHeapBlock, size, 0x18);
VALIDATE_OFFSET(RwResHeapBlock, used, 0x1C);

// --- resmem.cpp API (addresses/sizes TERAMATI) -------------------
RwBool _rwResHeapInit(void* heap, uint32 size);   // 0x2826E4, 68
RwBool _rwResHeapClose(void* heap);               // 0x282728, 8
void _rwResHeapFree(void* ptr);                   // 0x282730, 140
void* _rwResHeapAlloc(void* heap, uint32 size);   // 0x2827BC, 268
void* _rwResHeapCalloc(void* heap, uint32 num,
                       uint32 size);              // 0x2828C8, 64
void* _rwResHeapRealloc(void* ptr, uint32 size);  // 0x282908, 728
RwBool _rwResHeapGetStats(void* heap, uint32* totalUsed,
                          uint32* totalFree, uint32* maxUsed,
                          uint32* maxFree, uint32* minUsed,
                          uint32* minFree);       // 0x282BE0, 180
