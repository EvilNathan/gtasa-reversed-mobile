#pragma once

#include "../../core/Types.h"

// P2Resort — original RWMBR/SDK/src/pipe/p2/p2resort.cpp
// (p2resort.h). Both ledger symbols of that TU
// (0x27C300..0x27C8D0) reimplemented in P2Resort.cpp from
// the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical home of the p2resort.h
// prototypes below. No struct layout is exported by the
// TU; the only layout is the radix partition stack entry
// {uint8* l; uint8* r; uint32 partitioningBit;} (0x18,
// 32 entries on the stack), pinned in P2Resort.cpp.
//
// Both sorts order elements ascending by the uint32 key
// at elementKeyOffset inside each elementSize-byte
// element. Shared guards (TERAMATI): null elements,
// elementKeyOffset + 4 > elementSize (64-bit compare),
// or keyLo >= keyHi all return without touching anything.
//
// Quirks preserved (TERAMATI, details in P2Resort.cpp):
// - Element swaps move only whole 4-byte words:
//   elementSize & ~3 bytes. Trailing elementSize % 4
//   bytes never move (the guard forces elementSize >= 4,
//   so the key word itself always swaps).
// - _rxSelectionSort ignores keyLo/keyHi beyond the
//   guard; keys outside [keyLo, keyHi] sort normally.
//   Strict < keeps the first minimum; no swap when the
//   element itself is already the minimum.
// - _rx_rxRadixExchangeSort uses only keyHi (keyLo is
//   guard-only): for numElements >= 6 it radix-exchange
//   partitions by bits from msbit(keyHi) down, recursing
//   (explicit stack, right range deferred) only into
//   subranges of >= 6 elements, then finishes with
//   insertion sort. For numElements < 6 it is insertion
//   sort alone. numElements < 2 returns after the radix
//   phase (which itself requires >= 6, so a no-op).
// - Insertion phase sentinel: the minimum of the first
//   min(numElements, 5) elements is swapped to index 0
//   first (downward scan, strict <, so among equal
//   minima the HIGHEST index wins) and the backward
//   insertion scan has no lower bound check — it relies
//   on elements[0] being the global minimum. That holds
//   when every key's bits above msbit(keyHi) are equal
//   (INFERENSI: intended keys <= keyHi); a smaller key
//   beyond the first 5 with a differing high bit walks
//   off the front of the array, as in the original.
// - Pointer offsets (numElements - 1) * elementSize and
//   the min-scan index * elementSize are 32-bit
//   multiplies, zero-extended (TERAMATI).
//
// BELUM TERBUKTI: original spelling of the inlined
// _repartition/_msbitpos helpers' key-offset access
// (DWARF names them, _repartition takes only
// l/r/elementSize/partitioningBit, yet reads the key at
// elementKeyOffset) — only observable behaviour is
// reproduced.

void _rx_rxRadixExchangeSort(void* elements,
                             uint32 numElements,
                             uint32 elementSize,
                             uint32 elementKeyOffset,
                             uint32 keyLo, uint32 keyHi);
void _rxSelectionSort(void* elements, uint32 numElements,
                      uint32 elementSize,
                      uint32 elementKeyOffset, uint32 keyLo,
                      uint32 keyHi);
