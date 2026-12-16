// Host tests for CWorldScan (reversed, not device-verified).
// CGeneral::GetATanOfXY is already reversed in Core/General.cpp,
// so its stub here is weak and out-of-line (the strong
// definition there wins when linked together); the formula is
// copied from that TU. NumExtraBlocks/ExtraBlocksX/Y are
// defined by WorldScan.cpp itself.

#include "../source/game/Renderer/WorldScan.h"
#include "../source/game/Core/General.h"

#include <cmath>
#include <cstdio>
#include <utility>
#include <vector>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// Completes the forward declaration in WorldScan.h.
struct RwV2d {
    float x, y;
};

// ---- weak stub (already reversed elsewhere) ---------------------------
// CGeneral::GetATanOfXY (Core/General.cpp), same formula/quirk:
// (0,0) -> 0, (positive, 0) -> exactly 2pi.
__attribute__((weak)) float CGeneral::GetATanOfXY(float x, float y) {
    if (x == 0.0f && y == 0.0f)
        return 0.0f;
    constexpr float kPi = 3.1415927f;
    constexpr float kHalfPi = 1.5707964f;
    constexpr float kTwoPi = 6.2831855f;
    constexpr float kThreeHalfPi = 4.712389f;
    if (std::fabs(x) >= std::fabs(y)) {
        if (y > 0.0f) {
            if (x > 0.0f)
                return std::atan(y / x);
            return kPi - std::atan(y / -x);
        }
        if (x > 0.0f)
            return kTwoPi - std::atan(-y / x);
        return std::atan(y / x) + kPi;
    }
    if (y > 0.0f) {
        if (x > 0.0f)
            return kHalfPi - std::atan(x / y);
        return std::atan(-x / y) + kHalfPi;
    }
    if (x > 0.0f)
        return std::atan(x / -y) + kThreeHalfPi;
    return kThreeHalfPi - std::atan(x / y);
}

static std::vector<std::pair<int32, int32>> g_blocks;
static void Collect(int32 x, int32 y) { g_blocks.emplace_back(x, y); }

static bool BlocksEqual(
    const std::vector<std::pair<int32, int32>>& expected) {
    if (g_blocks == expected)
        return true;
    std::printf("  got %zu blocks:", g_blocks.size());
    for (auto& b : g_blocks)
        std::printf(" (%d,%d)", b.first, b.second);
    std::printf("\n  expected %zu:", expected.size());
    for (auto& b : expected)
        std::printf(" (%d,%d)", b.first, b.second);
    std::printf("\n");
    return false;
}

static std::vector<std::pair<int32, int32>> Rect(int32 x0, int32 x1,
                                                 int32 y0, int32 y1) {
    std::vector<std::pair<int32, int32>> out;
    for (int32 y = y0; y <= y1; y++)
        for (int32 x = x0; x <= x1; x++)
            out.emplace_back(x, y);
    return out;
}

