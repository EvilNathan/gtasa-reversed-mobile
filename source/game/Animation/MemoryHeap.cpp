#include "MemoryHeap.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Core/Timer.h"

// Reimplemented from arm64 disassembly 0x6F6A00..0x6F7900 in the
// locked target build. Quirks are preserved and marked TERAMATI.

namespace {
constexpr std::size_t kHeaderSize = sizeof(HeapBlockDesc); // 0x18

HeapBlockDesc* BlockFromPtr(void* ptr) {
    return reinterpret_cast<HeapBlockDesc*>(static_cast<char*>(ptr) -
                                            kHeaderSize);
}
void* PtrFromBlock(HeapBlockDesc* block) {
    return reinterpret_cast<char*>(block) + kHeaderSize;
}
HeapBlockDesc* NextBlock(HeapBlockDesc* block) {
    return reinterpret_cast<HeapBlockDesc*>(
        reinterpret_cast<char*>(block) + block->blockSize + kHeaderSize);
}
// Sizes are rounded up to a multiple of 16; 0 stays 0 (TERAMATI).
std::size_t AlignSize(std::size_t size) {
    return (size & 0xF) ? (size + 0x10) & ~std::size_t(0xF) : size;
}
// CommonSize bin for a size: 0x10 -> 0, ..., 0x400 -> 63. Size 0
// gives -1 and the original really indexes before the array
// (quirk TERAMATI in Malloc/Free; not exercised by the tests).
int32 CommonIndex(std::size_t size) {
    return static_cast<int32>(size >> 4) - 1;
}
} // namespace

// --- HeapBlockDesc --------------------------------------------------
// 0x6F6AB8: empty body.
void HeapBlockDesc::InsertHeapBlock(HeapBlockDesc*) {}

// --- HeapFreeBlockDesc ----------------------------------------------
HeapFreeBlockDesc* HeapFreeBlockDesc::FindSmallestFreeBlock(int32 size) {
    // Unsigned compare against the sign-extended size (TERAMATI);
    // the end sentinel's huge blockSize terminates the walk.
    HeapFreeBlockDesc* block = m_pNextFreeBlock;
    while (block->hb.blockSize <
           static_cast<std::size_t>(static_cast<int64>(size)))
        block = block->m_pNextFreeBlock;
    return block;
}

void HeapFreeBlockDesc::InsertHeapFreeBlock(HeapFreeBlockDesc* block) {
    block->m_pNextFreeBlock = m_pNextFreeBlock;
    m_pNextFreeBlock->m_pPrevFreeBlock = block;
    block->m_pPrevFreeBlock = this;
    m_pNextFreeBlock = block;
}

void HeapFreeBlockDesc::InsertOrderedHeapFreeBlock(
    HeapFreeBlockDesc* block) {
    // Only the low 32 bits of the new block's size take part in
    // the search, sign-extended (quirk TERAMATI: ldrsw).
    HeapFreeBlockDesc* at = FindSmallestFreeBlock(
        static_cast<int32>(block->hb.blockSize));
    at->m_pPrevFreeBlock->InsertHeapFreeBlock(block);
}

void HeapFreeBlockDesc::RemoveHeapFreeBlock() {
    m_pPrevFreeBlock->m_pNextFreeBlock = m_pNextFreeBlock;
    m_pNextFreeBlock->m_pPrevFreeBlock = m_pPrevFreeBlock;
}

void HeapFreeBlockDesc::ReplaceHeapFreeBlock(HeapFreeBlockDesc* block) {
    block->m_pNextFreeBlock = m_pNextFreeBlock;
    m_pNextFreeBlock->m_pPrevFreeBlock = block;
    block->m_pPrevFreeBlock = m_pPrevFreeBlock;
    m_pPrevFreeBlock->m_pNextFreeBlock = block;
}

// --- CommonSize -----------------------------------------------------
void CommonSize::Init(int32 size) {
    // Sentinel blockSizes and the outer links are left untouched
    // (quirk TERAMATI); only the inner links are wired.
    m_endBlock.m_pPrevFreeBlock = &m_startBlock;
    m_size = size;
    m_startBlock.m_pNextFreeBlock = &m_endBlock;
    m_count = 0;
    m_free = 0;
}

HeapBlockDesc* CommonSize::Malloc() {
    HeapFreeBlockDesc* block = m_startBlock.m_pNextFreeBlock;
    if (block == &m_endBlock) {
        ++m_count; // miss counter
        return nullptr;
    }
    --m_free;
    block->RemoveHeapFreeBlock();
    return &block->hb;
}

