// Host tests for EmuLighting (reversed, not device-verified).
// Build: g++ -std=c++17 -O2 tests/test_emu_lighting.cpp
//            source/game/Renderer/EmuLighting.cpp
// The unreversed externals EmuLighting.cpp calls
// (GetCurrentObjectMatrix, GetMobileEffectSetting and the
// curShaderStateFlags/curEmulatorStateFlags globals) get
// strong fakes with the original mangled names here (they
// also have weak inert stubs in collision_stubs.cpp). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/EmuLighting.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- strong fakes for unreversed externals ------------------
uint32 curShaderStateFlags asm("curShaderStateFlags");
uint32 curEmulatorStateFlags asm("curEmulatorStateFlags");

static RQMatrix g_objectMatrix;
RQMatrix* StubObjectMatrix()
    asm("_Z22GetCurrentObjectMatrixv");
RQMatrix* StubObjectMatrix() { return &g_objectMatrix; }

static int32 g_mobileEffectSetting;
int32 StubMobileEffect()
    asm("_Z22GetMobileEffectSettingv");
int32 StubMobileEffect() {
    return g_mobileEffectSetting;
}

// ---- state reset ---------------------------------------------
static EmuLight g_savedLights[8];
static void ResetState() {
    std::memcpy(EmulatorLights, g_savedLights,
                sizeof(EmulatorLights));
    std::memset(AssignedLights, 0, sizeof(AssignedLights));
    AmbientLightColor = RQVector(0.2f, 0.2f, 0.2f, 1.0f);
    MaterialAmbient = RQVector(0.2f, 0.2f, 0.2f, 1.0f);
    MaterialDiffuse = RQVector(0.8f, 0.8f, 0.8f, 1.0f);
    MaterialSpecular = RQVector(0.0f, 0.0f, 0.0f, 1.0f);
    MaterialEmissive = RQVector(0.0f, 0.0f, 0.0f, 1.0f);
    MaterialShininess = 0.0f;
    MaterialDirty = false;
    AmbientLightDirty = true;
    alphaStack = 0;
    curAlphaModulate = 1.0f;
    curShaderStateFlags = 0;
    curEmulatorStateFlags = 0;
    g_objectMatrix = RQMatrix();
    g_mobileEffectSetting = 0;
}

static bool VecEq(const RQVector& v, float x, float y, float z,
                  float w) {
    return v.arr[0] == x && v.arr[1] == y && v.arr[2] == z &&
           v.arr[3] == w;
}

