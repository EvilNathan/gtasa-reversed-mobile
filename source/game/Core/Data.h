#pragma once

#include "Text.h"

// CData — Text/text.cpp in the original (DWARF text.h:91,
// byte_size 0x10, no vtable). Both ledger CData symbols
// reimplemented in Data.cpp from the arm64 disassembly
// (0x66D210-0x66D2A8) of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only after Farhan's
// real-device A/B test).
//
// Layout (TERAMATI, DWARF + disassembly): the canonical
// CData definition already lives in Text.h (pBuffer
// GxtChar* text.h:94 +0x00, Count Int32 text.h:95 +0x08,
// size 0x10) and is reused here, not redefined. Text.h
// declares no CData methods, and C++ cannot reopen the
// class, so the two methods are declared below as free
// functions with an explicit `self` and asm labels carrying
// the exact original mangled names. CONFLICT/integration
// note for the coordinator: when Text.h is deduped, move
// these declarations into CData as members (dropping
// `self`/asm labels) and adjust the definitions/callers;
// the bodies do not change.
//
// Signatures are DWARF (TERAMATI): Load text.h:99 returns
// bool8, Unload text.h:100 returns void. bool8 is spelled
// uint8 and GxtChar uint16 (same ABI; mangling 'h'/'t',
// never bool 'b'), the file handle is unsigned long long
// ('y', u_native, see FileMgr.h). Parameter names are
// INFERENSI (mirroring CKeyArray::Load). DWARF also
// declares a ctor (text.h:97) but it has no symbol in the
// locked build/ledger (inlined into CText), so it is not
// declared/defined here; BELUM TERBUKTI whether a dtor was
// declared (Unload is the explicit teardown).
//
// Quirks retained (TERAMATI, detail in Data.cpp): Load
// always returns 1, ignores its flag and the Read_old
// result, leaks any previous pBuffer, allocates size & ~1
// bytes but reads the full size (1-byte heap overrun on
// odd size), and advances *offset by the full size;
// Unload nulls pBuffer only on the non-null path.

VALIDATE_SIZE(CData, 0x10);
VALIDATE_OFFSET(CData, pBuffer, 0x0);
VALIDATE_OFFSET(CData, Count, 0x8);

// 0x66D210, bool8 CData::Load(uint32, u_native, uint32*,
// bool8)
uint8 CData_Load(CData* self, uint32 size,
                 unsigned long long file, uint32* offset,
                 uint8 flag)
    asm("_ZN5CData4LoadEjyPjh");
// 0x66D278, void CData::Unload()
void CData_Unload(CData* self) asm("_ZN5CData6UnloadEv");
