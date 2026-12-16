#pragma once

#include "TextureDatabaseRuntime.h"

// TextureDatabase — original in RWMBR/SDK/src/texdb/batexdb.cpp,
// declared in batexdb.h:516 (DWARF), size 0xA8. The class layout
// itself is already defined canonically in
// TextureDatabaseRuntime.h (base of TextureDatabaseRuntime) and
// is NOT redefined here; the VALIDATEs below just re-pin it.
// All 9 ledger TextureDatabase symbols (0x283808..0x285128) are
// implemented in TextureDatabase.cpp, except the destructor
// (D1/D2 0x283808, D0 0x2839BC), which already lives inline in
// TextureDatabaseRuntime.h and is emitted weak from this TU too.
// Status: reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build,
// sha256 12527bfd...) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00, name 0x08,
// categories 0x10, entries 0x20, thumbs[6] 0x30, toFree 0x90,
// loadedFormat 0xA0, size 0xA8.
//
// CONFLICT for the coordinator: the canonical class in
// TextureDatabaseRuntime.h declares LoadEntries / LoadThumbs /
// LoadDataOffsets / GetPNGFilename but NOT LoadEntry (0x2839E0)
// or LoadDataFile (0x2845B4), and this worker may not edit that
// header. Those two are therefore declared/defined through
// asm-label free functions with the exact original mangled
// names. Integration fix: add the two member declarations to
// the canonical class and turn the definitions into members;
// mangling does not change. Likewise the inline destructor in
// the canonical header should move out-of-line into
// TextureDatabase.cpp at integration (weak duplicates merge
// harmlessly until then).

VALIDATE_SIZE(TextureDatabase, 0xA8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(TextureDatabase, name, 0x8);
VALIDATE_OFFSET(TextureDatabase, categories, 0x10);
VALIDATE_OFFSET(TextureDatabase, entries, 0x20);
VALIDATE_OFFSET(TextureDatabase, thumbs, 0x30);
VALIDATE_OFFSET(TextureDatabase, toFree, 0x90);
VALIDATE_OFFSET(TextureDatabase, loadedFormat, 0xA0);
#pragma GCC diagnostic pop

// TextureDatabase::LoadEntry(char*, bool) — 0x2839E0. The bool
// is never read by the original (TERAMATI, quirk kept).
void TextureDatabase_LoadEntry(TextureDatabase* self, char* line,
                               bool hashName)
    asm("_ZN15TextureDatabase9LoadEntryEPcb");

// TextureDatabase::LoadDataFile(char const*,
// TDBArray<TextureListingContainer>&) — 0x2845B4.
bool TextureDatabase_LoadDataFile(
    TextureDatabase* self, const char* filename,
    TDBArray<TextureListingContainer>& intoArray)
    asm("_ZN15TextureDatabase12LoadDataFileEPKcR8TDBArrayI23"
        "TextureListingContainerE");
