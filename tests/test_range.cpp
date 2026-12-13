// Host tests for CRange2D / CRange3D. No device, no game process.
// GetRandomPointInRange uses libc rand() like the original, so the
// tests seed with srand() and replay the same sequence to predict it.
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "../source/game/Core/Range.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    // CRange2D ctor + Set/Get roundtrip.
    {
        CRange2D r(CVector2D(1.0f, 2.0f), CVector2D(11.0f, 22.0f));
        CHECK(r.GetTopLeft().x == 1.0f && r.GetTopLeft().y == 2.0f);
        CHECK(r.GetBotRight().x == 11.0f && r.GetBotRight().y == 22.0f);
        r.SetTopLeft(CVector2D(-1.0f, -2.0f));
        r.SetBotRight(CVector2D(3.0f, 4.0f));
        CHECK(r.GetTopLeft().x == -1.0f && r.GetBotRight().y == 4.0f);
    }
    // CRange2D::IsInRange — inside, and strict on every edge.
    {
        CRange2D r(CVector2D(0.0f, 0.0f), CVector2D(10.0f, 20.0f));
        CHECK(r.IsInRange(CVector2D(5.0f, 5.0f)));
        CHECK(!r.IsInRange(CVector2D(0.0f, 5.0f)));   // left edge
        CHECK(!r.IsInRange(CVector2D(10.0f, 5.0f)));  // right edge
        CHECK(!r.IsInRange(CVector2D(5.0f, 0.0f)));   // top edge
        CHECK(!r.IsInRange(CVector2D(5.0f, 20.0f)));  // bottom edge
        CHECK(!r.IsInRange(CVector2D(-1.0f, 5.0f)));
        CHECK(!r.IsInRange(CVector2D(5.0f, 21.0f)));
        CHECK(!r.IsInRange(CVector2D(NAN, 5.0f)));
    }
    // CRange2D::GetRandomPointInRange — exact replay of rand() % span,
    // x drawn before y; span truncated (10.9 -> 10), offsets whole.
    {
        CRange2D r(CVector2D(1.5f, 2.5f), CVector2D(12.4f, 7.4f));
        std::srand(12345);
        const float expectX = 1.5f + static_cast<float>(std::rand() % 10);
        const float expectY = 2.5f + static_cast<float>(std::rand() % 4);
        std::srand(12345);
        const CVector2D p = r.GetRandomPointInRange();
        CHECK(p.x == expectX && p.y == expectY);
        CHECK(p.x >= 1.5f && p.x < 11.5f && p.y >= 2.5f && p.y < 6.5f);
    }
    // Reversed corners: fabs span, base stays topLeft (points land
    // above/right of it, outside the nominal range).
    {
        CRange2D r(CVector2D(10.0f, 20.0f), CVector2D(0.0f, 0.0f));
        std::srand(7);
        const float expectX = 10.0f + static_cast<float>(std::rand() % 10);
        const float expectY = 20.0f + static_cast<float>(std::rand() % 20);
        std::srand(7);
        const CVector2D p = r.GetRandomPointInRange();
        CHECK(p.x == expectX && p.y == expectY);
    }
    // Zero span quirk: hardware div-by-zero gives offset = rand().
    {
        CRange2D r(CVector2D(3.0f, 4.0f), CVector2D(3.9f, 4.0f));
        std::srand(99);
        const float expectX = 3.0f + static_cast<float>(std::rand());
        const float expectY = 4.0f + static_cast<float>(std::rand());
        std::srand(99);
        const CVector2D p = r.GetRandomPointInRange();
        CHECK(p.x == expectX && p.y == expectY);
    }
    // DebugShowRange is a stub; just prove it returns.
    {
        CRange2D r(CVector2D(0.0f, 0.0f), CVector2D(1.0f, 1.0f));
        r.DebugShowRange(1.0f, 2);
    }

    // CRange3D default ctor zeroes both corners.
    {
        CRange3D r;
        CHECK(r.GetTopLeft().x == 0.0f && r.GetBotRight().z == 0.0f);
        CHECK(!r.IsInRange(CVector(0.0f, 0.0f, 0.0f)));
    }
    // CRange3D ctor + Set/Get + IsInRange strict on all six sides.
    {
        CRange3D r(CVector(0.0f, 0.0f, 0.0f), CVector(10.0f, 20.0f, 30.0f));
        CHECK(r.GetBotRight().z == 30.0f);
        r.SetTopLeft(CVector(-1.0f, -1.0f, -1.0f));
        CHECK(r.GetTopLeft().y == -1.0f);
        r.SetTopLeft(CVector(0.0f, 0.0f, 0.0f));
        CHECK(r.IsInRange(CVector(5.0f, 5.0f, 5.0f)));
        CHECK(!r.IsInRange(CVector(0.0f, 5.0f, 5.0f)));
        CHECK(!r.IsInRange(CVector(10.0f, 5.0f, 5.0f)));
        CHECK(!r.IsInRange(CVector(5.0f, 0.0f, 5.0f)));
        CHECK(!r.IsInRange(CVector(5.0f, 20.0f, 5.0f)));
        CHECK(!r.IsInRange(CVector(5.0f, 5.0f, 0.0f)));
        CHECK(!r.IsInRange(CVector(5.0f, 5.0f, 30.0f)));
        CHECK(!r.IsInRange(CVector(5.0f, 5.0f, NAN)));
    }
    // CRange3D::GetRandomPointInRange — rand() drawn x, then y, then z.
    {
        CRange3D r(CVector(1.0f, 2.0f, 3.0f), CVector(11.0f, 22.0f, 33.0f));
        std::srand(4242);
        const float expectX = 1.0f + static_cast<float>(std::rand() % 10);
        const float expectY = 2.0f + static_cast<float>(std::rand() % 20);
        const float expectZ = 3.0f + static_cast<float>(std::rand() % 30);
        std::srand(4242);
        const CVector p = r.GetRandomPointInRange();
        CHECK(p.x == expectX && p.y == expectY && p.z == expectZ);
        r.DebugShowRange(3); // stub
    }

    if (failures == 0) {
        std::printf("all range tests passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
