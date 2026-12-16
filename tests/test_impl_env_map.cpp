// Host tests for ImplEnvMap (reversed, not device-verified).
// Build: g++ -std=c++17 -O2 tests/test_impl_env_map.cpp
//            source/game/Renderer/ImplEnvMap.cpp
// RQTexture::~RQTexture / SetAniso / SetWrap / SetMipMode are
// reversed (RQTexture.cpp); the weak out-of-line definitions
// below stand in for them when that TU is not linked, and
// yield to it when it is. curShaderStateFlags is unreversed
// (ImplState.cpp), so it gets a strong definition here.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/ImplEnvMap.h"
#include "../source/game/Renderer/RQTexture.h"

#include <cmath>
#include <cstdio>
#include <limits>

// ---- weak stand-ins for reversed RQTexture members ---------
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode,
                                              RQWrapMode) {}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode) {}

// ---- strong definition of the unreversed external ----------
uint32 curShaderStateFlags asm("curShaderStateFlags");

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-6f;
}

// Records the virtual calls emu_SetEnvMap makes, in order.
struct FakeTex : RQTexture {
    FakeTex() : RQTexture(TF_RGBA_8888, 4, 4, false) {}
    ~FakeTex() override {}
    void UploadMip(uint32, const void*) override {}
    void Select(uint32 stage) override {
        calls[callsN++] = 100 + (int)stage;
    }
    void SetWrap(RQWrapMode x, RQWrapMode y) override {
        calls[callsN++] = 200 + (int)x * 10 + (int)y;
    }
    int calls[32] = {};
    int callsN = 0;
};

static void ResetState() {
    curShaderStateFlags = 0;
    envMapCoefficient = 1.0f;
    emu_cameraPosition[0] = emu_cameraPosition[1] =
        emu_cameraPosition[2] = 0.0f;
    emu_cameraPositionDirty = 1;
    emu_fogdistances[0] = 50.0f;
    emu_fogdistances[1] = 200.0f;
    emu_fogdistances[2] = 1.0f / 150.0f;
    emu_fogcolor[0] = emu_fogcolor[1] = emu_fogcolor[2] = 1.0f;
    emu_fogdirty = 1;
}

