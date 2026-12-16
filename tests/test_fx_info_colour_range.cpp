// Host tests for FxInfoColourRange_c (Fx/FxInfoColourRange.cpp).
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

#include "../source/game/Fx/FxInfoColourRange.h"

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
static float stubValues[7] = {};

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
    for (int i = 0; i < 7; ++i)
        values[i] = stubValues[i];
}

// ---- strong stub: base FxInfo_c not yet reversed ----
// Pure-virtual dtor definition; also emits the base
// vtable/typeinfo naturally.
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: m_type/m_numAttribs set, m_keys
    // pool-allocated 0x38/align 4 from g_fxMan+0x100,
    // m_timeModeParticle left untouched.
    alignas(16) uint8 raw[sizeof(FxInfoColourRange_c)];
    std::memset(raw, 0xAB, sizeof(raw));
    FxInfoColourRange_c* range = new (raw) FxInfoColourRange_c();
    CHECK(interpCtorCalls == 1);
    CHECK(interpThis == &range->m_interpInfo);
    CHECK(range->m_type == 0x4100);
    CHECK(range->m_interpInfo.m_numAttribs == 7);
    CHECK(range->m_interpInfo.m_looped == 0);
    CHECK(range->m_interpInfo.m_times == nullptr);
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 0x38 && getMemAlign == 4);
    CHECK(reinterpret_cast<uint8*>(range->m_interpInfo.m_keys) ==
          poolBuffer);
    CHECK(raw[0x0A] == 0xAB); // m_timeModeParticle uninitialised

    // Load forwards the file; version is ignored.
    range->Load(0x1234, 1);
    CHECK(interpLoadCalls == 1);
    CHECK(interpThis == &range->m_interpInfo);
    CHECK(interpLoadFile == 0x1234);
    range->Load(0x5678, 999);
    CHECK(interpLoadCalls == 2);
    CHECK(interpLoadFile == 0x5678);

    // m_timeModeParticle == 0: interp time is b (a/d ignored).
    // Values interleave colour {v0,v2,v4,v6} / colour2
    // {v1,v3,v5}; colour2.a untouched; colId = 1; conversion
    // truncates and wraps modulo 256 (300.9 -> 44, 256 -> 0).
    range->m_timeModeParticle = 0;
    const float vals1[7] = {10.9f, 20.1f, 30.0f, 40.99f,
                            255.9f, 300.9f, 256.0f};
    std::memcpy(stubValues, vals1, sizeof(vals1));
    RenderInfo_t info;
    std::memset(static_cast<void*>(&info), 0xCD, sizeof(info));
    range->GetValue(10.0f, 0.25f, 99.0f, 2.0f, 1, &info);
    CHECK(interpGetValCalls == 1);
    CHECK(interpThis == &range->m_interpInfo);
    CHECK(interpGetValTime == 0.25f);
    CHECK(info.colour.r == 10 && info.colour.g == 30);
    CHECK(info.colour.b == 255 && info.colour.a == 0);
    CHECK(info.colour2.r == 20 && info.colour2.g == 40);
    CHECK(info.colour2.b == 44);
    CHECK(info.colour2.a == 0xCD); // never written (quirk)
    CHECK(info.colId == 1);
    const uint8* bytes = reinterpret_cast<const uint8*>(&info);
    bool restUntouched = true;
    for (std::size_t i = 0x0C; i < sizeof(info); ++i) {
        if (bytes[i] != 0xCD)
            restUntouched = false;
    }
    CHECK(restUntouched);

    // m_timeModeParticle != 0 (any nonzero): interp time is
    // a / d, b/c/flag ignored. fcvtzu saturation: negative and
    // NaN -> 0, huge -> 0xFF.
    range->m_timeModeParticle = 7;
    const float vals2[7] = {-1.0f, 1.0e30f, __builtin_nanf(""),
                            12.5f, 0.5f, -0.5f, 511.9f};
    std::memcpy(stubValues, vals2, sizeof(vals2));
    RenderInfo_t info2;
    std::memset(static_cast<void*>(&info2), 0xCD, sizeof(info2));
    range->GetValue(1.0f, 9.0f, -3.0f, 4.0f, 0, &info2);
    CHECK(interpGetValCalls == 2);
    CHECK(interpGetValTime == 0.25f);
    CHECK(info2.colour.r == 0 && info2.colour.g == 0);
    CHECK(info2.colour.b == 0 && info2.colour.a == 255);
    CHECK(info2.colour2.r == 0xFF && info2.colour2.g == 12);
    CHECK(info2.colour2.b == 0);
    CHECK(info2.colour2.a == 0xCD);
    CHECK(info2.colId == 1);

    // Dtor destroys m_interpInfo only.
    range->~FxInfoColourRange_c();
    CHECK(interpDtorCalls == 1);
    CHECK(interpThis == &range->m_interpInfo);

    // Deleting through the base (D0 path) also destroys the
    // interp member exactly once.
    FxInfo_c* base = new FxInfoColourRange_c();
    CHECK(base->m_type == 0x4100);
    const int dtorBefore = interpDtorCalls;
    delete base;
    CHECK(interpDtorCalls == dtorBefore + 1);

    if (failures == 0)
        std::printf("test_fx_info_colour_range: OK\n");
    return failures ? 1 : 0;
}
