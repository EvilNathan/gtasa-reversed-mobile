// Host tests for FxInfoForce_c (Fx/FxInfoForce.cpp).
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

#include "../source/game/Fx/FxInfoForce.h"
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
    // (0x18 bytes, align 4, g_fxMan pool); m_timeModeParticle
    // and m_numKeys left uninitialised (0xAB sentinel kept).
    alignas(16) uint8 storage[sizeof(FxInfoForce_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoForce_c* info = new (storage) FxInfoForce_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x2002);
    CHECK(info->m_timeModeParticle == 0xAB);
    CHECK(info->m_interpInfo.m_looped == 0);
    CHECK(info->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));
    CHECK(info->m_interpInfo.m_numAttribs == 3);
    CHECK(info->m_interpInfo.m_times == nullptr);
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 0x18 && getMemAlign == 4);
    CHECK(info->m_interpInfo.m_keys ==
          reinterpret_cast<int16**>(poolBuffer));

    // Load forwards the file and ignores the version.
    info->Load(0x1234, 0);
    CHECK(interpLoadCalls == 1 && interpLoadFile == 0x1234);
    info->Load(0x5678, 99);
    CHECK(interpLoadCalls == 2 && interpLoadFile == 0x5678);

    // GetValue, m_timeModeParticle == 0: interp time is b
    // (a/d ignored), vel accumulates values * c; flag and the
    // rest of MovementInfo_t are untouched.
    MovementInfo_t movement;
    std::memset(static_cast<void*>(&movement), 0xAB,
                sizeof(movement));
    movement.pos.x = 11.0f;
    movement.vel.x = 1.0f;
    movement.vel.y = 2.0f;
    movement.vel.z = 3.0f;
    movement.rot[0] = 5.0f;
    movement.hasFloatInfo = 7;
    info->m_timeModeParticle = 0;
    info->GetValue(100.0f, 0.5f, 2.0f, 4.0f, 1, &movement);
    CHECK(interpGetValCalls == 1 && interpGetValTime == 0.5f);
    // values = {6, 7, 8}; vel += values * 2
    CHECK(movement.vel.x == 13.0f && movement.vel.y == 16.0f &&
          movement.vel.z == 19.0f);
    CHECK(movement.pos.x == 11.0f && movement.rot[0] == 5.0f &&
          movement.hasFloatInfo == 7);

    // GetValue, m_timeModeParticle != 0: interp time is a / d
    // (b ignored); accumulation continues from current vel.
    info->m_timeModeParticle = 1;
    info->GetValue(3.0f, 100.0f, 0.5f, 2.0f, 0, &movement);
    CHECK(interpGetValCalls == 2 && interpGetValTime == 1.5f);
    // values = {16, 17, 18}; vel += values * 0.5
    CHECK(movement.vel.x == 21.0f && movement.vel.y == 24.5f &&
          movement.vel.z == 28.0f);

    // Any nonzero m_timeModeParticle takes the a / d branch.
    info->m_timeModeParticle = 0xAB;
    info->GetValue(1.0f, 9.0f, 0.0f, 4.0f, 0, &movement);
    CHECK(interpGetValTime == 0.25f);
    CHECK(movement.vel.x == 21.0f && movement.vel.y == 24.5f &&
          movement.vel.z == 28.0f);

    // Dtor destroys m_interpInfo, frees no pool memory.
    const int getMemBefore = getMemCalls;
    info->~FxInfoForce_c();
    CHECK(interpDtorCalls == 1);
    CHECK(getMemCalls == getMemBefore);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoForce_c;
    CHECK(heap->m_type == 0x2002);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_force: OK\n");
    return failures ? 1 : 0;
}
