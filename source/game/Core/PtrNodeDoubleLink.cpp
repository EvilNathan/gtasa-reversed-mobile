#include "PtrNodeDoubleLink.h"

// Bodies for CPtrNodeDoubleLink; see PtrNodeDoubleLink.h for
// the symbol map. The only external dependency is
// CPools::ms_pPtrNodeDoubleLinkPool (Pools.cpp, already
// reversed).

// 0x4F28AC: CPool<CPtrNodeDoubleLink>::New inlined over
// CPools::ms_pPtrNodeDoubleLinkPool. Scan from
// m_nFreeIndex + 1, wrap to slot 0 once, give up with nullptr
// after a full wrap (the free-index hint is left at 0 in that
// case). A free slot (flag bit 7 set) is claimed by clearing
// bit 7 and bumping the low-7-bit generation counter,
// wrapping 0x7F -> 0. Quirks TERAMATI: the size argument is
// ignored (stride is always sizeof(CPtrNodeDoubleLink) ==
// 0x18, the madd constant in the original), no exception on
// exhaustion, the generation bump re-reads the flag through
// m_nFreeIndex (which equals the found index on every path),
// and the pool pointer is dereferenced unchecked — allocating
// before CPools::Initialise crashes. Since the pool starts
// with m_nFreeIndex == 0, slot 0 is only handed out after the
// scan wraps.
void* CPtrNodeDoubleLink::operator new(std::size_t) throw() {
    CPtrNodeDoubleLinkPool* pool =
        CPools::ms_pPtrNodeDoubleLinkPool;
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

// 0x4F2930: CPool<CPtrNodeDoubleLink>::Delete inlined. Mark
// the slot free (flag bit 7, generation untouched) and pull
// the free-index hint back to it when the hint was past it.
// Quirks TERAMATI: no null check and no bounds check — the
// index is plain typed pointer arithmetic over the pool
// storage. The original's shift/multiply division sequence
// assumes the difference is a multiple of 0x18 (TERAMATI: it
// only yields the slot index then), so only valid pool
// pointers may be passed (INFERENSI). Deleting an already
// free slot is a no-op apart from the hint rewind.
void CPtrNodeDoubleLink::operator delete(void* ptr) {
    CPtrNodeDoubleLinkPool* pool =
        CPools::ms_pPtrNodeDoubleLinkPool;
    const int32 index = static_cast<int32>(
        static_cast<CPtrNodeDoubleLink*>(ptr) - pool->m_aStorage);
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}
