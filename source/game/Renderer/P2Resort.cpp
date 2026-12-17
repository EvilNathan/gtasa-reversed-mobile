// P2Resort — RWMBR/SDK/src/pipe/p2/p2resort.cpp, see
// P2Resort.h for quirks. Status: reversed, NOT verified
// on device.
#include "P2Resort.h"

#include <cstring>

namespace {

uint32 Key(const uint8* element, uint32 keyOffset) {
    uint32 key;
    std::memcpy(&key, element + keyOffset, sizeof(key));
    return key;
}

// Original swap macro (DWARF _l/_r/_elementSize/t0/t1):
// whole 4-byte words only, trailing bytes stay put.
void SwapElements(uint8* l, uint8* r, uint32 elementSize) {
    for (uint32 offset = 0; offset + 4 <= elementSize;
         offset += 4) {
        uint32 t0, t1;
        std::memcpy(&t0, l + offset, sizeof(t0));
        std::memcpy(&t1, r + offset, sizeof(t1));
        std::memcpy(l + offset, &t1, sizeof(t1));
        std::memcpy(r + offset, &t0, sizeof(t0));
    }
}

bool GuardsFail(void* elements, uint32 elementSize,
                uint32 elementKeyOffset, uint32 keyLo,
                uint32 keyHi) {
    return !elements ||
           static_cast<uint64>(elementKeyOffset) + 4 >
               elementSize ||
           keyLo >= keyHi;
}

// DWARF _msbitpos (inlined): index of highest set bit.
// keyHi >= 1 here (keyLo < keyHi guard).
uint32 Msbit(uint32 un) {
    int32 pos = -1;
    while (un) {
        un >>= 1;
        pos++;
    }
    return 1u << pos;
}

// DWARF _repartition (inlined): radix-exchange partition
// of [l, r] by partitioningBit, then by each lower bit.
// Subranges of >= 6 elements only; the right subrange is
// deferred on a 32-entry stack, the left is processed in
// place. Bits strictly decrease along the stack, so 32
// entries always suffice.
struct PartitionEntry {
    uint8* l;               // 0x00
    uint8* r;               // 0x08
    uint32 partitioningBit; // 0x10
    uint32 pad14;           // 0x14
};
VALIDATE_SIZE(PartitionEntry, 0x18);
VALIDATE_OFFSET(PartitionEntry, r, 0x8);
VALIDATE_OFFSET(PartitionEntry, partitioningBit, 0x10);

void Repartition(uint8* l, uint8* r, uint32 elementSize,
                 uint32 elementKeyOffset,
                 uint32 partitioningBit) {
    PartitionEntry stack[32];
    PartitionEntry* stackptr = stack;
    *stackptr++ = {l, r, partitioningBit, 0};
    while (stackptr != stack) {
        PartitionEntry entry = *--stackptr;
        uint8* savel = entry.l;
        uint8* saver = entry.r;
        uint32 bit = entry.partitioningBit;
        for (;;) {
            uint8* lo = savel;
            uint8* hi = saver;
            for (;;) {
                while (!(Key(lo, elementKeyOffset) & bit)) {
                    lo += elementSize;
                    if (lo > hi)
                        goto partitioned;
                }
                while (Key(hi, elementKeyOffset) & bit) {
                    hi -= elementSize;
                    if (lo > hi)
                        goto partitioned;
                }
                SwapElements(lo, hi, elementSize);
                lo += elementSize;
                hi -= elementSize;
                if (lo > hi)
                    break;
            }
        partitioned:
            bit >>= 1;
            if (!bit)
                break;
            // Right subrange [hi + size, saver] deferred
            // when it holds >= 6 elements.
            uint8* deferL = hi + elementSize;
            if (saver >= deferL + 5 * elementSize)
                *stackptr++ = {deferL, saver, bit, 0};
            // Left subrange [savel, lo - size] processed
            // now when it holds >= 6 elements.
            uint8* newSaver = lo - elementSize;
            if (newSaver < savel + 5 * elementSize)
                break;
            saver = newSaver;
        }
    }
}

} // namespace

void _rx_rxRadixExchangeSort(void* elements,
                             uint32 numElements,
                             uint32 elementSize,
                             uint32 elementKeyOffset,
                             uint32 keyLo, uint32 keyHi) {
    if (GuardsFail(elements, elementSize, elementKeyOffset,
                   keyLo, keyHi))
        return;
    uint8* base = static_cast<uint8*>(elements);
    if (numElements >= 6) {
        uint8* last =
            base + (numElements - 1) * elementSize;
        Repartition(base, last, elementSize,
                    elementKeyOffset, Msbit(keyHi));
    }
    if (numElements < 2)
        return;
    // Sentinel: minimum of the first min(numElements, 5)
    // elements to index 0. Downward scan, strict <, so
    // the highest index wins among equal minima.
    uint32 minKeyIndex =
        numElements - 1 < 4 ? numElements - 1 : 4;
    uint32 minKey =
        Key(base + minKeyIndex * elementSize,
            elementKeyOffset);
    for (int32 i = numElements >= 5
                       ? 3
                       : static_cast<int32>(numElements) - 2;
         i >= 0; i--) {
        uint32 key = Key(base + static_cast<uint32>(i) *
                                    elementSize,
                         elementKeyOffset);
        if (key < minKey) {
            minKey = key;
            minKeyIndex = static_cast<uint32>(i);
        }
    }
    if (minKeyIndex)
        SwapElements(base,
                     base + minKeyIndex * elementSize,
                     elementSize);
    // Insertion sort; no lower bound check, elements[0]
    // is the sentinel (see header).
    uint8* prev = base;
    for (uint32 n = numElements - 1; n--;) {
        uint8* cur = prev + elementSize;
        if (Key(prev, elementKeyOffset) >
            Key(cur, elementKeyOffset)) {
            uint32 key = Key(cur, elementKeyOffset);
            uint8* at = cur;
            do {
                SwapElements(at, at - elementSize,
                             elementSize);
                at -= elementSize;
            } while (Key(at - elementSize,
                         elementKeyOffset) > key);
        }
        prev = cur;
    }
}

void _rxSelectionSort(void* elements, uint32 numElements,
                      uint32 elementSize,
                      uint32 elementKeyOffset, uint32 keyLo,
                      uint32 keyHi) {
    if (GuardsFail(elements, elementSize, elementKeyOffset,
                   keyLo, keyHi) ||
        numElements < 2)
        return;
    uint8* elem = static_cast<uint8*>(elements);
    for (uint32 remaining = numElements; remaining > 1;
         remaining--, elem += elementSize) {
        uint8* minKeyPtr = nullptr;
        uint32 minKey = Key(elem, elementKeyOffset);
        uint8* scan = elem + elementSize;
        for (uint32 n = 1; n < remaining;
             n++, scan += elementSize) {
            uint32 key = Key(scan, elementKeyOffset);
            if (key < minKey) {
                minKey = key;
                minKeyPtr = scan;
            }
        }
        if (minKeyPtr)
            SwapElements(elem, minKeyPtr, elementSize);
    }
}
