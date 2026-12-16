// RwResMem — RWMBR/SDK/src/plcore/resmem.cpp, 7/7 ledger
// symbols. See RwResMem.h for layouts and quirks. All branch
// conditions, comparison signedness and update order below
// mirror the arm64 disassembly (TERAMATI); helper factoring
// is INFERENSI (the original inlines Free/split into Realloc).
#include "RwResMem.h"

#include <cstdint>
#include <cstring>

namespace {
using Block = RwResHeapBlock;
constexpr uint32 kHeader = 0x30;

inline uint32 Round32(uint32 size) { return (size + 0x1F) & ~0x1Fu; }
inline Block* BlockOf(void* ptr) {
    return reinterpret_cast<Block*>(static_cast<uint8*>(ptr) - kHeader);
}
inline void* Payload(Block* b) {
    return reinterpret_cast<uint8*>(b) + kHeader;
}

// Split `b` (payload `b->size`, keeping `need`): remainder block
// after b's payload, merged with b's successor when that is
// free. Caller guarantees b->size > need + 0x40. Does not touch
// firstFree (callers differ, TERAMATI). Returns the remainder.
inline Block* SplitTail(Block* b, uint32 need) {
    Block* rem = reinterpret_cast<Block*>(
        reinterpret_cast<uint8*>(b) + kHeader + need);
    Block* next = b->next;
    if (next && !static_cast<uint8>(next->used)) {
        rem->next = next->next;
        rem->size = b->size - need + next->size;
    } else {
        rem->next = next;
        rem->size = b->size - need - kHeader;
    }
    rem->used = 0;
    b->next = rem;
    rem->prev = b;
    if (rem->next)
        rem->next->prev = rem;
    rem->heap = b->heap;
    b->size = need;
    return rem;
}
} // namespace

// 0x2826E4 (decl resmem.cpp:374, DWARF)
RwBool _rwResHeapInit(void* heapPtr, uint32 size) {
    auto heapAddr = reinterpret_cast<uintptr_t>(heapPtr);
    Block* first = reinterpret_cast<Block*>((heapAddr + 0x2F) & ~uintptr_t(0x1F));
    // 32-bit arithmetic on the low words, as in the original.
    uint32 blockSize = (static_cast<uint32>(heapAddr) + size) & ~0x1Fu;
    blockSize = blockSize - kHeader - static_cast<uint32>(
                                          reinterpret_cast<uintptr_t>(first));
    if (static_cast<int32>(blockSize) < 0x20)
        return 0;
    first->size = blockSize;
    first->used = 0;
    first->next = nullptr;
    first->prev = nullptr;
    first->heap = static_cast<RwResHeap*>(heapPtr);
    auto* heap = static_cast<RwResHeap*>(heapPtr);
    heap->first = first;
    heap->firstFree = first;
    return 1;
}

// 0x282728: unconditional TRUE, argument ignored.
RwBool _rwResHeapClose(void*) { return 1; }

// 0x282730
void _rwResHeapFree(void* ptr) {
    Block* block = BlockOf(ptr);
    RwResHeap* heap = block->heap;
    block->used = 0;
    Block* next = block->next;
    Block* prev = block->prev;
    if (!heap->firstFree || heap->firstFree > block)
        heap->firstFree = block;
    if (prev && !static_cast<uint8>(prev->used)) {
        prev->next = next;
        if (next)
            next->prev = prev;
        prev->size += block->size + kHeader;
        block = prev;
    }
    if (next && !static_cast<uint8>(next->used)) {
        block->next = next->next;
        if (next->next)
            next->next->prev = block;
        block->size += next->size + kHeader;
    }
}

