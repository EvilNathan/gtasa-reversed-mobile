// Host tests for FxInfoEmSpeed_c (Fx/FxInfoEmSpeed.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfo32_c ctor/dtor/Load/
// GetVal) are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c / FxInterpInfo_c are stubbed
// strong and inert. No libc/std::/new/delete or vtable/
// typeinfo stubs, no vptr asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoEmSpeed.h"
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
    // (0x10 bytes, align 4, g_fxMan pool); m_timeModeParticle
    // and m_numKeys left uninitialised (0xAB sentinel kept).
    alignas(16) uint8 storage[sizeof(FxInfoEmSpeed_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoEmSpeed_c* info = new (storage) FxInfoEmSpeed_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x1008);
    CHECK(info->m_timeModeParticle == 0xAB);
    CHECK(info->m_interpInfo.m_looped == 0);
    CHECK(info->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));
    CHECK(info->m_interpInfo.m_numAttribs == 2);
    CHECK(info->m_interpInfo.m_times == nullptr);
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 0x10 && getMemAlign == 4);
    CHECK(info->m_interpInfo.m_keys ==
          reinterpret_cast<int16**>(poolBuffer));

    // Load forwards the file and ignores the version.
    info->Load(0x1234, 0);
    CHECK(interpLoadCalls == 1 && interpLoadFile == 0x1234);
    info->Load(0x5678, 99);
    CHECK(interpLoadCalls == 2 && interpLoadFile == 0x5678);

    // GetValue evaluates at `a` only and writes speed.x/y;
    // b/c/d/flag and the rest of EmissionInfo_t are untouched.
    EmissionInfo_t emission;
    std::memset(static_cast<void*>(&emission), 0xAB, sizeof(emission));
    emission.count = 7.0f;
    emission.angle.x = 3.0f;
    emission.life.x = 4.0f;
    info->GetValue(0.5f, 100.0f, -2.0f, 9.0f, 1, &emission);
    CHECK(interpGetValCalls == 1 && interpGetValTime == 0.5f);
    CHECK(emission.speed.x == 6.0f && emission.speed.y == 7.0f);
    CHECK(emission.count == 7.0f && emission.angle.x == 3.0f &&
          emission.life.x == 4.0f);
    info->GetValue(0.5f, -1.0f, 0.0f, 0.0f, 0, &emission);
    CHECK(emission.speed.x == 6.0f && emission.speed.y == 7.0f);

    // Dtor destroys m_interpInfo, frees no pool memory.
    const int getMemBefore = getMemCalls;
    info->~FxInfoEmSpeed_c();
    CHECK(interpDtorCalls == 1);
    CHECK(getMemCalls == getMemBefore);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoEmSpeed_c;
    CHECK(heap->m_type == 0x1008);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_em_speed: OK\n");
    return failures ? 1 : 0;
}
