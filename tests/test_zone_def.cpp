// Host tests for CZoneDef (reversed, not device-verified).
// No external symbols: the 3 functions are self-contained.

#undef NDEBUG
#include "../source/game/Core/ZoneDef.h"

#include <cmath>
#include <cstdio>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

int main() {
    CHECK(sizeof(CZoneDef) == 0x10);

    // FindCenter: corner + half edges, z = (MinZ + MaxZ) / 2.
    CZoneDef z{100, -50, 30, 21, -11, 5, -3, 10};
    CVector c = z.FindCenter();
    CHECK(c.x == 109.5f && c.y == -37.0f && c.z == 3.5f);
    CZoneDef extreme{-32768, 32767, 32767, -32768, 1, 1, -32768, 32767};
    c = extreme.FindCenter();
    CHECK(c.x == -16384.0f && c.y == 16383.5f && c.z == -0.5f);

    // FindBoundingBox: negative edge parts go to min, positive to max.
    CVector mn, mx;
    z.FindBoundingBox(&mn, &mx);
    CHECK(mn.x == 89.0f && mx.x == 130.0f);
    CHECK(mn.y == -50.0f && mx.y == -24.0f);
    CHECK(mn.z == -3.0f && mx.z == 10.0f);
    // Inverted z is copied as-is, not reordered (quirk).
    CZoneDef inv{0, 0, -10, -20, -30, 5, 30, -10};
    inv.FindBoundingBox(&mn, &mx);
    CHECK(mn.x == -40.0f && mx.x == 0.0f);
    CHECK(mn.y == -20.0f && mx.y == 5.0f);
    CHECK(mn.z == 30.0f && mx.z == -10.0f);
    // min == max aliasing: store order leaves the max values.
    CVector both;
    z.FindBoundingBox(&both, &both);
    CHECK(both.x == 130.0f && both.y == -24.0f && both.z == 10.0f);

    // IsPointWithin: axis box, edges inclusive, z strict.
    CZoneDef box{0, 0, 20, 0, 0, 20, 0, 10};
    CHECK(box.IsPointWithin(CVector(10, 10, 5)));
    CHECK(box.IsPointWithin(CVector(0, 0, 5)));
    CHECK(box.IsPointWithin(CVector(20, 20, 5)));
    CHECK(!box.IsPointWithin(CVector(20.1f, 10, 5)));
    CHECK(!box.IsPointWithin(CVector(-0.1f, 10, 5)));
    CHECK(!box.IsPointWithin(CVector(10, -0.1f, 5)));
    CHECK(!box.IsPointWithin(CVector(10, 20.1f, 5)));
    CHECK(!box.IsPointWithin(CVector(10, 10, 0)));
    CHECK(!box.IsPointWithin(CVector(10, 10, 10)));
    const float nan = std::nanf("");
    CHECK(!box.IsPointWithin(CVector(nan, 10, 5)));
    CHECK(!box.IsPointWithin(CVector(10, nan, 5)));
    CHECK(!box.IsPointWithin(CVector(10, 10, nan)));

    // Negative-direction edges.
    CZoneDef neg{10, 10, -10, 0, 0, -10, 0, 10};
    CHECK(neg.IsPointWithin(CVector(5, 5, 5)));
    CHECK(neg.IsPointWithin(CVector(0, 0, 5)));
    CHECK(!neg.IsPointWithin(CVector(11, 5, 5)));

    // Slanted parallelogram: corners (0,0) (10,10) (-10,10) (0,20).
    CZoneDef slant{0, 0, 10, 10, -10, 10, 0, 10};
    CHECK(slant.IsPointWithin(CVector(0, 10, 5)));
    CHECK(slant.IsPointWithin(CVector(0, 20, 5)));
    CHECK(slant.IsPointWithin(CVector(-10, 10, 5)));
    CHECK(!slant.IsPointWithin(CVector(10, 0, 5)));
    CHECK(!slant.IsPointWithin(CVector(0, 21, 5)));

    // Degenerate zero edges: dot == len2 == 0, any finite x/y passes
    // as long as z is strictly inside (quirk).
    CZoneDef deg{5, 5, 0, 0, 0, 0, 0, 10};
    CHECK(deg.IsPointWithin(CVector(10000, -10000, 5)));
    CHECK(!deg.IsPointWithin(CVector(5, 5, 10)));

    // Len2 int32 wrap quirk: Vec1 (-32768,-32768) wraps to INT32_MIN,
    // so even the corner itself is rejected.
    CZoneDef wrap{0, 0, -32768, -32768, 10, 0, 0, 10};
    CHECK(!wrap.IsPointWithin(CVector(0, 0, 5)));
    CHECK(!wrap.IsPointWithin(CVector(-16384, -16384, 5)));

    if (failures == 0)
        std::printf("test_zone_def: all checks passed\n");
    return failures != 0;
}
