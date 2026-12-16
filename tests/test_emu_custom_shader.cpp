// Host tests for EmuCustomShader (reversed, not
// device-verified).
// Build: g++ -std=c++17 -O2 tests/test_emu_custom_shader.cpp
//            source/game/Renderer/EmuCustomShader.cpp
// EmuShader's ctor/dtor/statics, GetCurrentTextureMatrix,
// RQMatrix::Identity and the curShaderStateFlags /
// waterVars / colorInterp globals get strong fakes with the
// original mangled names here (some also have weak inert
// stubs in collision_stubs.cpp). No libc/libm/std::/new/
// delete/vtable/typeinfo stubs: operator new/delete are the
// real ones, as in the original.
#undef NDEBUG
#include "../source/game/Renderer/EmuCustomShader.h"
#include "../source/game/Renderer/RQMatrixOp.h"

#include <cstdint>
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

static uint32 Bits(float f) {
    uint32 b;
    std::memcpy(&b, &f, 4);
    return b;
}

// ---- strong fakes for externals -----------------------------
uint32 curShaderStateFlags asm("curShaderStateFlags");
float waterVars[4] asm("waterVars");
float colorInterp asm("colorInterp");
RQMatrix RQMatrix_Identity asm("_ZN8RQMatrix8IdentityE");

EmuShader* EmuShader::curCustomShader;
RQShader* EmuShader::curSelectedShader;
EmuShader* EmuShader::ShaderCloset[256];

static int g_ctorCalls, g_dtorCalls;
static void* g_ctorThis;
static const char* g_ctorPixel;
static const char* g_ctorVertex;
static void* g_dtorThis;
void StubEmuShaderCtor(void* self, const char* pixel,
                       const char* vertex)
    asm("_ZN9EmuShaderC1EPKcS1_");
void StubEmuShaderCtor(void* self, const char* pixel,
                       const char* vertex) {
    g_ctorCalls++;
    g_ctorThis = self;
    g_ctorPixel = pixel;
    g_ctorVertex = vertex;
    std::memset(self, 0xA5, sizeof(EmuShader));
}
void StubEmuShaderCtor2(void* self, const char* pixel,
                        const char* vertex)
    asm("_ZN9EmuShaderC2EPKcS1_");
void StubEmuShaderCtor2(void* self, const char* pixel,
                        const char* vertex) {
    StubEmuShaderCtor(self, pixel, vertex);
}
void StubEmuShaderDtor(void* self) asm("_ZN9EmuShaderD1Ev");
void StubEmuShaderDtor(void* self) {
    g_dtorCalls++;
    g_dtorThis = self;
}
void StubEmuShaderDtor2(void* self) asm("_ZN9EmuShaderD2Ev");
void StubEmuShaderDtor2(void* self) { StubEmuShaderDtor(self); }

static RQMatrix g_curTextureMatrix;
static int g_getTexCalls;
static uint32 g_flagsAtGetTex;
RQMatrix* StubGetCurrentTextureMatrix()
    asm("_Z23GetCurrentTextureMatrixv");
RQMatrix* StubGetCurrentTextureMatrix() {
    g_getTexCalls++;
    g_flagsAtGetTex = curShaderStateFlags;
    return &g_curTextureMatrix;
}

