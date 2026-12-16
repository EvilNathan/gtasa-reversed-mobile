// Host tests for FxInfoEmWeather_c (Fx/FxInfoEmWeather.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfoFloat_c ctor/dtor/Load/
// GetVal) are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c and FxInterpInfo_c are
// stubbed strong (their dtors are pure/abstract-side only).
// No libc/std::/new/delete or vtable/typeinfo stubs, no vptr
// asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoEmWeather.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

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
    ++getMemCalls;
    getMemPool = this;
    getMemSize = size;
    getMemAlign = align;
    if (align > 1)
        poolUsed = (poolUsed + align - 1) / align * align;
    uint8* p = poolBuffer + poolUsed;
    poolUsed += size;
    return p;
}

static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static int interpLoadCalls = 0;
static void* interpLoadThis = nullptr;
static unsigned long long interpLoadFile = 0;
static int getValCalls = 0;
static void* getValThis = nullptr;
static float getValTime = 0.0f;

// Bodies mimic the originals (ctor zeroes m_looped/m_times via
// the base and m_keys itself; dtor empty).
__attribute__((weak)) FxInterpInfoFloat_c::FxInterpInfoFloat_c()
    : m_keys(nullptr) {
    ++interpCtorCalls;
}
__attribute__((weak)) FxInterpInfoFloat_c::~FxInterpInfoFloat_c() {
    ++interpDtorCalls;
}
__attribute__((weak)) void FxInterpInfoFloat_c::Load(
    unsigned long long file) {
    ++interpLoadCalls;
    interpLoadThis = this;
    interpLoadFile = file;
}
__attribute__((weak)) void FxInterpInfoFloat_c::GetVal(float* values,
                                                       float time) {
    ++getValCalls;
    getValThis = this;
    getValTime = time;
    values[0] = 1.5f;
    values[1] = -2.5f;
    values[2] = 3.25f;
    values[3] = 42.0f;
}

// ---- strong stubs: bases not yet reversed ----
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: type/attribs/keys set, pool
    // allocation is 0x20 bytes at align 4 from g_fxMan+0x100,
    // m_timeModeParticle and m_numKeys left untouched (quirk).
    alignas(16) uint8 raw[sizeof(FxInfoEmWeather_c)];
    std::memset(raw, 0xAB, sizeof(raw));
    auto* obj = new (raw) FxInfoEmWeather_c();
    CHECK(obj->m_type == 0x1100);
    CHECK(obj->m_interpInfo.m_numAttribs == 4);
    CHECK(obj->m_interpInfo.m_looped == 0);
    CHECK(obj->m_interpInfo.m_times == nullptr);
    CHECK(obj->m_interpInfo.m_keys ==
          reinterpret_cast<float**>(poolBuffer));
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == static_cast<void*>(g_fxManStorage + 0x100));
    CHECK(getMemSize == 0x20);
    CHECK(getMemAlign == 4);
    CHECK(interpCtorCalls == 1);
    CHECK(obj->m_timeModeParticle == 0xAB);
    CHECK(obj->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));

    // Load forwards the file, ignores the version.
    obj->Load(0x1122334455667788ULL, 7);
    CHECK(interpLoadCalls == 1);
    CHECK(interpLoadThis == static_cast<void*>(&obj->m_interpInfo));
    CHECK(interpLoadFile == 0x1122334455667788ULL);

    // GetValue: only `a` reaches GetVal; all 4 values land in
    // weather, nothing else in `out` is written, and b/c/d/flag
    // make no difference.
    const uint8 flags[] = {0, 1, 0xFF};
    for (uint8 flag : flags) {
        EmissionInfo_t info;
        std::memset(static_cast<void*>(&info), 0xCD, sizeof(info));
        const int before = getValCalls;
        obj->GetValue(2.0f, 99.0f, -7.0f, 123.0f, flag, &info);
        CHECK(getValCalls == before + 1);
        CHECK(getValThis == static_cast<void*>(&obj->m_interpInfo));
        CHECK_NEAR(getValTime, 2.0f);
        CHECK_NEAR(info.weather[0], 1.5f);
        CHECK_NEAR(info.weather[1], -2.5f);
        CHECK_NEAR(info.weather[2], 3.25f);
        CHECK_NEAR(info.weather[3], 42.0f);
        uint8 head[0x58];
        std::memset(head, 0xCD, sizeof(head));
        CHECK(std::memcmp(&info, head, sizeof(head)) == 0);
    }

    // Dtor destroys only m_interpInfo; delete (D0 path) too.
    obj->~FxInfoEmWeather_c();
    CHECK(interpDtorCalls == 1);
    auto* heap = new FxInfoEmWeather_c();
    CHECK(interpCtorCalls == 2);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_em_weather: OK\n");
    return failures == 0 ? 0 : 1;
}
