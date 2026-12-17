// Host tests for RwBBoxFree (babbox.cpp). No device, no game
// process, no stubs: the TU has no externals. numVerts <= 0 is
// deliberately NOT exercised — the original (and this port)
// reads out of bounds for (numVerts - 1) mod 2^32 iterations.
#undef NDEBUG
#include "../source/game/Renderer/RwBBoxFree.h"

#include <cmath>
#include <cstdio>

static int failures = 0;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,    \
                        #cond);                                    \
            ++failures;                                            \
        }                                                          \
    } while (0)

static bool Eq(const RwV3d& v, float x, float y, float z) {
    return v.x == x && v.y == y && v.z == z;
}

int main() {
    // ---- Initialize: sup = inf = point, returns bbox ---------
    RwBBox box{{9, 9, 9}, {8, 8, 8}};
    const RwV3d p{1, -2, 3.5f};
    CHECK(RwBBoxInitialize(&box, &p) == &box);
    CHECK(Eq(box.sup, 1, -2, 3.5f));
    CHECK(Eq(box.inf, 1, -2, 3.5f));

    // Aliasing: point == &box.sup and point == &box.inf.
    box = {{4, 5, 6}, {7, 8, 9}};
    RwBBoxInitialize(&box, &box.sup);
    CHECK(Eq(box.sup, 4, 5, 6) && Eq(box.inf, 4, 5, 6));
    box = {{4, 5, 6}, {7, 8, 9}};
    RwBBoxInitialize(&box, &box.inf);
    CHECK(Eq(box.sup, 7, 8, 9) && Eq(box.inf, 7, 8, 9));

    // ---- AddPoint: grows each axis independently, returns bbox
    box = {{1, 1, 1}, {-1, -1, -1}};
    const RwV3d inside{0, 0.5f, -0.5f};
    CHECK(RwBBoxAddPoint(&box, &inside) == &box);
    CHECK(Eq(box.sup, 1, 1, 1) && Eq(box.inf, -1, -1, -1));
    const RwV3d grow{2, -3, 0};
    RwBBoxAddPoint(&box, &grow);
    CHECK(Eq(box.sup, 2, 1, 1) && Eq(box.inf, -1, -3, -1));
    // Equal to a face: no move, -0/+0 keep their sign.
    box = {{0.0f, 1, 1}, {-0.0f, -1, -1}};
    const RwV3d zeros{-0.0f, 1, -1};
    RwBBoxAddPoint(&box, &zeros);
    CHECK(!std::signbit(box.sup.x) && std::signbit(box.inf.x));

    // NaN asymmetry (quirk): NaN point leaves inf, poisons sup.
    box = {{1, 1, 1}, {-1, -1, -1}};
    const RwV3d nanP{NAN, 0, 2};
    RwBBoxAddPoint(&box, &nanP);
    CHECK(Eq(box.inf, -1, -1, -1));
    CHECK(std::isnan(box.sup.x) && box.sup.y == 1 &&
          box.sup.z == 2);
    // NaN inf stays NaN; NaN sup is overwritten by the point.
    box = {{NAN, 1, 1}, {NAN, -1, -1}};
    const RwV3d q{5, 0, 0};
    RwBBoxAddPoint(&box, &q);
    CHECK(std::isnan(box.inf.x) && box.sup.x == 5);

    // ---- Calculate: 1 point, many points, order-free ---------
    const RwV3d one[] = {{3, -4, 5}};
    CHECK(RwBBoxCalculate(&box, one, 1) == &box);
    CHECK(Eq(box.sup, 3, -4, 5) && Eq(box.inf, 3, -4, 5));
    const RwV3d verts[] = {{0, 0, 0}, {2, -1, 3}, {-5, 4, 1},
                           {2, 4, -6}, {0, 0, 0}};
    RwBBoxCalculate(&box, verts, 5);
    CHECK(Eq(box.sup, 2, 4, 3) && Eq(box.inf, -5, -1, -6));
    // Prefix counts only add that many points.
    RwBBoxCalculate(&box, verts, 2);
    CHECK(Eq(box.sup, 2, 0, 3) && Eq(box.inf, 0, -1, 0));
    // Infinities propagate as ordinary extremes.
    const RwV3d infs[] = {{0, 0, 0}, {INFINITY, -INFINITY, 1}};
    RwBBoxCalculate(&box, infs, 2);
    CHECK(box.sup.x == INFINITY && box.inf.y == -INFINITY);

    // ---- ContainsPoint: inclusive faces, per-axis rejection --
    box = {{2, 3, 4}, {-2, -3, -4}};
    const RwV3d center{0, 0, 0};
    const RwV3d corner{2, 3, 4};
    const RwV3d cornerLo{-2, -3, -4};
    CHECK(RwBBoxContainsPoint(&box, &center) == 1);
    CHECK(RwBBoxContainsPoint(&box, &corner) == 1);
    CHECK(RwBBoxContainsPoint(&box, &cornerLo) == 1);
    const RwV3d outs[] = {{2.5f, 0, 0}, {-2.5f, 0, 0},
                          {0, 3.5f, 0}, {0, -3.5f, 0},
                          {0, 0, 4.5f}, {0, 0, -4.5f}};
    for (const RwV3d& out : outs)
        CHECK(RwBBoxContainsPoint(&box, &out) == 0);
    // Degenerate box contains exactly its point.
    RwBBoxInitialize(&box, &p);
    CHECK(RwBBoxContainsPoint(&box, &p) == 1);

    // NaN (quirk): NaN inf passes its check, NaN sup / NaN
    // point reaching a sup check rejects.
    box = {{2, 3, 4}, {NAN, -3, -4}};
    CHECK(RwBBoxContainsPoint(&box, &center) == 1);
    box = {{NAN, 3, 4}, {-2, -3, -4}};
    CHECK(RwBBoxContainsPoint(&box, &center) == 0);
    box = {{2, 3, NAN}, {-2, -3, -4}};
    CHECK(RwBBoxContainsPoint(&box, &center) == 0);
    box = {{2, 3, 4}, {-2, -3, -4}};
    const RwV3d nanPoint{0, NAN, 0};
    CHECK(RwBBoxContainsPoint(&box, &nanPoint) == 0);

    if (failures == 0)
        std::printf("test_rw_bbox_free: all checks passed\n");
    return failures ? 1 : 0;
}
