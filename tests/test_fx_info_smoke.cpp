// Host tests for FxInfoSmoke_c (Fx/FxInfoSmoke.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfoU255_c ctor/dtor/Load/
// GetVal) are stubbed weak at the front, out-of-line; the
// not-yet-reversed base FxInfo_c dtor is stubbed strong. No
// libc/std::/new/delete or vtable/typeinfo stubs, and no
// vptr assertions. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoSmoke.h"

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

static uint8 poolBuffer[256];
static int getMemCalls = 0;
static void* getMemPool = nullptr;
static int32 getMemSize = 0;
static int32 getMemAlign = 0;

__attribute__((weak)) uint8* PoolGetMemStub(void* pool, int32 size,
                                            int32 align)
    asm("_ZN14FxMemoryPool_c6GetMemEii");
__attribute__((weak)) uint8* PoolGetMemStub(void* pool, int32 size,
                                            int32 align) {
    ++getMemCalls;
    getMemPool = pool;
    getMemSize = size;
    getMemAlign = align;
    return poolBuffer;
}

// FxInterpInfoU255_c stubs mimic the reversed bodies' visible
// effects (ctor zeroes m_looped/m_times/m_keys only).
static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static void* interpThis = nullptr;
static int interpLoadCalls = 0;
static unsigned long long interpLoadFile = 0;
static int interpGetValCalls = 0;
static float interpGetValTime = 0.0f;
static float stubValues[8] = {};

__attribute__((weak)) void InterpCtorStub(void* self)
    asm("_ZN18FxInterpInfoU255_cC1Ev");
__attribute__((weak)) void InterpCtorStub(void* self) {
    ++interpCtorCalls;
    interpThis = self;
    uint8* p = static_cast<uint8*>(self);
    p[0x08] = 0; // m_looped
    std::memset(p + 0x10, 0, sizeof(void*)); // m_times
    std::memset(p + 0x18, 0, sizeof(void*)); // m_keys
}

__attribute__((weak)) void InterpDtorStub(void* self)
    asm("_ZN18FxInterpInfoU255_cD1Ev");
__attribute__((weak)) void InterpDtorStub(void* self) {
    ++interpDtorCalls;
    interpThis = self;
}

__attribute__((weak)) void InterpLoadStub(void* self,
                                          unsigned long long file)
    asm("_ZN18FxInterpInfoU255_c4LoadEy");
__attribute__((weak)) void InterpLoadStub(void* self,
                                          unsigned long long file) {
    ++interpLoadCalls;
    interpThis = self;
    interpLoadFile = file;
}

__attribute__((weak)) void InterpGetValStub(void* self, float* values,
                                            float time)
    asm("_ZN18FxInterpInfoU255_c6GetValEPff");
__attribute__((weak)) void InterpGetValStub(void* self, float* values,
                                            float time) {
    ++interpGetValCalls;
    interpThis = self;
    interpGetValTime = time;
    for (int i = 0; i < 8; ++i)
        values[i] = stubValues[i];
}

