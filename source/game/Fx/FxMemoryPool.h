#pragma once

#include "../../core/Types.h"

// FxMemoryPool_c — canonical owner (original Effects/fxMem.h:39,
// bodies in Effects/fxMem.cpp). All 9 ledger FxMemoryPool_c symbols
// (ctor/dtor C1/C2/D1/D2 aliases counted separately) reimplemented
// in FxMemoryPool.cpp from the arm64 disassembly at
// 0x43E928..0x43E9C8 of the locked target build (libGTASA.so
// sha256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is spelled
// uint8 here (same ABI/mangling).
//
// Layout (TERAMATI, DWARF): no vtable, size 0x10.
// m_pMem 0x00 (uint8*), m_size 0x08 (uint32), m_currByte 0x0C
// (uint32). GetMem parameter names are INFERENSI (DWARF carries no
// names; callers pass (size, 4)).
//
// QUIRKS preserved (TERAMATI):
// - Ctor/dtor/Optimise are empty: members are left uninitialised
//   by the ctor and the buffer is not freed by the dtor.
// - Init always allocates exactly 0x80000 bytes via
//   CMemoryMgr::Malloc and zeroes them; on allocation failure it
//   returns 0 with m_size/m_currByte already set. Re-Init leaks
//   the previous buffer.
// - Exit frees m_pMem if non-null but does not clear it (or
//   m_size/m_currByte), so a second Exit double-frees.
// - Reset only zeroes m_currByte; contents are not cleared.
// - GetMem is a bump allocator with NO bounds check against
//   m_size: it aligns the m_currByte offset (not the absolute
//   pointer), advances by size, and returns m_pMem + old offset,
//   even past the end of the buffer. All arithmetic wraps in
//   uint32, so negative size/align act as huge unsigned values.
// - GetMem with align == 0 follows the arm64 udiv-by-zero result
//   (quotient 0, remainder = m_currByte): a nonzero m_currByte is
//   reset to 0 before allocating. Reproduced with defined
//   unsigned arithmetic instead of % 0.
//
// CONFLICTS / DEDUPE for the coordinator (do not include together):
// - Fx/FxManager.h defines its own FxMemoryPool_c (same layout and
//   signatures). This header is the canonical owner; replace that
//   definition with an include of this file at integration.

class FxMemoryPool_c {
public:
    uint8* m_pMem;     // 0x00
    uint32 m_size;     // 0x08
    uint32 m_currByte; // 0x0C

    FxMemoryPool_c();  // 0x43E928 (C1/C2), empty
    ~FxMemoryPool_c(); // 0x43E92C (D1/D2), empty

    uint8 Init();  // 0x43E930, bool8: 1 ok, 0 alloc failure
    void Exit();   // 0x43E974
    void Reset();  // 0x43E984
    // 0x43E98C: bump-allocate `size` bytes at `align`-aligned offset
    uint8* GetMem(int32 size, int32 align);
    void Optimise(); // 0x43E9C4, empty
};
VALIDATE_SIZE(FxMemoryPool_c, 0x10);
VALIDATE_OFFSET(FxMemoryPool_c, m_pMem, 0x0);
VALIDATE_OFFSET(FxMemoryPool_c, m_size, 0x8);
VALIDATE_OFFSET(FxMemoryPool_c, m_currByte, 0xC);
