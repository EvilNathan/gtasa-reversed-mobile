#pragma once

#include "TextureDatabase.h" // canonical TextureDatabaseEntry layout

// TextureDatabaseEntry — original in RWMBR/SDK/src/texdb/
// batexdb.cpp (operator==) and batexdb_runtime.cpp
// (LoadInstance / LoadPNG / Delete), declared in batexdb.h:352
// (DWARF), size 0x1F, packed. The class layout itself is
// already defined canonically in TextureDatabaseRuntime.h
// (included via TextureDatabase.h) and is NOT redefined here;
// the VALIDATEs below just re-pin it. All 4 ledger
// TextureDatabaseEntry symbols (0x2831B8, 0x2853F0, 0x285514,
// 0x2855CC) are implemented in TextureDatabaseEntry.cpp.
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build,
// sha256 12527bfd...) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF batexdb.h:358..376 + disassembly):
// name 0x00, nameHash 0x08, format/alphaFormat/streamMode/
// status bitfields 0x0C (4 bits each, low to high), flags
// 0x0E, category 0x10, detailTexture 0x11, detailTiling 0x12,
// width 0x13, height 0x15, union instance/matchingName 0x17.
// No vtable, no ctor/dtor symbols. The DWARF also declares
// inline helpers (IsAffiliate, HasDetailTexture, operator!=,
// ... batexdb.h:434..508) with no standalone symbols; they
// are not ledger rows and are not reproduced here.
//
// CONFLICT for the coordinator: the canonical class in
// TextureDatabaseRuntime.h declares LoadInstance / LoadPNG
// but NOT operator== (batexdb.h:506) or Delete (batexdb.h:503),
// and this worker may not edit that header. Those two are
// therefore declared/defined through asm-label free functions
// with the exact original mangled names. Integration fix: add
// the two member declarations to the canonical class and turn
// the definitions into members; mangling does not change.

VALIDATE_SIZE(TextureDatabaseEntry, 0x1F);
VALIDATE_OFFSET(TextureDatabaseEntry, name, 0x0);
VALIDATE_OFFSET(TextureDatabaseEntry, nameHash, 0x8);
VALIDATE_OFFSET(TextureDatabaseEntry, flags, 0xE);
VALIDATE_OFFSET(TextureDatabaseEntry, category, 0x10);
VALIDATE_OFFSET(TextureDatabaseEntry, detailTexture, 0x11);
VALIDATE_OFFSET(TextureDatabaseEntry, detailTiling, 0x12);
VALIDATE_OFFSET(TextureDatabaseEntry, width, 0x13);
VALIDATE_OFFSET(TextureDatabaseEntry, height, 0x15);
VALIDATE_OFFSET(TextureDatabaseEntry, instance, 0x17);
// format/alphaFormat/streamMode/status are bitfields at 0x0C
// (no offsetof).

// TextureDatabaseEntry::operator==(TextureDatabaseEntry
// const&) const — 0x2831B8, returns bool (DWARF).
bool TextureDatabaseEntry_Equal(const TextureDatabaseEntry* self,
                                const TextureDatabaseEntry& other)
    asm("_ZNK20TextureDatabaseEntryeqERKS_");

// TextureDatabaseEntry::Delete() — 0x2855CC, returns uint32
// texels freed (DWARF "unsigned int").
uint32 TextureDatabaseEntry_Delete(TextureDatabaseEntry* self)
    asm("_ZN20TextureDatabaseEntry6DeleteEv");
