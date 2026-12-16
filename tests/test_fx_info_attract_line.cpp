// Host tests for FxInfoAttractLine_c
// (Fx/FxInfoAttractLine.cpp). Symbols already reversed
// elsewhere (g_fxMan, FxMemoryPool_c::GetMem,
// FxInterpInfo32_c ctor/dtor/Load/GetVal, RwV3dLength,
// RwV3dNormalize) are stubbed weak at the front, out-of-line;
// the not-yet-reversed bases FxInfo_c and FxInterpInfo_c are
// stubbed strong and inert (their dtors are pure/abstract-side
// only). No libc/libm/std::/new/delete or vtable/typeinfo
// stubs, no vptr asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoAttractLine.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(got, want) \
    CHECK(std::fabs((got) - (want)) < 1e-5f)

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
// Line A=(0,0,0), B=(10,0,0), strength 2 unless a test
// overrides.
static float interpValues[7] = {0.0f, 0.0f, 0.0f, 10.0f,
                                0.0f, 0.0f, 2.0f};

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
    for (int i = 0; i < 7; ++i)
        values[i] = interpValues[i];
}

static int lengthCalls = 0;
static int normalizeCalls = 0;

__attribute__((weak)) float stubRwV3dLength(const RwV3d* vec)
    asm("_Z11RwV3dLengthPK5RwV3d");
__attribute__((weak)) float stubRwV3dLength(const RwV3d* vec) {
    ++lengthCalls;
    return std::sqrt(vec->x * vec->x + vec->y * vec->y +
                     vec->z * vec->z);
}
__attribute__((weak)) float stubRwV3dNormalize(RwV3d* out,
                                               const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
__attribute__((weak)) float stubRwV3dNormalize(RwV3d* out,
                                               const RwV3d* in) {
    ++normalizeCalls;
    const float len = std::sqrt(in->x * in->x + in->y * in->y +
                                in->z * in->z);
    out->x = in->x / len;
    out->y = in->y / len;
    out->z = in->z / len;
    return len;
}

// ---- strong inert stubs: bases not yet reversed ----
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}
FxInfo_c::~FxInfo_c() {}

static MovementInfo_t MakeInfo(float px, float py, float pz) {
    MovementInfo_t info;
    std::memset(static_cast<void*>(&info), 0xAB, sizeof(info));
    info.pos = {px, py, pz};
    info.vel = {1.0f, 1.0f, 1.0f};
    return info;
}

