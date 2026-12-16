// Host tests for FxInfoTrail_c (Fx/FxInfoTrail.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfoU255_c ctor/dtor/Load/
// GetVal) are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c and FxInterpInfo_c are
// stubbed strong and inert (their dtors are pure/abstract-side
// only). No libc/libm/std::/new/delete or vtable/typeinfo
// stubs, no vptr asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoTrail.h"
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
static int interpGetValCalls = 0;
static void* interpGetValThis = nullptr;
static float interpGetValTime = 0.0f;
static float interpValues[2] = {0.0f, 0.0f};

// Bodies mimic the originals (ctor zeroes m_looped/m_times via
// the base and m_keys itself; dtor empty).
__attribute__((weak)) FxInterpInfoU255_c::FxInterpInfoU255_c()
    : m_keys(nullptr) {
    ++interpCtorCalls;
}
__attribute__((weak)) FxInterpInfoU255_c::~FxInterpInfoU255_c() {
    ++interpDtorCalls;
}
__attribute__((weak)) void FxInterpInfoU255_c::Load(
    unsigned long long file) {
    ++interpLoadCalls;
    interpLoadThis = this;
    interpLoadFile = file;
}
__attribute__((weak)) void FxInterpInfoU255_c::GetVal(float* values,
                                                      float time) {
    ++interpGetValCalls;
    interpGetValThis = this;
    interpGetValTime = time;
    values[0] = interpValues[0];
    values[1] = interpValues[1];
}

// ---- strong inert stubs: bases not yet reversed ----
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: type/attribs/keys set, pool
    // allocation is 0x10 bytes at align 4 from g_fxMan+0x100,
    // m_timeModeParticle and m_numKeys left untouched (quirk).
    {
        alignas(16) uint8 raw[sizeof(FxInfoTrail_c)];
        std::memset(raw, 0xAB, sizeof(raw));
        auto* obj = new (raw) FxInfoTrail_c();
        CHECK(obj->m_type == 0x4010);
        CHECK(obj->m_interpInfo.m_numAttribs == 2);
        CHECK(obj->m_interpInfo.m_looped == 0);
        CHECK(obj->m_interpInfo.m_times == nullptr);
        CHECK(obj->m_interpInfo.m_keys ==
              reinterpret_cast<uint16**>(poolBuffer));
        CHECK(getMemCalls == 1);
        CHECK(getMemPool ==
              static_cast<void*>(g_fxManStorage + 0x100));
        CHECK(getMemSize == 0x10);
        CHECK(getMemAlign == 4);
        CHECK(interpCtorCalls == 1);
        CHECK(obj->m_timeModeParticle == 0xAB);
        CHECK(obj->m_interpInfo.m_numKeys ==
              static_cast<int8>(0xAB));
        obj->~FxInfoTrail_c();
        CHECK(interpDtorCalls == 1);
    }

    // Load forwards the file to the interp info, ignores the
    // version argument; also via the FxInfo_c vtable slot.
    {
        FxInfoTrail_c obj;
        obj.Load(0x12345678ULL, 999);
        CHECK(interpLoadCalls == 1);
        CHECK(interpLoadThis ==
              static_cast<void*>(&obj.m_interpInfo));
        CHECK(interpLoadFile == 0x12345678ULL);
        FxInfo_c* base = &obj;
        base->Load(7ULL, -1);
        CHECK(interpLoadCalls == 2);
        CHECK(interpLoadFile == 7ULL);
    }

    // GetValue, m_timeModeParticle == 0: interp time is a / d
    // (b, c and flag ignored). values[1] <= 0.1f keeps
    // trailId = 1; trailTime = values[0]; no other
    // RenderInfo_t field is touched.
    {
        FxInfoTrail_c obj;
        obj.m_timeModeParticle = 0;
        interpValues[0] = 2.5f;
        interpValues[1] = 0.05f;
        RenderInfo_t info;
        std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
        obj.GetValue(1.0f, 99.0f, 123.0f, 4.0f, 1, &info);
        CHECK(interpGetValCalls == 1);
        CHECK(interpGetValThis ==
              static_cast<void*>(&obj.m_interpInfo));
        CHECK(interpGetValTime == 0.25f);
        CHECK(info.trailId == 1);
        CHECK(info.trailTime == 2.5f);
        uint32 colourBits = 0;
        std::memcpy(&colourBits, &info.colour, sizeof(colourBits));
        CHECK(colourBits == 0xABABABABu);
        CHECK(info.hasAnimTextures == 0xAB);
        uint32 smokeBits = 0;
        std::memcpy(&smokeBits, &info.smokeTime, sizeof(smokeBits));
        CHECK(smokeBits == 0xABABABABu);
    }

    // GetValue, m_timeModeParticle != 0: interp time is b
    // (a / d still evaluated but discarded). Threshold:
    // values[1] == 0.1f keeps trailId = 1, > 0.1f sets 2,
    // NaN keeps 1. Dispatched through the base vtable slot.
    {
        FxInfoTrail_c obj;
        obj.m_timeModeParticle = 1;
        FxInfo_c* base = &obj;
        RenderInfo_t info;
        interpValues[0] = -1.5f;
        interpValues[1] = 0.1f;
        std::memset(static_cast<void*>(&info), 0, sizeof(info));
        base->GetValue(8.0f, 0.75f, -3.0f, 2.0f, 0, &info);
        CHECK(interpGetValCalls == 2);
        CHECK(interpGetValTime == 0.75f);
        CHECK(info.trailId == 1);
        CHECK(info.trailTime == -1.5f);

        interpValues[1] = 0.100001f;
        obj.GetValue(8.0f, 0.75f, -3.0f, 2.0f, 0, &info);
        CHECK(info.trailId == 2);
        CHECK(info.trailTime == -1.5f);

        interpValues[1] = std::nan("");
        obj.GetValue(8.0f, 0.75f, -3.0f, 2.0f, 0, &info);
        CHECK(info.trailId == 1);

        // Any nonzero time-mode byte selects b, not just 1.
        obj.m_timeModeParticle = 0xAB;
        interpValues[1] = 1.0f;
        obj.GetValue(8.0f, 0.5f, 0.0f, 2.0f, 1, &info);
        CHECK(interpGetValTime == 0.5f);
        CHECK(info.trailId == 2);
    }

    // Deleting dtor (D0) smoke tests, direct and via base:
    // the interp dtor runs exactly once each.
    {
        const int before = interpDtorCalls;
        delete new FxInfoTrail_c();
        CHECK(interpDtorCalls == before + 1);
        FxInfo_c* base = new FxInfoTrail_c();
        delete base;
        CHECK(interpDtorCalls == before + 2);
    }

    if (failures == 0)
        std::printf("test_fx_info_trail: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
