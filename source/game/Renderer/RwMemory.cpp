// RwMemory — RWMBR/SDK/src/plcore/bamemory.cpp, see
// RwMemory.h for layouts, statics and quirks. Status:
// reversed, NOT verified on device.
#include "RwMemory.h"

#include <cstdlib>
#include <cstring>

// TU statics (addresses TERAMATI via nm; names are the
// original file-static symbols).
static RwBool FreeListsEnabled = 1;       // 0x85AC60
static RwLinkList _freeListList;          // 0x89A880
static RwFreeList* _masterFreeListPtr;    // 0x89A890
static RwFreeList _masterFreeList;        // 0x89A898

namespace {

// RwGlobals fields by TERAMATI offset (full layout in
// RwDevice.h, not includable here — see RwMemory.h).
RwMemoryFunctions& MemoryFuncs() {
    return *reinterpret_cast<RwMemoryFunctions*>(
        static_cast<char*>(RwEngineInstance) + 0x248);
}
using MemoryAllocFn = void* (*)(RwFreeList* freeList);
using MemoryFreeFn = RwFreeList* (*)(RwFreeList* freeList,
                                     void* entry);
MemoryAllocFn MemoryAlloc() {
    return *reinterpret_cast<MemoryAllocFn*>(
        static_cast<char*>(RwEngineInstance) + 0x268);
}
MemoryFreeFn MemoryFree() {
    return *reinterpret_cast<MemoryFreeFn*>(
        static_cast<char*>(RwEngineInstance) + 0x270);
}

void LinkRemove(RwLLLink* link) {
    link->next->prev = link->prev;
    link->prev->next = link->next;
}
void LinkInsertHead(RwLLLink* head, RwLLLink* link) {
    link->next = head->next;
    link->prev = head;
    head->next->prev = link;
    head->next = link;
}

// Frees the RwFreeList struct itself unless flags bit0
// (in-place storage). Heap structs come from the master
// list, so they go back through memoryFree — except the
// master list's own struct and the no-master-yet case,
// which use rwfree directly (TERAMATI in Destroy, the
// FreeListCreate failure path and _rwMemoryClose).
void FreeFreeListStruct(RwFreeList* freeList) {
    if (freeList->flags & 1)
        return;
    if (_masterFreeListPtr && _masterFreeListPtr != freeList)
        MemoryFree()(_masterFreeListPtr, freeList);
    else
        MemoryFuncs().rwfree(freeList);
}

void FreeAllBlocks(RwFreeList* freeList) {
    RwLLLink* lastLink = &freeList->blockList.link;
    RwLLLink* link = lastLink->next;
    while (link != lastLink) {
        RwLLLink* next = link->next;
        LinkRemove(link);
        MemoryFuncs().rwfree(link);
        link = next;
    }
}

// Sum of the occupancy bitmap; zero means the block is
// empty (the original unrolls this by hand).
uint32 BitmapSum(const uint8* heap, uint32 heapSize) {
    uint32 sum = 0;
    for (uint32 i = 0; i < heapSize; ++i)
        sum += heap[i];
    return sum;
}

// First entry of a block: align_up(block + 0x10 + heapSize,
// alignment), recomputed from the live fields at every use
// in the original.
char* EntriesBase(const RwFreeList* freeList, char* dataBlock) {
    const uintptr_t alignment = freeList->alignment;
    return reinterpret_cast<char*>(
        (reinterpret_cast<uintptr_t>(dataBlock) + alignment - 1) &
        ~uintptr_t(alignment - 1));
}

} // namespace

void _rwFreeListEnable(RwBool enabled) { // 0x27F2C0
    FreeListsEnabled = enabled;
}

