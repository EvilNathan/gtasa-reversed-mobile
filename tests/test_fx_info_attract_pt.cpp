// Host tests for FxInfoAttractPt_c (Fx/FxInfoAttractPt.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfo32_c ctor/dtor/Load/
// GetVal) are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c / FxInterpInfo_c are stubbed
// strong and inert; RwV3dLength/RwV3dNormalize (external, not
// yet reversed) are stubbed strong with their plain maths.
// No libc/std::/new/delete or vtable/typeinfo stubs, no vptr
// asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoAttractPt.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(got, want) CHECK(std::fabs((got) - (want)) < 1e-6f)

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
// recording calls; GetVal writes the preset attrib values.
static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static int interpLoadCalls = 0;
static unsigned long long interpLoadFile = 0;
static int interpGetValCalls = 0;
static float interpGetValTime = 0.0f;
static float presetValues[4] = {0.0f, 0.0f, 0.0f, 0.0f};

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
    for (int32 i = 0; i < m_numAttribs && i < 4; ++i)
        values[i] = presetValues[i];
}

// ---- strong stubs: bases not yet reversed, inert ----
FxInfo_c::~FxInfo_c() {}
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

// ---- strong stubs: external RwV3d helpers, plain maths ----
static int lengthCalls = 0;
static int normalizeCalls = 0;

float RwV3dLength(const RwV3d* vec) {
    ++lengthCalls;
    return std::sqrt(vec->x * vec->x + vec->y * vec->y +
                     vec->z * vec->z);
}
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    ++normalizeCalls;
    const float len = std::sqrt(in->x * in->x + in->y * in->y +
                                in->z * in->z);
    out->x = in->x / len;
    out->y = in->y / len;
    out->z = in->z / len;
    return out;
}

static MovementInfo_t makeInfo(float px, float py, float pz) {
    MovementInfo_t info;
    std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
    info.pos = {px, py, pz};
    info.vel = {1.0f, 2.0f, 3.0f};
    return info;
}

