#include "WorldScan.h"

#include "../Core/General.h" // CGeneral::GetATanOfXY (reversed)

#include <cmath>
#include <cstring>

// CWorldScan bodies from the arm64 disassembly (see WorldScan.h
// for provenance/quirks). Register-level structure of the
// original is mirrored where its quirks are observable
// (early return, extra-block removal resuming at index 5,
// final-row edge walks). TERAMATI unless noted.

struct RwV2d {
    float x, y;
};

int32 NumExtraBlocks;    // 0xD2193C
int32 ExtraBlocksX[4];   // 0xD21940
int32 ExtraBlocksY[4];   // 0xD21950

namespace {

// fcvtms / fcvtps: round to -inf / +inf, then convert with
// saturation; NaN converts to 0 (TERAMATI instruction choice).
int32 FloorToInt(float v) {
    const float f = std::floor(v);
    if (!(f >= -2147483648.0f))
        return f < 0.0f ? INT32_MIN : 0;
    if (f >= 2147483648.0f)
        return INT32_MAX;
    return static_cast<int32>(f);
}

int32 CeilToInt(float v) {
    const float f = std::ceil(v);
    if (!(f >= -2147483648.0f))
        return f < 0.0f ? INT32_MIN : 0;
    if (f >= 2147483648.0f)
        return INT32_MAX;
    return static_cast<int32>(f);
}

// Edge slope dx/dy, with an infinite result replaced by 0
// (fcmp |slope|, inf / fcsel ne; a NaN slope is kept).
float SlopeOrZero(float slope) {
    return std::isinf(std::fabs(slope)) ? 0.0f : slope;
}

constexpr float kTwoPi = 6.2831855f;    // 0x40C90FDB
constexpr float kNoAngle = 99999.9f;    // 0x47C34FF3

} // namespace

// 0x6F3A60. Queue every integer block in the rectangle
// [floor(minX), ceil(maxX)) x [floor(minY), ceil(maxY)).
// No bounds check against ExtraBlocksX/Y[4] (TERAMATI).
void CWorldScan::SetExtraRectangleToScan(float minX, float maxX,
                                         float minY, float maxY) {
    const int32 xBegin = FloorToInt(minX);
    const int32 xEnd = CeilToInt(maxX);
    if (xBegin >= xEnd)
        return;
    const int32 yBegin = FloorToInt(minY);
    const int32 yEnd = CeilToInt(maxY);
    for (int32 x = xBegin; x != xEnd; x++) {
        if (yBegin >= yEnd)
            continue;
        const int32 base = NumExtraBlocks;
        for (int32 y = yBegin; y != yEnd; y++) {
            ExtraBlocksX[base + (y - yBegin)] = x;
            ExtraBlocksY[base + (y - yBegin)] = y;
        }
        NumExtraBlocks = base + (yEnd - yBegin);
    }
}

