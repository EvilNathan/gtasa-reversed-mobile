// Host tests for CPlaneBanner (reversed, not device-
// verified). The original bodies are bare `ret`s, so the
// tests prove the no-op: aPoints survive every call
// bit-for-bit. No externals, so no stubs are needed.

#include "../source/game/Renderer/PlaneBanner.h"

#include <cstdio>
#include <cstring>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

int main() {
    // Layout stride: CPlaneBanners::aArray is CPlaneBanner[5]
    // (DWARF), so 5 banners span 5 * 0x60 with no padding.
    CPlaneBanner banners[5];
    CHECK(sizeof(banners) == 5 * 0x60);
    CHECK(reinterpret_cast<char*>(&banners[1]) -
              reinterpret_cast<char*>(&banners[0]) ==
          0x60);

    // Sentinel-fill every point, then run all 4 methods:
    // nothing may change, including via RegisterPoint.
    CPlaneBanner banner;
    for (int i = 0; i < 8; i++)
        banner.aPoints[i] =
            CVector(1.0f + i, -2.0f - i, 0.5f * i);
    CPlaneBanner before = banner;

    banner.Init();
    CHECK(std::memcmp(&banner, &before, sizeof(banner)) == 0);
    banner.Update();
    CHECK(std::memcmp(&banner, &before, sizeof(banner)) == 0);
    banner.Render();
    CHECK(std::memcmp(&banner, &before, sizeof(banner)) == 0);
    banner.RegisterPoint(CVector(100.0f, 200.0f, 300.0f));
    CHECK(std::memcmp(&banner, &before, sizeof(banner)) == 0);

    // Repeated calls stay no-ops (no hidden state).
    for (int i = 0; i < 16; i++) {
        banner.RegisterPoint(CVector(i, i, i));
        banner.Update();
    }
    CHECK(std::memcmp(&banner, &before, sizeof(banner)) == 0);

    // `this` is never dereferenced in the original (bare
    // ret), so even a null banner returns quietly. This
    // mirrors the locked binary exactly; it is not a
    // pattern to copy elsewhere.
    volatile unsigned long zero = 0; // opaque null for -Wnonnull
    CPlaneBanner* none =
        reinterpret_cast<CPlaneBanner*>(zero);
    none->Init();
    none->Update();
    none->Render();
    none->RegisterPoint(CVector(1.0f, 2.0f, 3.0f));
    CHECK(true); // reached: no crash, no dereference

    if (failures == 0)
        std::printf("test_plane_banner: all checks passed\n");
    return failures ? 1 : 0;
}