// ---- strong stub: base FxInfo_c not yet reversed ----
// Pure-virtual dtor definition; also emits the base
// vtable/typeinfo naturally.
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: m_type/m_numAttribs set, m_keys
    // pool-allocated 0x40/align 4 from g_fxMan+0x100,
    // m_timeModeParticle left untouched.
    alignas(16) uint8 raw[sizeof(FxInfoSmoke_c)];
    std::memset(raw, 0xAB, sizeof(raw));
    FxInfoSmoke_c* smoke = new (raw) FxInfoSmoke_c();
    CHECK(interpCtorCalls == 1);
    CHECK(interpThis == &smoke->m_interpInfo);
    CHECK(smoke->m_type == 0x8001);
    CHECK(smoke->m_interpInfo.m_numAttribs == 8);
    CHECK(smoke->m_interpInfo.m_looped == 0);
    CHECK(smoke->m_interpInfo.m_times == nullptr);
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 0x40 && getMemAlign == 4);
    CHECK(reinterpret_cast<uint8*>(smoke->m_interpInfo.m_keys) ==
          poolBuffer);
    CHECK(raw[0x0A] == 0xAB); // m_timeModeParticle uninitialised

    // Load forwards the file; version is ignored.
    smoke->Load(0x1234, 1);
    CHECK(interpLoadCalls == 1);
    CHECK(interpThis == &smoke->m_interpInfo);
    CHECK(interpLoadFile == 0x1234);
    smoke->Load(0x5678, 999);
    CHECK(interpLoadCalls == 2);
    CHECK(interpLoadFile == 0x5678);

    // m_timeModeParticle == 0: interp time is b (a/d ignored).
    // v0 -> smokeType truncating/wrapping (300.9 -> 44),
    // v1..v7 copied raw to smokeRed..smokeTime; rest untouched.
    smoke->m_timeModeParticle = 0;
    const float vals1[8] = {300.9f, 0.1f, 0.2f, 0.3f,
                            0.4f, 1.5f, 2.5f, 3.5f};
    std::memcpy(stubValues, vals1, sizeof(vals1));
    RenderInfo_t info;
    std::memset(static_cast<void*>(&info), 0xCD, sizeof(info));
    smoke->GetValue(10.0f, 0.25f, 99.0f, 2.0f, 1, &info);
    CHECK(interpGetValCalls == 1);
    CHECK(interpThis == &smoke->m_interpInfo);
    CHECK(interpGetValTime == 0.25f);
    CHECK(info.smokeType == 44);
    CHECK(info.smokeRed == 0.1f && info.smokeGreen == 0.2f);
    CHECK(info.smokeBlue == 0.3f && info.smokeAlpha == 0.4f);
    CHECK(info.smokeBright == 1.5f && info.smokeSize == 2.5f);
    CHECK(info.smokeTime == 3.5f);
    const uint8* bytes = reinterpret_cast<const uint8*>(&info);
    bool restUntouched = true;
    for (std::size_t i = 0; i < sizeof(info); ++i) {
        if (i == 0x7B || (i >= 0x88 && i < 0xA4))
            continue;
        if (bytes[i] != 0xCD)
            restUntouched = false;
    }
    CHECK(restUntouched);

    // m_timeModeParticle != 0 (any nonzero): interp time is
    // a / d, b/c/flag ignored. fcvtzs: 128.9 -> -128 (wrap).
    smoke->m_timeModeParticle = 7;
    const float vals2[8] = {128.9f, -1.0f, 0.0f, 255.0f,
                            0.5f, -0.5f, 10.0f, 20.0f};
    std::memcpy(stubValues, vals2, sizeof(vals2));
    RenderInfo_t info2;
    std::memset(static_cast<void*>(&info2), 0xCD, sizeof(info2));
    smoke->GetValue(1.0f, 9.0f, -3.0f, 4.0f, 0, &info2);
    CHECK(interpGetValCalls == 2);
    CHECK(interpGetValTime == 0.25f);
    CHECK(info2.smokeType == -128);
    CHECK(info2.smokeRed == -1.0f && info2.smokeGreen == 0.0f);
    CHECK(info2.smokeBlue == 255.0f && info2.smokeAlpha == 0.5f);
    CHECK(info2.smokeBright == -0.5f && info2.smokeSize == 10.0f);
    CHECK(info2.smokeTime == 20.0f);

    // fcvtzs edge cases for smokeType: negative truncates
    // toward zero then wraps (-1.5 -> -1, -257 -> -1,
    // -256 -> 0); NaN -> 0; huge saturates INT32_MAX -> -1;
    // very negative saturates INT32_MIN -> 0.
    const struct {
        float in;
        int8 want;
    } edges[] = {{-1.5f, -1}, {-257.0f, -1}, {-256.0f, 0},
                 {__builtin_nanf(""), 0},
                 {1.0e30f, -1}, {-1.0e30f, 0}};
    for (const auto& e : edges) {
        stubValues[0] = e.in;
        RenderInfo_t edge;
        std::memset(static_cast<void*>(&edge), 0xCD, sizeof(edge));
        smoke->GetValue(1.0f, 0.0f, 0.0f, 1.0f, 0, &edge);
        CHECK(edge.smokeType == e.want);
    }

    // Dtor destroys m_interpInfo only.
    smoke->~FxInfoSmoke_c();
    CHECK(interpDtorCalls == 1);
    CHECK(interpThis == &smoke->m_interpInfo);

    // Deleting through the base (D0 path) also destroys the
    // interp member exactly once.
    FxInfo_c* base = new FxInfoSmoke_c();
    CHECK(base->m_type == 0x8001);
    const int dtorBefore = interpDtorCalls;
    delete base;
    CHECK(interpDtorCalls == dtorBefore + 1);

    if (failures == 0)
        std::printf("test_fx_info_smoke: OK\n");
    return failures ? 1 : 0;
}
