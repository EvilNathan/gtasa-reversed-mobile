#pragma once

#include <cstddef>

#include "../../core/Types.h"

// CMemoryHeap + CommonSize + HeapBlockDesc + HeapFreeBlockDesc —
// Animation/MemoryHeap.cpp in the original (DWARF decl
// Animation/MemoryHeap.h:25/41/58/76). All 29 ledger symbols
// (C1/C2 share one body) reimplemented in MemoryHeap.cpp from the
// arm64 disassembly at 0x6F6A00..0x6F7900. Status: reversed, NOT
// yet verified on device (see ledger).
//
// Block model (TERAMATI): every allocation is preceded by a 0x18
// HeapBlockDesc header; blockSize is the payload size, so the next
// physical block is at header + blockSize + 0x18. Free blocks are
// HeapFreeBlockDesc (header + free-list links inside the payload)
// kept in an ordered-by-size doubly linked list between the
// m_startFreeBlock/m_endFreeBlock sentinels, or — when common
// sizes are enabled — in 64 CommonSize bins for sizes 0x10..0x400.
//
// Header-only DWARF declarations with no symbols in the binary are
// not reimplemented (same convention as AnimBlendSequence):
// CommonSize::PreAlloc (inlined into CMemoryHeap::Init),
// CMemoryHeap::GetHeapBase/GetHeapEnd/SetRestrictMemoryMove/
// GetMemoryUsed/SetMemId/GetLargestFreeBlock/GetMemorySize/
// GetBlockSize/GetBlockId/GetHeapBlockFromMemPtr/
// GetMemPtrFromHeapBlock/GetHeapFreeBlockFromMemPtr/
// GetNextHeapBlock, and AppendFreeBlocks (inlined into Free and
// FillInBlockData; kept as an inline helper in the .cpp).

struct HeapBlockDesc {
    std::size_t blockSize;     // 0x00 payload size
    uint8 isAllocated;         // 0x08
    uint8 pad;                 // 0x09
    int16 refId;               // 0x0A
    uint32 m_debugInfo;        // 0x0C
    HeapBlockDesc* m_pPrevBlock; // 0x10 previous physical block

    // _ZN13HeapBlockDesc15InsertHeapBlockEPS_ @ 0x6F6AB8: empty
    // body in the binary (quirk TERAMATI — a plain ret).
    void InsertHeapBlock(HeapBlockDesc* block);
};
VALIDATE_SIZE(HeapBlockDesc, 0x18);
VALIDATE_OFFSET(HeapBlockDesc, isAllocated, 0x8);
VALIDATE_OFFSET(HeapBlockDesc, refId, 0xA);
VALIDATE_OFFSET(HeapBlockDesc, m_debugInfo, 0xC);
VALIDATE_OFFSET(HeapBlockDesc, m_pPrevBlock, 0x10);

struct HeapFreeBlockDesc {
    HeapBlockDesc hb;                       // 0x00
    HeapFreeBlockDesc* m_pNextFreeBlock;    // 0x18
    HeapFreeBlockDesc* m_pPrevFreeBlock;    // 0x20

    HeapFreeBlockDesc* FindSmallestFreeBlock(int32 size);
    void InsertHeapFreeBlock(HeapFreeBlockDesc* block);
    void InsertOrderedHeapFreeBlock(HeapFreeBlockDesc* block);
    void RemoveHeapFreeBlock();
    void ReplaceHeapFreeBlock(HeapFreeBlockDesc* block);
};
VALIDATE_SIZE(HeapFreeBlockDesc, 0x28);
VALIDATE_OFFSET(HeapFreeBlockDesc, m_pNextFreeBlock, 0x18);
VALIDATE_OFFSET(HeapFreeBlockDesc, m_pPrevFreeBlock, 0x20);

class CMemoryHeap;

struct CommonSize {
    HeapFreeBlockDesc m_startBlock; // 0x00 sentinel
    HeapFreeBlockDesc m_endBlock;   // 0x28 sentinel
    int32 m_size;                   // 0x50
    int32 m_count;                  // 0x54 misses (Malloc on empty)
    int32 m_free;                   // 0x58 blocks currently binned

