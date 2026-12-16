// Host tests for FxInfoGroundCollide_c
// (Fx/FxInfoGroundCollide.cpp). Symbols already reversed
// elsewhere (g_fxMan, FxMemoryPool_c::GetMem,
// FxInterpInfo32_c ctor/dtor/Load/GetVal,
// CWorld::ProcessVerticalLine, RwV3dNormalize/RwV3dLength)
// are stubbed weak at the front, out-of-line; the
// not-yet-reversed bases FxInfo_c / FxInterpInfo_c are
// stubbed strong and inert. rand/srand are the real libc
// ones (reseeded to predict the sequence). No
// libc/libm/std::/new/delete or vtable/typeinfo stubs, no
// vptr asserts. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoGroundCollide.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float x, float y) { return std::fabs(x - y) < 1e-5f; }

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
static unsigned long long interpLoadFile = 0;
static int interpGetValCalls = 0;
static float interpGetValTime = 0.0f;
static float interpValues[3] = {0.5f, 2.0f, 0.25f};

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
    values[0] = interpValues[0];
    values[1] = interpValues[1];
    values[2] = interpValues[2];
}

// CWorld::ProcessVerticalLine stand-in: records its arguments
// and writes colPoint position/normal at the real offsets.
static int verticalCalls = 0;
static RwV3d verticalPos;
static float verticalDistZ = 0.0f;
static int verticalBools = 0;
static void* verticalStored = nullptr;
static bool verticalResult = false;
static RwV3d colPos = {0.0f, 0.0f, 0.0f};
static RwV3d colNormal = {0.0f, 0.0f, 1.0f};

