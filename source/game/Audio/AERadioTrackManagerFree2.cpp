#include "AERadioTrackManagerFree2.h"

// AERadioTrackManagerFree2 — reimplemented from the arm64
// disassembly of the locked target build (SHA-256
// 12527bfd...c6af11), functions at 0x47B0EC and 0x47B1E0.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI. Quirks
// are kept as-is (see the header): replaceable singletons
// that are not "removed", and replacements that can land
// back inside a removed range with no re-check.
//
// The original spells the ranges as unsigned
// (trackID - first) < count tests (IsRemovedTrack, OR-ing
// all 15) and (trackID - first) <= count - 1 branches
// (ReplaceTrack, first match wins; ranges are disjoint so
// order is unobservable, TERAMATI). The 1301-1314 range is
// split into two 7-wide tests sharing one delta in
// ReplaceTrack, and the 1706-1712 range shares the +28
// delta code with 1118-1124; both are compiler artefacts
// with no semantic effect (INFERENSI). The signed
// first..last form below is equivalent for every int,
// including negatives (unsigned tests reject them).

namespace {

struct RemovedRange {
    int first;
    int last;
    int delta; // replacement = trackID + delta
};

constexpr RemovedRange kRemovedRanges[] = {
    {294, 300, -62},   {513, 519, 57},   {527, 533, 50},
    {848, 854, 29},    {883, 889, 35},   {932, 938, -98},
    {1118, 1124, 28},  {1152, 1157, 43}, {1301, 1314, 42},
    {1556, 1569, 49},  {1706, 1712, 28}, {1741, 1747, 27},
    {1754, 1767, 33},  {1782, 1786, 32}, {1809, 1813, -89},
};

} // namespace

bool IsRemovedTrack(int trackID) { // 0x47B0EC
    for (const RemovedRange& range : kRemovedRanges) {
        if (trackID >= range.first && trackID <= range.last)
            return true;
    }
    return false;
}

bool ReplaceTrack(int trackID, int* replacement) { // 0x47B1E0
    for (const RemovedRange& range : kRemovedRanges) {
        if (trackID >= range.first && trackID <= range.last) {
            *replacement = trackID + range.delta;
            return true;
        }
    }
    // Singletons checked last, after every range (TERAMATI);
    // neither is in a removed range, so IsRemovedTrack
    // disagrees with ReplaceTrack for them (quirk kept).
    if (trackID == 177) {
        *replacement = 178;
        return true;
    }
    if (trackID == 669) {
        *replacement = 670;
        return true;
    }
    return false; // *replacement untouched (TERAMATI)
}