void CommonSize::Free(HeapFreeBlockDesc* block) {
    m_startBlock.InsertHeapFreeBlock(block);
    ++m_free;
}

// --- CMemoryHeap ----------------------------------------------------
CMemoryHeap::CMemoryHeap() : m_pHeap(nullptr) {}

void CMemoryHeap::Init(void* mem, std::size_t size, bool useCommonSizes) {
    m_restrictMemoryMove = true; // always, whatever the flag says
    m_memUsed = 0;
    m_id = -1;
    m_pHeap = static_cast<uint8*>(mem);
    m_pHeapEnd = reinterpret_cast<HeapBlockDesc*>(
        static_cast<char*>(mem) + size - kHeaderSize);

    // End sentinel: allocated, refId -1, size 0, prev = first block.
    m_pHeapEnd->isAllocated = 1;
    m_pHeapEnd->refId = -1;
    m_pHeapEnd->blockSize = 0;
    m_pHeapEnd->m_pPrevBlock = reinterpret_cast<HeapBlockDesc*>(mem);

    HeapBlockDesc* first = reinterpret_cast<HeapBlockDesc*>(mem);
    first->blockSize = size - 2 * kHeaderSize;
    first->isAllocated = 0;
    first->m_pPrevBlock = nullptr;
    // first->pad/refId/m_debugInfo untouched (quirk TERAMATI).

    // Only the low 32 bits of the end sentinel's blockSize are
    // written (quirk TERAMATI); the upper half keeps whatever the
    // CMemoryHeap object already held.
    const int32 endSize = 0x7FFFFFFF;
    std::memcpy(&m_endFreeBlock.hb.blockSize, &endSize, sizeof endSize);
    m_startFreeBlock.m_pNextFreeBlock = &m_endFreeBlock;
    m_endFreeBlock.m_pPrevFreeBlock = &m_startFreeBlock;
    reinterpret_cast<HeapFreeBlockDesc*>(first)->m_pNextFreeBlock =
        &m_endFreeBlock;
    m_endFreeBlock.m_pPrevFreeBlock =
        reinterpret_cast<HeapFreeBlockDesc*>(first);
    reinterpret_cast<HeapFreeBlockDesc*>(first)->m_pPrevFreeBlock =
        &m_startFreeBlock;
    m_startFreeBlock.m_pNextFreeBlock =
        reinterpret_cast<HeapFreeBlockDesc*>(first);
    // m_startFreeBlock.m_pPrevFreeBlock / m_endFreeBlock next link
    // and sentinel blockSize (start) untouched (quirk TERAMATI).

    if (useCommonSizes) {
        m_pCommonSizes = nullptr; // so this Malloc uses the main list
        m_pCommonSizes =
            static_cast<CommonSize*>(Malloc(64 * sizeof(CommonSize)));
        // Bin 0 is wired by hand in the original and its m_count
        // is left untouched (quirk TERAMATI); bins 1..63 go
        // through CommonSize::Init (inlined PreAlloc).
        CommonSize& bin0 = m_pCommonSizes[0];
        bin0.m_startBlock.m_pNextFreeBlock = &bin0.m_endBlock;
        bin0.m_free = 0;
        bin0.m_endBlock.m_pPrevFreeBlock = &bin0.m_startBlock;
        bin0.m_size = 0x10;
        for (int32 i = 1; i < 64; ++i)
            m_pCommonSizes[i].Init((i + 1) * 0x10);
    }
}

void CMemoryHeap::Shutdown() {
    std::free(m_pHeap);
    m_pHeap = nullptr;
}

void CMemoryHeap::PrintMemoryLeaks() {} // 0x6F6DB0: empty body

void CMemoryHeap::RegisterMalloc(HeapBlockDesc* block) {
    block->isAllocated = 1;
    block->refId = static_cast<int16>(m_id);
    m_memUsed += static_cast<int32>(block->blockSize) +
                 static_cast<int32>(kHeaderSize);
}

void CMemoryHeap::RegisterFree(HeapFreeBlockDesc* block) {
    m_memUsed -= static_cast<int32>(block->hb.blockSize) +
                 static_cast<int32>(kHeaderSize);
}

