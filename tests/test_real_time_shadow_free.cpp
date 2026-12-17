// Host tests for RealTimeShadowFree (reversed, not
// device-verified). The two callbacks are static (_ZL...)
// in the original TU, so this test includes the .cpp to
// reach them — do NOT also link RealTimeShadowFree.cpp into
// the test executable. Externals already reversed in other
// TUs get weak stubs; the strong definitions there win when
// integrated. No libc/libm/std:: stubs.

#undef NDEBUG
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

// ---- weak stubs (already reversed elsewhere) ------------------
static int g_defaultCalls;
static void* g_defaultArg;
static void* g_cbDuringRender; // atomic+0x70 seen by the stub
__attribute__((weak)) void* StubAtomicDefaultRender(void* atomic)
    asm("_Z27AtomicDefaultRenderCallBackP8RpAtomic");
void* StubAtomicDefaultRender(void* atomic) {
    g_defaultCalls++;
    g_defaultArg = atomic;
    g_cbDuringRender =
        *reinterpret_cast<void**>(static_cast<char*>(atomic) + 0x70);
    return atomic;
}

// Address-only external; the vehicle callback compares
// atomic+0x70 against this symbol's address.
__attribute__((weak)) char StubRenderVehicleLowDetailCB[1]
    asm("_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");

static int g_primCalls;
static int g_primType;
static int g_primCount;
static unsigned char g_primVerts[4 * 0x1C];
__attribute__((weak)) int StubIm2DRenderPrimitive(int type,
                                                  void* vertices,
                                                  int count)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");
int StubIm2DRenderPrimitive(int type, void* vertices, int count) {
    g_primCalls++;
    g_primType = type;
    g_primCount = count;
    std::memcpy(g_primVerts, vertices, sizeof(g_primVerts));
    return 0; // failure result: Im2DRenderQuad must ignore it
}

#include "../source/game/Renderer/RealTimeShadowFree.cpp"

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// Fake RpAtomic: only flags +0x02 and renderCallBack +0x70
// are touched (size 0xA8 per Renderer/RwClump.h).
struct FakeAtomic {
    unsigned char bytes[0xA8];
    void* callback() {
        return *reinterpret_cast<void**>(bytes + 0x70);
    }
    void setCallback(void* cb) {
        *reinterpret_cast<void**>(bytes + 0x70) = cb;
    }
    RpAtomic* get() { return reinterpret_cast<RpAtomic*>(bytes); }
};

static void* const kDefault =
    reinterpret_cast<void*>(&ext_atomicDefaultRender);
static void* const kLowDetail =
    reinterpret_cast<void*>(ext_renderVehicleLowDetailCB);
static int g_otherCbAnchor;
static void* const kOther = &g_otherCbAnchor;

static float vertFloat(int vertex, int offset) {
    float v;
    std::memcpy(&v, g_primVerts + vertex * 0x1C + offset, 4);
    return v;
}
static uint32_t vertColour(int vertex) {
    uint32_t v;
    std::memcpy(&v, g_primVerts + vertex * 0x1C + 0x10, 4);
    return v;
}

