// Host tests for FxInfoFriction_c (Fx/FxInfoFriction.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfo32_c ctor/dtor/Load/
// GetVal) are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c / FxInterpInfo_c are stubbed
// strong and inert. No libc/std::/new/delete or vtable/
// typeinfo stubs, no vptr asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoFriction.h"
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
// recording calls. GetVal yields a fixed friction factor.
static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static int interpLoadCalls = 0;
static unsigned long long interpLoadFile = 0;
static int interpGetValCalls = 0;
static float interpGetValTime = 0.0f;
static float interpValue = 0.5f;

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
        values[i] = interpValue;
}

// ---- strong stubs: bases not yet reversed, inert ----
FxInfo_c::~FxInfo_c() {}
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

int main() {
    // Ctor: type/numAttribs set, m_keys pool-allocated
    // (0x8 bytes, align 4, g_fxMan pool); m_timeModeParticle
    // and m_numKeys left uninitialised (0xAB sentinel kept).
    alignas(16) uint8 storage[sizeof(FxInfoFriction_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoFriction_c* info = new (storage) FxInfoFriction_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x2004);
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

    // GetValue, m_timeModeParticle == 0: interp time is a / d;
    // vel scaled by powf(value, c * 50); pos/rot/flags and
    // `flag` untouched/ignored.
    MovementInfo_t movement;
    std::memset(static_cast<void*>(&movement), 0xAB,
                sizeof(movement));
    movement.pos = {1.0f, 2.0f, 3.0f};
    movement.vel = {8.0f, -4.0f, 2.0f};
    movement.rot[0] = 7.0f;
    movement.hasFloatInfo = 0x5A;
    info->m_timeModeParticle = 0;
    info->GetValue(1.0f, 99.0f, 0.02f, 4.0f, 1, &movement);
    CHECK(interpGetValCalls == 1 && interpGetValTime == 0.25f);
    // powf(0.5, 0.02 * 50) == powf(0.5, 1) == 0.5
    CHECK(movement.vel.x == 4.0f && movement.vel.y == -2.0f &&
          movement.vel.z == 1.0f);
    CHECK(movement.pos.x == 1.0f && movement.pos.y == 2.0f &&
          movement.pos.z == 3.0f);
    CHECK(movement.rot[0] == 7.0f && movement.hasFloatInfo == 0x5A);

    // m_timeModeParticle != 0: interp time is b instead.
    info->m_timeModeParticle = 1;
    info->GetValue(1.0f, 0.75f, 0.04f, 4.0f, 0, &movement);
    CHECK(interpGetValCalls == 2 && interpGetValTime == 0.75f);
    // powf(0.5, 0.04 * 50) == powf(0.5, 2) == 0.25
    CHECK(movement.vel.x == 1.0f && movement.vel.y == -0.5f &&
          movement.vel.z == 0.25f);

    // Any nonzero m_timeModeParticle byte selects b.
    info->m_timeModeParticle = 0xAB;
    interpValue = 1.0f; // powf(1, anything) == 1: vel unchanged
    info->GetValue(8.0f, 0.5f, 3.0f, 2.0f, 0xFF, &movement);
    CHECK(interpGetValTime == 0.5f);
    CHECK(movement.vel.x == 1.0f && movement.vel.y == -0.5f &&
          movement.vel.z == 0.25f);

    // Dtor destroys m_interpInfo, frees no pool memory.
    const int getMemBefore = getMemCalls;
    info->~FxInfoFriction_c();
    CHECK(interpDtorCalls == 1);
    CHECK(getMemCalls == getMemBefore);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoFriction_c;
    CHECK(heap->m_type == 0x2004);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_friction: OK\n");
    return failures ? 1 : 0;
}
