// Host tests for CDraw (reversed, not device-verified).
// OS_ScreenGetWidth/Height are not yet reversed, so their stubs
// here are strong.

#include "../source/game/Renderer/Draw.h"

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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

// Protected statics are reached through a derived view, matching
// the original access levels.
struct DrawView : CDraw {
    using CDraw::Drawn;
    using CDraw::ms_fAspectRatio;
    using CDraw::ms_fFOV;
    using CDraw::ms_fFarClipZ;
    using CDraw::ms_fLODDistance;
    using CDraw::ms_fNearClipZ;
    using CDraw::NotDrawn;
};

static uint32 g_width = 1920;
static uint32 g_height = 1080;
static float g_aspectSeenByWidth = -1.0f;

uint32 OS_ScreenGetWidth() {
    g_aspectSeenByWidth = DrawView::ms_fAspectRatio;
    return g_width;
}
uint32 OS_ScreenGetHeight() { return g_height; }

int main() {
    // .data initial value and BSS statics.
    CHECK_F(DrawView::ms_fFOV, 45.0f);
    CHECK_F(DrawView::ms_fNearClipZ, 0.0f);
    CHECK_F(DrawView::ms_fFarClipZ, 0.0f);
    CHECK_F(DrawView::ms_fLODDistance, 0.0f);
    CHECK(DrawView::Drawn == 0 && DrawView::NotDrawn == 0);
    CHECK(CDraw::FadeRed == 0 && CDraw::FadeGreen == 0 &&
          CDraw::FadeBlue == 0 && CDraw::FadeValue == 0);

    // CalculateAspectRatio: zeroes first (observed from inside the
    // width query), stores and returns width/height.
    DrawView::ms_fAspectRatio = 99.0f;
    const float ratio = CDraw::CalculateAspectRatio();
    CHECK_F(g_aspectSeenByWidth, 0.0f);
    CHECK_F(ratio, 1920.0f / 1080.0f);
    CHECK_F(DrawView::ms_fAspectRatio, ratio);

    g_width = 800;
    g_height = 600;
    CHECK_F(CDraw::CalculateAspectRatio(), 800.0f / 600.0f);

    // SetFOV: fov + (aspect - 1.3333334f) * 11 / 0.44444f, with
    // the bool ignored either way.
    DrawView::ms_fAspectRatio = 16.0f / 9.0f;
    CDraw::SetFOV(70.0f, false);
    const float expected =
        (16.0f / 9.0f - 1.3333334f) * 11.0f / 0.44444f + 70.0f;
    CHECK_F(DrawView::ms_fFOV, expected);
    CDraw::SetFOV(70.0f, true);
    CHECK_F(DrawView::ms_fFOV, expected);

    // 4:3 aspect leaves the requested FOV (nearly) untouched.
    DrawView::ms_fAspectRatio = 4.0f / 3.0f;
    CDraw::SetFOV(120.0f, false);
    CHECK_F(DrawView::ms_fFOV, 120.0f);

    if (failures == 0)
        std::printf("test_draw: all checks passed\n");
    return failures != 0;
}