int main() {
    // Ctor on poisoned memory: type/attribs/keys set, pool
    // allocation is 0x38 bytes at align 4 from g_fxMan+0x100,
    // m_timeModeParticle and m_numKeys left untouched (quirk).
    {
        alignas(16) uint8 raw[sizeof(FxInfoAttractLine_c)];
        std::memset(raw, 0xAB, sizeof(raw));
        auto* obj = new (raw) FxInfoAttractLine_c();
        CHECK(obj->m_type == 0x2010);
        CHECK(obj->m_interpInfo.m_numAttribs == 7);
        CHECK(obj->m_interpInfo.m_looped == 0);
        CHECK(obj->m_interpInfo.m_times == nullptr);
        CHECK(obj->m_interpInfo.m_keys ==
              reinterpret_cast<int16**>(poolBuffer));
        CHECK(getMemCalls == 1);
        CHECK(getMemPool ==
              static_cast<void*>(g_fxManStorage + 0x100));
        CHECK(getMemSize == 0x38);
        CHECK(getMemAlign == 4);
        CHECK(interpCtorCalls == 1);
        CHECK(obj->m_timeModeParticle == 0xAB);
        CHECK(obj->m_interpInfo.m_numKeys ==
              static_cast<int8>(0xAB));
        obj->~FxInfoAttractLine_c();
        CHECK(interpDtorCalls == 1);
    }

    // Load forwards the file to the interp info, ignores the
    // version argument; also via the FxInfo_c vtable slot.
    {
        FxInfoAttractLine_c obj;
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

    // GetValue, m_timeModeParticle == 0: interp time is a / d.
    // pos (5,3,0) projects to (5,0,0); delta (0,-3,0), length
    // 3 > 0.1, normalised (0,-1,0), scale = strength 2 * c
    // 0.5 = 1, so vel (1,1,1) -> (1,0,1). pos and the rest of
    // MovementInfo_t are untouched.
    {
        FxInfoAttractLine_c obj;
        obj.m_timeModeParticle = 0;
        MovementInfo_t info = MakeInfo(5.0f, 3.0f, 0.0f);
        obj.GetValue(2.0f, 100.0f, 0.5f, 4.0f, 1, &info);
        CHECK(interpGetValCalls == 1);
        CHECK(interpGetValThis ==
              static_cast<void*>(&obj.m_interpInfo));
        CHECK(interpGetValTime == 0.5f);
        CHECK_NEAR(info.vel.x, 1.0f);
        CHECK_NEAR(info.vel.y, 0.0f);
        CHECK_NEAR(info.vel.z, 1.0f);
        CHECK(info.pos.x == 5.0f && info.pos.y == 3.0f);
        uint32 rotBits = 0;
        std::memcpy(&rotBits, &info.rot[0], sizeof(rotBits));
        CHECK(rotBits == 0xABABABABu);
        CHECK(info.hasFloatInfo == 0xAB);
    }

    // m_timeModeParticle != 0: interp time is b. Projection
    // clamps past B: pos (13,4,0) -> closest (10,0,0), delta
    // (-3,-4,0), length 5, normalised (-0.6,-0.8,0), scale =
    // 2 * 1 = 2, vel -> (1-1.2, 1-1.6, 1). Via base vtable.
    {
        FxInfoAttractLine_c obj;
        obj.m_timeModeParticle = 1;
        MovementInfo_t info = MakeInfo(13.0f, 4.0f, 0.0f);
        FxInfo_c* base = &obj;
        base->GetValue(2.0f, 0.25f, 1.0f, 4.0f, 0, &info);
        CHECK(interpGetValTime == 0.25f);
        CHECK_NEAR(info.vel.x, -0.2f);
        CHECK_NEAR(info.vel.y, -0.6f);
        CHECK_NEAR(info.vel.z, 1.0f);
    }

    // Projection clamps before A: pos (-3,4,0) -> closest
    // (0,0,0), delta (3,-4,0), length 5, scale 2 * 0.5 = 1,
    // vel -> (1.6, 0.2, 1).
    {
        FxInfoAttractLine_c obj;
        obj.m_timeModeParticle = 0;
        MovementInfo_t info = MakeInfo(-3.0f, 4.0f, 0.0f);
        obj.GetValue(1.0f, 0.0f, 0.5f, 1.0f, 0, &info);
        CHECK_NEAR(info.vel.x, 1.6f);
        CHECK_NEAR(info.vel.y, 0.2f);
        CHECK_NEAR(info.vel.z, 1.0f);
    }

    // Dead zone: distance 0.05 <= 0.1 leaves vel untouched,
    // but the delta is still normalised (length > 0).
    {
        FxInfoAttractLine_c obj;
        obj.m_timeModeParticle = 0;
        MovementInfo_t info = MakeInfo(5.0f, 0.05f, 0.0f);
        const int normBefore = normalizeCalls;
        obj.GetValue(1.0f, 0.0f, 10.0f, 1.0f, 0, &info);
        CHECK(normalizeCalls == normBefore + 1);
        CHECK(info.vel.x == 1.0f && info.vel.y == 1.0f &&
              info.vel.z == 1.0f);
    }

    // On the line: length 0, no normalise, vel untouched.
    {
        FxInfoAttractLine_c obj;
        obj.m_timeModeParticle = 0;
        MovementInfo_t info = MakeInfo(5.0f, 0.0f, 0.0f);
        const int normBefore = normalizeCalls;
        const int lenBefore = lengthCalls;
        obj.GetValue(1.0f, 0.0f, 10.0f, 1.0f, 0, &info);
        CHECK(lengthCalls == lenBefore + 1);
        CHECK(normalizeCalls == normBefore);
        CHECK(info.vel.x == 1.0f && info.vel.y == 1.0f &&
              info.vel.z == 1.0f);
    }

    // Degenerate line A == B == (1,2,3): 0/0 = NaN clamps to
    // t = 0, closest is A; pos (1,2,7), delta (0,0,-4),
    // length 4, scale = strength 3 * c 0.5 = 1.5,
    // vel -> (1, 1, -0.5).
    {
        const float saved[7] = {interpValues[0], interpValues[1],
                                interpValues[2], interpValues[3],
                                interpValues[4], interpValues[5],
                                interpValues[6]};
        interpValues[0] = interpValues[3] = 1.0f;
        interpValues[1] = interpValues[4] = 2.0f;
        interpValues[2] = interpValues[5] = 3.0f;
        interpValues[6] = 3.0f;
        FxInfoAttractLine_c obj;
        obj.m_timeModeParticle = 0;
        MovementInfo_t info = MakeInfo(1.0f, 2.0f, 7.0f);
        obj.GetValue(1.0f, 0.0f, 0.5f, 1.0f, 0, &info);
        CHECK_NEAR(info.vel.x, 1.0f);
        CHECK_NEAR(info.vel.y, 1.0f);
        CHECK_NEAR(info.vel.z, -0.5f);
        for (int i = 0; i < 7; ++i)
            interpValues[i] = saved[i];
    }

    // Deleting dtor (D0) smoke tests, direct and via base:
    // the interp dtor runs exactly once each.
    {
        const int before = interpDtorCalls;
        delete new FxInfoAttractLine_c();
        CHECK(interpDtorCalls == before + 1);
        FxInfo_c* base = new FxInfoAttractLine_c();
        delete base;
        CHECK(interpDtorCalls == before + 2);
    }

    if (failures == 0)
        std::printf("test_fx_info_attract_line: all checks "
                    "passed\n");
    return failures == 0 ? 0 : 1;
}
