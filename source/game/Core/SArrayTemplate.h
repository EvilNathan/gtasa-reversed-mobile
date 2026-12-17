#pragma once

#include <cstdlib>

#include "../../core/Types.h"
#include "Vector.h" // CVector (canonical)

class CTask;

// SArrayTemplate — the 2 remaining unmapped ledger rows
// whose source_file_dwarf is Core/SArray.h, reimplemented
// in SArrayTemplate.cpp from the arm64 disassembly of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the samptest merged_jni_libs copy; the jniLibs
// copy hashes differently). Status: reversed, NOT verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
//   SArray<CTask const*>::~SArray() 0x5A4DFC, 52 B, weak D2
//   SArray<CVector>::~SArray()      0x5A4E30, 52 B, weak D2
// Only the D2 symbol exists for each in the target (no D1,
// TERAMATI symtab); the .cpp explicitly instantiates just
// the destructors, matching the ledger 2/2.
//
// Layout (TERAMATI, DWARF + disassembly): 0x10 bytes —
// numAlloced +0x00, numEntries +0x04, dataPtr +0x08.
//
// Behaviour (TERAMATI, both bodies identical): numEntries
// is zeroed first, then free(dataPtr) and dataPtr = nullptr
// only when dataPtr is non-null, then numAlloced = 0
// (zeroed even when dataPtr was null). Elements are never
// destructed — free only, even for CVector (trivial) and
// CTask const* (pointers not deleted).
//
// Integration conflict (do not edit that file from here;
// dedupe when integrating): Peds/PedAttractorManager.h
// already defines SArray<T> (same layout, with Add) because
// no reversed header carried it then. This definition adds
// the destructor; the two must merge into one canonical
// SArray.h (this dtor + that Add) — they cannot be included
// together as-is. Add is deliberately not duplicated here
// (ponytail: only the ledger rows above are this batch).

template <typename T>
class SArray {
public:
    uint32 numAlloced = 0; // 0x00
    uint32 numEntries = 0; // 0x04
    T* dataPtr = nullptr;  // 0x08

    // Core/SArray.h in the original; see header notes for
    // the exact store order and the no-element-dtor quirk.
    ~SArray() {
        T* data = dataPtr;
        numEntries = 0;
        if (data) {
            std::free(const_cast<void*>(
                static_cast<const void*>(data)));
            dataPtr = nullptr;
        }
        numAlloced = 0;
    }
};

// Explicitly instantiated in SArrayTemplate.cpp (weak D2,
// as in the target).
extern template SArray<CTask const*>::~SArray();
extern template SArray<CVector>::~SArray();

VALIDATE_SIZE(SArray<CTask const*>, 0x10);
VALIDATE_OFFSET(SArray<CTask const*>, numAlloced, 0x0);
VALIDATE_OFFSET(SArray<CTask const*>, numEntries, 0x4);
VALIDATE_OFFSET(SArray<CTask const*>, dataPtr, 0x8);
VALIDATE_SIZE(SArray<CVector>, 0x10);
VALIDATE_OFFSET(SArray<CVector>, numAlloced, 0x0);
VALIDATE_OFFSET(SArray<CVector>, numEntries, 0x4);
VALIDATE_OFFSET(SArray<CVector>, dataPtr, 0x8);
