// Host tests for FxInfoAnimTexture_c
// (Fx/FxInfoAnimTexture.cpp). Symbols already reversed
// elsewhere (g_fxMan, FxMemoryPool_c::GetMem,
// FxInterpInfo32_c ctor/dtor/Load/GetVal) are stubbed weak at
// the front, out-of-line; the not-yet-reversed bases
// FxInfo_c / FxInterpInfo_c are stubbed strong and inert. No
// libc/std::/new/delete or vtable/typeinfo stubs, no vptr
// asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoAnimTexture.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere ----
__attribute__((weak)) alignas(16) uint8 g_fxManStorage[0x118]
    asm("g_fxMan");

static uint8 poolBuffer[1024];
static int poolUsed = 0;
static int getMemCalls = 0;
static void* getMemPool = nullptr;
static int32 getMemSize = 0;
static int32 getMemAlign = 0;

__attribute__((weak)) uint8* FxMemoryPool_c::GetMem(int32 size,
                                                    int32 align) {
    getMemPool = this;
    getMemSize = size;
    getMemAlign = align;
    ++getMemCalls;
    if (align > 1)
        poolUsed = (poolUsed + align - 1) / align * align;
    uint8* p = poolBuffer + poolUsed;
    poolUsed += size;
    return p;
}

// Mimic the reversed FxInterpInfo32_c bodies' observable
// effects (ctor zeroes m_looped/m_times/m_keys only) while
// recording calls.
static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static int interpLoadCalls = 0;
static unsigned long long interpLoadFile = 0;
static int interpGetValCalls = 0;
static float interpGetValTime = 0.0f;

__attribute__((weak)) FxInterpInfo32_c::FxInterpInfo32_c()
    : m_keys(nullptr) {
    ++interpCtorCalls;
}
__attribute__((weak)) FxInterpInfo32_c::~FxInterpInfo32_c() {
    ++interpDtorCalls;
}
__attribute__((weak)) void
FxInterpInfo32_c::Load(unsigned long long file) {
    ++interpLoadCalls;
    interpLoadFile = file;
}
__attribute__((weak)) void FxInterpInfo32_c::GetVal(float* values,
                                                    float time) {
    ++interpGetValCalls;
    interpGetValTime = time;
    for (int32 i = 0; i < m_numAttribs; ++i)
        values[i] = time * 10.0f + static_cast<float>(i + 1);
}

// ---- strong stubs: bases not yet reversed, inert ----
FxInfo_c::~FxInfo_c() {}
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

int main() {
    // Ctor: type/numAttribs set, m_keys pool-allocated
    // (0x8 bytes, align 4, g_fxMan pool); m_timeModeParticle
    // and m_numKeys left uninitialised (0xAB sentinel kept).
    alignas(16) uint8 storage[sizeof(FxInfoAnimTexture_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoAnimTexture_c* info = new (storage) FxInfoAnimTexture_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x4080);
    CHECK(info->m_timeModeParticle == 0xAB);
    CHECK(info->m_interpInfo.m_looped == 0);
    CHECK(info->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));
    CHECK(info->m_interpInfo.m_numAttribs == 1);
    CHECK(info->m_interpInfo.m_times == nullptr);
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 0x8 && getMemAlign == 4);
    CHECK(info->m_interpInfo.m_keys ==
          reinterpret_cast<int16**>(poolBuffer));

    // Load forwards the file and ignores the version.
    info->Load(0x1234, 0);
    CHECK(interpLoadCalls == 1 && interpLoadFile == 0x1234);
    info->Load(0x5678, 99);
    CHECK(interpLoadCalls == 2 && interpLoadFile == 0x5678);

    // GetValue, m_timeModeParticle == 0: time is a / d, b/c/
    // flag ignored; only hasAnimTextures/currTexId written.
    RenderInfo_t render;
    std::memset(static_cast<void*>(&render), 0xAB, sizeof(render));
    render.colId = 7;
    render.trailId = 9;
    info->m_timeModeParticle = 0;
    info->GetValue(1.0f, 100.0f, -2.0f, 2.0f, 1, &render);
    CHECK(interpGetValCalls == 1 && interpGetValTime == 0.5f);
    CHECK(render.hasAnimTextures == 1);
    CHECK(render.currTexId == 6); // (int8)(0.5*10 + 1)
    CHECK(render.colId == 7 && render.trailId == 9);
    CHECK(render.hasHeatHaze == 0xAB && render.isSelfLit == 0xAB);

    // GetValue, m_timeModeParticle != 0: time is b (a / d
    // still computed but unused); currTexId truncates toward
    // zero and wraps mod 256.
    info->m_timeModeParticle = 1;
    info->GetValue(1.0f, 0.25f, 0.0f, 2.0f, 0, &render);
    CHECK(interpGetValTime == 0.25f);
    CHECK(render.hasAnimTextures == 1 && render.currTexId == 3);
    info->GetValue(0.0f, -0.35f, 0.0f, 1.0f, 0, &render);
    CHECK(render.currTexId == -2); // (int8)(-2.5f)
    info->GetValue(0.0f, 29.97f, 0.0f, 1.0f, 0, &render);
    CHECK(render.currTexId == 44); // (int8)300 wraps

    // Dtor destroys m_interpInfo, frees no pool memory.
    const int getMemBefore = getMemCalls;
    info->~FxInfoAnimTexture_c();
    CHECK(interpDtorCalls == 1);
    CHECK(getMemCalls == getMemBefore);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoAnimTexture_c;
    CHECK(heap->m_type == 0x4080);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_anim_texture: OK\n");
    return failures ? 1 : 0;
}