int main() {
    // ---- Create / Get / Delete ------------------------------
    EmuShader::curCustomShader = nullptr;
    const char* pixel = "pixel-src";
    const char* vertex = "vertex-src";
    void* shader = emu_CustomShaderCreate(pixel, vertex);
    CHECK(shader != nullptr);
    CHECK(g_ctorCalls == 1);
    CHECK(g_ctorThis == shader);
    CHECK(g_ctorPixel == pixel);   // arg order not swapped
    CHECK(g_ctorVertex == vertex);
    // Create does not select the shader (quirk).
    CHECK(EmuShader::curCustomShader == nullptr);
    CHECK(emu_GetCustomShader() == nullptr);

    EmuShader* sentinel =
        reinterpret_cast<EmuShader*>(std::uintptr_t(0x12340));
    EmuShader::curCustomShader = sentinel;
    CHECK(emu_GetCustomShader() ==
          static_cast<void*>(sentinel));
    EmuShader::curCustomShader = nullptr;

    emu_CustomShaderDelete(nullptr); // no-op
    CHECK(g_dtorCalls == 0);
    emu_CustomShaderDelete(shader);
    CHECK(g_dtorCalls == 1);
    CHECK(g_dtorThis == shader);

    // ---- emu_SetWater: bit 19 only --------------------------
    curShaderStateFlags = 0xFFFFFFFFu;
    emu_SetWater(0);
    CHECK(curShaderStateFlags == 0xFFF7FFFFu);
    emu_SetWater(1);
    CHECK(curShaderStateFlags == 0xFFFFFFFFu);
    curShaderStateFlags = 0x12345678u;
    emu_SetWater(0x80); // any nonzero byte is on
    CHECK(curShaderStateFlags == (0x12345678u | 0x80000u));
    emu_SetWater(0);
    CHECK(curShaderStateFlags == (0x12345678u & ~0x80000u));

    // ---- emu_SetWaterTime -----------------------------------
    waterVars[0] = waterVars[1] = waterVars[2] = 9.0f;
    waterVars[3] = 7.25f;
    emu_SetWaterTime(2.5f);
    CHECK(waterVars[0] == 2.5f);
    CHECK(Bits(waterVars[1]) == 0x3C360B61u); // 0.011111111f
    CHECK(Bits(waterVars[2]) == 0x3F266666u); // 0.65f
    CHECK(waterVars[3] == 7.25f);             // untouched
    emu_SetWaterTime(-1.0f);
    CHECK(waterVars[0] == -1.0f);
    CHECK(Bits(waterVars[1]) == 0x3C360B61u);
    CHECK(waterVars[3] == 7.25f);

    // ---- emu_SetSecondVertexColor: bit 20 + colorInterp -----
    curShaderStateFlags = 0x12345678u;
    colorInterp = -3.0f;
    emu_SetSecondVertexColor(1, 0.375f);
    CHECK(curShaderStateFlags == (0x12345678u | 0x100000u));
    CHECK(colorInterp == 0.375f);
    emu_SetSecondVertexColor(0, 0.875f);
    CHECK(curShaderStateFlags == (0x12345678u & ~0x100000u));
    CHECK(colorInterp == 0.375f); // balance ignored (quirk)
    emu_SetSecondVertexColor(0xFF, 1.5f);
    CHECK(curShaderStateFlags & 0x100000u);
    CHECK(colorInterp == 1.5f);

    // ---- emu_SetTextureMatrixEnabled: bit 25 ----------------
    // Distinct sentinel Identity so the copy source is proven,
    // not a hardcoded identity.
    for (int i = 0; i < 16; i++)
        RQMatrix_Identity.arr[i] = 100.0f + i;
    RQMatrix_Identity.dirty = false;
    for (int i = 0; i < 16; i++)
        g_curTextureMatrix.arr[i] = 200.0f + i;
    g_curTextureMatrix.dirty = false;
    unsigned char* pad =
        reinterpret_cast<unsigned char*>(&g_curTextureMatrix) +
        0x41;
    pad[0] = 0x11;
    pad[1] = 0x22;
    pad[2] = 0x33;

    float src[16];
    for (int i = 0; i < 16; i++)
        src[i] = 10.0f + i;

    // Disabled: matrix ignored (nullptr ok), current matrix
    // and GetCurrentTextureMatrix untouched.
    curShaderStateFlags = 0xFFFFFFFFu;
    g_getTexCalls = 0;
    emu_SetTextureMatrixEnabled(nullptr, 0);
    CHECK(curShaderStateFlags == 0xFDFFFFFFu);
    CHECK(g_getTexCalls == 0);
    CHECK(g_curTextureMatrix.arr[0] == 200.0f);
    CHECK(!g_curTextureMatrix.dirty);

    // Enabled: flag stored before the getter runs, identity
    // copy, dirty = true, pad untouched, six floats replaced.
    curShaderStateFlags = 0x12345678u;
    emu_SetTextureMatrixEnabled(src, 1);
    CHECK(curShaderStateFlags == (0x12345678u | 0x2000000u));
    CHECK(g_getTexCalls == 1);
    CHECK(g_flagsAtGetTex & 0x2000000u);
    const float expect[16] = {
        src[0],  src[1],  102.0f,  103.0f,  src[4],  src[5],
        106.0f,  107.0f,  src[12], src[13], 110.0f,  111.0f,
        112.0f,  113.0f,  114.0f,  115.0f,
    };
    for (int i = 0; i < 16; i++)
        CHECK(g_curTextureMatrix.arr[i] == expect[i]);
    CHECK(g_curTextureMatrix.dirty);
    CHECK(pad[0] == 0x11 && pad[1] == 0x22 && pad[2] == 0x33);
    for (int i = 0; i < 16; i++)
        CHECK(src[i] == 10.0f + i); // source untouched

    // Aliasing quirk: matrix == current arr reads the
    // identity values written by the reset copy.
    emu_SetTextureMatrixEnabled(g_curTextureMatrix.arr, 0x80);
    CHECK(g_curTextureMatrix.arr[0] == 100.0f);
    CHECK(g_curTextureMatrix.arr[1] == 101.0f);
    CHECK(g_curTextureMatrix.arr[4] == 104.0f);
    CHECK(g_curTextureMatrix.arr[5] == 105.0f);
    CHECK(g_curTextureMatrix.arr[8] == 112.0f);
    CHECK(g_curTextureMatrix.arr[9] == 113.0f);
    CHECK(g_curTextureMatrix.arr[2] == 102.0f);
    CHECK(g_curTextureMatrix.dirty);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