    void Init(int32 size);
    HeapBlockDesc* Malloc();
    void Free(HeapFreeBlockDesc* block);
};
VALIDATE_SIZE(CommonSize, 0x60);
VALIDATE_OFFSET(CommonSize, m_endBlock, 0x28);
VALIDATE_OFFSET(CommonSize, m_size, 0x50);
VALIDATE_OFFSET(CommonSize, m_count, 0x54);
VALIDATE_OFFSET(CommonSize, m_free, 0x58);

// External dependencies, not yet reversed in this repo. Declared
// here only so this class links; move to their own headers when
// those classes are reversed.
//   CFileMgr::OpenFileForWriting _ZN8CFileMgr18OpenFileForWritingEPKc @ 0x4D2C4C
//   CFileMgr::Write              _ZN8CFileMgr5WriteEyPci               @ 0x4D2CB4
//   CFileMgr::CloseFile          _ZN8CFileMgr9CloseFileEy              @ 0x4D2F4C
// CTimer::Stop/Update come from ../Core/Timer.h (already reversed).
class CFileMgr {
public:
    static unsigned long long OpenFileForWriting(const char* filename);
    static void Write(unsigned long long file, char* data, int32 size);
    static void CloseFile(unsigned long long file);
};

// Global byte counter bumped by every MoveMemory/MoveHeapBlock
// (TERAMATI at libGTASA+0xD28368; owner TU unknown, INFERENSI
// MemoryHeap.cpp itself).
extern int32 memMoved;

class CMemoryHeap {
public:
    CMemoryHeap();
    void Init(void* mem, std::size_t size, bool useCommonSizes);
    void Shutdown();
    void PrintMemoryLeaks();
    void* Malloc(std::size_t size);
    void Free(void* ptr);
    void* Realloc(void* ptr, std::size_t size);
    void* MoveMemory(void* ptr);
    void* MoveMemory(void* ptr, void** ptr2, int32 alignment);
    void IntegrityCheck() const;
    void ParseHeap() const;
    int32 GetSizeOfHoles() const;

    // Private in the original; public here only because the
    // mangled names must match and tests exercise them directly.
    void FillInBlockData(HeapBlockDesc* block, HeapBlockDesc* next,
                         std::size_t size);
    void RegisterMalloc(HeapBlockDesc* block);
    void RegisterFree(HeapFreeBlockDesc* block);
    static void SetDebugInfo(void* ptr, uint32 info);
    static uint32 GetDebugInfo(void* ptr);
    void* MoveHeapBlock(HeapFreeBlockDesc* freeBlock,
                        HeapBlockDesc* block);
    HeapFreeBlockDesc* WhereShouldMemoryMove(void* ptr);

private:
    // DWARF-declared member, inlined everywhere in the binary (no
    // symbol); defined inline in the .cpp.
    void AppendFreeBlocks(HeapFreeBlockDesc* block);

    friend struct CMemoryHeapLayout; // offsetof checks below
    uint8* m_pHeap;                  // 0x00
    HeapBlockDesc* m_pHeapEnd;       // 0x08 end sentinel header
    HeapFreeBlockDesc m_startFreeBlock; // 0x10
    HeapFreeBlockDesc m_endFreeBlock;   // 0x38
    CommonSize* m_pCommonSizes;      // 0x60 64 bins or nullptr
    bool m_restrictMemoryMove;       // 0x68
    int32 m_memUsed;                 // 0x6C
    int32 m_id;                      // 0x70 stamped into refId
};
VALIDATE_SIZE(CMemoryHeap, 0x78);

struct CMemoryHeapLayout {
    static_assert(offsetof(CMemoryHeap, m_pHeap) == 0x0);
    static_assert(offsetof(CMemoryHeap, m_pHeapEnd) == 0x8);
    static_assert(offsetof(CMemoryHeap, m_startFreeBlock) == 0x10);
    static_assert(offsetof(CMemoryHeap, m_endFreeBlock) == 0x38);
    static_assert(offsetof(CMemoryHeap, m_pCommonSizes) == 0x60);
    static_assert(offsetof(CMemoryHeap, m_restrictMemoryMove) == 0x68);
    static_assert(offsetof(CMemoryHeap, m_memUsed) == 0x6C);
    static_assert(offsetof(CMemoryHeap, m_id) == 0x70);
};
