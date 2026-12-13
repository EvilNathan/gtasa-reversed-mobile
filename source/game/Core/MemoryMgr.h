#pragma once

#include "../../core/Types.h"

// CMemoryMgr — RwStuff/MemoryMgr.cpp + RwStuff/MemoryMgr.h:45 in
// the original (DWARF). All 28 ledger symbols reimplemented in
// MemoryMgr.cpp from the arm64 disassembly at 0x6F7900..0x6F7F3C
// in the locked target build. Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Mobile overlay (TERAMATI): the public Malloc/Free/Realloc/Calloc
// tail-jump straight to libc; Init/Shutdown/LockScratchPad/
// ReleaseScratchPad/MoveMemory/PrintFrequencies are empty (plain
// ret, MoveMemory returns its argument). The three file-static
// CMemoryHeap objects (gMainHeap 0xD28370, gSmallHeap 0xD283E8,
// gScratchPadHeap 0xD28460) back InternalMalloc/InternalRealloc
// and the scratch pad, but CMemoryHeap::Init has exactly one
// caller in the whole binary — InitScratchPad — so the main and
// small heaps are never initialised in this build and the
// Internal*/GetLargestFreeBlock/GetSizeOfHoles paths would fault
// on their zeroed free lists if reached (INFERENSI: dead code
// left over from the PC memory manager).
//
// DWARF-declared members with no symbol in the binary are not
// reimplemented (inlined or compiled out): GetMemoryUsed() and
// GetBlocksUsed() overloads, InitAllocationCapture,
// CaptureAllocation, CaptureFreeOfMemoryWithoutId, GetCaptureId,
// ReleaseFreeCapture, EnableMallocHintDebugging. The free
// functions mallocAlignPC/freeAlignPC (0x6F7F3C/0x6F7F7C, same
// TU, not class members) are likewise left out of this batch.

// CStack<int, 16> — DWARF type of CMemoryMgr::m_idStack
// (Templates/gtastack.h in the original). Layout TERAMATI from
// PushMemId/PopMemId: entries first, count at +0x40. Member
// names INFERENSI.
template <typename T, int32 N>
struct CStack {
    T m_data[N];   // 0x00
    int32 m_count; // +sizeof(T) * N
};
using MemIdStack = CStack<int, 16>;
VALIDATE_SIZE(MemIdStack, 0x44);
VALIDATE_OFFSET(MemIdStack, m_count, 0x40);

class CMemoryMgr {
public:
    static void Init();     // 0x6F7900 empty
    static void Shutdown(); // 0x6F7904 empty

    static void* Malloc(unsigned long size);   // 0x6F7A68 -> malloc
    static void* Calloc(unsigned long count,
                        unsigned long size);   // 0x6F7A70 -> calloc
    static void* Realloc(void* ptr,
                         unsigned long size);  // 0x6F7A6C -> realloc
    static void* MallocAlign(unsigned long size,
                             unsigned long align); // 0x6F7C50
    static void Free(void* ptr);               // 0x6F7A64 -> free
    static void FreeAlign(void* ptr);          // 0x6F7C88

    static void InitScratchPad(); // 0x6F7A74
    static void* MallocFromScratchPad(unsigned long size); // 0x6F7A90
    static void* MallocAlignFromScratchPad(
        unsigned long size, unsigned long align); // 0x6F7B98
    static void LockScratchPad();    // 0x6F7C48 empty
    static void ReleaseScratchPad(); // 0x6F7C4C empty

    static void* MoveMemory(void* ptr); // 0x6F7C90 identity
    static void* MoveMemory(void* ptr, void** ptr2,
                            int32 alignment); // 0x6F7C94 identity
    static void SetRestrictMemoryMove(bool restrict); // 0x6F7C98

    static void InitMemoryTracking(int32 numIds); // 0x6F7D08
    static int32 GetMemoryUsed(int32 id);         // 0x6F7F14
    static int32 GetBlocksUsed(int32 id);         // 0x6F7F28
    static void PushMemId(int32 id);              // 0x6F7E14
    static void PopMemId();                       // 0x6F7E5C
    static void PrintFrequencies();               // 0x6F7D04 empty
    static uint32 GetLargestFreeBlock();          // 0x6F7CB8
    static uint32 GetSizeOfHoles();               // 0x6F7CCC

    // Private in the original (MemoryMgr.h:128-131); public here
    // only because the mangled names must match and tests
    // exercise them directly.
    static void* InternalMalloc(unsigned long size); // 0x6F7908
    static void* InternalRealloc(void* ptr,
                                 unsigned long size); // 0x6F7958
    static void RegisterMalloc(void* ptr);            // 0x6F7B24
    static void RegisterFree(void* ptr);              // 0x6F7E9C

    // Static storage (DWARF types; addresses in the locked build
    // in comments). All zero-initialised.
    static uint32 m_minLargeAllocation; // 0xD284E0, unused here
    static uint32 m_largeAllocation;    // 0xD284E4, unused here
    static int32 m_idCapture;           // 0xD28548, unused here
    static int32 m_memUsed;             // 0xD284D8 total bytes
    static MemIdStack m_idStack;        // 0xD284E8
    static int32 m_id;                  // 0xD2852C current id
    static int32* m_pMemUsedArray;      // 0xD28530 per-id bytes
    static int32 m_blocksUsed;          // 0xD28538 total blocks
    static int32* m_pBlockArray;        // 0xD28540 per-id blocks
    static bool m_bMallocHintDebugging; // 0xD284DC, unused here
};
VALIDATE_SIZE(CMemoryMgr, 0x1); // all-static, DWARF byte_size 1