int main() {
    const float nan = std::numeric_limits<float>::quiet_NaN();

    // Global initial values (.data/.bss), before any reset.
    CHECK(envMapCoefficient == 1.0f);
    CHECK(emu_cameraPosition[0] == 0.0f &&
          emu_cameraPosition[1] == 0.0f &&
          emu_cameraPosition[2] == 0.0f);
    CHECK(emu_cameraPositionDirty == 1);
    CHECK(emu_fogdistances[0] == 50.0f &&
          emu_fogdistances[1] == 200.0f &&
          Near(emu_fogdistances[2], 1.0f / 150.0f));
    CHECK(emu_fogcolor[0] == 1.0f && emu_fogcolor[1] == 1.0f &&
          emu_fogcolor[2] == 1.0f);
    CHECK(emu_fogdirty == 1);
    CHECK(emu_GetEnvMapCoefficient() == 1.0f);
    CHECK(emu_GetCameraPosition() == emu_cameraPosition);
    CHECK(emu_DistanceFogGetColor() == emu_fogcolor);
    CHECK(emu_DistanceFogGetParameters() == emu_fogdistances);

    // emu_SetEnvMap mode 0: flag 0x40, coefficient stored raw.
    ResetState();
    {
        FakeTex tex;
        emu_SetEnvMap(&tex, 2.5f, 0);
        CHECK(curShaderStateFlags == 0x40u);
        CHECK(emu_GetEnvMapCoefficient() == 2.5f);
        CHECK(tex.callsN == 2 && tex.calls[0] == 101 &&
              tex.calls[1] == 200); // Select(1), SetWrap(0,0)
    }
    // Mode 1: flag 0x1000000, clamp to [0.01, 0.32] * 1.4.
    ResetState();
    {
        FakeTex tex;
        emu_SetEnvMap(&tex, 0.2f, 1);
        CHECK(curShaderStateFlags == 0x1000000u);
        CHECK(Near(emu_GetEnvMapCoefficient(), 0.2f * 1.4f));
        emu_SetEnvMap(&tex, 5.0f, 1);
        CHECK(Near(emu_GetEnvMapCoefficient(), 0.32f * 1.4f));
        emu_SetEnvMap(&tex, 0.001f, 1);
        CHECK(Near(emu_GetEnvMapCoefficient(), 0.01f * 1.4f));
        emu_SetEnvMap(&tex, -1.0f, 1);
        CHECK(Near(emu_GetEnvMapCoefficient(), 0.01f * 1.4f));
        // Quirk: coefficient 0 is stored unclamped.
        emu_SetEnvMap(&tex, 0.0f, 1);
        CHECK(emu_GetEnvMapCoefficient() == 0.0f);
        // Quirk: NaN clamps to the 0.32 end (fminnm).
        emu_SetEnvMap(&tex, nan, 1);
        CHECK(Near(emu_GetEnvMapCoefficient(), 0.32f * 1.4f));
        CHECK(tex.callsN == 12); // every call selects+wraps
    }
    // Quirk: other modes set no flag and do not clamp, but
    // still select/wrap and store.
    ResetState();
    {
        FakeTex tex;
        emu_SetEnvMap(&tex, 3.0f, 2);
        CHECK(curShaderStateFlags == 0u);
        CHECK(emu_GetEnvMapCoefficient() == 3.0f);
        CHECK(tex.callsN == 2);
        emu_SetEnvMap(&tex, 4.0f, -1);
        CHECK(curShaderStateFlags == 0u);
        CHECK(emu_GetEnvMapCoefficient() == 4.0f);
    }
    // ResetEnvMap clears both mode bits only (quirk: the
    // coefficient and other flags survive).
    ResetState();
    curShaderStateFlags = 0x40u | 0x1000000u | 0x200u;
    envMapCoefficient = 7.0f;
    emu_ResetEnvMap();
    CHECK(curShaderStateFlags == 0x200u);
    CHECK(envMapCoefficient == 7.0f);

    // Flag setters; SetRenderingSphere ignores direction
    // (nullptr must be safe).
    ResetState();
    emu_SetRenderingSphere(nullptr, 1);
    CHECK(curShaderStateFlags == 0x800000u);
    emu_SetRenderingSphere(nullptr, 0);
    CHECK(curShaderStateFlags == 0u);
    emu_SetRenderingSphere(nullptr, 0xFF);
    CHECK(curShaderStateFlags == 0x800000u);
    emu_SetCameraBasedNormals(1);
    CHECK(curShaderStateFlags == (0x800000u | 0x200u));
    emu_SetCameraBasedNormals(0);
    CHECK(curShaderStateFlags == 0x800000u);
    emu_DistanceFogSetEnabled(1);
    CHECK(curShaderStateFlags == (0x800000u | 0x400u));
    emu_DistanceFogSetEnabled(0);
    CHECK(curShaderStateFlags == 0x800000u);
    emu_GammaSet(1);
    CHECK(curShaderStateFlags == (0x800000u | 0x4000000u));
    emu_GammaSet(0);
    CHECK(curShaderStateFlags == 0x800000u);

    // Camera position: copy + dirty only on change.
    ResetState();
    emu_CameraPositionSetDirty(0);
    CHECK(emu_CameraPositionIsDirty() == 0);
    {
        float pos[3] = {0.0f, -0.0f, 0.0f}; // -0 == 0: no change
        emu_SetCameraPosition(pos);
        CHECK(emu_CameraPositionIsDirty() == 0);
        pos[1] = 2.0f;
        emu_SetCameraPosition(pos);
        CHECK(emu_CameraPositionIsDirty() == 1);
        CHECK(emu_cameraPosition[1] == 2.0f);
        emu_CameraPositionSetDirty(0);
        emu_SetCameraPosition(pos); // identical: stays clean
        CHECK(emu_CameraPositionIsDirty() == 0);
        pos[2] = nan; // NaN counts as changed
        emu_SetCameraPosition(pos);
        CHECK(emu_CameraPositionIsDirty() == 1);
        CHECK(std::isnan(emu_cameraPosition[2]));
    }
    // Quirk: dirty setters store the raw byte.
    emu_CameraPositionSetDirty(0xAB);
    CHECK(emu_CameraPositionIsDirty() == 0xAB);
    emu_DistanceFogSetDirty(0xCD);
    CHECK(emu_DistanceFogIsDirty() == 0xCD);

    // Distance fog setup: change detection + cached inverse.
    ResetState();
    emu_DistanceFogSetDirty(0);
    emu_DistanceFogSetup(50.0f, 200.0f, 1.0f, 1.0f, 1.0f);
    CHECK(emu_DistanceFogIsDirty() == 0); // nothing changed
    emu_DistanceFogSetup(10.0f, 110.0f, 1.0f, 1.0f, 1.0f);
    CHECK(emu_DistanceFogIsDirty() == 1);
    CHECK(emu_fogdistances[0] == 10.0f &&
          emu_fogdistances[1] == 110.0f &&
          Near(emu_fogdistances[2], 0.01f));
    emu_DistanceFogSetDirty(0);
    emu_DistanceFogSetup(10.0f, 110.0f, 0.5f, 0.25f, 0.0f);
    CHECK(emu_DistanceFogIsDirty() == 1); // colour changed
    CHECK(emu_fogcolor[0] == 0.5f && emu_fogcolor[1] == 0.25f &&
          emu_fogcolor[2] == 0.0f);
    // Quirk: min == max (after a change) caches +inf.
    emu_DistanceFogSetup(60.0f, 60.0f, 0.5f, 0.25f, 0.0f);
    CHECK(std::isinf(emu_fogdistances[2]) &&
          emu_fogdistances[2] > 0.0f);
    // NaN distance counts as changed every time.
    emu_DistanceFogSetDirty(0);
    emu_DistanceFogSetup(nan, 60.0f, 0.5f, 0.25f, 0.0f);
    CHECK(emu_DistanceFogIsDirty() == 1);
    CHECK(std::isnan(emu_fogdistances[0]));

    if (failures == 0)
        std::printf("test_impl_env_map: all checks passed\n");
    return failures ? 1 : 0;
}
