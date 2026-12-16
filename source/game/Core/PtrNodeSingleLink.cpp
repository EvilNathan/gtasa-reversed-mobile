#include "PtrNodeSingleLink.h"

#include <cstdint>

// CPtrNodeSingleLink — reimplemented from the arm64
// disassembly of the locked target build (SHA-256
// 12527bfd...c6af11): operator new 0x4F27F0, operator delete
// 0x4F2870. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Quirks of the original are kept and noted.
//
// Both operators work on CPools::ms_pPtrNodeSingleLinkPool
// (0xBC3BA0; the GOT slot 0x84DE48 both load through carries
// an R_AARCH64_GLOB_DAT relocation to that symbol, TERAMATI)
// with the CPool layout from Pools.h: storage +0x00, flag
// bytes +0x08 (bit 7 = free, low 7 bits = generation), size
// +0x10, free index +0x14. Slot stride is 0x10 (lsl #4).

void* CPtrNodeSingleLink::operator new(std::size_t) noexcept {
    // 0x4F27F0. The size argument is never read (TERAMATI).
    // Scan starts at m_nFreeIndex + 1 and wraps at most once:
    // hitting m_nSize resets m_nFreeIndex to 0, and hitting
    // it a second time returns nullptr leaving m_nFreeIndex
    // at 0 (quirk TERAMATI). The wrap-once flag is a local
    // starting false; the pool's m_bDealWithNoMemory byte is
    // never loaded, so it has no effect here (TERAMATI).
    // A free slot (flag bit 7 set) is claimed by clearing
    // bit 7 and bumping the 7-bit generation, which wraps
    // 127 -> 0. The generation bump and the returned pointer
    // are indexed by the reloaded m_nFreeIndex, not by the
    // scan candidate (TERAMATI; identical single-threaded).
    // No null check on the pool: allocating before
    // CPools::Initialise dereferences null (TERAMATI).
    auto* pool = CPools::ms_pPtrNodeSingleLinkPool;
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
        if (static_cast<int8>(pool->m_aFlags[index]) < 0) {
            pool->m_aFlags[index] &= 0x7F;
            const int32 freeIndex = pool->m_nFreeIndex;
            const uint8 flag = pool->m_aFlags[freeIndex];
            pool->m_aFlags[freeIndex] = static_cast<uint8>(
                (flag & 0x80) | ((flag + 1) & 0x7F));
            return &pool->m_aStorage[freeIndex];
        }
    }
}

void CPtrNodeSingleLink::operator delete(void* ptr) {
    // 0x4F2870. No null or range check (TERAMATI): the slot
    // index is (ptr - storage) >> 4, its free bit is set
    // (generation untouched), and m_nFreeIndex rewinds to it
    // only if it was further along, so a just-freed slot is
    // not the next one handed out unless the scan wraps.
    // The flag index is the low 32 bits of the shifted
    // difference sign-extended (sbfx #4,#32), while the
    // rewind comparison uses the low 32 bits of the logical
    // shift (lsr #4) as a signed value (TERAMATI; identical
    // for any in-pool pointer, kept for out-of-pool ones).
    // The node's contents are not touched (TERAMATI).
    auto* pool = CPools::ms_pPtrNodeSingleLinkPool;
    const auto diff = static_cast<std::uintptr_t>(
                          reinterpret_cast<std::uintptr_t>(ptr) -
                          reinterpret_cast<std::uintptr_t>(
                              pool->m_aStorage)) >>
                      4;
    const int32 index = static_cast<int32>(diff);
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}
