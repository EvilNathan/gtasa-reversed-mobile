// P2Heap — RWMBR/SDK/src/pipe/p2/p2heap.cpp, see P2Heap.h
// for layouts and quirks. Status: reversed, NOT verified
// on device.
#include "P2Heap.h"

#include <cstring>

// External RenderWare calls (not reversed in this TU;
// signatures TERAMATI from mangling/DWARF).
int32 _rwerror(int32 code, ...);   // _Z8_rwerroriz
void RwErrorSet(RwError* error);   // _Z10RwErrorSetP7RwError

namespace {

// RwGlobals fields by TERAMATI offset: stringFuncs.sprintf
// +0x1D0, memoryFuncs +0x248 (full layout elsewhere).
RwMemoryFunctions& MemoryFuncs() {
    return *reinterpret_cast<RwMemoryFunctions*>(
        static_cast<char*>(RwEngineInstance) + 0x248);
}
using SprintfFn = int32 (*)(char*, const char*, ...);
SprintfFn EngineSprintf() {
    return *reinterpret_cast<SprintfFn*>(
        static_cast<char*>(RwEngineInstance) + 0x1D0);
}

void SetAllocError(uint64 size) {
    RwError error;
    error.pluginID = 0;
    error.errorCode =
        _rwerror(static_cast<int32>(0x80000013u), size);
    RwErrorSet(&error);
}

rxHeapBlockHeader* HeaderOf(void* block) {
    return reinterpret_cast<rxHeapBlockHeader*>(
        static_cast<char*>(block) - 0x30);
}
void* UserOf(rxHeapBlockHeader* hdr) {
    return reinterpret_cast<char*>(hdr) + 0x30;
}
rxHeapBlockHeader* TailOf(rxHeapSuperBlockDescriptor* desc) {
    return reinterpret_cast<rxHeapBlockHeader*>(
        static_cast<char*>(desc->start) + desc->size - 0x30);
}

// Swap-with-last removal from heap->freeBlocks (inlined in
// the original at every call site).
void RemoveFreeEntry(RxHeap* heap, rxHeapFreeBlock* entry) {
    rxHeapFreeBlock* last =
        &heap->freeBlocks[heap->entriesUsed - 1];
    if (last != entry) {
        *entry = *last;
        entry->ptr->freeEntry = entry;
    }
    heap->entriesUsed--;
}

// Lay out a fresh superblock: sentinel header at start, one
// free block header at start+0x30, sentinel at end-0x30.
// The tail sentinel's pad receives the head sentinel's old
// pad bytes; head/mid pads are left untouched (TERAMATI).
void InitSuperBlock(rxHeapSuperBlockDescriptor* desc,
                    rxHeapFreeBlock* entry) {
    char* start = static_cast<char*>(desc->start);
    rxHeapBlockHeader* head =
        reinterpret_cast<rxHeapBlockHeader*>(start);
    rxHeapBlockHeader* mid =
        reinterpret_cast<rxHeapBlockHeader*>(start + 0x30);
    rxHeapBlockHeader* tail = TailOf(desc);
    uint32 savedPad[4];
    std::memcpy(savedPad, head->pad, sizeof(savedPad));
    head->freeEntry = nullptr;
    head->size = 0;
    head->prev = nullptr;
    head->next = nullptr;
    std::memcpy(tail->pad, savedPad, sizeof(savedPad));
    tail->size = 0;
    tail->freeEntry = nullptr;
    tail->prev = nullptr;
    tail->next = nullptr;
    mid->prev = head;
    mid->next = tail;
    head->next = mid;
    tail->prev = mid;
    mid->size = static_cast<uint32>(
        reinterpret_cast<char*>(tail) - (start + 0x60));
    mid->freeEntry = entry;
    entry->ptr = mid;
    entry->size = mid->size;
}

// Chain desc's block list after prevDesc's tail sentinel.
void LinkAfterSuperBlock(rxHeapSuperBlockDescriptor* prevDesc,
                         rxHeapSuperBlockDescriptor* desc) {
    rxHeapBlockHeader* prevTail = TailOf(prevDesc);
    rxHeapBlockHeader* head =
        reinterpret_cast<rxHeapBlockHeader*>(desc->start);
    prevTail->next = head;
    head->prev = prevTail;
}

// Hand out aligned bytes from a free entry: split off the
// tail as a new free block only when the remainder exceeds
// 0xFF, else consume the entry whole (size unchanged).
void* AllocFromEntry(RxHeap* heap, rxHeapFreeBlock* entry,
                     uint32 aligned) {
    rxHeapBlockHeader* hdr = entry->ptr;
    if (entry->size - aligned > 0xFF) {
        rxHeapBlockHeader* rest =
            reinterpret_cast<rxHeapBlockHeader*>(
                static_cast<char*>(UserOf(hdr)) + aligned);
        rest->size = entry->size - aligned - 0x30;
        rest->freeEntry = entry;
        rest->prev = hdr;
        rest->next = hdr->next;
        hdr->size = aligned;
        hdr->next = rest;
        if (rest->next)
            rest->next->prev = rest;
        entry->ptr = rest;
        entry->size = rest->size;
    } else {
        RemoveFreeEntry(heap, entry);
    }
    hdr->freeEntry = nullptr;
    return UserOf(hdr);
}

} // namespace