// File-static (0x27F2D8). blocks is the preallocate count;
// freeList is optional in-place storage for the struct.
static RwFreeList* FreeListCreate(uint32 entrySize,
                                  uint32 entriesPerBlock,
                                  uint32 alignment, uint32 blocks,
                                  RwFreeList* freeList) {
    if (!FreeListsEnabled)
        blocks = 0;
    if (!alignment)
        alignment = 4;
    if (freeList) {
        freeList->flags = 3;
    } else {
        if (_masterFreeListPtr)
            freeList = static_cast<RwFreeList*>(
                MemoryAlloc()(_masterFreeListPtr));
        else
            freeList = static_cast<RwFreeList*>(
                MemoryFuncs().rwmalloc(sizeof(RwFreeList)));
        if (!freeList)
            return nullptr;
        freeList->flags = 2;
    }
    const uint32 alignedEntrySize =
        (entrySize + alignment - 1) & (0u - alignment);
    freeList->entrySize = alignedEntrySize;
    freeList->entriesPerBlock = static_cast<int32>(entriesPerBlock);
    const uint32 heapSize =
        ((entriesPerBlock + 15) >> 3) & 0x1FFFFFFEu;
    freeList->heapSize = heapSize;
    freeList->alignment = alignment;
    freeList->blockList.link.next = &freeList->blockList.link;
    freeList->blockList.link.prev = &freeList->blockList.link;
    while (blocks) {
        void* block = MemoryFuncs().rwmalloc(
            static_cast<size_t>(heapSize) + alignment +
            alignedEntrySize * entriesPerBlock + 15);
        if (!block) {
            // Quirk: storage keeps its written fields and is
            // never registered; heap structs are freed.
            FreeAllBlocks(freeList);
            FreeFreeListStruct(freeList);
            return nullptr;
        }
        LinkInsertHead(&freeList->blockList.link,
                       static_cast<RwLLLink*>(block));
        std::memset(static_cast<char*>(block) + 0x10, 0, heapSize);
        --blocks;
    }
    LinkInsertHead(&_freeListList.link, &freeList->link);
    return freeList;
}

RwFreeList* RwFreeListCreate(int32 entrySize,
                             int32 entriesPerBlock,
                             int32 alignment) { // 0x27F2CC
    return FreeListCreate(static_cast<uint32>(entrySize),
                          static_cast<uint32>(entriesPerBlock),
                          static_cast<uint32>(alignment), 1,
                          nullptr);
}

RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPreallocate,
    RwFreeList* inPlaceSpaceForFreeListStruct) { // 0x27F4A8
    return FreeListCreate(
        static_cast<uint32>(entrySize),
        static_cast<uint32>(entriesPerBlock),
        static_cast<uint32>(alignment),
        static_cast<uint32>(numBlocksToPreallocate),
        inPlaceSpaceForFreeListStruct);
}

RwBool RwFreeListDestroy(RwFreeList* freeList) { // 0x27F4AC
    LinkRemove(&freeList->link);
    FreeAllBlocks(freeList);
    FreeFreeListStruct(freeList);
    return 1;
}

void RwFreeListSetFlags(RwFreeList* freeList,
                        uint32 flags) { // 0x27F568
    freeList->flags |= flags & ~1u;
}

uint32 RwFreeListGetFlags(RwFreeList* freeList) { // 0x27F57C
    return freeList->flags;
}

