// CEntryInfoList — see EntryInfoList.h. Body from the
// arm64 disassembly of the locked target build,
// 0x4CFFD8..0x4D007C (164 bytes, no calls). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Flush walks the list from m_pHead, unlinks every node
// (head advance, previous->next, next->previous) and
// returns its slot to CPools::ms_pEntryInfoNodePool: the
// CEntryInfoNode operator delete / CPool::Delete body is
// inlined here (flag bit 7 set, free-index hint pulled
// back), exactly as in Buildings/EntryInfoNode.cpp; no
// operator delete call is emitted. Quirks kept as-is
// (TERAMATI):
// - An empty list returns before the pool global is even
//   loaded, so flushing with a null pool pointer is safe;
//   a non-empty list dereferences the pool unchecked.
// - Only m_pPrevious/m_pNext (0x18/0x20) are touched. The
//   node's m_ppListHead/m_pPtrNode/m_pSector fields are
//   neither unlinked from any sector list nor cleared,
//   and the freed slot's bytes keep their stale contents.
// - The generation bits of the pool flag are untouched;
//   the hint ends at min(initial hint, flushed indices).
// - The head comparison is re-done against the reloaded
//   m_pHead every iteration. In a well-formed acyclic
//   list the node is always the head (m_pHead advances to
//   next each step), so the non-head unlink path is only
//   reachable through an inconsistent list (INFERENSI);
//   a cyclic list never terminates and re-frees slots.
// - The slot index is plain pointer arithmetic over the
//   pool storage (the original divides by 0x28 with an
//   asr/magic-multiply sequence, so a pointer before the
//   storage floors instead of truncating; only valid pool
//   pointers are ever passed, INFERENSI). Double-flush is
//   a no-op only because m_pHead is left null.

#include "EntryInfoList.h"

#include <cstddef>

// CPool<CEntryInfoNode> layout mirror (Core/Pools.h cannot
// be included with Core/Physical.h; see EntryInfoList.h):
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

void CEntryInfoList::Flush() { // 0x4CFFD8
    for (CEntryInfoNode* node = m_pHead; node;) {
        CEntryInfoNode* next = node->m_pNext;
        if (m_pHead == node)
            m_pHead = next;
        if (node->m_pPrevious)
            node->m_pPrevious->m_pNext = next;
        if (next)
            next->m_pPrevious = node->m_pPrevious;

        // Inlined CEntryInfoNode::operator delete over
        // CPools::ms_pEntryInfoNodePool.
        EntryInfoNodePool* pool = ms_pEntryInfoNodePool;
        const int32 index = static_cast<int32>(
            (reinterpret_cast<char*>(node) -
             reinterpret_cast<char*>(pool->m_aStorage)) /
            sizeof(CEntryInfoNode));
        pool->m_aFlags[index] |= 0x80;
        if (pool->m_nFreeIndex > index)
            pool->m_nFreeIndex = index;

        node = next;
    }
}
