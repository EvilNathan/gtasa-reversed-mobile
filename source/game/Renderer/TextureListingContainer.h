#pragma once

#include "TextureDatabase.h" // canonical container/entry layout
#include "TextureListing.h"  // GetRQFormat/GetMipCount/GetMipSize

// TextureListingContainer — original in RWMBR/SDK/src/texdb/
// batexdb.cpp (dtor) and batexdb_runtime.cpp (CreateRaster),
// declared in batexdb.h:294 (DWARF), size 0x15, packed. The
// class layout itself is already defined canonically in
// TextureDatabaseRuntime.h (included via TextureDatabase.h)
// and is NOT redefined here; the VALIDATEs below just re-pin
// it. All 3 ledger TextureListingContainer symbols (dtor
// D1/D2 0x2837D4, CreateRaster 0x2851DC) are implemented in
// TextureListingContainer.cpp. Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build,
// sha256 12527bfd...) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF batexdb.h:295..298 + disassembly):
// listing 0x00, data 0x08, dataSize 0x10, ownsData 0x14.
// No vtable. DWARF also declares Create (batexdb.h:301) and
// Write (batexdb.h:304) but the locked build has no symbols
// for them and they are not ledger rows; not reproduced
// (BELUM TERBUKTI bodies).
//
// CONFLICT for the coordinator: the canonical class in
// TextureDatabaseRuntime.h declares the dtor but NOT
// CreateRaster (batexdb.h:307), and this worker may not edit
// that header. CreateRaster is therefore declared/defined
// through an asm-label free function with the exact original
// mangled name. Integration fix: add the member declaration
// to the canonical class and turn the definition into a
// member; mangling does not change. Likewise
// TextureDatabaseEntry.cpp's private asm-label declaration of
// CreateRaster and the strong dtor/CreateRaster stubs in
// tests/test_texture_database*.cpp should be dropped in
// favour of this header / the real definitions (weak inert
// stubs in tests/collision_stubs.cpp merge harmlessly).

VALIDATE_SIZE(TextureListingContainer, 0x15);
VALIDATE_OFFSET(TextureListingContainer, listing, 0x0);
VALIDATE_OFFSET(TextureListingContainer, data, 0x8);
VALIDATE_OFFSET(TextureListingContainer, dataSize, 0x10);
VALIDATE_OFFSET(TextureListingContainer, ownsData, 0x14);

// TextureListingContainer::CreateRaster(
//     TextureDatabaseEntry const&) const — 0x2851DC.
RwRaster* TextureListingContainer_CreateRaster(
    const TextureListingContainer* self,
    const TextureDatabaseEntry& entry)
    asm("_ZNK23TextureListingContainer12CreateRasterERK20"
        "TextureDatabaseEntry");
