// Host tests for FxInfoColourBright_c
// (Fx/FxInfoColourBright.cpp). Symbols already reversed
// elsewhere (g_fxMan, FxMemoryPool_c::GetMem,
// FxInterpInfoU255_c ctor/dtor/Load/GetVal) are stubbed weak
// at the front, out-of-line; the not-yet-reversed base
// FxInfo_c dtor is stubbed strong. No libc/std::/new/delete
// or vtable/typeinfo stubs, and no vptr assertions.
// Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoColourBright.h"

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
static float interpValues[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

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
    for (int i = 0; i < 5; ++i)
        values[i] = interpValues[i];
}

// ---- strong stub: base FxInfo_c not yet reversed ----
// Pure-virtual dtor definition; also emits the base
// vtable/typeinfo naturally.
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: m_type/m_numAttribs set, m_keys
    // pool-allocated 0x28/align 4 from g_fxMan+0x100,
    // m_timeModeParticle left untouched.
    alignas(16) uint8 raw[sizeof(FxInfoColourBright_c)];
    std::memset(raw, 0xAB, sizeof(raw));
    FxInfoColourBright_c* bright =
        new (raw) FxInfoColourBright_c();
    CHECK(interpCtorCalls == 1);
    CHECK(interpThis == &bright->m_interpInfo);
    CHECK(bright->m_type == 0x4400);
    CHECK(bright->m_interpInfo.m_numAttribs == 5);
    CHECK(bright->m_interpInfo.m_looped == 0);
    CHECK(bright->m_interpInfo.m_times == nullptr);
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 0x28 && getMemAlign == 4);
    CHECK(reinterpret_cast<uint8*>(bright->m_interpInfo.m_keys) ==
          poolBuffer);
    CHECK(raw[0x0A] == 0xAB); // m_timeModeParticle uninitialised

    // Load forwards the file; version is ignored.
    bright->Load(0x1234, 1);
    CHECK(interpLoadCalls == 1);
    CHECK(interpThis == &bright->m_interpInfo);
    CHECK(interpLoadFile == 0x1234);
    bright->Load(0x5678, 999);
    CHECK(interpLoadCalls == 2);
    CHECK(interpLoadFile == 0x5678);

    // m_timeModeParticle == 0: interp time is a / d (fcsel eq
    // selects the ratio), whatever b/c/flag say. Channels
    // truncate toward zero UNSIGNED and wrap modulo 256;
    // values[4] lands in colour2.a, colId becomes 2, and
    // colour2.r/g/b plus everything else stay untouched.
    bright->m_timeModeParticle = 0;
    interpValues[0] = 10.9f;
    interpValues[1] = 255.9f;
    interpValues[2] = 300.9f; // 300 -> 44
    interpValues[3] = -1.9f;  // fcvtzu: negative -> 0
    interpValues[4] = 258.9f; // 258 -> 2
    RenderInfo_t info;
    std::memset(static_cast<void*>(&info), 0xCD, sizeof(info));
    bright->GetValue(3.0f, 0.25f, 8.0f, 4.0f, 1, &info);
    CHECK(interpGetValCalls == 1);
    CHECK(interpThis == &bright->m_interpInfo);
    CHECK(interpGetValTime == 0.75f);
    CHECK(info.colour.r == 10);
    CHECK(info.colour.g == 255);
    CHECK(info.colour.b == 44);
    CHECK(info.colour.a == 0);
    CHECK(info.colour2.a == 2);
    CHECK(info.colId == 2);
    const uint8* bytes = reinterpret_cast<const uint8*>(&info);
    bool restUntouched = true;
    for (std::size_t i = 4; i < sizeof(info); ++i) {
        if (i == 7 || (i >= 8 && i < 12))
            continue; // colour2.a and colId are written
        if (bytes[i] != 0xCD)
            restUntouched = false;
    }
    CHECK(restUntouched);

    // m_timeModeParticle != 0: interp time is b; a/c/d/flag
    // are ignored. NaN -> 0 and +inf saturates (fcvtzu),
    // whose low byte is 0xFF; -inf -> 0.
    bright->m_timeModeParticle = 1;
    interpValues[0] = std::nanf("");
    interpValues[1] = INFINITY;
    interpValues[2] = -INFINITY;
    interpValues[3] = 128.0f;
    interpValues[4] = -5.0f;
    bright->GetValue(9.0f, 0.25f, -5.0f, 7.0f, 0, &info);
    CHECK(interpGetValCalls == 2);
    CHECK(interpGetValTime == 0.25f);
    CHECK(info.colour.r == 0);
    CHECK(info.colour.g == 255);
    CHECK(info.colour.b == 0);
    CHECK(info.colour.a == 128);
    CHECK(info.colour2.a == 0);
    CHECK(info.colId == 2);

    // Any nonzero m_timeModeParticle takes the b branch.
    bright->m_timeModeParticle = 0xAB;
    bright->GetValue(1.0f, 0.5f, 0.0f, 2.0f, 1, &info);
    CHECK(interpGetValTime == 0.5f);

    // Dtor destroys m_interpInfo only.
    bright->~FxInfoColourBright_c();
    CHECK(interpDtorCalls == 1);
    CHECK(interpThis == &bright->m_interpInfo);

    // Deleting through the base (D0 path) also destroys the
    // interp member exactly once.
    FxInfo_c* base = new FxInfoColourBright_c();
    CHECK(base->m_type == 0x4400);
    const int dtorBefore = interpDtorCalls;
    delete base;
    CHECK(interpDtorCalls == dtorBefore + 1);

    if (failures == 0)
        std::printf("test_fx_info_colour_bright: OK\n");
    return failures ? 1 : 0;
}
