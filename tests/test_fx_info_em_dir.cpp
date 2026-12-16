// Host tests for FxInfoEmDir_c (Fx/FxInfoEmDir.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfo32_c ctor/dtor/Load/
// GetVal) are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c and FxInterpInfo_c are
// stubbed strong and inert (their dtors are pure/abstract-side
// only). No libc/libm/std::/new/delete or vtable/typeinfo
// stubs, no vptr asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoEmDir.h"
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
// the base and m_keys itself; dtor empty).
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
    values[0] = 1.5f;
    values[1] = -2.5f;
    values[2] = 3.5f;
}

// ---- strong inert stubs: bases not yet reversed ----
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}
FxInfo_c::~FxInfo_c() {}

int main() {
    // Ctor on poisoned memory: type/attribs/keys set, pool
    // allocation is 0x18 bytes at align 4 from g_fxMan+0x100,
    // m_timeModeParticle and m_numKeys left untouched (quirk).
    {
        alignas(16) uint8 raw[sizeof(FxInfoEmDir_c)];
        std::memset(raw, 0xAB, sizeof(raw));
        auto* obj = new (raw) FxInfoEmDir_c();
        CHECK(obj->m_type == 0x1010);
        CHECK(obj->m_interpInfo.m_numAttribs == 3);
        CHECK(obj->m_interpInfo.m_looped == 0);
        CHECK(obj->m_interpInfo.m_times == nullptr);
        CHECK(obj->m_interpInfo.m_keys ==
              reinterpret_cast<int16**>(poolBuffer));
        CHECK(getMemCalls == 1);
        CHECK(getMemPool ==
              static_cast<void*>(g_fxManStorage + 0x100));
        CHECK(getMemSize == 0x18);
        CHECK(getMemAlign == 4);
        CHECK(interpCtorCalls == 1);
        CHECK(obj->m_timeModeParticle == 0xAB);
        CHECK(obj->m_interpInfo.m_numKeys ==
              static_cast<int8>(0xAB));
        obj->~FxInfoEmDir_c();
        CHECK(interpDtorCalls == 1);
    }

    // Load forwards the file to the interp info, ignores the
    // version argument; also via the FxInfo_c vtable slot.
    {
        FxInfoEmDir_c obj;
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

    // GetValue: only the first float is the interp time; the
    // 3 values land verbatim in dir (unnormalised) and no
    // other EmissionInfo_t field is touched.
    {
        FxInfoEmDir_c obj;
        EmissionInfo_t info;
        std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
        obj.GetValue(2.5f, 100.0f, 200.0f, 300.0f, 1, &info);
        CHECK(interpGetValCalls == 1);
        CHECK(interpGetValThis ==
              static_cast<void*>(&obj.m_interpInfo));
        CHECK(interpGetValTime == 2.5f);
        CHECK(info.dir.x == 1.5f);
        CHECK(info.dir.y == -2.5f);
        CHECK(info.dir.z == 3.5f);
        uint32 countBits = 0;
        std::memcpy(&countBits, &info.count, sizeof(countBits));
        CHECK(countBits == 0xABABABABu);
        uint32 angleBits = 0;
        std::memcpy(&angleBits, &info.angle.x, sizeof(angleBits));
        CHECK(angleBits == 0xABABABABu);
        uint32 lifeBits = 0;
        std::memcpy(&lifeBits, &info.life.x, sizeof(lifeBits));
        CHECK(lifeBits == 0xABABABABu);
        // Different b/c/d/flag, same a: identical result,
        // dispatched through the base vtable slot.
        EmissionInfo_t info2;
        std::memset(static_cast<void*>(&info2), 0, sizeof(info2));
        FxInfo_c* base = &obj;
        base->GetValue(2.5f, -1.0f, 0.0f, 42.0f, 0, &info2);
        CHECK(interpGetValCalls == 2);
        CHECK(interpGetValTime == 2.5f);
        CHECK(info2.dir.x == 1.5f);
        CHECK(info2.dir.y == -2.5f);
        CHECK(info2.dir.z == 3.5f);
        CHECK(info2.count == 0.0f);
    }

    // Deleting dtor (D0) smoke tests, direct and via base:
    // the interp dtor runs exactly once each.
    {
        const int before = interpDtorCalls;
        delete new FxInfoEmDir_c();
        CHECK(interpDtorCalls == before + 1);
        FxInfo_c* base = new FxInfoEmDir_c();
        delete base;
        CHECK(interpDtorCalls == before + 2);
    }

    if (failures == 0)
        std::printf("test_fx_info_em_dir: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
