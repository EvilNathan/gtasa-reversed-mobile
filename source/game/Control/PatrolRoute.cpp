#include "PatrolRoute.h"

#include <cstring>

#include "../Core/Pools.h" // CPools::ms_pPatrolRoutePool

// Bodies for CPatrolRoute; see PatrolRoute.h for the symbol
// map. The only external dependencies are
// CPools::ms_pPatrolRoutePool (Pools.cpp, already reversed)
// and strcpy (PLT 0x22B850, GOT relocation strcpy@LIBC,
// TERAMATI).

// 0x63E154: bare ret (weak in the original). Defined as D2
// only via asm label so no D1 symbol is emitted, matching
// the original symbol set (TERAMATI).
__attribute__((used)) void DestructPatrolRoute(CPatrolRoute* self)
    asm("_ZN12CPatrolRouteD2Ev");
void DestructPatrolRoute(CPatrolRoute*) {}

// 0x3EF604: CPool<CPatrolRoute>::New inlined over
// CPools::ms_pPatrolRoutePool (0xBC3C00). Scan from
// m_nFreeIndex + 1, wrap to slot 0 once, give up with
// nullptr after a full wrap (the free-index hint is left at
// 0 in that case). A free slot (flag bit 7 set) is claimed
// by clearing bit 7 and bumping the low-7-bit generation
// counter, wrapping 0x7F -> 0. Quirks TERAMATI: the size
// argument is ignored (stride is always sizeof(CPatrolRoute)
// == 0x1A4), no exception on exhaustion, and the generation
// bump re-reads the flag through m_nFreeIndex, which equals
// the found index on every path.
void* CPatrolRoute::operator new(std::size_t) noexcept {
    CPatrolRoutePool* pool = CPools::ms_pPatrolRoutePool;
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

// 0x3EF688: CPool<CPatrolRoute>::Delete inlined. Mark the
// slot free (flag bit 7) and pull the free-index hint back
// to it when the hint was past it. Quirks TERAMATI: no null
// check and no bounds check — the index is plain pointer
// arithmetic over the pool storage (the original divides by
// 0x1A4 with a shift/multiply sequence, so a pointer before
// the storage floors instead of truncating; only valid pool
// pointers are ever passed, INFERENSI).
void CPatrolRoute::operator delete(void* ptr) {
    CPatrolRoutePool* pool = CPools::ms_pPatrolRoutePool;
    const int32 index = static_cast<int32>(
        (static_cast<char*>(ptr) -
         reinterpret_cast<char*>(pool->m_aStorage)) /
        sizeof(CPatrolRoute));
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}

// 0x63E158: if m_iRouteSize < 2, return untouched (negative
// sizes included, TERAMATI). Otherwise swap, for
// i in [0, size/2), element i with element size-1-i: first
// the route point (whole CVector through a stack temporary),
// then the anim descriptor's two strings via six strcpy
// calls through a stack CAnimNameDescriptor temporary, in
// the order temp-name, temp-group, i-name, i-group, j-name,
// j-group (TERAMATI). The middle element of an odd size is
// untouched and m_iRouteSize itself is never written.
// Quirks TERAMATI: no cap at the 8-element arrays (a size
// above 8 reads/writes past m_anims/m_routePoints, and the
// loop bound is fixed from the size read on entry), and
// strcpy is unbounded — a name/group without a NUL inside
// its 24/16-byte field overflows the destination, while
// bytes past the NUL in a destination field are left as
// they were instead of being copied.
void CPatrolRoute::Reverse() {
    const int32 size = m_iRouteSize;
    if (size < 2)
        return;
    for (int32 i = 0; i < size / 2; ++i) {
        const int32 j = size - 1 - i;
        const CVector point = m_routePoints[i];
        m_routePoints[i] = m_routePoints[j];
        m_routePoints[j] = point;
        CAnimNameDescriptor anim;
        std::strcpy(anim.m_animName, m_anims[i].m_animName);
        std::strcpy(anim.m_animGroupName,
                    m_anims[i].m_animGroupName);
        std::strcpy(m_anims[i].m_animName, m_anims[j].m_animName);
        std::strcpy(m_anims[i].m_animGroupName,
                    m_anims[j].m_animGroupName);
        std::strcpy(m_anims[j].m_animName, anim.m_animName);
        std::strcpy(m_anims[j].m_animGroupName,
                    anim.m_animGroupName);
    }
}
