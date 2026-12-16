// Host tests for FxInfoDir_c (Fx/FxInfoDir.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfoFloat_c ctor/dtor/Load/
// GetVal) and the external RwV3dLength are stubbed weak at the
// front, out-of-line; the not-yet-reversed bases FxInfo_c and
// FxInterpInfo_c are stubbed strong and inert (their dtors are
// pure/abstract-side only). No libc/libm/std::/new/delete or
// vtable/typeinfo stubs, no vptr asserts. Reversed, NOT
// verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoDir.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere / external ----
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
static float interpValues[3] = {1.5f, -2.5f, 3.5f};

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
    ++interpGetValCalls;
    interpGetValThis = this;
    interpGetValTime = time;
    values[0] = interpValues[0];
    values[1] = interpValues[1];
    values[2] = interpValues[2];
}

static int lengthCalls = 0;
static const RwV3d* lengthArg = nullptr;
static float lengthResult = 10.0f;

__attribute__((weak)) float RwV3dLength(const RwV3d* vec)
    asm("_Z11RwV3dLengthPK5RwV3d");
__attribute__((weak)) float RwV3dLength(const RwV3d* vec) {
    ++lengthCalls;
    lengthArg = vec;
    return lengthResult;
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
        alignas(16) uint8 raw[sizeof(FxInfoDir_c)];
        std::memset(raw, 0xAB, sizeof(raw));
        auto* obj = new (raw) FxInfoDir_c();
        CHECK(obj->m_type == 0x4040);
        CHECK(obj->m_interpInfo.m_numAttribs == 3);
        CHECK(obj->m_interpInfo.m_looped == 0);
        CHECK(obj->m_interpInfo.m_times == nullptr);
        CHECK(obj->m_interpInfo.m_keys ==
              reinterpret_cast<float**>(poolBuffer));
        CHECK(getMemCalls == 1);
        CHECK(getMemPool ==
              static_cast<void*>(g_fxManStorage + 0x100));
        CHECK(getMemSize == 0x18);
        CHECK(getMemAlign == 4);
        CHECK(interpCtorCalls == 1);
        CHECK(obj->m_timeModeParticle == 0xAB);
        CHECK(obj->m_interpInfo.m_numKeys ==
              static_cast<int8>(0xAB));
        obj->~FxInfoDir_c();
        CHECK(interpDtorCalls == 1);
    }

    // Load forwards the file to the interp info, ignores the
    // version argument; also via the FxInfo_c vtable slot.
    {
        FxInfoDir_c obj;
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

    // GetValue, m_timeModeParticle == 0: interp time is a/d
    // (b/c/flag ignored); dirVec verbatim, hasDir set, long
    // direction leaves useVel untouched (never cleared), and
    // no other RenderInfo_t field is touched.
    {
        FxInfoDir_c obj;
        obj.m_timeModeParticle = 0;
        RenderInfo_t info;
        std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
        lengthResult = 10.0f;
        obj.GetValue(1.0f, 100.0f, 200.0f, 4.0f, 1, &info);
        CHECK(interpGetValCalls == 1);
        CHECK(interpGetValThis ==
              static_cast<void*>(&obj.m_interpInfo));
        CHECK(interpGetValTime == 0.25f);
        CHECK(info.hasDir == 1);
        CHECK(info.dirVec.x == 1.5f);
        CHECK(info.dirVec.y == -2.5f);
        CHECK(info.dirVec.z == 3.5f);
        CHECK(lengthCalls == 1);
        CHECK(lengthArg == &info.dirVec);
        CHECK(info.useVel == 0xAB); // untouched, not cleared
        CHECK(info.isFlat == 0xAB);
        uint32 colourBits = 0;
        std::memcpy(&colourBits, &info.colour, sizeof(colourBits));
        CHECK(colourBits == 0xABABABABu);
        uint32 smokeBits = 0;
        std::memcpy(&smokeBits, &info.smokeRed, sizeof(smokeBits));
        CHECK(smokeBits == 0xABABABABu);
    }

    // GetValue, m_timeModeParticle != 0: interp time is b
    // (a/d discarded); short direction (< 0.001) sets useVel,
    // dispatched through the base vtable slot.
    {
        FxInfoDir_c obj;
        obj.m_timeModeParticle = 1;
        RenderInfo_t info;
        std::memset(static_cast<void*>(&info), 0, sizeof(info));
        lengthResult = 0.0005f;
        FxInfo_c* base = &obj;
        base->GetValue(1.0f, 7.5f, -1.0f, 4.0f, 0, &info);
        CHECK(interpGetValCalls == 2);
        CHECK(interpGetValTime == 7.5f);
        CHECK(info.hasDir == 1);
        CHECK(info.dirVec.x == 1.5f);
        CHECK(info.dirVec.y == -2.5f);
        CHECK(info.dirVec.z == 3.5f);
        CHECK(info.useVel == 1);
        CHECK(info.isFlat == 0);
    }

    // Boundary: length exactly 0.001f is not < 0.001f, so
    // useVel stays as the caller left it (0 here, and a
    // previous 1 would equally survive).
    {
        FxInfoDir_c obj;
        obj.m_timeModeParticle = 0;
        RenderInfo_t info;
        std::memset(static_cast<void*>(&info), 0, sizeof(info));
        lengthResult = 0.001f;
        obj.GetValue(2.0f, 0.0f, 0.0f, 2.0f, 0, &info);
        CHECK(interpGetValTime == 1.0f);
        CHECK(info.hasDir == 1);
        CHECK(info.useVel == 0);
        info.useVel = 1;
        lengthResult = 5.0f;
        obj.GetValue(2.0f, 0.0f, 0.0f, 2.0f, 0, &info);
        CHECK(info.useVel == 1); // never cleared (quirk)
    }

    // Deleting dtor (D0) smoke tests, direct and via base:
    // the interp dtor runs exactly once each.
    {
        const int before = interpDtorCalls;
        delete new FxInfoDir_c();
        CHECK(interpDtorCalls == before + 1);
        FxInfo_c* base = new FxInfoDir_c();
        delete base;
        CHECK(interpDtorCalls == before + 2);
    }

    if (failures == 0)
        std::printf("test_fx_info_dir: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
