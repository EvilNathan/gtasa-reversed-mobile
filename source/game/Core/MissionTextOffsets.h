#pragma once

#include "Text.h"

// CMissionTextOffsets — Text/text.cpp in the original
// (DWARF text.h:109, byte_size 0x964, no vtable). Its one
// ledger symbol, Load (0x66D2A8, 188 bytes), is
// reimplemented in MissionTextOffsets.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device (verified only after Farhan's real-device A/B
// test).
//
// Layout (TERAMATI, DWARF + disassembly): the canonical
// MissionTextOffset/CMissionTextOffsets definitions
// already live in Text.h (MissionTextOffset: KeyStem
// char[8] text.h:105 +0x00, Offset UInt32 text.h:106
// +0x08, size 0x0C; CMissionTextOffsets: OffsetEntries
// MissionTextOffset[200] text.h:112 +0x000,
// NumberOfEntries UInt16 text.h:113 +0x960, size 0x964)
// and are reused here, not redefined. Text.h declares no
// CMissionTextOffsets methods, and C++ cannot reopen the
// class, so Load is declared below as a free function
// with an explicit `self` and an asm label carrying the
// exact original mangled name. CONFLICT/integration note
// for the coordinator: when Text.h is deduped, move this
// declaration into CMissionTextOffsets as a member
// (dropping `self`/asm label) and adjust the
// definition/callers; the body does not change. Note
// CText::Load (Text.cpp) currently inlines this body for
// the TABL chunk instead of calling it, as the original
// does at 0x66D7D8 (TERAMATI, DWARF inlined_subroutine).
//
// Signature is DWARF (TERAMATI, text.h:116): Load returns
// void (no DW_AT_type) and takes (const UInt32, u_native,
// UInt32*, int32). The file handle is unsigned long long
// ('y', u_native, see FileMgr.h); the trailing int32
// mangles as 'i'. Parameter names are INFERENSI. DWARF
// also declares a ctor (text.h:115) but it has no symbol
// in the locked build/ledger (inlined into CText), so it
// is not declared/defined here; BELUM TERBUKTI whether a
// dtor was declared.
//
// Quirks retained (TERAMATI, detail in
// MissionTextOffsets.cpp): the trailing int32 argument
// and the Read_old result are ignored; only
// (size / 12) * 12 bytes are read and added to *offset
// (the size % 12 remainder is dropped, unlike the
// CKeyArray/CData siblings); there is no clamp to the
// 200-entry array, so a larger chunk overruns
// OffsetEntries (and NumberOfEntries itself) before
// NumberOfEntries is stored last as (uint16)(size / 12);
// and a store-free loop over the entry count hangs
// forever when size / 12 > 0xFFFF.

VALIDATE_SIZE(MissionTextOffset, 0xC);
VALIDATE_OFFSET(MissionTextOffset, KeyStem, 0x0);
VALIDATE_OFFSET(MissionTextOffset, Offset, 0x8);
VALIDATE_SIZE(CMissionTextOffsets, 0x964);
VALIDATE_OFFSET(CMissionTextOffsets, OffsetEntries, 0x0);
VALIDATE_OFFSET(CMissionTextOffsets, NumberOfEntries, 0x960);

// 0x66D2A8, void CMissionTextOffsets::Load(const uint32,
// u_native, uint32*, int32)
void CMissionTextOffsets_Load(CMissionTextOffsets* self,
                              uint32 size,
                              unsigned long long file,
                              uint32* offset, int32 unused)
    asm("_ZN19CMissionTextOffsets4LoadEjyPji");
