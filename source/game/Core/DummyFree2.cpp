#include "DummyFree2.h"

#include <cstddef>

// DummyFree2 — reimplemented from the arm64 disassembly of
// the locked target build (SHA-256 12527bfd...c6af11),
// functions at 0x4CA5E0 and 0x4CA624. Status: reversed, NOT
// yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Quirks are kept as-is (see
// the header): index == m_nSize accepted, slot flags never
// read, no in-world check in either variant.
//
// The original derives the index with a modular-inverse
// multiply: ((dummy - m_aStorage) >> 5) * 0xAAAAAAAB, low
// 32 bits kept, rejecting a set sign bit and accepting when
// m_nSize >= index (signed). For a byte offset
// 0x60*index + r that yields index only when r < 32; r in
// [32, 64) yields a negative value and r in [64, 96) a huge
// positive one, both rejected. The readable form below
// reproduces that window exactly; only an offset large
// enough to wrap the 32-bit index could differ (BELUM
// TERBUKTI reachable, cf. PoolsTemplate.cpp).

bool IsDummyPointerValid_NotInWorld(CDummy* dummy) { // 0x4CA624
    if (!dummy)
        return false;
    const CDummyPool* pool = CPools::ms_pDummyPool;
    const std::ptrdiff_t diff =
        reinterpret_cast<const uint8*>(dummy) -
        reinterpret_cast<const uint8*>(pool->m_aStorage);
    if (diff < 0)
        return false;
    if (diff % static_cast<std::ptrdiff_t>(sizeof(CDummy)) >= 32)
        return false; // outside the accepted window (quirk)
    const std::ptrdiff_t index =
        diff / static_cast<std::ptrdiff_t>(sizeof(CDummy));
    return index <= pool->m_nSize; // == accepted (quirk)
}

bool IsDummyPointerValid(CDummy* dummy) { // 0x4CA5E0
    // DWARF: the _NotInWorld body inlined at Dummy.cpp:120
    // is the whole function; no in-world check follows.
    return IsDummyPointerValid_NotInWorld(dummy);
}