int main() {
    // SetExtraRectangleToScan: floor/ceil ranges, x outer.
    NumExtraBlocks = 0;
    CWorldScan::SetExtraRectangleToScan(10.2f, 11.0f, 5.7f, 7.0f);
    CHECK(NumExtraBlocks == 2);
    CHECK(ExtraBlocksX[0] == 10 && ExtraBlocksY[0] == 5);
    CHECK(ExtraBlocksX[1] == 10 && ExtraBlocksY[1] == 6);
    // Empty x range queues nothing; empty y range neither.
    CWorldScan::SetExtraRectangleToScan(2.0f, 2.0f, 0.0f, 5.0f);
    CWorldScan::SetExtraRectangleToScan(0.0f, 2.0f, 3.0f, 3.0f);
    CHECK(NumExtraBlocks == 2);
    // Negative coordinates floor away from zero.
    NumExtraBlocks = 0;
    CWorldScan::SetExtraRectangleToScan(-1.5f, -0.5f, -2.0f, -1.0f);
    CHECK(NumExtraBlocks == 2);
    CHECK(ExtraBlocksX[0] == -2 && ExtraBlocksY[0] == -2);
    CHECK(ExtraBlocksX[1] == -1 && ExtraBlocksY[1] == -2);

    // Rectangle scan: rows 0..2, x 0..2, then queued extras
    // flushed in order and the queue cleared.
    NumExtraBlocks = 0;
    CWorldScan::SetExtraRectangleToScan(10.2f, 11.0f, 5.7f, 7.0f);
    RwV2d rect[] = {{0, 0}, {2, 0}, {2, 2}, {0, 2}};
    g_blocks.clear();
    CWorldScan::ScanWorld(rect, 4, &Collect);
    auto expected = Rect(0, 2, 0, 2);
    expected.emplace_back(10, 5);
    expected.emplace_back(10, 6);
    CHECK(BlocksEqual(expected));
    CHECK(NumExtraBlocks == 0);

    // Same rectangle given in scrambled order scans the same
    // (polar-angle ordering around the lowest point).
    RwV2d scrambled[] = {{2, 2}, {0, 0}, {0, 2}, {2, 0}};
    g_blocks.clear();
    CWorldScan::ScanWorld(scrambled, 4, &Collect);
    CHECK(BlocksEqual(Rect(0, 2, 0, 2)));

    // Exact duplicates are removed in place in the caller's
    // array, first copy kept, order preserved.
    RwV2d dup[] = {{0, 0}, {2, 0}, {2, 0}, {2, 2}, {0, 2}};
    g_blocks.clear();
    CWorldScan::ScanWorld(dup, 5, &Collect);
    CHECK(BlocksEqual(Rect(0, 2, 0, 2)));
    CHECK(dup[0].x == 0 && dup[1].x == 2 && dup[1].y == 0);
    CHECK(dup[2].x == 2 && dup[2].y == 2);
    CHECK(dup[3].x == 0 && dup[3].y == 2);

    // A queued block the scan also emits is dropped from the
    // queue, not emitted twice.
    NumExtraBlocks = 0;
    CWorldScan::SetExtraRectangleToScan(1.0f, 2.0f, 0.0f, 1.0f);
    RwV2d rect2[] = {{0, 0}, {2, 0}, {2, 2}, {0, 2}};
    g_blocks.clear();
    CWorldScan::ScanWorld(rect2, 4, &Collect);
    CHECK(BlocksEqual(Rect(0, 2, 0, 2)));
    CHECK(NumExtraBlocks == 0);

    // Quirk: the same block queued twice at low indices —
    // removal resumes the queue scan at index 5, so the
    // second copy survives and is flushed at the end.
    NumExtraBlocks = 0;
    CWorldScan::SetExtraRectangleToScan(1.0f, 2.0f, 0.0f, 1.0f);
    CWorldScan::SetExtraRectangleToScan(1.0f, 2.0f, 0.0f, 1.0f);
    CHECK(NumExtraBlocks == 2);
    RwV2d rect3[] = {{0, 0}, {2, 0}, {2, 2}, {0, 2}};
    g_blocks.clear();
    CWorldScan::ScanWorld(rect3, 4, &Collect);
    expected = Rect(0, 2, 0, 2);
    expected.emplace_back(1, 0);
    CHECK(BlocksEqual(expected));
    CHECK(NumExtraBlocks == 0);

    // Fewer than 3 ordered points: early return, queued
    // extras are neither flushed nor cleared.
    NumExtraBlocks = 0;
    CWorldScan::SetExtraRectangleToScan(7.0f, 8.0f, 7.0f, 8.0f);
    RwV2d two[] = {{0, 0}, {3, 3}};
    g_blocks.clear();
    CWorldScan::ScanWorld(two, 2, &Collect);
    CHECK(g_blocks.empty());
    CHECK(NumExtraBlocks == 1);
    RwV2d one[] = {{0, 0}};
    CWorldScan::ScanWorld(one, 1, &Collect);
    CHECK(g_blocks.empty());
    CHECK(NumExtraBlocks == 1);
    NumExtraBlocks = 0;

    // Right triangle (0,0)-(3,0)-(0,3): inclusive scanline
    // rows as transcribed (right edge x = 3,3,2,1 by row; the
    // final-row right advance floors rightXf - slope = 1).
    RwV2d tri[] = {{0, 0}, {3, 0}, {0, 3}};
    g_blocks.clear();
    CWorldScan::ScanWorld(tri, 3, &Collect);
    expected.clear();
    for (int32 x = 0; x <= 3; x++)
        expected.emplace_back(x, 0);
    for (int32 x = 0; x <= 3; x++)
        expected.emplace_back(x, 1);
    for (int32 x = 0; x <= 2; x++)
        expected.emplace_back(x, 2);
    expected.emplace_back(0, 3);
    expected.emplace_back(1, 3);
    CHECK(BlocksEqual(expected));
    CHECK(NumExtraBlocks == 0);

    if (failures == 0)
        std::printf("test_world_scan: all checks passed\n");
    return failures ? 1 : 0;
}
