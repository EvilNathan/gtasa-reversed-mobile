#pragma once

#include "AERadioTrackManager.h" // canonical CAERadioTrackManager
                                 // layout + VALIDATEs (reused)

// AERadioTrackManagerFree2 — the 2 free functions of the
// original Audio/AERadioTrackManager.cpp not yet reversed
// (ledger scope=game, source_file_dwarf exactly
// 'Audio/AERadioTrackManager.cpp', status != reversed: 2 rows;
// the CAERadioTrackManager methods are already in
// AERadioTrackManager.h/.cpp), reimplemented in
// AERadioTrackManagerFree2.cpp from the arm64 disassembly of
// the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the copy read). Status: reversed, NOT verified
// on device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI (no formal-parameter DIEs
// survive); return type bool is DWARF for both.
//
// No new struct/layout here, so no new VALIDATE_SIZE/OFFSET;
// the manager/settings layouts are already pinned in
// AERadioTrackManager.h. Neither function reads or writes any
// global (TERAMATI): both are pure functions of the track ID
// (plus the out-pointer store in ReplaceTrack).
//
// Behaviour (TERAMATI, disassembly): 15 disjoint, ascending
// removed-track ranges (inclusive bounds):
//   294-300, 513-519, 527-533, 848-854, 883-889, 932-938,
//   1118-1124, 1152-1157, 1301-1314, 1556-1569, 1706-1712,
//   1741-1747, 1754-1767, 1782-1786, 1809-1813.
// ReplaceTrack maps each range by a fixed delta (in range
// order: -62, +57, +50, +29, +35, -98, +28, +43, +42, +49,
// +28, +27, +33, +32, -89) and additionally maps the two
// singletons 177 -> 178 and 669 -> 670. Quirks kept:
// - The singletons are replaceable but IsRemovedTrack
//   returns false for them (the two functions disagree).
// - A replacement can itself land in a removed range:
//   854 -> 883 and 1124 -> 1152 are the first IDs of the
//   883-889 and 1152-1157 ranges. No re-check is done.
// - On a non-matching ID ReplaceTrack returns false and
//   leaves *replacement untouched; the out-pointer is
//   dereferenced only on the matching path, with no null
//   check. Negative/huge IDs match nothing (the original
//   range tests are unsigned).

// 0x47B0EC, size 244, decl AERadioTrackManager.cpp:280.
// True iff trackID is in one of the 15 ranges above.
// Inlined into several CAERadioTrackManager methods in the
// original (DWARF inlined_subroutine); this is the
// out-of-line copy.
bool IsRemovedTrack(int trackID);

// 0x47B1E0, size 352, decl AERadioTrackManager.cpp:302.
// If trackID is in a removed range or is 177/669, stores
// the replacement ID in *replacement and returns true;
// otherwise returns false and does not store.
bool ReplaceTrack(int trackID, int* replacement);