void* _rwFreeListAllocReal(RwFreeList* freeList) { // 0x27F584
    const uint32 heapSize = freeList->heapSize;
    RwLLLink* lastLink = &freeList->blockList.link;
    for (RwLLLink* link = lastLink->next; link != lastLink;
         link = link->next) {
        if (!heapSize)
            continue;
        int32 checkEntries = freeList->entriesPerBlock;
        uint8* heap = reinterpret_cast<uint8*>(link) + 0x10;
        char* dataBlock = reinterpret_cast<char*>(heap) + heapSize;
        uint32 entryBase = 0;
        for (uint32 i = 0; i < heapSize; ++i, entryBase += 8) {
            const uint8 heapElement = heap[i];
            if (heapElement == 0xFF) {
                checkEntries -= 8;
                continue;
            }
            if (!checkEntries)
                continue;
            for (uint32 j = 0;; ++j) {
                const uint8 mask = static_cast<uint8>(0x80u >> j);
                if (!(mask & heapElement)) {
                    heap[i] = static_cast<uint8>(heapElement | mask);
                    void* freeEntry =
                        EntriesBase(freeList, dataBlock) +
                        (freeList->entrySize * entryBase +
                         j * freeList->entrySize);
                    if (freeEntry)
                        return freeEntry;
                    // Null entry (only via a wrapped base):
                    // bit stays set, scan moves on (quirk).
                    checkEntries -= static_cast<int32>(j);
                    break;
                }
                if (static_cast<int32>(j) == checkEntries - 1) {
                    checkEntries -= static_cast<int32>(j) + 1;
                    break;
                }
                if (j + 1 >= 8) {
                    checkEntries -= 8;
                    break;
                }
            }
        }
    }
    void* block = MemoryFuncs().rwmalloc(
        static_cast<size_t>(heapSize) +
        freeList->entrySize *
            static_cast<uint32>(freeList->entriesPerBlock) +
        freeList->alignment + 15);
    if (!block)
        return nullptr;
    std::memset(static_cast<char*>(block) + 0x10, 0, heapSize);
    LinkInsertHead(lastLink, static_cast<RwLLLink*>(block));
    static_cast<uint8*>(block)[0x10] = 0x80;
    return EntriesBase(freeList,
                       static_cast<char*>(block) + 0x10 + heapSize);
}

RwFreeList* _rwFreeListFreeReal(RwFreeList* freeList,
                                void* entry) { // 0x27F6F8
    RwLLLink* lastLink = &freeList->blockList.link;
    for (RwLLLink* link = lastLink->next; link != lastLink;
         link = link->next) {
        const uint32 heapSize = freeList->heapSize;
        uint8* heap = reinterpret_cast<uint8*>(link) + 0x10;
        char* dataBlock = reinterpret_cast<char*>(heap) + heapSize;
        if (dataBlock > static_cast<char*>(entry))
            continue;
        char* end = dataBlock +
                    freeList->entrySize *
                        static_cast<uint32>(
                            freeList->entriesPerBlock);
        if (end < static_cast<char*>(entry))
            continue;
        const uint32 entryIndex = static_cast<uint32>(
            (static_cast<char*>(entry) - dataBlock) /
            static_cast<int64>(freeList->entrySize));
        heap[(entryIndex >> 3) & 0x1FFFFFFFu] &=
            static_cast<uint8>(~(0x80u >> (entryIndex & 7)));
        if (!(freeList->flags & 2))
            return freeList;
        if (BitmapSum(heap, heapSize))
            return freeList;
        // Empty block: freed unless it is the only block.
        if (link == lastLink->next && link->next == lastLink)
            return freeList;
        LinkRemove(link);
        MemoryFuncs().rwfree(link);
        return freeList;
    }
    return nullptr;
}

int32 RwFreeListPurge(RwFreeList* freeList) { // 0x27F848
    RwLLLink* lastLink = &freeList->blockList.link;
    RwLLLink* link = lastLink->next;
    if (link == lastLink)
        return 0;
    const uint32 heapSize = freeList->heapSize;
    uint32 blocksFreed = 0;
    for (;;) {
        RwLLLink* block = link;
        LinkRemove(block);
        if (lastLink->next == lastLink) {
            // Last remaining block is always kept.
            LinkInsertHead(lastLink, block);
            break;
        }
        link = block->next;
        if (BitmapSum(reinterpret_cast<uint8*>(block) + 0x10,
                      heapSize)) {
            // Occupied: back in at the head (order quirk).
            LinkInsertHead(lastLink, block);
        } else {
            MemoryFuncs().rwfree(block);
            ++blocksFreed;
        }
        if (link == lastLink)
            break;
    }
    return static_cast<int32>(freeList->entrySize * blocksFreed);
}