// 0x6F31F0. Scanline-fill the polygon through `points`,
// emitting integer blocks via callback(x, y), then emit any
// queued extra blocks the scan did not already cover.
void CWorldScan::ScanWorld(RwV2d* points, int32 count,
                           void (*callback)(int32, int32)) {
    // Remove exact duplicates in place, first copy kept
    // (fcmp ne on both components: NaN never matches).
    if (count >= 2) {
        for (int32 i = 0; i < count - 1; i++) {
            for (int32 j = i + 1; j < count; j++) {
                if (points[i].x == points[j].x &&
                    points[i].y == points[j].y) {
                    count--;
                    if (j < count)
                        std::memmove(&points[j], &points[j + 1],
                                     (count - j) * sizeof(RwV2d));
                    j--;
                }
            }
        }
    }

    // Index of the lowest-y point (first strict minimum;
    // fminnm keeps a non-NaN running minimum).
    int32 cur = 0;
    if (count > 1) {
        float minY = points[0].y;
        for (int32 i = 1; i < count; i++) {
            if (points[i].y < minY)
                cur = i;
            minY = std::fmin(points[i].y, minY);
        }
    }

    // Order points by polar angle around the current point:
    // repeatedly take the smallest non-negative angle delta
    // from the previous heading, starting at the lowest
    // point. Fixed 5-point local buffer (TERAMATI stack
    // layout); points[0] is read even when count <= 0.
    RwV2d ordered[5];
    bool used[5] = {};
    ordered[0] = points[cur];
    used[cur] = true;
    int32 numOrdered = 1;
    float prevAngle = 0.0f;
    for (;;) {
        float bestDelta = kNoAngle;
        int32 next = cur;
        if (count >= 1) {
            for (int32 i = 0; i < count; i++) {
                if (i == cur)
                    continue;
                float delta = CGeneral::GetATanOfXY(
                                  points[i].x - points[cur].x,
                                  points[i].y - points[cur].y) -
                              prevAngle;
                if (delta < 0.0f) {
                    do {
                        delta += kTwoPi;
                    } while (delta < 0.0f);
                }
                while (delta >= kTwoPi)
                    delta -= kTwoPi;
                if (delta < bestDelta) {
                    bestDelta = delta;
                    next = i;
                }
            }
        }
        if (used[next])
            break;
        ordered[numOrdered++] = points[next];
        used[next] = true;
        prevAngle += bestDelta;
        cur = next;
    }

    // Early return: extra blocks are neither flushed nor
    // cleared (TERAMATI).
    if (numOrdered < 3)
        return;

    const int32 m = numOrdered;
    float minY = ordered[0].y;
    float maxY = ordered[0].y;
    int32 minIndex = 0;
    for (int32 i = 1; i < m; i++) {
        if (ordered[i].y < minY) {
            minIndex = i;
            minY = ordered[i].y;
        } else if (ordered[i].y > maxY) {
            maxY = ordered[i].y;
        }
    }

    // Left edge: walk backwards from the lowest point while
    // the previous vertex is on the same integer row.
    int32 leftX = 9999;
    int32 leftIdx = minIndex;
    int32 leftEnd = minIndex;
    for (int32 steps = 1;; steps++) {
        const int32 prev = leftIdx < 1 ? m - 1 : leftIdx - 1;
        if (ordered[leftIdx].x < 9999.0f)
            leftX = FloorToInt(ordered[leftIdx].x);
        if (steps < m &&
            FloorToInt(ordered[leftIdx].y) ==
                FloorToInt(ordered[prev].y)) {
            leftIdx = prev;
            continue;
        }
        leftEnd = leftIdx;
        leftIdx = prev;
        break;
    }

    // Right edge: same walk forwards.
    int32 rightX = -9999;
    int32 rightIdx = minIndex;
    int32 rightEnd = minIndex;
    for (int32 steps = 1;; steps++) {
        const int32 next = rightIdx + 1 == m ? 0 : rightIdx + 1;
        if (ordered[rightIdx].x > -9999.0f)
            rightX = FloorToInt(ordered[rightIdx].x);
        if (steps < m &&
            FloorToInt(ordered[rightIdx].y) ==
                FloorToInt(ordered[next].y)) {
            rightIdx = next;
            continue;
        }
        rightEnd = rightIdx;
        rightIdx = next;
        break;
    }

    int32 row = FloorToInt(minY);
    const int32 maxRow = FloorToInt(maxY);
    float leftSlope = SlopeOrZero(
        (ordered[leftIdx].x - ordered[leftEnd].x) /
        (ordered[leftIdx].y - ordered[leftEnd].y));
    float rightSlope = SlopeOrZero(
        (ordered[rightIdx].x - ordered[rightEnd].x) /
        (ordered[rightIdx].y - ordered[rightEnd].y));
    float leftXf = (std::ceil(ordered[leftEnd].y) -
                    ordered[leftEnd].y) *
                       leftSlope +
                   ordered[leftEnd].x;
    float rightXf = (std::ceil(ordered[rightEnd].y) -
                     ordered[rightEnd].y) *
                        rightSlope +
                    ordered[rightEnd].x;
    if (row != maxRow) {
        if (leftSlope < 0.0f && leftX > FloorToInt(leftXf))
            leftX = FloorToInt(leftXf);
        if (rightSlope >= 0.0f && rightX < FloorToInt(rightXf))
            rightX = FloorToInt(rightXf);
    }

    if (row <= maxRow) {
        int32 savedRightIdx = rightIdx;
        for (;;) {
            // Emit this row; drop matching queued extras so
            // the final flush does not emit them again.
            for (int32 x = leftX; x <= rightX; x++) {
                callback(x, row);
                int32 queued = NumExtraBlocks;
                if (queued < 1)
                    continue;
                for (int32 i = 0;; i++) {
                    if (ExtraBlocksX[i] == x &&
                        ExtraBlocksY[i] == row) {
                        queued--;
                        if (i < queued) {
                            std::memmove(&ExtraBlocksX[i],
                                         &ExtraBlocksX[i + 1],
                                         (queued - i) *
                                             sizeof(int32));
                            std::memmove(&ExtraBlocksY[i],
                                         &ExtraBlocksY[i + 1],
                                         (queued - i) *
                                             sizeof(int32));
                        }
                        NumExtraBlocks = queued;
                        i = 4; // quirk: resume scan at 5
                    }
                    if (i + 1 >= queued)
                        break;
                }
            }

            const int32 nextRow = row + 1;

            // Advance the left edge.
            const float leftVertexY = ordered[leftIdx].y;
            leftXf += leftSlope;
            if (nextRow != FloorToInt(leftVertexY)) {
                leftX = FloorToInt(leftSlope < 0.0f
                                       ? leftXf
                                       : leftXf - leftSlope);
            } else if (nextRow != maxRow) {
                leftX = FloorToInt(leftSlope < 0.0f
                                       ? ordered[leftIdx].x
                                       : leftXf - leftSlope);
                int32 idx = leftIdx;
                for (;;) {
                    const int32 prev = idx < 1 ? m - 1 : idx - 1;
                    const float vx = ordered[idx].x;
                    const float py = ordered[prev].y;
                    if (leftX > FloorToInt(vx))
                        leftX = FloorToInt(vx);
                    leftIdx = prev;
                    if (nextRow == FloorToInt(py)) {
                        idx = prev;
                        continue;
                    }
                    leftSlope = SlopeOrZero(
                        (ordered[prev].x - vx) /
                        (py - ordered[idx].y));
                    leftXf = (std::ceil(ordered[idx].y) -
                              ordered[idx].y) *
                                 leftSlope +
                             vx;
                    if (leftSlope < 0.0f &&
                        leftX > FloorToInt(leftXf))
                        leftX = FloorToInt(leftXf);
                    break;
                }
            } else if (leftSlope < 0.0f) {
                // Final row reached on the left: walk back
                // while x keeps decreasing.
                int32 idx = leftIdx;
                for (;;) {
                    const float vx = ordered[idx].x;
                    idx = idx < 1 ? m - 1 : idx - 1;
                    leftX = FloorToInt(vx);
                    if (leftX <= FloorToInt(ordered[idx].x))
                        break;
                }
                leftIdx = idx;
            } else {
                leftX = FloorToInt(leftXf - leftSlope);
            }

            // Advance the right edge.
            rightXf += rightSlope;
            const float rightVertexY = ordered[rightIdx].y;
            if (nextRow != FloorToInt(rightVertexY)) {
                rightX = FloorToInt(rightSlope >= 0.0f
                                        ? rightXf
                                        : rightXf - rightSlope);
                if (row >= maxRow)
                    break;
                row = nextRow;
                continue;
            }
            if (nextRow != maxRow) {
                rightX = FloorToInt(rightSlope < 0.0f
                                        ? rightXf - rightSlope
                                        : ordered[savedRightIdx].x);
                int32 idx = rightIdx;
                for (;;) {
                    const int32 next =
                        idx + 1 == m ? 0 : idx + 1;
                    const float vx = ordered[idx].x;
                    const float ny = ordered[next].y;
                    if (rightX < FloorToInt(vx))
                        rightX = FloorToInt(vx);
                    rightIdx = next;
                    if (nextRow == FloorToInt(ny)) {
                        idx = next;
                        continue;
                    }
                    rightSlope = SlopeOrZero(
                        (ordered[next].x - vx) /
                        (ny - ordered[idx].y));
                    rightXf = (std::ceil(ordered[idx].y) -
                               ordered[idx].y) *
                                  rightSlope +
                              vx;
                    if (rightSlope >= 0.0f &&
                        rightX < FloorToInt(rightXf))
                        rightX = FloorToInt(rightXf);
                    break;
                }
                if (row >= maxRow)
                    break;
                row = nextRow;
                savedRightIdx = rightIdx;
                continue;
            }
            if (rightSlope < 0.0f) {
                rightX = FloorToInt(rightXf - rightSlope);
                if (row >= maxRow)
                    break;
                row = nextRow;
                continue;
            }
            // Final row reached on the right: walk forwards
            // while x keeps increasing, then jump to maxRow.
            for (;;) {
                const int32 old = rightIdx;
                rightIdx = old + 1 == m ? 0 : old + 1;
                rightX = FloorToInt(ordered[old].x);
                if (rightX >= FloorToInt(ordered[rightIdx].x))
                    break;
            }
            if (row >= maxRow)
                break;
            row = maxRow;
            savedRightIdx = rightIdx;
        }
    }

    // Flush remaining queued extras, then clear the queue.
    for (int32 i = 0; i < NumExtraBlocks; i++)
        callback(ExtraBlocksX[i], ExtraBlocksY[i]);
    NumExtraBlocks = 0;
}
