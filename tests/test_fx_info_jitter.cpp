// Host tests for FxInfoJitter_c (Fx/FxInfoJitter.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfo32_c ctor/dtor/Load/
// GetVal, RwV3dNormalize) are stubbed weak at the front,
// out-of-line; the not-yet-reversed bases FxInfo_c /
// FxInterpInfo_c are stubbed strong and inert. libc rand is
// used for real (seeded) — no libc/std::/new/delete or
// vtable/typeinfo stubs, no vptr asserts. Reversed, NOT
// verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoJitter.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool near(float x, float y) { return std::fabs(x - y) < 1e-5f; }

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
static bool consumeRandInGetVal = false;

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
    if (consumeRandInGetVal)
        (void)std::rand();
    for (int32 i = 0; i < m_numAttribs; ++i)
        values[i] = time * 10.0f + static_cast<float>(i + 1);
}

// Identity "normalise" that records its arguments, so the
// rand mapping/order and the accumulation are checked
// exactly; the real RwV3dNormalize is reversed in Fx.cpp.
static int normalizeCalls = 0;
static RwV3d normalizeIn = {0.0f, 0.0f, 0.0f};
static bool normalizeInPlace = false;

__attribute__((weak)) float RwV3dNormalize(RwV3d* out,
                                           const RwV3d* in) {
    ++normalizeCalls;
    normalizeIn = *in;
    normalizeInPlace = (out == in);
    *out = *in;
    return 1.0f;
}

// ---- strong stubs: bases not yet reversed, inert ----
FxInfo_c::~FxInfo_c() {}
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

// Expected jitter component for one rand() draw.
static float jitterOf(int r) {
    return static_cast<float>(r % 10000) * 0.0002f - 1.0f;
}

int main() {
    // Ctor: type/numAttribs set, m_keys pool-allocated
    // (0x8 bytes, align 4, g_fxMan pool); m_timeModeParticle
    // and m_numKeys left uninitialised (0xAB sentinel kept).
    alignas(16) uint8 storage[sizeof(FxInfoJitter_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoJitter_c* info = new (storage) FxInfoJitter_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x2080);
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

    // GetValue, m_timeModeParticle == 0: interp time is b;
    // three seeded rand() draws map x/y/z in order, are
    // normalised in place, scaled by values[0] * c and
    // accumulated into pos only (vel/rot/flags untouched).
    MovementInfo_t movement;
    std::memset(static_cast<void*>(&movement), 0xAB, sizeof(movement));
    movement.pos = {10.0f, 20.0f, 30.0f};
    movement.vel = {1.0f, 2.0f, 3.0f};
    movement.hasFloatInfo = 0x5A;

    std::srand(12345);
    const int r0 = std::rand(), r1 = std::rand(), r2 = std::rand();
    info->m_timeModeParticle = 0;
    std::srand(12345);
    // a=8, b=0.5, c=2, d=4, flag=1: time=b=0.5,
    // values[0]=0.5*10+1=6, scale=6*2=12.
    info->GetValue(8.0f, 0.5f, 2.0f, 4.0f, 1, &movement);
    CHECK(interpGetValCalls == 1 && interpGetValTime == 0.5f);
    CHECK(normalizeCalls == 1 && normalizeInPlace);
    CHECK(near(normalizeIn.x, jitterOf(r0)));
    CHECK(near(normalizeIn.y, jitterOf(r1)));
    CHECK(near(normalizeIn.z, jitterOf(r2)));
    CHECK(near(movement.pos.x, 10.0f + jitterOf(r0) * 12.0f));
    CHECK(near(movement.pos.y, 20.0f + jitterOf(r1) * 12.0f));
    CHECK(near(movement.pos.z, 30.0f + jitterOf(r2) * 12.0f));
    CHECK(movement.vel.x == 1.0f && movement.vel.y == 2.0f &&
          movement.vel.z == 3.0f);
    CHECK(movement.hasFloatInfo == 0x5A);

    // m_timeModeParticle != 0: interp time is a / d; flag is
    // ignored. GetVal runs before the rand() draws: making
    // the stub consume one rand() shifts the vector to the
    // 2nd..4th draws.
    std::srand(999);
    const int s0 = std::rand(), s1 = std::rand(), s2 = std::rand(),
              s3 = std::rand();
    (void)s0;
    info->m_timeModeParticle = 1;
    consumeRandInGetVal = true;
    movement.pos = {0.0f, 0.0f, 0.0f};
    std::srand(999);
    // a=1, b=0.5, c=1, d=4: time=0.25, values[0]=3.5, scale=3.5.
    info->GetValue(1.0f, 0.5f, 1.0f, 4.0f, 0, &movement);
    consumeRandInGetVal = false;
    CHECK(interpGetValCalls == 2 && interpGetValTime == 0.25f);
    CHECK(normalizeCalls == 2 && normalizeInPlace);
    CHECK(near(normalizeIn.x, jitterOf(s1)));
    CHECK(near(normalizeIn.y, jitterOf(s2)));
    CHECK(near(normalizeIn.z, jitterOf(s3)));
    CHECK(near(movement.pos.x, jitterOf(s1) * 3.5f));
    CHECK(near(movement.pos.y, jitterOf(s2) * 3.5f));
    CHECK(near(movement.pos.z, jitterOf(s3) * 3.5f));

    // Dtor destroys m_interpInfo, frees no pool memory.
    const int getMemBefore = getMemCalls;
    info->~FxInfoJitter_c();
    CHECK(interpDtorCalls == 1);
    CHECK(getMemCalls == getMemBefore);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoJitter_c;
    CHECK(heap->m_type == 0x2080);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_jitter: OK\n");
    return failures ? 1 : 0;
}
