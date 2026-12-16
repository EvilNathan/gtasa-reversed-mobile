#include "Dummy.h"

// Bodies for CDummy; see Dummy.h for the symbol map. The only
// external dependency is CPools::ms_pDummyPool (Pools.cpp,
// already reversed) plus the CEntity base ctor/dtor
// (Entity.cpp, already reversed).

// 0x4CA468: CEntity::CEntity() (PLT call, TERAMATI), then
// m_info byte at +0x5A &= 0xF8, |= 5 — type 5 (dummy) with
// the status bits the base ctor set preserved (TERAMATI).
// Nothing else is initialised; CDummy has no own members.
CDummy::CDummy() {
    SetType(5); // dummy
}

// 0x4CA4AC: a bare tail-branch to CEntity::~CEntity (D2);
// the deleting destructor D0 0x4CA4B0 runs the same base dtor
// and then the pool free inlined below as operator delete.
// A defaulted destructor reproduces both.
CDummy::~CDummy() = default;

// 0x4CA55C: CPool<CDummy>::New inlined over
// CPools::ms_pDummyPool. Scan from m_nFreeIndex + 1, wrap to
// slot 0 once, give up with nullptr after a full wrap (the
// free-index hint is left at 0 in that case). A free slot
// (flag bit 7 set) is claimed by clearing bit 7 and bumping
// the low-7-bit generation counter, wrapping 0x7F -> 0.
// Quirks TERAMATI: the size argument is ignored (stride is
// always sizeof(CDummy) == 0x60), no exception on exhaustion,
// and the generation bump re-reads the flag through
// m_nFreeIndex, which equals the found index on every path.
void* CDummy::operator new(std::size_t) noexcept {
    CDummyPool* pool = CPools::ms_pDummyPool;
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

// 0x4CA514: CPool<CDummy>::Delete inlined (also inlined into
// the D0 destructor 0x4CA4B0). Mark the slot free (flag
// bit 7) and pull the free-index hint back to it when the
// hint was past it. Quirks TERAMATI: no null check and no
// bounds check — the index is plain pointer arithmetic over
// the pool storage (the original divides by 0x60 with a
// shift/multiply sequence, so a pointer before the storage
// floors instead of truncating; only valid pool pointers
// are ever passed, INFERENSI).
void CDummy::operator delete(void* ptr) {
    CDummyPool* pool = CPools::ms_pDummyPool;
    const int32 index = static_cast<int32>(
        (static_cast<char*>(ptr) -
         reinterpret_cast<char*>(pool->m_aStorage)) /
        sizeof(CDummy));
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}
