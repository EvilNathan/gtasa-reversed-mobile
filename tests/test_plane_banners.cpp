// Host tests for CPlaneBanners (reversed, not
// device-verified). The class has no externals: all 4
// functions are bare `ret`s in the locked binary, so there
// is nothing to stub. aArray has no symbol in the binary
// either; this test provides the storage itself purely to
// prove the functions never touch it.

#include "../source/game/Renderer/PlaneBanners.h"

#include <cstdio>
#include <cstring>
#include <limits>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// Test-owned storage (see header: not defined by the TU).
CPlaneBanner CPlaneBanners::aArray[5];

int main() {
    CHECK(sizeof(CPlaneBanner) == 0x60);
    CHECK(sizeof(CPlaneBanners) == 0x1);
    CHECK(sizeof(CPlaneBanners::aArray) == 5 * 0x60);

    // Sentinel-fill every point, then exercise all 4
    // functions; nothing may change.
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 8; j++)
            CPlaneBanners::aArray[i].aPoints[j] =
                CVector(i + 0.5f, j + 0.25f, -1.0f);
    CPlaneBanner before[5];
    std::memcpy(before, CPlaneBanners::aArray, sizeof(before));

    CPlaneBanners::Init();
    CPlaneBanners::Render();
    CPlaneBanners::Update();
    // In-range, boundary, and wildly out-of-range indices:
    // all silently dropped (no bounds check exists).
    CPlaneBanners::RegisterPoint(CVector(1.0f, 2.0f, 3.0f), 0);
    CPlaneBanners::RegisterPoint(CVector(1.0f, 2.0f, 3.0f), 4);
    CPlaneBanners::RegisterPoint(CVector(1.0f, 2.0f, 3.0f), 5);
    CPlaneBanners::RegisterPoint(
        CVector(std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f),
        0xFFFFFFFFu);

    CHECK(std::memcmp(before, CPlaneBanners::aArray,
                      sizeof(before)) == 0);

    if (failures == 0)
        std::printf("test_plane_banners: all checks passed\n");
    return failures ? 1 : 0;
}
