// Host tests for BaUtilGl (bautilgl.cpp). No device, no game
// process. Already-reversed externals (emu_glMultMatrixf,
// RwMatrixCreate) get weak recording stubs up front so this
// TU links standalone; the strong definitions in their own
// TUs win when linked into the library.
#include <cstdio>
#include <cstring>

#include "../source/game/Renderer/BaUtilGl.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed --------------------------------
static float g_mult[16];
static int g_multCalls = 0;
__attribute__((weak)) void emu_glMultMatrixf(const float* m) {
    std::memcpy(g_mult, m, sizeof(g_mult));
    ++g_multCalls;
}

static RwMatrixTag g_created;
static int g_createCalls = 0;
__attribute__((weak)) RwMatrixTag* RwMatrixCreate() {
    ++g_createCalls;
    return &g_created;
}

int main() {
    // GetMax*: hardcoded constants, stable across calls.
    CHECK(_rwOpenGLGetMaxSupportedTextureSize() == 2048);
    CHECK(_rwOpenGLGetMaxSupportedTextureSize() == 2048);
    CHECK(_rwOpenGLGetMaxSupportedHardwareLights() == 8);
    CHECK(_rwOpenGLGetMaxSupportedHardwareLights() == 8);

    // ApplyRwMatrix: xyz copied, flags/pads ignored, w forced.
    RwMatrixTag mat{};
    mat.right = {1, 2, 3};
    mat.flags = 0xDEADBEEF;
    mat.up = {4, 5, 6};
    mat.pad1 = 0x11111111;
    mat.at = {7, 8, 9};
    mat.pad2 = 0x22222222;
    mat.pos = {10, 11, 12};
    mat.pad3 = 0x33333333;
    _rwOpenGLApplyRwMatrix(&mat);
    const float wantMult[16] = {1, 2, 3, 0, 4, 5, 6, 0,
                                7, 8, 9, 0, 10, 11, 12, 1};
    CHECK(g_multCalls == 1);
    CHECK(std::memcmp(g_mult, wantMult, sizeof(wantMult)) == 0);

    // MatrixToRwMatrix: 12 floats copied, w dropped,
    // flags/pads zeroed even when the created matrix and the
    // input w column carry junk.
    std::memset((void*)&g_created, 0xA5, sizeof(g_created));
    float gl[16] = {1, 2, 3, 99, 4, 5, 6, 98,
                    7, 8, 9, 97, 10, 11, 12, 96};
    RwMatrixTag* out = _rwOpenGLMatrixToRwMatrix(gl);
    CHECK(out == &g_created);
    CHECK(g_createCalls == 1);
    CHECK(out->right.x == 1 && out->right.y == 2 &&
          out->right.z == 3);
    CHECK(out->up.x == 4 && out->up.y == 5 && out->up.z == 6);
    CHECK(out->at.x == 7 && out->at.y == 8 && out->at.z == 9);
    CHECK(out->pos.x == 10 && out->pos.y == 11 &&
          out->pos.z == 12);
    CHECK(out->flags == 0 && out->pad1 == 0 && out->pad2 == 0 &&
          out->pad3 == 0);

    // DescribeMipLevel: normal levels, stride = width * bpp.
    int32 w = -1, h = -1, stride = -1;
    CHECK(_rwOpenGLDescribeMipLevel(0, 256, 128, 4, &w, &h,
                                    &stride) == 1);
    CHECK(w == 256 && h == 128 && stride == 1024);
    CHECK(_rwOpenGLDescribeMipLevel(3, 256, 128, 4, &w, &h,
                                    &stride) == 1);
    CHECK(w == 32 && h == 16 && stride == 128);
    // One dimension shifts to 0 -> clamped to 1, level valid
    // via the other dimension.
    CHECK(_rwOpenGLDescribeMipLevel(4, 256, 8, 2, &w, &h,
                                    &stride) == 1);
    CHECK(w == 16 && h == 1 && stride == 32);
    // Level past both dimensions: 0, nothing written.
    w = h = stride = -7;
    CHECK(_rwOpenGLDescribeMipLevel(9, 256, 128, 4, &w, &h,
                                    &stride) == 0);
    CHECK(w == -7 && h == -7 && stride == -7);
    CHECK(_rwOpenGLDescribeMipLevel(0, 0, 0, 4, &w, &h,
                                    &stride) == 0);
    // Null outs: 1 with no writes when the level exists,
    // still 0 when it does not.
    CHECK(_rwOpenGLDescribeMipLevel(0, 256, 128, 4, nullptr,
                                    nullptr, nullptr) == 1);
    CHECK(_rwOpenGLDescribeMipLevel(9, 256, 128, 4, nullptr,
                                    nullptr, nullptr) == 0);
    w = h = stride = -7;
    CHECK(_rwOpenGLDescribeMipLevel(0, 256, 128, 4, &w, nullptr,
                                    &stride) == 1);
    CHECK(w == -7 && stride == -7);
    // Shift count masked to 5 bits (arm64 asr): level 32 == 0.
    CHECK(_rwOpenGLDescribeMipLevel(32, 256, 128, 4, &w, &h,
                                    &stride) == 1);
    CHECK(w == 256 && h == 128 && stride == 1024);
    // Negative dimension: arithmetic shift, kept not clamped.
    CHECK(_rwOpenGLDescribeMipLevel(1, -256, 128, 4, &w, &h,
                                    &stride) == 1);
    CHECK(w == -128 && h == 64 && stride == -512);

    // DetermineMaxMipLevel: first level shifting to 0.
    CHECK(_rwOpenGLDetermineMaxMipLevel(0, 0) == 0);
    CHECK(_rwOpenGLDetermineMaxMipLevel(1, 1) == 1);
    CHECK(_rwOpenGLDetermineMaxMipLevel(256, 1) == 9);
    CHECK(_rwOpenGLDetermineMaxMipLevel(256, 128) == 9);
    CHECK(_rwOpenGLDetermineMaxMipLevel(255, 255) == 8);
    CHECK(_rwOpenGLDetermineMaxMipLevel(0, 1024) == 11);

    if (failures == 0)
        std::printf("test_ba_util_gl: all checks passed\n");
    return failures ? 1 : 0;
}