void* CMemoryHeap::Malloc(std::size_t size) {
    size = AlignSize(size);
    if (size <= 0x400 && m_pCommonSizes) {
        // Try this size's bin, then larger bins up to index 62;
        // bin 63 is only tried for an exact 0x400 request, and a
        // 0 request starts at bin -1 (quirks TERAMATI).
        for (int32 i = static_cast<int32>(size >> 4);; ++i) {
            HeapBlockDesc* block = m_pCommonSizes[i - 1].Malloc();
            if (block) {
                RegisterMalloc(block);
                return PtrFromBlock(block);
            }
            if (i > 62)
                break;
        }
    }
    HeapFreeBlockDesc* freeBlock =
        m_startFreeBlock.FindSmallestFreeBlock(static_cast<int32>(size));
    if (freeBlock == &m_endFreeBlock)
        return nullptr;
    freeBlock->RemoveHeapFreeBlock();
    FillInBlockData(&freeBlock->hb, NextBlock(&freeBlock->hb), size);
    return PtrFromBlock(&freeBlock->hb);
}

// Inlined into Free/FillInBlockData in the binary (no symbol):
// coalesce with free physical neighbours, then file the block in
// its CommonSize bin or the ordered main list.
inline void CMemoryHeap::AppendFreeBlocks(HeapFreeBlockDesc* block) {
    HeapBlockDesc* next = NextBlock(&block->hb);
    HeapBlockDesc* end;
    if (!next->isAllocated) {
        reinterpret_cast<HeapFreeBlockDesc*>(next)->RemoveHeapFreeBlock();
        end = NextBlock(next);
    } else {
        end = next;
    }
    HeapBlockDesc* prev = block->hb.m_pPrevBlock;
    if (prev && !prev->isAllocated) {
        reinterpret_cast<HeapFreeBlockDesc*>(prev)->RemoveHeapFreeBlock();
        block = reinterpret_cast<HeapFreeBlockDesc*>(prev);
    }
    block->hb.blockSize = static_cast<std::size_t>(
        reinterpret_cast<char*>(end) - kHeaderSize -
        reinterpret_cast<char*>(block));
    end->m_pPrevBlock = &block->hb;
    if (m_pCommonSizes && block->hb.blockSize <= 0x400)
        m_pCommonSizes[CommonIndex(block->hb.blockSize)].Free(block);
    else
        m_startFreeBlock.InsertOrderedHeapFreeBlock(block);
}

void CMemoryHeap::FillInBlockData(HeapBlockDesc* block,
                                  HeapBlockDesc* next, std::size_t size) {
    char* rest = reinterpret_cast<char*>(block) + size + kHeaderSize;
    int64 remainder = (reinterpret_cast<char*>(next) - kHeaderSize) - rest;
    block->blockSize = size;
    if (remainder > 0) {
        RegisterMalloc(block);
        HeapFreeBlockDesc* freeBlock =
            reinterpret_cast<HeapFreeBlockDesc*>(rest);
        freeBlock->hb.blockSize = static_cast<std::size_t>(remainder);
        freeBlock->hb.isAllocated = 0;
        freeBlock->hb.m_pPrevBlock = block;
        next->m_pPrevBlock = &freeBlock->hb;
        AppendFreeBlocks(freeBlock);
    } else {
        if (rest < reinterpret_cast<char*>(next))
            block->blockSize = static_cast<std::size_t>(
                reinterpret_cast<char*>(next) - kHeaderSize -
                reinterpret_cast<char*>(block));
        next->m_pPrevBlock = block;
        RegisterMalloc(block);
    }
}

void CMemoryHeap::Free(void* ptr) {
    if (!ptr)
        return;
    HeapBlockDesc* block = BlockFromPtr(ptr);
    RegisterFree(reinterpret_cast<HeapFreeBlockDesc*>(block));
    block->isAllocated = 0;
    AppendFreeBlocks(reinterpret_cast<HeapFreeBlockDesc*>(block));
}