int main() {
    // --- ShCamStdClumpRenderCB: swap, render, restore ---
    {
        FakeAtomic a{};
        a.setCallback(kOther);
        g_defaultCalls = 0;
        CHECK(ShCamStdClumpRenderCB(a.get(), nullptr) == a.get());
        CHECK(g_defaultCalls == 1);
        CHECK(g_defaultArg == a.bytes);
        CHECK(g_cbDuringRender == kDefault); // swapped in
        CHECK(a.callback() == kOther);       // restored
    }
    // Quirk: null old callback is restored as the default.
    {
        FakeAtomic a{};
        a.setCallback(nullptr);
        g_defaultCalls = 0;
        CHECK(ShCamStdClumpRenderCB(a.get(), a.bytes) == a.get());
        CHECK(g_defaultCalls == 1);
        CHECK(g_cbDuringRender == kDefault);
        CHECK(a.callback() == kDefault);
    }
    // Already-default callback stays default.
    {
        FakeAtomic a{};
        a.setCallback(kDefault);
        CHECK(ShCamStdClumpRenderCB(a.get(), nullptr) == a.get());
        CHECK(a.callback() == kDefault);
    }

    // --- ShCamStdClumpRenderVehicleCB ---
    // Flag bit 2 clear: never renders, whatever the callback.
    for (void* cb : {kOther, kLowDetail, (void*)nullptr}) {
        FakeAtomic a{};
        a.bytes[0x2] = 0xFB; // every bit except bit 2
        a.setCallback(cb);
        g_defaultCalls = 0;
        CHECK(ShCamStdClumpRenderVehicleCB(a.get(), nullptr) ==
              a.get());
        CHECK(g_defaultCalls == 0);
        CHECK(a.callback() == cb); // never swapped
    }
    // Flag set + low-detail callback: skipped.
    {
        FakeAtomic a{};
        a.bytes[0x2] = 0x04;
        a.setCallback(kLowDetail);
        g_defaultCalls = 0;
        CHECK(ShCamStdClumpRenderVehicleCB(a.get(), nullptr) ==
              a.get());
        CHECK(g_defaultCalls == 0);
        CHECK(a.callback() == kLowDetail);
    }
    // Flag set + any other callback (incl. null/default):
    // renders once, callback untouched during and after.
    for (void* cb : {kOther, (void*)nullptr, kDefault}) {
        FakeAtomic a{};
        a.bytes[0x2] = 0xFF;
        a.setCallback(cb);
        g_defaultCalls = 0;
        CHECK(ShCamStdClumpRenderVehicleCB(a.get(), a.bytes) ==
              a.get());
        CHECK(g_defaultCalls == 1);
        CHECK(g_defaultArg == a.bytes);
        CHECK(g_cbDuringRender == cb); // no swap in this CB
        CHECK(a.callback() == cb);
    }

    // --- Im2DRenderQuad ---
    {
        g_primCalls = 0;
        CHECK(Im2DRenderQuad(10.0f, 20.0f, 110.0f, 70.0f, 0.5f,
                             2.0f, 0.25f) == 1);
        CHECK(g_primCalls == 1);
        CHECK(g_primType == 4); // tristrip
        CHECK(g_primCount == 4);
        // (x, y) tristrip order.
        CHECK(vertFloat(0, 0x00) == 10.0f);
        CHECK(vertFloat(0, 0x04) == 20.0f);
        CHECK(vertFloat(1, 0x00) == 10.0f);
        CHECK(vertFloat(1, 0x04) == 70.0f);
        CHECK(vertFloat(2, 0x00) == 110.0f);
        CHECK(vertFloat(2, 0x04) == 20.0f);
        CHECK(vertFloat(3, 0x00) == 110.0f);
        CHECK(vertFloat(3, 0x04) == 70.0f);
        for (int i = 0; i < 4; i++) {
            CHECK(vertFloat(i, 0x08) == 0.5f);  // z
            CHECK(vertFloat(i, 0x0C) == 2.0f);  // rhw
            CHECK(vertColour(i) == 0xFFFFFFFFu);
        }
        // UVs: (uv,uv) (uv,uv+1) (uv+1,uv) (uv+1,uv+1).
        CHECK(vertFloat(0, 0x14) == 0.25f);
        CHECK(vertFloat(0, 0x18) == 0.25f);
        CHECK(vertFloat(1, 0x14) == 0.25f);
        CHECK(vertFloat(1, 0x18) == 1.25f);
        CHECK(vertFloat(2, 0x14) == 1.25f);
        CHECK(vertFloat(2, 0x18) == 0.25f);
        CHECK(vertFloat(3, 0x14) == 1.25f);
        CHECK(vertFloat(3, 0x18) == 1.25f);
    }
    // uv = 0 (the Mirrors.cpp call) gives plain 0/1 UVs, and
    // the stub's 0 result is still ignored.
    {
        CHECK(Im2DRenderQuad(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
                             0.0f) == 1);
        CHECK(vertFloat(0, 0x14) == 0.0f);
        CHECK(vertFloat(3, 0x14) == 1.0f);
        CHECK(vertFloat(3, 0x18) == 1.0f);
    }

    if (failures == 0)
        std::printf("test_real_time_shadow_free: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