// 0x2827BC (decl resmem.cpp:536, DWARF): best-fit from firstFree.
void* _rwResHeapAlloc(void* heapPtr, uint32 size) {
    auto* heap = static_cast<RwResHeap*>(heapPtr);
    if (!heap->firstFree)
        return nullptr;
    uint32 need = Round32(size);
    Block* best = nullptr;
    for (Block* b = heap->firstFree; b; b = b->next) {
        if (static_cast<uint8>(b->used) || b->size < need)
            continue;
        if (!best || b->size < best->size)
            best = b;
    }
    if (!best)
        return nullptr;
    if (best->size > need + 0x40)
        SplitTail(best, need);
    if (best == heap->firstFree) {
        Block* b = best;
        do {
            b = b->next;
            heap->firstFree = b;
        } while (b && static_cast<uint8>(b->used));
    }
    best->used = 1;
    return Payload(best);
}

// 0x2828C8: unchecked 32-bit product, memset only on success.
void* _rwResHeapCalloc(void* heap, uint32 num, uint32 size) {
    uint32 total = num * size;
    void* ptr = _rwResHeapAlloc(heap, total);
    if (ptr)
        std::memset(ptr, 0, total);
    return ptr;
}

// 0x282908
void* _rwResHeapRealloc(void* ptr, uint32 size) {
    Block* block = BlockOf(ptr);
    uint32 oldSize = block->size;
    uint32 need = Round32(size);
    if (need <= oldSize) {
        if (oldSize > need + 0x40) {
            Block* rem = SplitTail(block, need);
            RwResHeap* heap = block->heap;
            if (!heap->firstFree || rem < heap->firstFree)
                heap->firstFree = rem;
        }
        return ptr;
    }
    uint32 delta = need - oldSize;
    Block* next = block->next;
    uint32 avail = (next && !static_cast<uint8>(next->used))
                       ? next->size + kHeader
                       : 0;
    if (avail < delta) {
        void* fresh = _rwResHeapAlloc(block->heap, need);
        if (!fresh)
            return nullptr;
        std::memcpy(fresh, ptr, oldSize);
        _rwResHeapFree(ptr);
        return fresh;
    }
    RwResHeap* heap = block->heap;
    if (delta + 0x40 < avail) {
        // Grow, splitting the free successor's tail off.
        Block* rem = reinterpret_cast<Block*>(
            static_cast<uint8*>(ptr) + need);
        rem->next = next->next;
        rem->prev = block;
        rem->heap = heap;
        rem->size = avail - delta - kHeader;
        rem->used = 0;
        if (heap->firstFree == next)
            heap->firstFree = rem;
        block->next = rem;
        if (rem->next)
            rem->next->prev = rem;
        block->size = need;
    } else {
        // Grow, consuming the free successor whole (slack kept).
        if (heap->firstFree == next) {
            Block* b = next;
            do {
                b = b->next;
                heap->firstFree = b;
            } while (b && static_cast<uint8>(b->used));
        }
        block->next = next->next;
        if (block->next)
            block->next->prev = block;
        block->size = oldSize + avail;
    }
    return ptr;
}

// 0x282BE0 (decl resmem.cpp:833, DWARF)
RwBool _rwResHeapGetStats(void* heapPtr, uint32* totalUsed,
                          uint32* totalFree, uint32* maxUsed,
                          uint32* maxFree, uint32* minUsed,
                          uint32* minFree) {
    *totalUsed = 0;
    *totalFree = 0;
    *maxUsed = 0;
    *maxFree = 0;
    *minUsed = 0xFFFFFFFFu;
    *minFree = 0xFFFFFFFFu;
    auto* heap = static_cast<RwResHeap*>(heapPtr);
    for (Block* b = heap->first; b; b = b->next) {
        if (static_cast<uint8>(b->used)) {
            *totalUsed += b->size;
            if (b->size < *minUsed)
                *minUsed = b->size;
            if (b->size > *maxUsed)
                *maxUsed = b->size;
        } else {
            *totalFree += b->size;
            if (b->size < *minFree)
                *minFree = b->size;
            if (b->size > *maxFree)
                *maxFree = b->size;
        }
    }
    return 1;
}