void* CMemoryHeap::Realloc(void* ptr, std::size_t size) {
    if (!ptr)
        return Malloc(size);
    size = AlignSize(size);
    HeapBlockDesc* block = BlockFromPtr(ptr);
    if (size <= block->blockSize) {
        RegisterFree(reinterpret_cast<HeapFreeBlockDesc*>(block));
        FillInBlockData(block, NextBlock(block), size);
        return ptr;
    }
    HeapBlockDesc* next = NextBlock(block);
    if (!next->isAllocated &&
        block->blockSize + next->blockSize + kHeaderSize >= size) {
        reinterpret_cast<HeapFreeBlockDesc*>(next)->RemoveHeapFreeBlock();
        RegisterFree(reinterpret_cast<HeapFreeBlockDesc*>(block));
        FillInBlockData(block, NextBlock(next), size);
        return ptr;
    }
    void* fresh = Malloc(size);
    if (!fresh)
        return nullptr; // old block left untouched
    std::memcpy(fresh, ptr, block->blockSize);
    Free(ptr);
    return fresh;
}

void CMemoryHeap::IntegrityCheck() const {
    // The walks below have no observable effect in the binary
    // (asserts compiled out); they are kept so a corrupt list
    // faults the same way. TERAMATI.
    HeapFreeBlockDesc* block = m_startFreeBlock.m_pNextFreeBlock;
    while (block != &m_endFreeBlock)
        block = block->m_pNextFreeBlock;
    if (m_pCommonSizes) {
        for (int32 i = 0; i < 64; ++i) {
            HeapFreeBlockDesc* binBlock =
                m_pCommonSizes[i].m_startBlock.m_pNextFreeBlock;
            while (binBlock != &m_pCommonSizes[i].m_endBlock)
                binBlock = binBlock->m_pNextFreeBlock;
        }
    }
    int32 usedByRefId[20] = {};
    HeapBlockDesc* phys = reinterpret_cast<HeapBlockDesc*>(m_pHeap);
    while (phys != m_pHeapEnd) {
        if (phys->isAllocated && phys->refId != -1)
            // refId >= 20 overflows this array in the original
            // too (quirk TERAMATI).
            usedByRefId[phys->refId] +=
                static_cast<int32>(phys->blockSize) +
                static_cast<int32>(kHeaderSize);
        phys = NextBlock(phys);
    }
    // Backward prev-chain walk from the end sentinel.
    HeapBlockDesc* back = m_pHeapEnd->m_pPrevBlock;
    while (back) {
        (void)back->isAllocated;
        back = back->m_pPrevBlock;
    }
    (void)usedByRefId;
}

int32 CMemoryHeap::GetSizeOfHoles() const {
    int32 total = 0;
    // Main list: every free block except the last (largest) one
    // is counted (quirk TERAMATI).
    for (HeapFreeBlockDesc* block = m_startFreeBlock.m_pNextFreeBlock;
         block != &m_endFreeBlock &&
         block->m_pNextFreeBlock != &m_endFreeBlock;
         block = block->m_pNextFreeBlock)
        total += static_cast<int32>(block->hb.blockSize);
    if (m_pCommonSizes) {
        for (int32 i = 0; i < 64; ++i) {
            for (HeapFreeBlockDesc* block =
                     m_pCommonSizes[i].m_startBlock.m_pNextFreeBlock;
                 block != &m_pCommonSizes[i].m_endBlock;
                 block = block->m_pNextFreeBlock)
                total += static_cast<int32>(block->hb.blockSize);
        }
    }
    return total;
}

void CMemoryHeap::ParseHeap() const {
    unsigned long long file = CFileMgr::OpenFileForWriting("heap.txt");
    CTimer::Stop();
    int32 pos = 0;
    auto emit = [&](char c) {
        if ((pos & 0x3F) == 0) {
            char buf[16];
            std::sprintf(buf, "\n%5dK:", pos >> 6);
            CFileMgr::Write(file, buf, 8); // fixed length, TERAMATI
        }
        CFileMgr::Write(file, &c, 1);
        ++pos;
    };
    for (HeapBlockDesc* block = reinterpret_cast<HeapBlockDesc*>(m_pHeap);
         reinterpret_cast<uintptr_t>(block) <
             reinterpret_cast<uintptr_t>(m_pHeapEnd);
         block = NextBlock(block)) {
        emit('#');
        // One char per 16 payload bytes: '@' + refId low byte,
        // or '*' when that byte is 0 (TERAMATI).
        char c = (block->refId & 0xFF)
                     ? static_cast<char>((block->refId + 0x40) & 0xFF)
                     : '*';
        for (std::size_t i = 0; i < block->blockSize >> 4; ++i)
            emit(c);
    }
    CTimer::Update();
    CFileMgr::CloseFile(file);
}

void CMemoryHeap::SetDebugInfo(void* ptr, uint32 info) {
    BlockFromPtr(ptr)->m_debugInfo = info;
}

