#pragma once

#include "../../core/Types.h"

// EntryIndex — local struct of RWMBR/SDK/src/texdb/
// batexdb_runtime.cpp:1217 (DWARF), the TextureDatabaseRuntime
// TU; used only by TextureDatabaseRuntime::SortEntries as the
// qsort element/comparator pair (index = original entry slot,
// hash = nameHash % numHashes). The canonical family header
// TextureDatabaseRuntime.h does NOT declare it (TERAMATI), so
// the definition lives here instead of being duplicated; only
// Types.h is needed. This TU implements the 1 ledger
// EntryIndex symbol, sort (0x287D14, 16 bytes), from the arm64
// disassembly of the locked target (sha256 12527bfd...).
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): index uint32 @0x0, hash int32
// @0x4, size 0x8, no vptr. sort is static, returns int
// (DWARF), and is a WEAK symbol in the original (defined
// in-class at batexdb_runtime.cpp:1221); here it is a strong
// out-of-line definition with the same mangling.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TextureDatabaseRuntime.cpp still carries its own local
//   EntryIndex definition (identical layout/declaration, so
//   ODR-compatible) and declares sort external; replace it
//   with #include "EntryIndex.h" so this TU provides sort.
// - tests/test_texture_database_runtime.cpp defines its own
//   EntryIndex plus a STRONG sort body; linking it together
//   with EntryIndex.cpp duplicates the symbol. Drop that
//   local copy and include this header instead.
// - tests/collision_stubs.cpp weak-stubs sort (stub_tdb_5);
//   the strong definition here wins when linked together.
//
// Quirks preserved (TERAMATI, see EntryIndex.cpp): sort is a
// plain signed subtraction a.hash - b.hash (wrapping 32-bit
// sub, no three-way compare), index is ignored, and neither
// pointer is null-checked. In SortEntries hash is a small
// non-negative bucket number, so the wrap is unreachable
// there (INFERENSI from the caller).

struct EntryIndex {
    uint32 index; // 0x00
    int32 hash;   // 0x04

    // qsort comparator (0x287D14): a.hash - b.hash.
    static int32 sort(const void* a, const void* b);
};

VALIDATE_SIZE(EntryIndex, 0x8);
VALIDATE_OFFSET(EntryIndex, index, 0x0);
VALIDATE_OFFSET(EntryIndex, hash, 0x4);