__attribute__((weak)) bool VerticalLineStub(
    const RwV3d& pos, float distZ, void* colPoint, void*& entity,
    bool buildings, bool vehicles, bool peds, bool objects,
    bool dummies, bool seeThrough, void* storedPoly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool VerticalLineStub(
    const RwV3d& pos, float distZ, void* colPoint, void*& entity,
    bool buildings, bool vehicles, bool peds, bool objects,
    bool dummies, bool seeThrough, void* storedPoly) {
    ++verticalCalls;
    verticalPos = pos;
    verticalDistZ = distZ;
    verticalBools = (buildings ? 1 : 0) | (vehicles ? 2 : 0) |
                    (peds ? 4 : 0) | (objects ? 8 : 0) |
                    (dummies ? 16 : 0) | (seeThrough ? 32 : 0);
    verticalStored = storedPoly;
    entity = nullptr;
    uint8* col = static_cast<uint8*>(colPoint);
    std::memcpy(col, &colPos, sizeof(colPos));
    std::memcpy(col + 0x10, &colNormal, sizeof(colNormal));
    return verticalResult;
}

__attribute__((weak)) float NormalizeStub(RwV3d* out,
                                          const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
__attribute__((weak)) float NormalizeStub(RwV3d* out,
                                          const RwV3d* in) {
    const float len =
        std::sqrt(in->x * in->x + in->y * in->y + in->z * in->z);
    out->x = in->x / len;
    out->y = in->y / len;
    out->z = in->z / len;
    return len;
}
__attribute__((weak)) float LengthStub(const RwV3d* vec)
    asm("_Z11RwV3dLengthPK5RwV3d");
__attribute__((weak)) float LengthStub(const RwV3d* vec) {
    return std::sqrt(vec->x * vec->x + vec->y * vec->y +
                     vec->z * vec->z);
}

// ---- strong stubs: bases not yet reversed, inert ----
FxInfo_c::~FxInfo_c() {}
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

int main() {
    // Ctor on poisoned memory: type/attribs/keys set, pool
    // allocation 0x18/align 4 from g_fxMan+0x100;
    // m_timeModeParticle and m_numKeys left uninitialised.
    alignas(16) uint8 storage[sizeof(FxInfoGroundCollide_c)];
    std::memset(storage, 0xAB, sizeof(storage));
    FxInfoGroundCollide_c* info = new (storage) FxInfoGroundCollide_c;
    CHECK(interpCtorCalls == 1);
    CHECK(info->m_type == 0x2020);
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

    MovementInfo_t move;
    std::memset(static_cast<void*>(&move), 0xAB, sizeof(move));
    move.pos = {10.0f, 20.0f, 30.0f};
    move.vel = {1.0f, 2.0f, -3.0f};
    info->m_timeModeParticle = 0;

    // No ground hit: untouched, exact call arguments.
    verticalResult = false;
    info->GetValue(1.0f, 9.0f, 0.4f, 2.0f, 1, &move);
    CHECK(verticalCalls == 1);
    CHECK(verticalPos.x == 10.0f && verticalPos.y == 20.0f &&
          verticalPos.z == 30.0f);
    CHECK(verticalDistZ == 33.0f); // pos.z - vel.z
    CHECK(verticalBools == 1);     // buildings only
    CHECK(verticalStored == nullptr);
    CHECK(interpGetValCalls == 0);
    CHECK(move.pos.z == 30.0f && move.vel.z == -3.0f);

    // QUIRK: a hit below pos returns untouched...
    verticalResult = true;
    colPos = {10.0f, 20.0f, 25.0f};
    info->GetValue(1.0f, 9.0f, 0.4f, 2.0f, 0, &move);
    CHECK(interpGetValCalls == 0);
    CHECK(move.pos.z == 30.0f && move.vel.x == 1.0f);
    // ...and so does a hit above pos (and exactly at pos).
    colPos.z = 35.0f;
    info->GetValue(1.0f, 9.0f, 0.4f, 2.0f, 0, &move);
    colPos.z = 30.0f;
    info->GetValue(1.0f, 9.0f, 0.4f, 2.0f, 0, &move);
    CHECK(interpGetValCalls == 0);
    CHECK(move.pos.z == 30.0f && move.vel.x == 1.0f);

    // Only NaN pos.z falls through to the bounce. Predict the
    // rand() sequence by reseeding around an identical
    // computation.
    const float nan = std::nanf("");
    move.pos = {10.0f, 20.0f, nan};
    move.vel = {1.0f, 2.0f, -3.0f};
    colPos = {10.0f, 20.0f, 5.0f};
    colNormal = {0.0f, 0.0f, 1.0f};
    std::srand(42);
    RwV3d expectedRandom;
    expectedRandom.x = std::fmaf(
        static_cast<float>(std::rand() % 10000), 0.0002f, -1.0f);
    expectedRandom.y = std::fmaf(
        static_cast<float>(std::rand() % 10000), 0.0002f, -1.0f);
    expectedRandom.z = std::fmaf(
        static_cast<float>(std::rand() % 10000), 0.0002f, -1.0f);
    NormalizeStub(&expectedRandom, &expectedRandom);
    const float randomScale = interpValues[2] * 0.4f * 5.0f;
    expectedRandom.x *= randomScale;
    expectedRandom.y *= randomScale;
    expectedRandom.z *= randomScale;
    // Reflected vel: dot = -3, scale = 0.5 * -6 = -3,
    // reflected = vel - normal * -3 = (1, 2, 0), length sqrt(5).
    RwV3d expectedVel = {1.0f + expectedRandom.x,
                         2.0f + expectedRandom.y,
                         0.0f + expectedRandom.z};
    NormalizeStub(&expectedVel, &expectedVel);
    const float expectedLength = std::sqrt(5.0f);
    expectedVel.x = interpValues[1] * (expectedLength * expectedVel.x);
    expectedVel.y = interpValues[1] * (expectedLength * expectedVel.y);
    expectedVel.z = interpValues[1] * (expectedLength * expectedVel.z);

    std::srand(42);
    info->GetValue(1.0f, 9.0f, 0.4f, 2.0f, 1, &move);
    CHECK(interpGetValCalls == 1);
    CHECK(interpGetValTime == 0.5f); // a / d, timeMode 0
    CHECK(move.pos.x == 10.0f && move.pos.y == 20.0f);
    CHECK(move.pos.z == 5.0f); // snapped to colPoint.z
    CHECK(Near(move.vel.x, expectedVel.x));
    CHECK(Near(move.vel.y, expectedVel.y));
    CHECK(Near(move.vel.z, expectedVel.z));

    // m_timeModeParticle != 0: interp time is b.
    info->m_timeModeParticle = 1;
    move.pos.z = nan;
    move.vel = {1.0f, 2.0f, -3.0f};
    std::srand(42);
    info->GetValue(1.0f, 9.0f, 0.4f, 2.0f, 0, &move);
    CHECK(interpGetValCalls == 2 && interpGetValTime == 9.0f);
    CHECK(move.pos.z == 5.0f);
    CHECK(Near(move.vel.x, expectedVel.x));

    // Dtor destroys m_interpInfo, frees no pool memory.
    const int getMemBefore = getMemCalls;
    info->~FxInfoGroundCollide_c();
    CHECK(interpDtorCalls == 1);
    CHECK(getMemCalls == getMemBefore);

    // Deleting dtor through the base (D0 path).
    FxInfo_c* heap = new FxInfoGroundCollide_c;
    CHECK(heap->m_type == 0x2020);
    delete heap;
    CHECK(interpDtorCalls == 2);

    if (failures == 0)
        std::printf("test_fx_info_ground_collide: OK\n");
    return failures ? 1 : 0;
}