uint32 CMemoryHeap::GetDebugInfo(void* ptr) {
    return BlockFromPtr(ptr)->m_debugInfo;
}

void* CMemoryHeap::MoveHeapBlock(HeapFreeBlockDesc* freeBlock,
                                 HeapBlockDesc* block) {
    int32 savedId = m_id;
    m_id = block->refId; // keep the block's identity across the move
    freeBlock->RemoveHeapFreeBlock();
    FillInBlockData(&freeBlock->hb, NextBlock(&freeBlock->hb),
                    block->blockSize);
    m_id = savedId;
    void* fresh = PtrFromBlock(&freeBlock->hb);
    std::memcpy(fresh, PtrFromBlock(block), block->blockSize);
    memMoved += static_cast<int32>(block->blockSize);
    Free(PtrFromBlock(block));
    return fresh;
}

HeapFreeBlockDesc* CMemoryHeap::WhereShouldMemoryMove(void* ptr) {
    HeapBlockDesc* block = BlockFromPtr(ptr);
    std::size_t size = block->blockSize;
    // Space the block would free up, including free neighbours
    // (32-bit arithmetic, TERAMATI).
    int32 total = static_cast<int32>(size);
    HeapBlockDesc* next = NextBlock(block);
    if (!next->isAllocated)
        total += static_cast<int32>(next->blockSize) +
                 static_cast<int32>(kHeaderSize);
    HeapBlockDesc* prev = block->m_pPrevBlock;
    if (prev && !prev->isAllocated)
        total += static_cast<int32>(prev->blockSize) +
                 static_cast<int32>(kHeaderSize);
    if (static_cast<int64>(total) == static_cast<int64>(size))
        return nullptr; // no free neighbour: moving gains nothing
    HeapFreeBlockDesc* candidate =
        m_startFreeBlock.FindSmallestFreeBlock(static_cast<int32>(size));
    if (candidate->hb.blockSize >=
        static_cast<std::size_t>(
            static_cast<int64>(total - static_cast<int32>(kHeaderSize))))
        return nullptr; // hole left behind would not shrink
    if (m_restrictMemoryMove &&
        24.0f + static_cast<float>(size) * 1.25f >
            static_cast<float>(candidate->hb.blockSize))
        return candidate;
    return m_restrictMemoryMove ? nullptr : candidate;
}

void* CMemoryHeap::MoveMemory(void* ptr) {
    // WhereShouldMemoryMove + MoveHeapBlock, both inlined in the
    // original; equivalent for any well-formed free list.
    HeapFreeBlockDesc* candidate = WhereShouldMemoryMove(ptr);
    if (!candidate)
        return ptr;
    return MoveHeapBlock(candidate, BlockFromPtr(ptr));
}

void* CMemoryHeap::MoveMemory(void* ptr, void** ptr2, int32 alignment) {
    HeapFreeBlockDesc* candidate = WhereShouldMemoryMove(ptr);
    if (!candidate)
        return ptr;
    HeapBlockDesc* block = BlockFromPtr(ptr);
    int32 savedId = m_id;
    m_id = block->refId;
    candidate->RemoveHeapFreeBlock();
    FillInBlockData(&candidate->hb, NextBlock(&candidate->hb),
                    block->blockSize);
    void* fresh = PtrFromBlock(&candidate->hb);
    std::memcpy(fresh, ptr, block->blockSize);
    m_id = savedId;
    // *ptr2 points into (or near) the block: copy the tail that
    // belongs to it and re-align the pointer inside the new home.
    // All offset arithmetic is 32-bit (TERAMATI).
    int32 offset = static_cast<int32>(reinterpret_cast<uintptr_t>(ptr)) -
                   static_cast<int32>(reinterpret_cast<uintptr_t>(*ptr2));
    int32 copySize =
        (offset + static_cast<int32>(block->blockSize)) & -alignment;
    std::memcpy(static_cast<char*>(fresh) - offset, *ptr2,
                static_cast<std::size_t>(static_cast<int64>(copySize)));
    *ptr2 = reinterpret_cast<void*>(
        (reinterpret_cast<uintptr_t>(fresh) + block->blockSize -
         static_cast<int64>(copySize)) &
        static_cast<uintptr_t>(-static_cast<int64>(alignment)));
    memMoved += static_cast<int32>(block->blockSize);
    Free(ptr);
    return fresh;
}
