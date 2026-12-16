// Host tests for FxInfoEmRate_c (Fx/FxInfoEmRate.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfoFloat_c ctor/dtor/Load/
// GetVal x2) are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c and FxInterpInfo_c are
// stubbed strong (their dtors are pure/abstract-side only).
// No libc/std::/new/delete or vtable/typeinfo stubs, no vptr
// asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>

#include "../source/game/Fx/FxInfoEmRate.h"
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
static int integralCalls = 0;
static int32 integralAttrib[8];
static float integralTime[8];
static float integralDelta[8];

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
    values[0] = 2.5f;
}
__attribute__((weak)) float FxInterpInfoFloat_c::GetVal(int32 attrib,
                                                        float time,
                                                        float delta) {
    integralAttrib[integralCalls] = attrib;
    integralTime[integralCalls] = time;
    integralDelta[integralCalls] = delta;
    ++integralCalls;
    return time * 10.0f + delta;
}

// ---- strong stubs: bases not yet reversed ----
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: type/attribs/keys set, pool
    // allocation is 8 bytes at align 4 from g_fxMan+0x100,
    // m_timeModeParticle and m_numKeys left untouched (quirk).
    alignas(16) uint8 raw[sizeof(FxInfoEmRate_c)];
    std::memset(raw, 0xAB, sizeof(raw));
    auto* obj = new (raw) FxInfoEmRate_c();
    CHECK(obj->m_type == 0x1001);
    CHECK(obj->m_interpInfo.m_numAttribs == 1);
    CHECK(obj->m_interpInfo.m_looped == 0);
    CHECK(obj->m_interpInfo.m_times == nullptr);
    CHECK(obj->m_interpInfo.m_keys ==
          reinterpret_cast<float**>(poolBuffer));
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == static_cast<void*>(g_fxManStorage + 0x100));
    CHECK(getMemSize == 8);
    CHECK(getMemAlign == 4);
    CHECK(interpCtorCalls == 1);
    CHECK(obj->m_timeModeParticle == 0xAB);
    CHECK(obj->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));

    // Load forwards the file, ignores the version.
    obj->Load(0x1122334455667788ULL, 7);
    CHECK(interpLoadCalls == 1);
    CHECK(interpLoadThis == static_cast<void*>(&obj->m_interpInfo));
    CHECK(interpLoadFile == 0x1122334455667788ULL);

    // flag != 0: count = value * c; `b` and `d` unused, no
    // integral calls. Only count is written.
    {
        EmissionInfo_t info;
        std::memset(static_cast<void*>(&info), 0xCD, sizeof(info));
        obj->GetValue(2.0f, 99.0f, 4.0f, 7.0f, 1, &info);
        CHECK_NEAR(info.count, 10.0f); // 2.5 * 4
        CHECK(getValCalls == 1);
        CHECK(getValThis == static_cast<void*>(&obj->m_interpInfo));
        CHECK_NEAR(getValTime, 2.0f);
        CHECK(integralCalls == 0);
        uint8 tail[sizeof(info) - 4];
        std::memset(tail, 0xCD, sizeof(tail));
        CHECK(std::memcmp(reinterpret_cast<uint8*>(&info) + 4, tail,
                          sizeof(tail)) == 0);
    }

    // flag == 0, a - c >= 0: single integral GetVal(0, a, c);
    // the plain GetVal(&value, a) still ran first (quirk).
    {
        EmissionInfo_t info{};
        obj->GetValue(5.0f, 99.0f, 2.0f, 7.0f, 0, &info);
        CHECK_NEAR(info.count, 52.0f); // 5*10 + 2
        CHECK(getValCalls == 2);
        CHECK_NEAR(getValTime, 5.0f);
        CHECK(integralCalls == 1);
        CHECK(integralAttrib[0] == 0);
        CHECK_NEAR(integralTime[0], 5.0f);
        CHECK_NEAR(integralDelta[0], 2.0f);
    }

    // flag == 0, a - c < 0: GetVal(0, d, -(a-c)) stored first,
    // then += GetVal(0, a, (a-c)+c), in that order.
    {
        EmissionInfo_t info{};
        integralCalls = 0;
        obj->GetValue(1.0f, 99.0f, 4.0f, 7.0f, 0, &info);
        CHECK_NEAR(info.count, 84.0f); // (7*10+3) + (1*10+1)
        CHECK(integralCalls == 2);
        CHECK(integralAttrib[0] == 0 && integralAttrib[1] == 0);
        CHECK_NEAR(integralTime[0], 7.0f);
        CHECK_NEAR(integralDelta[0], 3.0f);
        CHECK_NEAR(integralTime[1], 1.0f);
        CHECK_NEAR(integralDelta[1], 1.0f); // (1-4)+4
    }

    // NaN a: a - c >= 0 is false, so the two-integral branch
    // runs with NaN deltas (quirk preserved).
    {
        EmissionInfo_t info{};
        integralCalls = 0;
        const float nan = std::numeric_limits<float>::quiet_NaN();
        obj->GetValue(nan, 0.0f, 4.0f, 7.0f, 0, &info);
        CHECK(integralCalls == 2);
        CHECK_NEAR(integralTime[0], 7.0f);
        CHECK(std::isnan(integralDelta[0]));
        CHECK(std::isnan(integralTime[1]));
        CHECK(std::isnan(info.count));
    }

    // Dtor destroys only m_interpInfo; delete (D0 path) too.
    obj->~FxInfoEmRate_c();
    CHECK(interpDtorCalls == 1);
    auto* heap = new FxInfoEmRate_c();
    CHECK(interpCtorCalls == 2);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_em_rate: OK\n");
    return failures == 0 ? 0 : 1;
}
