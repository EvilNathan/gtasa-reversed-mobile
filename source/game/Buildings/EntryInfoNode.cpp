// CEntryInfoNode — see EntryInfoNode.h. Bodies from the
// arm64 disassembly of the locked target build,
// 0x4CFF0C..0x4CFFD8. Status: reversed, NOT yet verified
// on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Both bodies are CPool<CEntryInfoNode>::New/Delete inlined
// over CPools::ms_pEntryInfoNodePool (500 slots of 0x28,
// Pools.cpp Initialise). Quirks kept as-is (TERAMATI):
// - operator new ignores its size argument (stride is
//   always 0x28) and returns nullptr when the pool is
//   exhausted instead of throwing; the canonical
//   declaration in Core/Physical.h carries no noexcept,
//   so neither does this definition.
// - The scan starts at m_nFreeIndex + 1 and wraps to slot
//   0 once; on exhaustion m_nFreeIndex is left at 0. A
//   freed slot is therefore not reused until the scan
//   wraps back to it, unless operator delete pulled the
//   hint back to it.
// - Claiming a slot clears flag bit 7 (free) and bumps the
//   low-7-bit generation, wrapping 0x7F -> 0; the bump
//   re-reads the flag through m_nFreeIndex, which equals
//   the found index on every path.
// - operator delete has no null or range check: the index
//   is plain pointer arithmetic over the pool storage
//   (the original divides by 0x28 with an asr/magic-
//   multiply sequence, so a pointer before the storage
//   floors instead of truncating; only valid pool
//   pointers are ever passed, INFERENSI). It sets flag
//   bit 7 (generation untouched) and pulls m_nFreeIndex
//   back to the slot if the hint was past it; deleting
//   the same slot twice is not detected.
// - Neither body checks the pool pointer: allocating or
//   freeing before CPools::Initialise dereferences null.

#include "EntryInfoNode.h"

#include <cstddef>

// CPool<CEntryInfoNode> layout mirror (Core/Pools.h cannot
// be included with Core/Physical.h; see EntryInfoNode.h):
// storage, per-slot flag bytes (bit 7 = free, low 7 bits =
// generation), size, free-index hint. Full CPool is 0x20
// with m_bOwnsArrays/m_bDealWithNoMemory at 0x18/0x19,
// untouched here.
struct EntryInfoNodePool {
    CEntryInfoNode* m_aStorage; // 0x00
    uint8* m_aFlags;            // 0x08
    int32 m_nSize;              // 0x10
    int32 m_nFreeIndex;         // 0x14
};

extern EntryInfoNodePool* ms_pEntryInfoNodePool
    asm("_ZN6CPools21ms_pEntryInfoNodePoolE"); // 0xBC3BB0

#ifdef __clang__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wnew-returns-null"
#endif
void* CEntryInfoNode::operator new(std::size_t) { // 0x4CFF0C
    // Returning nullptr on exhaustion is the original
    // behaviour; the warning is a symptom of the canonical
    // declaration missing noexcept (see EntryInfoNode.h).
    EntryInfoNodePool* pool = ms_pEntryInfoNodePool;
    bool wrapped = false;
    for (;;) {
        int32 index = pool->m_nFreeIndex + 1;
        pool->m_nFreeIndex = index;
        if (index == pool->m_nSize) {
            pool->m_nFreeIndex = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        }
        if (pool->m_aFlags[index] & 0x80) { // free slot
            pool->m_aFlags[index] &= 0x7F;
            uint8& flag = pool->m_aFlags[pool->m_nFreeIndex];
            flag = static_cast<uint8>((flag & 0x80) |
                                      ((flag + 1) & 0x7F));
            return &pool->m_aStorage[pool->m_nFreeIndex];
        }
    }
}
#ifdef __clang__
#pragma GCC diagnostic pop
#endif

void CEntryInfoNode::operator delete(void* ptr) { // 0x4CFF90
    EntryInfoNodePool* pool = ms_pEntryInfoNodePool;
    const int32 index = static_cast<int32>(
        (static_cast<char*>(ptr) -
         reinterpret_cast<char*>(pool->m_aStorage)) /
        sizeof(CEntryInfoNode));
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}
