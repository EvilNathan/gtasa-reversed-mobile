#pragma once

#include "Text.h"

// CKeyArray — Text/text.cpp in the original (DWARF text.h:65,
// byte_size 0x10, no vtable). All 5 ledger CKeyArray symbols
// reimplemented in KeyArray.cpp from the arm64 disassembly
// (0x66CFAC-0x66D210) of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only after Farhan's
// real-device A/B test).
//
// Layout (TERAMATI, DWARF + disassembly): the canonical
// CKeyEntry/CKeyArray definitions already live in Text.h
// (CKeyEntry: pData GxtChar* +0x00, TextHashKey uint32 +0x08,
// size 0x10; CKeyArray: pBuffer CKeyEntry* +0x00, Count
// uint32 +0x08, size 0x10) and are reused here, not
// redefined. Text.h declares no CKeyArray methods, and C++
// cannot reopen the class, so the five methods are declared
// below as free functions with an explicit `self` and asm
// labels carrying the exact original mangled names.
// CONFLICT/integration note for the coordinator: when
// Text.h is deduped, move these declarations into CKeyArray
// as members (dropping `self`/asm labels) and adjust the
// definitions/callers; the bodies do not change.
//
// Signatures are DWARF (TERAMATI): Load text.h:73 returns
// bool8, Unload text.h:74 / Update text.h:75 return void,
// Search text.h:76 returns GxtChar*, BinarySearch text.h:83
// returns CKeyEntry*. bool8 is spelled uint8 and GxtChar
// uint16 (same ABI; mangling 'h'/'t', never bool 'b'), the
// file handle is unsigned long long ('y', u_native, see
// FileMgr.h). Parameter names are INFERENSI. DWARF also
// declares a ctor (text.h:71) but it has no symbol in the
// locked build/ledger (inlined into CText), so it is not
// declared/defined here; BELUM TERBUKTI whether a dtor was
// declared (Unload is the explicit teardown).
//
// Quirks retained (TERAMATI, detail in KeyArray.cpp): Load
// always returns 1, ignores its flag and the Read_old
// result, leaks any previous pBuffer, and advances *offset
// by the full size even when size is not a multiple of 8;
// Search/BinarySearch bounds are int16 (Count > 32768 makes
// Search miss everything, bound +/-1 wraps at the int16
// extremes); Update adds the base pointer as a raw byte
// offset, not scaled by sizeof(GxtChar).

VALIDATE_SIZE(CKeyEntry, 0x10);
VALIDATE_OFFSET(CKeyEntry, pData, 0x0);
VALIDATE_OFFSET(CKeyEntry, TextHashKey, 0x8);
VALIDATE_SIZE(CKeyArray, 0x10);
VALIDATE_OFFSET(CKeyArray, pBuffer, 0x0);
VALIDATE_OFFSET(CKeyArray, Count, 0x8);

// 0x66CFAC, bool8 CKeyArray::Load(uint32, u_native,
// uint32*, bool8)
uint8 CKeyArray_Load(CKeyArray* self, uint32 size,
                     unsigned long long file, uint32* offset,
                     uint8 flag)
    asm("_ZN9CKeyArray4LoadEjyPjh");
// 0x66D070, void CKeyArray::Unload()
void CKeyArray_Unload(CKeyArray* self)
    asm("_ZN9CKeyArray6UnloadEv");
// 0x66D0A0, void CKeyArray::Update(GxtChar*)
void CKeyArray_Update(CKeyArray* self, uint16* base)
    asm("_ZN9CKeyArray6UpdateEPt");
// 0x66D0D0, GxtChar* CKeyArray::Search(const char*, bool8*)
uint16* CKeyArray_Search(CKeyArray* self, const char* key,
                         uint8* found)
    asm("_ZN9CKeyArray6SearchEPKcPh");
// 0x66D18C, CKeyEntry* CKeyArray::BinarySearch(uint32,
// CKeyEntry*, int16, int16); `self` is never touched.
CKeyEntry* CKeyArray_BinarySearch(CKeyArray* self, uint32 hash,
                                  CKeyEntry* entries, int16 lo,
                                  int16 hi)
    asm("_ZN9CKeyArray12BinarySearchEjP9CKeyEntryss");
