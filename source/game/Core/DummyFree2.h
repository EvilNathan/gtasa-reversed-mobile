#pragma once

#include "Dummy.h" // canonical CDummy (size 0x60) + CPools /
                   // CDummyPool via Pools.h (reused)

// DummyFree2 — the 2 free functions of the original
// Core/Dummy.cpp not yet reversed (ledger scope=game,
// source_file_dwarf exactly 'Core/Dummy.cpp', status !=
// reversed: 2 rows; the CDummy ctor/dtor/new/delete are
// already in Dummy.h/.cpp), reimplemented in DummyFree2.cpp
// from the arm64 disassembly of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the copy read). Status: reversed, NOT
// verified on device. Claims are TERAMATI (DWARF/
// disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. Parameter names are
// INFERENSI (no formal-parameter DIEs survive); return type
// bool is DWARF for both.
//
// Layout (TERAMATI): CDummy is 0x60 bytes (VALIDATE_SIZE in
// Dummy.h) and CDummyPool is the usual 0x20-byte CPool —
// m_aStorage +0x00, m_aFlags +0x08, m_nSize +0x10,
// m_nFreeIndex +0x14. The only global read is
// CPools::ms_pDummyPool @ 0xBC3BD8 (GOT reloc TERAMATI).
//
// Behaviour (TERAMATI, disassembly): both functions are
// byte-for-byte the same test; DWARF shows
// IsDummyPointerValid_NotInWorld inlined into
// IsDummyPointerValid (call Dummy.cpp:120) with nothing
// after it, so despite the name the plain variant adds no
// in-world/entry-list check at all (unlike the object/
// vehicle pair in PoolsTemplate.cpp). The test: dummy is
// non-null, and the slot index derived from
// (dummy - pool->m_aStorage) / 0x60 satisfies
// 0 <= index <= pool->m_nSize, with the pointer landing in
// the first 32 bytes of its slot. Quirks kept:
// - index == m_nSize is accepted (signed >=, not >): a
//   pointer one slot past the end, within 32 bytes of that
//   slot start, is "valid"; with m_nSize == 0 even slot 0
//   is valid.
// - The slot flag byte is never read: a free slot
//   (bit 7 set) counts as valid, generation ignored.
// - No type/model check on the dummy itself.
// - Null dummy returns false before the pool pointer is
//   dereferenced, so null is safe even with no pool; a
//   non-null dummy with a null pool dereferences the pool
//   unchecked.
// - The 32-byte window comes from the original's
//   modular-inverse index arithmetic ((diff >> 5) *
//   0xAAAAAAAB, low 32 bits); a pointer 32..95 bytes into
//   a slot, or before the storage, derives a negative or
//   huge index and is rejected. Only a pointer far enough
//   away to wrap the 32-bit index back into range could
//   differ from the readable form in DummyFree2.cpp
//   (BELUM TERBUKTI that any caller can produce one).

VALIDATE_SIZE(CDummyPool, 0x20);
VALIDATE_OFFSET(CDummyPool, m_aStorage, 0x0);
VALIDATE_OFFSET(CDummyPool, m_aFlags, 0x8);
VALIDATE_OFFSET(CDummyPool, m_nSize, 0x10);

// 0x4CA5E0, size 68, decl Dummy.cpp:118. Exactly
// IsDummyPointerValid_NotInWorld(dummy) (see above).
bool IsDummyPointerValid(CDummy* dummy);

// 0x4CA624, size 68, decl Dummy.cpp:129. Pool-range test
// only; never looks at the world entry list.
bool IsDummyPointerValid_NotInWorld(CDummy* dummy);
