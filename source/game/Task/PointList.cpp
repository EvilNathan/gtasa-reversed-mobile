#include "PointList.h"

#include <cmath>
#include <cstring>

// See header. All offsets/constants TERAMATI from the arm64
// disassembly (0x667910..0x667A00) unless marked otherwise.
// No external calls: the three bodies only touch the list
// memory (MergeListsRemovingDoubles uses fsqrt/fmadd inline).
//
// Quirks kept (TERAMATI):
// - Empty zeroes the count and the 24 claimed flags but
//   leaves the points stale.
// - AddPoint silently drops the point once the count is
//   > 23; a negative count is NOT rejected and writes
//   before m_aPoints (raw slot addressing below, as in the
//   original madd).
// - MergeListsRemovingDoubles never reads `this`: it merges
//   listB into listA. A listB point is a double when its 3D
//   distance to any current listA point (including points
//   added earlier in the same merge) is < 1.5f; exactly 1.5
//   is kept. NaN distances are SKIPPED as doubles: the
//   original fcmp+b.lt is taken for unordered (NZCV=0011,
//   LT = N!=V), which C++ `dist < 1.5f` does not reproduce
//   (device A/B r2: 15 count diffs, all NaN-point cases).
//   Once listA's count exceeds 23 the whole
//   merge returns, ignoring the rest of listB. listB's count
//   is cached and reloaded only after a point is added, not
//   after a double is skipped — observable when listA ==
//   listB and a NaN point is skipped as a double of itself
//   (count unchanged). Neither list's
//   claimed flags are read as flags (a listB count > 24
//   reads them as point floats) nor written.

namespace {

// Point slot by raw offset so out-of-range counts read/write
// the adjacent memory exactly as the original does.
CVector RawPoint(const CPointList* list, int64 index) {
    CVector point;
    std::memcpy(&point,
                reinterpret_cast<const uint8*>(list) + 4 +
                    index * 12,
                sizeof(point));
    return point;
}
void SetRawPoint(CPointList* list, int64 index,
                 const CVector& point) {
    std::memcpy(reinterpret_cast<uint8*>(list) + 4 + index * 12,
                &point, sizeof(point));
}

} // namespace

void CPointList::Empty() { // 0x667910
    m_nPoints = 0;
    std::memset(m_aPointHasBeenClaimed, 0,
                sizeof(m_aPointHasBeenClaimed));
}

void CPointList::AddPoint(CVector point) { // 0x667930
    if (m_nPoints > 23)
        return;
    // Count stored before the point (TERAMATI): with
    // m_nPoints == -1 the point's z overwrites the count.
    const int32 index = m_nPoints;
    m_nPoints = index + 1;
    SetRawPoint(this, index, point);
}

void CPointList::MergeListsRemovingDoubles( // 0x667958
    CPointList* listA, CPointList* listB) {
    int32 countB = listB->m_nPoints;
    if (countB < 1)
        return;
    for (int64 i = 0; i < countB; ++i) {
        const int32 countA = listA->m_nPoints;
        if (countA > 23)
            return;
        const CVector point = RawPoint(listB, i);
        bool isDouble = false;
        for (int64 j = 0; j < countA; ++j) {
            const CVector existing = RawPoint(listA, j);
            const float dx = existing.x - point.x;
            const float dy = existing.y - point.y;
            const float dz = existing.z - point.z;
            // Original fmadd order: dx*dx + dy*dy, then
            // dz*dz + that, then fsqrt (TERAMATI).
            const float dist = std::sqrt(std::fma(
                dz, dz, std::fma(dx, dx, dy * dy)));
            // !(dist >= 1.5f), not dist < 1.5f: ARM fcmp/b.lt
            // also branches on NaN (see header comment).
            if (!(dist >= 1.5f)) {
                isDouble = true;
                break;
            }
        }
        if (isDouble)
            continue; // countB deliberately not reloaded
        listA->m_nPoints = countA + 1; // before the point,
        SetRawPoint(listA, countA, point); // as the original
        countB = listB->m_nPoints;
    }
}