int main() {
    std::memcpy(g_savedLights, EmulatorLights,
                sizeof(g_savedLights));

    // Global initial values (from _GLOBAL__sub_I / .data).
    CHECK(VecEq(AmbientLightColor, 0.2f, 0.2f, 0.2f, 1.0f));
    CHECK(VecEq(MaterialAmbient, 0.2f, 0.2f, 0.2f, 1.0f));
    CHECK(VecEq(MaterialDiffuse, 0.8f, 0.8f, 0.8f, 1.0f));
    CHECK(VecEq(MaterialSpecular, 0, 0, 0, 1));
    CHECK(VecEq(MaterialEmissive, 0, 0, 0, 1));
    CHECK(AmbientLightDirty);
    CHECK(GetAlphaModulate() == 1.0f);
    for (int i = 0; i < 8; i++) {
        const EmuLight& l = EmulatorLights[i];
        CHECK(!l.active && !l.dirty);
        CHECK(VecEq(l.ambientIntensity, 0, 0, 0, 1));
        CHECK(VecEq(l.diffuseIntensity, 1, 1, 1, 1));
        CHECK(VecEq(l.specularIntensity, 0, 0, 0, 1));
        CHECK(VecEq(l.position, 0, 0, 1, 0));
        CHECK(VecEq(l.spotDirection, 0, 0, -1, 0));
        CHECK(l.spotExponent == 0.0f);
        CHECK(l.spotCutoff == 180.0f);
        CHECK(VecEq(l.attenuation, 1, 0, 0, 1));
        CHECK(GetLight(i) == &EmulatorLights[i]);
    }
    CHECK(GetLightByType(ELT_SPOT, 7) == nullptr);
    AssignedLights[ELT_POINT][3] = &EmulatorLights[5];
    CHECK(GetLightByType(ELT_POINT, 3) == &EmulatorLights[5]);

    // GetMaterialParameter fallthrough quirk.
    ResetState();
    CHECK(&GetMaterialParameter(0x1200) == &MaterialAmbient);
    CHECK(&GetMaterialParameter(0x1201) == &MaterialDiffuse);
    CHECK(&GetMaterialParameter(0x1202) == &MaterialSpecular);
    CHECK(&GetMaterialParameter(0x1600) == &MaterialEmissive);
    CHECK(&GetMaterialParameter(0x9999) == &MaterialDiffuse);
    CHECK(&GetMaterialParameter(0) == &MaterialDiffuse);
    CHECK(&GetAmbientLightColor() == &AmbientLightColor);
    CHECK(GetAmbientLightDirty() == &AmbientLightDirty);
    SetMaterialDirty(true);
    CHECK(GetMaterialDirty());
    SetMaterialDirty(false);
    CHECK(!GetMaterialDirty());

    // Material setters + dirty only on change.
    ResetState();
    const float col[4] = {0.1f, 0.2f, 0.3f, 0.4f};
    emu_glMaterialfv(0x0404, 0x1200, col); // GL_FRONT
    CHECK(VecEq(MaterialAmbient, 0.1f, 0.2f, 0.3f, 0.4f));
    CHECK(MaterialDirty);
    MaterialDirty = false;
    emu_glMaterialfv(0x0404, 0x1200, col); // unchanged
    CHECK(!MaterialDirty);
    // GL_FRONT_AND_BACK quirk: ignored outright.
    const float col2[4] = {1, 1, 1, 1};
    emu_glMaterialfv(0x0405, 0x1201, col2);
    CHECK(VecEq(MaterialDiffuse, 0.8f, 0.8f, 0.8f, 1.0f));
    CHECK(!MaterialDirty);
    // Any other face is accepted.
    emu_glMaterialfv(0x1234, 0x1201, col2);
    CHECK(VecEq(MaterialDiffuse, 1, 1, 1, 1));
    CHECK(MaterialDirty);
    // Ambient+diffuse sets both.
    ResetState();
    emu_glMaterialfv(0x0404, 0x1602, col);
    CHECK(VecEq(MaterialAmbient, 0.1f, 0.2f, 0.3f, 0.4f));
    CHECK(VecEq(MaterialDiffuse, 0.1f, 0.2f, 0.3f, 0.4f));
    CHECK(MaterialDirty);
    // Shininess via the scalar entry point.
    ResetState();
    emu_glMaterialf(0x0404, 0x1601, 42.0f);
    CHECK(GetMaterialShininess() == 42.0f);
    CHECK(MaterialDirty);
    MaterialDirty = false;
    emu_glMaterialf(0x0404, 0x1601, 42.0f);
    CHECK(!MaterialDirty);
    // Unknown pname: nothing.
    emu_glMaterialfv(0x0404, 0x7777, col);
    CHECK(!MaterialDirty);

    // Light model ambient: fv scales 1.5, f scales 1.5/2.25.
    ResetState();
    AmbientLightDirty = false;
    const float amb[4] = {0.2f, 0.4f, 0.6f, 0.8f};
    emu_glLightModelfv(0x0B53, amb);
    CHECK(VecEq(AmbientLightColor, 0.2f * 1.5f, 0.4f * 1.5f,
                0.6f * 1.5f, 0.8f * 1.5f));
    CHECK(AmbientLightDirty);
    AmbientLightDirty = false;
    emu_glLightModelfv(0x0B53, amb); // unchanged
    CHECK(!AmbientLightDirty);
    emu_glLightModelfv(0x0B52, amb); // wrong pname
    CHECK(!AmbientLightDirty);
    emu_glLightModelf(0x0B53, 0.5f);
    CHECK(VecEq(AmbientLightColor, 0.75f, 1.125f, 1.125f,
                1.125f));
    CHECK(AmbientLightDirty);
    // iv: int * 2^-31 * 1.5.
    ResetState();
    AmbientLightDirty = false;
    const int32 iamb[4] = {1 << 30, -(1 << 30), 0, INT32_MAX};
    emu_glLightModeliv(0x0B53, iamb);
    CHECK(AmbientLightColor.arr[0] == 0.75f);
    CHECK(AmbientLightColor.arr[1] == -0.75f);
    CHECK(AmbientLightColor.arr[2] == 0.0f);
    CHECK(AmbientLightColor.arr[3] ==
          (float)INT32_MAX * 0x1p-31f * 1.5f);
    CHECK(AmbientLightDirty);
    // LightModeli is empty.
    ResetState();
    AmbientLightDirty = false;
    emu_glLightModeli(0x0B53, 123);
    CHECK(!AmbientLightDirty);
    CHECK(VecEq(AmbientLightColor, 0.2f, 0.2f, 0.2f, 1.0f));

    // Light setters on an inactive light: value stored, no
    // dirty, no emulator flag.
    ResetState();
    emu_glLightfv(0x4000, 0x1200, col);
    CHECK(VecEq(EmulatorLights[0].ambientIntensity, 0.1f, 0.2f,
                0.3f, 0.4f));
    CHECK(!EmulatorLights[0].dirty);
    // Diffuse scaled by 1.5.
    emu_glLightfv(0x4001, 0x1201, col);
    CHECK(VecEq(EmulatorLights[1].diffuseIntensity,
                0.1f * 1.5f, 0.2f * 1.5f, 0.3f * 1.5f,
                0.4f * 1.5f));
    // Specular / spot direction unscaled.
    emu_glLightfv(0x4002, 0x1202, col);
    CHECK(VecEq(EmulatorLights[2].specularIntensity, 0.1f,
                0.2f, 0.3f, 0.4f));
    emu_glLightfv(0x4002, 0x1204, col);
    CHECK(VecEq(EmulatorLights[2].spotDirection, 0.1f, 0.2f,
                0.3f, 0.4f));
    // Scalars via f/i, vector pname dropped by f.
    emu_glLightf(0x4003, 0x1205, 7.0f);
    CHECK(EmulatorLights[3].spotExponent == 7.0f);
    emu_glLightf(0x4003, 0x1206, 45.0f);
    CHECK(EmulatorLights[3].spotCutoff == 45.0f);
    emu_glLighti(0x4003, 0x1207, 2);
    CHECK(EmulatorLights[3].attenuation.arr[0] == 2.0f);
    emu_glLightf(0x4003, 0x1208, 0.5f);
    emu_glLightf(0x4003, 0x1209, 0.25f);
    CHECK(EmulatorLights[3].attenuation.arr[1] == 0.5f);
    CHECK(EmulatorLights[3].attenuation.arr[2] == 0.25f);
    CHECK(EmulatorLights[3].attenuation.arr[3] == 1.0f);
    emu_glLightf(0x4003, 0x1200, 9.0f); // dropped
    CHECK(VecEq(EmulatorLights[3].ambientIntensity, 0, 0, 0,
                1));
    // Invalid pname: nothing changes.
    emu_glLightfv(0x4003, 0x120A, col);
    CHECK(EmulatorLights[3].spotExponent == 7.0f);

    // Active light: dirty on change, type-change flag.
    ResetState();
    EmulatorLights[0].active = true;
    const float posDir[4] = {0, 0, 1, 0}; // directional
    emu_glLightfv(0x4000, 0x1203, posDir); // unchanged
    CHECK(!EmulatorLights[0].dirty);
    CHECK(curEmulatorStateFlags == 0);
    const float posPoint[4] = {1, 2, 3, 1}; // w != 0, cutoff
                                            // 180 -> point
    emu_glLightfv(0x4000, 0x1203, posPoint);
    CHECK(VecEq(EmulatorLights[0].position, 1, 2, 3, 1));
    CHECK(EmulatorLights[0].dirty);
    CHECK(curEmulatorStateFlags == 0x10000000u);
    // Cutoff < 180 -> spot: type change again.
    curEmulatorStateFlags = 0;
    EmulatorLights[0].dirty = false;
    emu_glLightf(0x4000, 0x1206, 30.0f);
    CHECK(EmulatorLights[0].dirty);
    CHECK(curEmulatorStateFlags == 0x10000000u);
    // Same-type change: dirty but no flag.
    curEmulatorStateFlags = 0;
    EmulatorLights[0].dirty = false;
    emu_glLightf(0x4000, 0x1206, 60.0f);
    CHECK(EmulatorLights[0].dirty);
    CHECK(curEmulatorStateFlags == 0);
    // Diffuse quirk: type recompute tests scaled blue, not
    // position.w. Spot light + diffuse blue 0 -> recomputed
    // directional -> flag; blue != 0 -> spot again -> none.
    curEmulatorStateFlags = 0;
    const float diffNoBlue[4] = {1, 1, 0, 1};
    emu_glLightfv(0x4000, 0x1201, diffNoBlue);
    CHECK(curEmulatorStateFlags == 0x10000000u);
    curEmulatorStateFlags = 0;
    const float diffBlue[4] = {1, 1, 1, 1};
    emu_glLightfv(0x4000, 0x1201, diffBlue);
    CHECK(curEmulatorStateFlags == 0);

    // Position goes through the object matrix (row-vector).
    ResetState();
    for (int i = 0; i < 16; i++)
        g_objectMatrix.arr[i] = (float)(i + 1);
    const float p[4] = {1, 2, 3, 4};
    emu_glLightfv(0x4000, 0x1203, p);
    // out[i] = 1*m[i] + 2*m[4+i] + 3*m[8+i] + 4*m[12+i]
    CHECK(VecEq(EmulatorLights[0].position, 90, 100, 110,
                120));

    // Lightiv scaling: colours 2^-31, position/scalars raw.
    ResetState();
    const int32 icol[4] = {1 << 30, 0, -(1 << 30), INT32_MAX};
    emu_glLightiv(0x4000, 0x1200, icol);
    CHECK(EmulatorLights[0].ambientIntensity.arr[0] == 0.5f);
    CHECK(EmulatorLights[0].ambientIntensity.arr[2] == -0.5f);
    emu_glLightiv(0x4000, 0x1201, icol); // + diffuse 1.5x
    CHECK(EmulatorLights[0].diffuseIntensity.arr[0] == 0.75f);
    const int32 ipos[4] = {5, 6, 7, 1};
    emu_glLightiv(0x4000, 0x1203, ipos);
    CHECK(VecEq(EmulatorLights[0].position, 5, 6, 7, 1));
    const int32 ispot[4] = {1, 0, -1, 99};
    emu_glLightiv(0x4000, 0x1204, ispot);
    CHECK(EmulatorLights[0].spotDirection.arr[0] == 1.0f);
    CHECK(EmulatorLights[0].spotDirection.arr[2] == -1.0f);
    // spotDirection.w is uninitialised-stack in the original;
    // not asserted.
    const int32 iexp[4] = {33, 0, 0, 0};
    emu_glLightiv(0x4000, 0x1205, iexp);
    CHECK(EmulatorLights[0].spotExponent == 33.0f);
    emu_glLightiv(0x4000, 0x9999, iexp); // forwarded, ignored
    CHECK(EmulatorLights[0].spotExponent == 33.0f);

    // Back light flag gated on mobile effect setting == 3.
    ResetState();
    g_mobileEffectSetting = 3;
    emu_LightingSetBackLight(1);
    CHECK(curShaderStateFlags == 0x1000u);
    emu_LightingSetBackLight(0);
    CHECK(curShaderStateFlags == 0);
    g_mobileEffectSetting = 2;
    emu_LightingSetBackLight(1);
    CHECK(curShaderStateFlags == 0);
    curShaderStateFlags = 0x1000;
    emu_LightingSetBackLight(1); // setting != 3 clears
    CHECK(curShaderStateFlags == 0);

    // Alpha modulate stack.
    ResetState();
    emu_EnableAlphaModulate(0.5f);
    CHECK(GetAlphaModulate() == 0.5f);
    CHECK(curShaderStateFlags == 0x4u);
    CHECK(alphaStack == 1);
    emu_EnableAlphaModulate(0.25f);
    CHECK(alphaStack == 2);
    emu_DisableAlphaModulate();
    CHECK(alphaStack == 1);
    CHECK(curShaderStateFlags == 0x4u); // still on
    emu_DisableAlphaModulate();
    CHECK(alphaStack == 0);
    CHECK(curShaderStateFlags == 0);
    emu_DisableAlphaModulate(); // goes negative, quirk
    CHECK(alphaStack == -1);
    CHECK(curShaderStateFlags == 0);
    CHECK(GetAlphaModulate() == 0.25f); // value kept

    if (failures == 0)
        std::printf("test_emu_lighting: all checks passed\n");
    return failures ? 1 : 0;
}