// 0x27B670. Static in the original (_ZL...); used/noinline
// keeps the symbol emitted at -O2/-O3.
static __attribute__((used, noinline)) rxHeapFreeBlock*
HeapFreeBlocksNewEntry(RxHeap* heap) {
    uint32 entriesUsed = heap->entriesUsed;
    rxHeapFreeBlock* freeBlocks = heap->freeBlocks;
    if (heap->entriesAlloced <= entriesUsed) {
        heap->entriesAlloced += 0x20;
        rxHeapFreeBlock* grown =
            static_cast<rxHeapFreeBlock*>(
                MemoryFuncs().rwrealloc(
                    freeBlocks,
                    static_cast<uint64>(heap->entriesAlloced)
                        << 4));
        if (grown) {
            if (entriesUsed && freeBlocks != grown) {
                for (uint32 i = 0; i < entriesUsed; i++)
                    grown[i].ptr->freeEntry = &grown[i];
            }
            freeBlocks = grown;
            heap->freeBlocks = grown;
        } else {
            SetAllocError(
                static_cast<uint64>(heap->entriesAlloced)
                << 4);
            heap->entriesAlloced -= 0x20;
            // Quirk: with an old array present the original
            // still returns the out-of-capacity next entry.
            if (!freeBlocks)
                return nullptr;
        }
    }
    rxHeapFreeBlock* entry = &freeBlocks[entriesUsed];
    heap->entriesUsed = entriesUsed + 1;
    return entry;
}

// 0x27B4E0
void RxHeapFree(RxHeap* heap, void* block) {
    rxHeapBlockHeader* blockHdr = HeaderOf(block);
    rxHeapBlockHeader* prev = blockHdr->prev;
    RwBool mergeBack = prev && prev->freeEntry;
    rxHeapBlockHeader* next = blockHdr->next;
    RwBool mergeFwd = next && next->freeEntry;
    if (mergeBack && mergeFwd) {
        RemoveFreeEntry(heap, next->freeEntry);
        prev->size += blockHdr->size + next->size + 0x60;
        prev->freeEntry->size = prev->size;
        prev->next = next->next;
        if (next->next)
            next->next->prev = prev;
    } else if (mergeFwd) {
        blockHdr->size += next->size + 0x30;
        blockHdr->freeEntry = next->freeEntry;
        blockHdr->freeEntry->ptr = blockHdr;
        blockHdr->freeEntry->size = blockHdr->size;
        blockHdr->next = next->next;
        if (next->next)
            next->next->prev = blockHdr;
    } else if (mergeBack) {
        prev->size += blockHdr->size + 0x30;
        prev->freeEntry->size = prev->size;
        prev->next = next;
        if (next)
            next->prev = prev;
    } else {
        rxHeapFreeBlock* freeEntry =
            HeapFreeBlocksNewEntry(heap);
        if (freeEntry) {
            freeEntry->ptr = blockHdr;
            freeEntry->size = blockHdr->size;
            blockHdr->freeEntry = freeEntry;
        }
    }
}

