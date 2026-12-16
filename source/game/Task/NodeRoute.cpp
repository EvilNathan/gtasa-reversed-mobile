#include "NodeRoute.h"

#include "../Core/Pools.h" // CPools::ms_pNodeRoutePool

// Bodies for CNodeRoute::operator new/delete; see
// NodeRoute.h for the symbol map and why these are free
// functions carrying the exact mangled names. The only
// external dependency is CPools::ms_pNodeRoutePool
// (Pools.cpp, already reversed).

// 0x3EF6D8: CPool<CNodeRoute>::New inlined over
// CPools::ms_pNodeRoutePool (0xBC3C08). Scan from
// m_nFreeIndex + 1, wrap to slot 0 once, give up with
// nullptr after a full wrap (the free-index hint is left
// at 0 in that case). A free slot (flag bit 7 set, tested
// via ldrsb sign, TERAMATI) is claimed by clearing bit 7
// and bumping the low-7-bit generation counter, wrapping
// 0x7F -> 0. Quirks TERAMATI: the size argument is
// ignored (stride is always 0x24 == sizeof(CNodeRoute),
// madd immediate), no exception on exhaustion, and the
// generation bump re-reads the flag through m_nFreeIndex,
// which equals the found index on every path.
void* CNodeRouteOperatorNew(std::size_t) noexcept {
    CNodeRoutePool* pool = CPools::ms_pNodeRoutePool;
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

// 0x3EF75C: CPool<CNodeRoute>::Delete inlined. Mark the
// slot free (flag bit 7) and pull the free-index hint
// back to it when the hint was past it. Quirks TERAMATI:
// no null check and no bounds check — the index is plain
// pointer arithmetic over the pool storage (the original
// divides by 0x24 with an asr/magic-multiply sequence, so
// a pointer before the storage floors instead of
// truncating; only valid pool pointers are ever passed,
// INFERENSI).
void CNodeRouteOperatorDelete(void* ptr) {
    CNodeRoutePool* pool = CPools::ms_pNodeRoutePool;
    const int32 index = static_cast<int32>(
        (static_cast<char*>(ptr) -
         reinterpret_cast<char*>(pool->m_aStorage)) /
        sizeof(CNodeRoute));
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}
