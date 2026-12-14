// Host tests for CMBlur (reversed, not device-verified).
// CTimer::ms_fTimeScale is already reversed in the repo, so its
// storage here is a weak stub (strong definition in Timer.cpp
// wins at integration).

#include "../source/game/Renderer/MBlur.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <limits>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

__attribute__((weak)) float CTimer::ms_fTimeScale = 0.0f;

int main() {
    // Initial static state (.data/.bss of the locked build).
    CHECK(CMBlur::BlurOn == true);
    CHECK(CMBlur::Drunkness == 0.0f);
    CHECK(CMBlur::ms_bJustInitialised == false);
    CHECK(CMBlur::pBufVertCount == 0);
    CHECK(CMBlur::pFrontBuffer == nullptr);

    // Ctor only nulls pFrontBuffer; other statics untouched.
    RwRaster raster{};
    CMBlur::pFrontBuffer = &raster;
    CMBlur::Drunkness = 0.5f;
    CMBlur::BlurOn = false;
    CMBlur::ms_bJustInitialised = true;
    CMBlur::pBufVertCount = 7;
    {
        CMBlur blur;
        CHECK(CMBlur::pFrontBuffer == nullptr);
        CHECK(CMBlur::Drunkness == 0.5f);
        CHECK(CMBlur::BlurOn == false);
        CHECK(CMBlur::ms_bJustInitialised == true);
        CHECK(CMBlur::pBufVertCount == 7);
    } // dtor: empty, no state change
    CHECK(CMBlur::Drunkness == 0.5f);

    // Open/Close unconditionally return 1, set nothing.
    CMBlur::pFrontBuffer = &raster;
    CHECK(CMBlur::MotionBlurOpen(nullptr) == 1);
    CHECK(CMBlur::MotionBlurClose() == 1);
    CHECK(CMBlur::pFrontBuffer == &raster); // not freed/nulled
    CHECK(CMBlur::ms_bJustInitialised == true);

    // Compiled-out render paths: callable, no state change.
    RwRect rect{1, 2, 3, 4};
    RwOpenGLVertex verts[4]{};
    RwRGBA color{10, 20, 30, 40};
    CMBlur::MotionBlurRender(nullptr, 1, 2, 3, 4, 5, 6);
    CMBlur::OverlayRenderFx(nullptr, &raster);
    CMBlur::OverlayRender(nullptr, &raster, color, 1, 2);
    CMBlur::CreateImmediateModeData(nullptr, &rect);
    CMBlur::CreateImmediateModeData(nullptr, &rect, verts, color, 1.0f,
                                    2.0f, 3.0f, 4.0f, 5.0f, 6);
    CHECK(CMBlur::pFrontBuffer == &raster);
    CHECK(CMBlur::Drunkness == 0.5f);
    CHECK(verts[0].x == 0.0f && rect.w == 3);

    // SetDrunkBlur clamp [0,1], incl. infinities and NaN quirk
    // (fminnm(NaN,1)=1 -> Drunkness 1.0f).
    CMBlur::SetDrunkBlur(0.25f);
    CHECK(CMBlur::Drunkness == 0.25f);
    CMBlur::SetDrunkBlur(2.5f);
    CHECK(CMBlur::Drunkness == 1.0f);
    CMBlur::SetDrunkBlur(-1.0f);
    CHECK(CMBlur::Drunkness == 0.0f);
    CMBlur::SetDrunkBlur(std::numeric_limits<float>::infinity());
    CHECK(CMBlur::Drunkness == 1.0f);
    CMBlur::SetDrunkBlur(-std::numeric_limits<float>::infinity());
    CHECK(CMBlur::Drunkness == 0.0f);
    CMBlur::SetDrunkBlur(std::numeric_limits<float>::quiet_NaN());
    CHECK(CMBlur::Drunkness == 1.0f);

    // ClearDrunkBlur: Drunkness=0 AND ms_fTimeScale=1.0f;
    // BlurOn/ms_bJustInitialised untouched.
    CTimer::ms_fTimeScale = 0.3f;
    CMBlur::ClearDrunkBlur();
    CHECK(CMBlur::Drunkness == 0.0f);
    CHECK(CTimer::ms_fTimeScale == 1.0f);
    CHECK(CMBlur::BlurOn == false);
    CHECK(CMBlur::ms_bJustInitialised == true);

    if (failures == 0)
        std::printf("test_m_blur: all checks passed\n");
    return failures ? 1 : 0;
}