// 0x27B74C
void* RxHeapAlloc(RxHeap* heap, uint32 size) {
    uint32 aligned = (size + 0x1F) & ~0x1Fu;
    // First fit scanning from the last entry down. No
    // entriesUsed == 0 guard in the original: the scan
    // starts at freeBlocks[-1] and --n wraps (TERAMATI).
    uint32 n = heap->entriesUsed;
    rxHeapFreeBlock* entry = &heap->freeBlocks[n - 1];
    while (entry->size < aligned) {
        entry--;
        if (--n == 0)
            goto grow;
    }
    heap->dirty = 1;
    return AllocFromEntry(heap, entry, aligned);

grow:
    uint32 need = aligned + 0x90;
    uint32 superSize =
        need < heap->superBlockSize ? heap->superBlockSize
                                    : need;
    rxHeapSuperBlockDescriptor* desc =
        static_cast<rxHeapSuperBlockDescriptor*>(
            MemoryFuncs().rwmalloc(
                static_cast<uint64>(superSize) + 0x97));
    if (!desc) {
        SetAllocError(aligned);
        return nullptr;
    }
    desc->start = reinterpret_cast<void*>(
        (reinterpret_cast<uintptr_t>(desc) + 0x97) &
        ~uintptr_t(0x7F));
    desc->size = superSize;
    desc->next = nullptr;
    rxHeapSuperBlockDescriptor* oldHead = heap->head;
    rxHeapFreeBlock* newEntry = HeapFreeBlocksNewEntry(heap);
    if (!newEntry) {
        MemoryFuncs().rwfree(desc);
        SetAllocError(aligned);
        return nullptr;
    }
    InitSuperBlock(desc, newEntry);
    if (oldHead)
        LinkAfterSuperBlock(oldHead, desc);
    desc->next = heap->head;
    heap->head = desc;
    // Dead debug sprintf into a stack buffer (TERAMATI).
    uint32 total = 0;
    for (rxHeapSuperBlockDescriptor* iter = desc; iter;
         iter = iter->next)
        total += iter->size;
    char buffer[256];
    EngineSprintf()(buffer,
                    "Heap resized from %d to %d bytes",
                    static_cast<int32>(total - superSize),
                    static_cast<int32>(total));
    heap->dirty = 1;
    return AllocFromEntry(heap, newEntry, aligned);
}

// 0x27BA5C. allowCopy is never read (TERAMATI quirk).
void* RxHeapRealloc(RxHeap* heap, void* block,
                    uint32 newSize, RwBool /*allowCopy*/) {
    rxHeapBlockHeader* blockHdr = HeaderOf(block);
    uint32 aligned = (newSize + 0x1F) & ~0x1Fu;
    int32 delta =
        static_cast<int32>(aligned - blockHdr->size);
    if (delta >= 1) {
        rxHeapBlockHeader* next = blockHdr->next;
        if (next && next->freeEntry &&
            static_cast<uint64>(next->size) + 0x30 >=
                static_cast<uint32>(delta)) {
            uint32 total =
                blockHdr->size + next->size + 0x30;
            if (total - aligned > 0xFF) {
                rxHeapBlockHeader* rest =
                    reinterpret_cast<rxHeapBlockHeader*>(
                        static_cast<char*>(block) + aligned);
                rest->freeEntry = next->freeEntry;
                rest->prev = blockHdr;
                rest->size =
                    next->size - static_cast<uint32>(delta);
                rest->next = next->next;
                if (rest->next)
                    rest->next->prev = rest;
                blockHdr->size = aligned;
                blockHdr->next = rest;
                rest->freeEntry->ptr = rest;
                rest->freeEntry->size = rest->size;
            } else {
                RemoveFreeEntry(heap, next->freeEntry);
                blockHdr->size = total;
                blockHdr->next = next->next;
                if (next->next)
                    next->next->prev = blockHdr;
            }
            return block;
        }
        void* result = RxHeapAlloc(heap, aligned);
        if (!result) {
            SetAllocError(aligned);
            return nullptr;
        }
        std::memcpy(result, block, blockHdr->size);
        RxHeapFree(heap, block);
        return result;
    }
    if (delta > -0x100)
        return block;
    rxHeapFreeBlock* entry = HeapFreeBlocksNewEntry(heap);
    if (!entry)
        return block;
    rxHeapBlockHeader* rest =
        reinterpret_cast<rxHeapBlockHeader*>(
            static_cast<char*>(block) + aligned);
    rest->size = static_cast<uint32>(-0x30 - delta);
    rest->freeEntry = entry;
    rest->prev = blockHdr;
    rest->next = blockHdr->next;
    blockHdr->size = aligned;
    blockHdr->next = rest;
    if (rest->next)
        rest->next->prev = rest;
    entry->ptr = rest;
    entry->size = rest->size;
    return block;
}

