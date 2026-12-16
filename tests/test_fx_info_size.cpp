// Host tests for FxInfoSize_c (Fx/FxInfoSize.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfo32_c ctor/dtor/Load/
// GetVal) are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c and FxInterpInfo_c are
// stubbed strong (their dtors are pure/abstract-side only).
// No libc/std::/new/delete or vtable/typeinfo stubs, no vptr
// asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoSize.h"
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

// Bodies mimic the originals (ctor zeroes m_looped/m_times via
// the base and m_keys itself; dtor empty; GetVal writes one
// value per attrib, values[i] = i + 1).
__attribute__((weak)) FxInterpInfo32_c::FxInterpInfo32_c()
    : m_keys(nullptr) {
    ++interpCtorCalls;
}
__attribute__((weak)) FxInterpInfo32_c::~FxInterpInfo32_c() {
    ++interpDtorCalls;
}
__attribute__((weak)) void FxInterpInfo32_c::Load(
    unsigned long long file) {
    ++interpLoadCalls;
    interpLoadThis = this;
    interpLoadFile = file;
}
__attribute__((weak)) void FxInterpInfo32_c::GetVal(float* values,
                                                    float time) {
    ++interpGetValCalls;
    interpGetValThis = this;
    interpGetValTime = time;
    for (int i = 0; i < m_numAttribs; ++i)
        values[i] = static_cast<float>(i + 1); // 1..attribs
}

// ---- strong stubs: bases not yet reversed ----
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: type/attribs/keys set, pool
    // allocation is 0x20 bytes at align 4 from g_fxMan+0x100,
    // m_timeModeParticle and m_numKeys left untouched (quirk).
    {
        alignas(16) uint8 raw[sizeof(FxInfoSize_c)];
        std::memset(raw, 0xAB, sizeof(raw));
        auto* obj = new (raw) FxInfoSize_c();
        CHECK(obj->m_type == 0x4002);
        CHECK(obj->m_interpInfo.m_numAttribs == 4);
        CHECK(obj->m_interpInfo.m_looped == 0);
        CHECK(obj->m_interpInfo.m_times == nullptr);
        CHECK(obj->m_interpInfo.m_keys ==
              reinterpret_cast<int16**>(poolBuffer));
        CHECK(getMemCalls == 1);
        CHECK(getMemPool ==
              static_cast<void*>(g_fxManStorage + 0x100));
        CHECK(getMemSize == 0x20);
        CHECK(getMemAlign == 4);
        CHECK(interpCtorCalls == 1);
        CHECK(obj->m_timeModeParticle == 0xAB);
        CHECK(obj->m_interpInfo.m_numKeys ==
              static_cast<int8>(0xAB));
        obj->~FxInfoSize_c();
        CHECK(interpDtorCalls == 1);
    }

    // Load: version <= 104 (signed) downgrades attribs to 2,
    // version > 104 leaves them; file always forwarded.
    {
        FxInfoSize_c obj;
        obj.Load(0x12345678ULL, 105);
        CHECK(obj.m_interpInfo.m_numAttribs == 4);
        CHECK(interpLoadCalls == 1);
        CHECK(interpLoadThis ==
              static_cast<void*>(&obj.m_interpInfo));
        CHECK(interpLoadFile == 0x12345678ULL);
        obj.Load(7ULL, 104);
        CHECK(obj.m_interpInfo.m_numAttribs == 2);
        CHECK(interpLoadCalls == 2);
        CHECK(interpLoadFile == 7ULL);
        // A later new-version Load does not restore attribs.
        obj.Load(8ULL, 1000);
        CHECK(obj.m_interpInfo.m_numAttribs == 2);
        FxInfoSize_c obj2;
        obj2.Load(9ULL, -1);
        CHECK(obj2.m_interpInfo.m_numAttribs == 2);
    }

    // GetValue, m_timeModeParticle == 0: interp time is a / d;
    // b, c and the flag are ignored. 4 attribs: size and
    // sizeBias both filled, nothing else touched.
    {
        FxInfoSize_c obj;
        obj.m_timeModeParticle = 0;
        RenderInfo_t info;
        std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
        obj.GetValue(3.0f, 100.0f, 200.0f, 2.0f, 1, &info);
        CHECK(interpGetValCalls == 1);
        CHECK(interpGetValThis ==
              static_cast<void*>(&obj.m_interpInfo));
        CHECK(interpGetValTime == 1.5f);
        CHECK(info.size.x == 1.0f);
        CHECK(info.size.y == 2.0f);
        CHECK(info.sizeBias.x == 3.0f);
        CHECK(info.sizeBias.y == 4.0f);
        uint32 colourBits = 0;
        std::memcpy(&colourBits, &info.colour, sizeof(colourBits));
        CHECK(colourBits == 0xABABABABu);
        CHECK(info.colId == static_cast<int32>(0xABABABABu));
    }

    // GetValue, m_timeModeParticle != 0: interp time is b,
    // even when a / d would be inf. With 2 attribs (old Load)
    // sizeBias is zeroed, not left as the caller had it.
    {
        FxInfoSize_c obj;
        obj.m_timeModeParticle = 1;
        obj.m_interpInfo.m_numAttribs = 2;
        RenderInfo_t info;
        std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
        obj.GetValue(1.0f, 0.25f, -5.0f, 0.0f, 0, &info);
        CHECK(interpGetValTime == 0.25f);
        CHECK(info.size.x == 1.0f);
        CHECK(info.size.y == 2.0f);
        CHECK(info.sizeBias.x == 0.0f);
        CHECK(info.sizeBias.y == 0.0f);
    }

    // Quirk: any attrib count other than exactly 4 zeroes
    // sizeBias, even 3 (values[2] computed but dropped) and 5.
    {
        FxInfoSize_c obj;
        obj.m_timeModeParticle = 0;
        RenderInfo_t info;
        obj.m_interpInfo.m_numAttribs = 3;
        std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
        obj.GetValue(2.0f, 9.0f, 9.0f, 1.0f, 0, &info);
        CHECK(info.size.x == 1.0f);
        CHECK(info.size.y == 2.0f);
        CHECK(info.sizeBias.x == 0.0f);
        CHECK(info.sizeBias.y == 0.0f);
        obj.m_interpInfo.m_numAttribs = 5;
        std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
        obj.GetValue(2.0f, 9.0f, 9.0f, 1.0f, 0, &info);
        CHECK(info.sizeBias.x == 0.0f);
        CHECK(info.sizeBias.y == 0.0f);
    }

    // Deleting dtor (D0) smoke test: interp dtor runs.
    {
        const int before = interpDtorCalls;
        delete new FxInfoSize_c();
        CHECK(interpDtorCalls == before + 1);
    }

    if (failures == 0)
        std::printf("test_fx_info_size: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
