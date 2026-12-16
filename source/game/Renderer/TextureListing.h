#pragma once

#include "RQTexture.h"       // RQTextureFormat (GetRQFormat)
#include "TextureDatabase.h" // canonical TextureListing layout

// TextureListing — original in RWMBR/SDK/src/texdb/batexdb.cpp,
// declared in batexdb.h:277 (DWARF), size 0x08. The class
// layout itself is already defined canonically in
// TextureDatabaseRuntime.h (included via TextureDatabase.h)
// and is NOT redefined here; the VALIDATEs below just re-pin
// it. All 5 ledger TextureListing symbols (0x28324C..0x2836A4)
// are implemented in TextureListing.cpp. Status: reversed,
// NOT yet verified on device (verified only by Farhan after
// a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build,
// sha256 12527bfd...) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF batexdb.h:281..285 + disassembly):
// nameHash 0x00, format 0x02 (a GL-style enum value, see
// TextureListing.cpp), width 0x04, height 0x06 bits 0..14,
// hasMipChain 0x06 bit 15. No vtable, no ctor/dtor symbols.
//
// CONFLICT for the coordinator: the canonical class in
// TextureDatabaseRuntime.h declares only GetTotalSize
// (batexdb.h:287) and GetRLESegSize (batexdb.h:291), not
// GetMipCount (288), GetMipSize (289) or GetRQFormat (290),
// and this worker may not edit that header. Those three are
// therefore declared/defined through asm-label free
// functions with the exact original mangled names.
// Integration fix: add the three member declarations to the
// canonical class and turn the definitions into members;
// mangling does not change.

VALIDATE_SIZE(TextureListing, 0x8);
VALIDATE_OFFSET(TextureListing, nameHash, 0x0);
VALIDATE_OFFSET(TextureListing, format, 0x2);
VALIDATE_OFFSET(TextureListing, width, 0x4);
// height/hasMipChain are bitfields at 0x06 (no offsetof).

// TextureListing::GetMipCount() const — 0x283454.
uint32 TextureListing_GetMipCount(const TextureListing* self)
    asm("_ZNK14TextureListing11GetMipCountEv");

// TextureListing::GetMipSize(unsigned int) const — 0x2834A8.
uint32 TextureListing_GetMipSize(const TextureListing* self,
                                 uint32 level)
    asm("_ZNK14TextureListing10GetMipSizeEj");

// TextureListing::GetRQFormat() const — 0x2836A4.
RQTextureFormat TextureListing_GetRQFormat(
    const TextureListing* self)
    asm("_ZNK14TextureListing11GetRQFormatEv");