int main() {
    // Ctor: type/numAttribs set, m_keys pool-allocated
    // (0x20 bytes, align 4, g_fxMan pool); m_timeModeParticle
    // and m_numKeys left uninitialised (0xAB sentinel kept).
    alignas(16) uint8 storage[sizeof(FxInfoAttractPt_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoAttractPt_c* info = new (storage) FxInfoAttractPt_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x2008);
    CHECK(info->m_timeModeParticle == 0xAB);
    CHECK(info->m_interpInfo.m_looped == 0);
    CHECK(info->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));
    CHECK(info->m_interpInfo.m_numAttribs == 4);
    CHECK(info->m_interpInfo.m_times == nullptr);
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 0x20 && getMemAlign == 4);
    CHECK(info->m_interpInfo.m_keys ==
          reinterpret_cast<int16**>(poolBuffer));

    // Load forwards the file and ignores the version.
    info->Load(0x1234, 0);
    CHECK(interpLoadCalls == 1 && interpLoadFile == 0x1234);
    info->Load(0x5678, 99);
    CHECK(interpLoadCalls == 2 && interpLoadFile == 0x5678);

    // GetValue, time mode 0: time = a / d. Point (3,4,0) from
    // pos origin: diff (3,4,0), len 5, normalised (0.6,0.8,0).
    // QUIRK: scale = values[0] * c = 3 * 2 = 6, values[3]=999
    // is never read. vel += (3.6, 4.8, 0); pos/rot/has* kept.
    presetValues[0] = 3.0f;
    presetValues[1] = 4.0f;
    presetValues[2] = 0.0f;
    presetValues[3] = 999.0f;
    info->m_timeModeParticle = 0;
    MovementInfo_t movement = makeInfo(0.0f, 0.0f, 0.0f);
    info->GetValue(1.0f, 7.0f, 2.0f, 4.0f, 1, &movement);
    CHECK(interpGetValCalls == 1 && interpGetValTime == 0.25f);
    CHECK(lengthCalls == 1 && normalizeCalls == 1);
    CHECK_NEAR(movement.vel.x, 1.0f + 3.6f);
    CHECK_NEAR(movement.vel.y, 2.0f + 4.8f);
    CHECK_NEAR(movement.vel.z, 3.0f);
    CHECK(movement.pos.x == 0.0f && movement.pos.y == 0.0f);
    CHECK(movement.hasFloatInfo == 0xAB);
    CHECK(movement.hasUnderwaterInfo == 0xAB);

    // Time mode nonzero: time = b (a / d still computed but
    // discarded); flag makes no difference. Point offset from
    // a nonzero pos: values (1,0,0), pos (1,0,-2) gives diff
    // (0,0,2), len 2, scale = values[0] * c = 1 * 0.5.
    presetValues[0] = 1.0f;
    presetValues[1] = 0.0f;
    presetValues[2] = 0.0f;
    presetValues[3] = -50.0f;
    info->m_timeModeParticle = 1;
    movement = makeInfo(1.0f, 0.0f, -2.0f);
    info->GetValue(9.0f, 7.0f, 0.5f, 3.0f, 0, &movement);
    CHECK(interpGetValTime == 7.0f);
    CHECK_NEAR(movement.vel.x, 1.0f);
    CHECK_NEAR(movement.vel.y, 2.0f);
    CHECK_NEAR(movement.vel.z, 3.0f + 0.5f);

    // len <= 0.1f: normalize still runs (len > 0) but vel is
    // not updated.
    presetValues[0] = 0.0625f;
    presetValues[1] = 0.0f;
    presetValues[2] = 0.0f;
    movement = makeInfo(0.0f, 0.0f, 0.0f);
    const int normalizeBefore = normalizeCalls;
    info->GetValue(0.0f, 0.0f, 100.0f, 1.0f, 0, &movement);
    CHECK(normalizeCalls == normalizeBefore + 1);
    CHECK(movement.vel.x == 1.0f && movement.vel.y == 2.0f &&
          movement.vel.z == 3.0f);

    // len just over 0.1f: vel updated, scale = 0.125 * 8 = 1
    // along +x.
    presetValues[0] = 0.125f;
    movement = makeInfo(0.0f, 0.0f, 0.0f);
    info->GetValue(0.0f, 0.0f, 8.0f, 1.0f, 0, &movement);
    CHECK_NEAR(movement.vel.x, 2.0f);
    CHECK(movement.vel.y == 2.0f && movement.vel.z == 3.0f);

    // len == 0 (point == pos): no normalize, no vel update,
    // even with a large c / values[3].
    presetValues[0] = 5.0f;
    presetValues[1] = 5.0f;
    presetValues[2] = 5.0f;
    presetValues[3] = 5.0f;
    movement = makeInfo(5.0f, 5.0f, 5.0f);
    const int normalizeBeforeZero = normalizeCalls;
    info->GetValue(0.0f, 0.0f, 100.0f, 1.0f, 0, &movement);
    CHECK(normalizeCalls == normalizeBeforeZero);
    CHECK(movement.vel.x == 1.0f && movement.vel.y == 2.0f &&
          movement.vel.z == 3.0f);

    // NaN distance: both branches skipped.
    presetValues[0] = std::nan("");
    movement = makeInfo(0.0f, 0.0f, 0.0f);
    const int normalizeBeforeNan = normalizeCalls;
    info->GetValue(0.0f, 0.0f, 1.0f, 1.0f, 0, &movement);
    CHECK(normalizeCalls == normalizeBeforeNan);
    CHECK(movement.vel.x == 1.0f && movement.vel.y == 2.0f &&
          movement.vel.z == 3.0f);

    // Dtor destroys m_interpInfo, frees no pool memory.
    const int getMemBefore = getMemCalls;
    info->~FxInfoAttractPt_c();
    CHECK(interpDtorCalls == 1);
    CHECK(getMemCalls == getMemBefore);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoAttractPt_c;
    CHECK(heap->m_type == 0x2008);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_attract_pt: OK\n");
    return failures ? 1 : 0;
}