RwFreeList* RwFreeListForAllUsed(RwFreeList* freeList,
                                 RwFreeListCallBack fpCallBack,
                                 void* pData) { // 0x27F99C
    RwLLLink* lastLink = &freeList->blockList.link;
    RwLLLink* link = lastLink->next;
    if (link == lastLink)
        return freeList;
    const uint32 heapSize = freeList->heapSize;
    for (;;) {
        uint8* heapCopy =
            static_cast<uint8*>(MemoryFuncs().rwmalloc(heapSize));
        if (!heapCopy)
            return nullptr;
        std::memcpy(heapCopy, reinterpret_cast<char*>(link) + 0x10,
                    heapSize);
        RwLLLink* nextLink = link->next;
        char* dataBlock =
            reinterpret_cast<char*>(link) + 0x10 + heapSize;
        uint32 entryIndex = 7;
        for (uint32 i = 0; i < heapSize; ++i, entryIndex += 8) {
            const uint8 heapElement = heapCopy[i];
            if (!heapElement)
                continue;
            for (int32 bit = 7; bit >= 0; --bit) {
                if (!(heapElement & (1u << bit)))
                    continue;
                void* entry =
                    EntriesBase(freeList, dataBlock) +
                    freeList->entrySize *
                        (entryIndex - static_cast<uint32>(bit));
                fpCallBack(entry, pData);
            }
        }
        MemoryFuncs().rwfree(heapCopy);
        link = nextLink;
        if (link == lastLink)
            break;
    }
    return freeList;
}

int32 RwFreeListPurgeAllFreeLists() { // 0x27FC38
    int32 memoryFreed = 0;
    RwLLLink* end = &_freeListList.link;
    for (RwLLLink* cur = end->next; cur != end; cur = cur->next) {
        RwFreeList* freeList = reinterpret_cast<RwFreeList*>(
            reinterpret_cast<char*>(cur) - 0x28);
        const int32 thisMemoryFreed = RwFreeListPurge(freeList);
        // Original: bic with asr #31 — a negative per-list
        // result contributes 0, not its value (quirk).
        if (thisMemoryFreed > 0)
            memoryFreed += thisMemoryFreed;
    }
    return memoryFreed;
}

// File-static default rwcalloc (0x27FE8C): product is
// unchecked, exactly as the original.
static void* FakeCalloc(size_t numObj, size_t sizeObj) {
    const size_t totalSize = numObj * sizeObj;
    void* newMem = std::malloc(totalSize);
    if (newMem)
        std::memset(newMem, 0, totalSize);
    return newMem;
}

RwBool _rwMemoryOpen(const RwMemoryFunctions* memFuncs) { // 0x27FDC8
    _freeListList.link.next = &_freeListList.link;
    _freeListList.link.prev = &_freeListList.link;
    _masterFreeListPtr = FreeListCreate(sizeof(RwFreeList), 0x10, 4,
                                        0, &_masterFreeList);
    if (!_masterFreeListPtr)
        return 0;
    LinkRemove(&_masterFreeListPtr->link);
    if (memFuncs) {
        MemoryFuncs() = *memFuncs;
    } else {
        MemoryFuncs().rwmalloc = std::malloc;
        MemoryFuncs().rwfree = std::free;
        MemoryFuncs().rwrealloc = std::realloc;
        MemoryFuncs().rwcalloc = FakeCalloc;
    }
    return 1;
}

void _rwMemoryClose() { // 0x27FECC
    while (_freeListList.link.next != &_freeListList.link) {
        RwFreeList* freeList = reinterpret_cast<RwFreeList*>(
            reinterpret_cast<char*>(_freeListList.link.next) - 0x28);
        RwFreeListDestroy(freeList);
    }
    // Master link is stale (unlinked at open); destroying it
    // rewrites the empty list head with itself, as in the
    // original. A second close dereferences nullptr there.
    RwFreeListDestroy(_masterFreeListPtr);
    _masterFreeListPtr = nullptr;
}

RwMemoryFunctions* RwOsGetMemoryInterface() { // 0x28003C
    return &MemoryFuncs();
}
