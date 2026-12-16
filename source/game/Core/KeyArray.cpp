// CKeyArray — see KeyArray.h. Reimplemented from the arm64
// disassembly (0x66CFAC-0x66D210) of the locked
// libGTASA.so. Status: reversed, NOT device-verified.
//
// Externals (TERAMATI via PLT/GOT relocations):
// operator new[] (_Znam), malloc/free, operator delete[]
// (_ZdaPv), CFileMgr::Read_old (0x4D2C64, reversed in
// FileMgr.cpp) and CKeyGen::GetUppercaseKey (0x4D7280,
// reversed in KeyGen.cpp) — the last two via their
// canonical headers, exact mangling from the class decls.
//
// Quirks retained (TERAMATI):
// - Load: Count = size >> 3 is stored BEFORE the allocation
//   and any previous pBuffer is overwritten without being
//   freed (leak). The on-disk entries are 8 bytes
//   {uint32 dataOffset, uint32 hash}; dataOffset is
//   zero-extended into pData (a byte offset until Update
//   rebases it). Trailing size % 8 bytes are read into the
//   temp buffer and counted in *offset += size but form no
//   entry. The flag argument and the Read_old return value
//   are ignored, malloc failure is not checked, and the
//   function always returns 1.
// - Unload: pBuffer is nulled only on the non-null path
//   (already-null stays null); Count is always cleared.
// - Update: pData += (uintptr_t)base per entry — a raw byte
//   addition, not GxtChar-scaled. Count is reloaded every
//   iteration; Count == 0 never dereferences pBuffer.
// - Search: hashes the key with GetUppercaseKey, then runs
//   BinarySearch inlined over [0, (int16)(Count - 1)]
//   (DWARF inlined-subroutine ranges 0x66D0FC-0x66D164), so
//   Count > 32768 truncates hi negative and nothing is
//   found. *found is written on every path (a null `found`
//   faults); the found path additionally checks the entry
//   pointer for null before setting *found = 1, but that
//   check is unreachable without faulting first, since
//   BinarySearch already dereferenced the entry's hash at
//   entry+8. Search returns the entry's pData, not the
//   entry.
// - BinarySearch: `self` is ignored entirely. Bounds and
//   mid are int16: mid = (lo + hi) / 2 truncating toward
//   zero, the entry index is (uint16)mid, comparisons are
//   unsigned, and lo = mid + 1 / hi = mid - 1 wrap at the
//   int16 extremes (32767 + 1 -> -32768 keeps searching
//   instead of terminating). No null check on the returned
//   entry pointer.

#include "KeyArray.h"

#include <cstdint>
#include <cstdlib>

#include "FileMgr.h"
#include "KeyGen.h"

// 0x66CFAC
uint8 CKeyArray_Load(CKeyArray* self, uint32 size,
                     unsigned long long file, uint32* offset,
                     uint8 /*flag*/) {
    self->Count = size >> 3;
    self->pBuffer = new CKeyEntry[self->Count];
    uint32* tmp = static_cast<uint32*>(std::malloc(size));
    CFileMgr::Read_old(file, reinterpret_cast<char*>(tmp),
                       static_cast<int32>(size));
    for (uint32 i = 0; i < self->Count; i++) {
        self->pBuffer[i].pData = reinterpret_cast<uint16*>(
            static_cast<std::uintptr_t>(tmp[2 * i]));
        self->pBuffer[i].TextHashKey = tmp[2 * i + 1];
    }
    *offset += size;
    std::free(tmp);
    return 1;
}

// 0x66D070
void CKeyArray_Unload(CKeyArray* self) {
    if (self->pBuffer) {
        delete[] self->pBuffer;
        self->pBuffer = nullptr;
    }
    self->Count = 0;
}

// 0x66D0A0
void CKeyArray_Update(CKeyArray* self, uint16* base) {
    CKeyEntry* entries = self->pBuffer;
    for (uint32 i = 0; i < self->Count; i++) {
        entries[i].pData = reinterpret_cast<uint16*>(
            reinterpret_cast<std::uintptr_t>(entries[i].pData) +
            reinterpret_cast<std::uintptr_t>(base));
    }
}

// 0x66D18C
CKeyEntry* CKeyArray_BinarySearch(CKeyArray* /*self*/,
                                  uint32 hash,
                                  CKeyEntry* entries, int16 lo,
                                  int16 hi) {
    while (lo <= hi) {
        int16 mid = static_cast<int16>((lo + hi) / 2);
        CKeyEntry& entry = entries[static_cast<uint16>(mid)];
        if (entry.TextHashKey == hash)
            return &entry;
        if (entry.TextHashKey < hash)
            lo = static_cast<int16>(mid + 1);
        else
            hi = static_cast<int16>(mid - 1);
    }
    return nullptr;
}

// 0x66D0D0 — BinarySearch inlined in the original; calling
// it here is behaviour-identical (see quirks above).
uint16* CKeyArray_Search(CKeyArray* self, const char* key,
                         uint8* found) {
    uint32 hash = CKeyGen::GetUppercaseKey(key);
    CKeyEntry* entry = CKeyArray_BinarySearch(
        self, hash, self->pBuffer, 0,
        static_cast<int16>(self->Count - 1));
    if (entry) {
        *found = 1;
        return entry->pData;
    }
    *found = 0;
    return nullptr;
}