// 0x27BC24
RwBool _rxHeapReset(RxHeap* heap) {
    heap->entriesUsed = 0;
    // Order quirk: head->next .. tail first, head last, so
    // headBlock ends up at the second-newest superblock.
    rxHeapSuperBlockDescriptor* prev = nullptr;
    for (rxHeapSuperBlockDescriptor* iter = heap->head->next;
         iter; iter = iter->next) {
        rxHeapFreeBlock* entry =
            HeapFreeBlocksNewEntry(heap);
        if (!entry)
            return 0;
        InitSuperBlock(iter, entry);
        if (prev)
            LinkAfterSuperBlock(prev, iter);
        else
            heap->headBlock =
                reinterpret_cast<rxHeapBlockHeader*>(
                    iter->start);
        prev = iter;
    }
    rxHeapSuperBlockDescriptor* head = heap->head;
    rxHeapFreeBlock* entry = HeapFreeBlocksNewEntry(heap);
    if (!entry)
        return 0;
    InitSuperBlock(head, entry);
    if (prev)
        LinkAfterSuperBlock(prev, head);
    else
        heap->headBlock =
            reinterpret_cast<rxHeapBlockHeader*>(head->start);
    heap->dirty = 0;
    return 1;
}

// 0x27BDA8
void RxHeapDestroy(RxHeap* heap) {
    if (!heap)
        return;
    if (heap->freeBlocks) {
        MemoryFuncs().rwfree(heap->freeBlocks);
        heap->freeBlocks = nullptr;
    }
    rxHeapSuperBlockDescriptor* superBlock = heap->head;
    while (superBlock) {
        rxHeapSuperBlockDescriptor* next = superBlock->next;
        MemoryFuncs().rwfree(superBlock);
        superBlock = next;
    }
    MemoryFuncs().rwfree(heap);
}

// 0x27BE3C
RxHeap* RxHeapCreate(uint32 size) {
    RxHeap* heap = static_cast<RxHeap*>(
        MemoryFuncs().rwmalloc(sizeof(RxHeap)));
    if (!heap)
        return nullptr;
    uint32 superSize = size > 0x400 ? size : 0x400;
    superSize = (superSize + 0x1F) & ~0x1Fu;
    if (superSize <= 0xB0)
        superSize = 0xB0;
    rxHeapSuperBlockDescriptor* desc =
        static_cast<rxHeapSuperBlockDescriptor*>(
            MemoryFuncs().rwmalloc(
                static_cast<uint64>(superSize) + 0x97));
    if (!desc) {
        MemoryFuncs().rwfree(heap);
        return nullptr;
    }
    desc->start = reinterpret_cast<void*>(
        (reinterpret_cast<uintptr_t>(desc) + 0x97) &
        ~uintptr_t(0x7F));
    desc->size = superSize;
    desc->next = nullptr;
    heap->superBlockSize = superSize;
    heap->head = desc;
    heap->freeBlocks = nullptr;
    heap->entriesAlloced = 0;
    heap->entriesUsed = 0;
    heap->dirty = 1;
    // headBlock/pads deliberately uninitialized (TERAMATI);
    // _rxHeapReset fills headBlock.
    if (_rxHeapReset(heap))
        return heap;
    MemoryFuncs().rwfree(desc);
    MemoryFuncs().rwfree(heap);
    return nullptr;
}
