// Host tests for FxInfoNoise_c (Fx/FxInfoNoise.cpp).
// Symbols already reversed elsewhere (g_fxMan,
// FxMemoryPool_c::GetMem, FxInterpInfo32_c ctor/dtor/Load/
// GetVal) and the external RwV3dNormalize/RwV3dLength are
// stubbed weak at the front, out-of-line; the not-yet-reversed
// bases FxInfo_c / FxInterpInfo_c are stubbed strong and
// inert. No libc/std::/new/delete or vtable/typeinfo stubs
// (rand/srand are the real libc ones, reseeded to predict the
// draws), and no vptr assertions. Reversed, NOT verified.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Fx/FxInfoNoise.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) {
    return std::fabs(a - b) <= 1e-5f * (1.0f + std::fabs(b));
}

// ---- weak stubs: already reversed elsewhere / external ----
__attribute__((weak)) alignas(16) uint8 g_fxManStorage[0x118]
    asm("g_fxMan");

static uint8 poolBuffer[256];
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
    return poolBuffer;
}

// Mimic the reversed FxInterpInfo32_c bodies' observable
// effects (ctor zeroes m_looped/m_times/m_keys only).
static int interpCtorCalls = 0;
static int interpDtorCalls = 0;
static void* interpThis = nullptr;
static int interpLoadCalls = 0;
static unsigned long long interpLoadFile = 0;
static int interpGetValCalls = 0;
static float interpGetValTime = 0.0f;
static float interpValue = 2.0f;

__attribute__((weak)) FxInterpInfo32_c::FxInterpInfo32_c()
    : m_keys(nullptr) {
    ++interpCtorCalls;
    interpThis = this;
}

__attribute__((weak)) FxInterpInfo32_c::~FxInterpInfo32_c() {
    ++interpDtorCalls;
    interpThis = this;
}

__attribute__((weak)) void
FxInterpInfo32_c::Load(unsigned long long file) {
    ++interpLoadCalls;
    interpThis = this;
    interpLoadFile = file;
}

__attribute__((weak)) void FxInterpInfo32_c::GetVal(float* values,
                                                    float time) {
    ++interpGetValCalls;
    interpThis = this;
    interpGetValTime = time;
    values[0] = interpValue;
}

// True-math stand-ins for the external RenderWare helpers,
// recording call order targets.
static int normalizeCalls = 0;
static const RwV3d* lastNormalizeIn = nullptr;
static int lengthCalls = 0;

__attribute__((weak)) float RwV3dLength(const RwV3d* vec)
    asm("_Z11RwV3dLengthPK5RwV3d");
__attribute__((weak)) float RwV3dLength(const RwV3d* vec) {
    ++lengthCalls;
    return std::sqrt(vec->x * vec->x + vec->y * vec->y +
                     vec->z * vec->z);
}

__attribute__((weak)) float RwV3dNormalize(RwV3d* out,
                                           const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
__attribute__((weak)) float RwV3dNormalize(RwV3d* out,
                                           const RwV3d* in) {
    ++normalizeCalls;
    lastNormalizeIn = in;
    const float len = std::sqrt(in->x * in->x + in->y * in->y +
                                in->z * in->z);
    if (len > 0.0f) {
        out->x = in->x / len;
        out->y = in->y / len;
        out->z = in->z / len;
    }
    return len;
}

// ---- strong stubs: bases not yet reversed, inert ----
FxInfo_c::~FxInfo_c() {}
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}
FxInterpInfo_c::~FxInterpInfo_c() {}

// Expected vel after one GetValue, replicating the documented
// algorithm from the same rand() seed (independent oracle for
// the wiring: draw order, scale, length preservation).
static RwV3d ExpectedVel(RwV3d vel, float scale, unsigned seed) {
    std::srand(seed);
    RwV3d noise;
    noise.x = std::fma(static_cast<float>(std::rand() % 10000),
                       0.0002f, -1.0f);
    noise.y = std::fma(static_cast<float>(std::rand() % 10000),
                       0.0002f, -1.0f);
    noise.z = std::fma(static_cast<float>(std::rand() % 10000),
                       0.0002f, -1.0f);
    const float nLen = std::sqrt(noise.x * noise.x +
                                 noise.y * noise.y +
                                 noise.z * noise.z);
    noise.x = noise.x / nLen * scale;
    noise.y = noise.y / nLen * scale;
    noise.z = noise.z / nLen * scale;
    const float oldLen = std::sqrt(vel.x * vel.x + vel.y * vel.y +
                                   vel.z * vel.z);
    vel.x += noise.x;
    vel.y += noise.y;
    vel.z += noise.z;
    const float newLen = std::sqrt(vel.x * vel.x + vel.y * vel.y +
                                   vel.z * vel.z);
    if (newLen > 0.0f) {
        vel.x /= newLen;
        vel.y /= newLen;
        vel.z /= newLen;
    }
    vel.x *= oldLen;
    vel.y *= oldLen;
    vel.z *= oldLen;
    return vel;
}

int main() {
    // Ctor on poisoned memory: m_type/m_numAttribs set, m_keys
    // pool-allocated 8/align 4 from g_fxMan+0x100;
    // m_timeModeParticle and m_numKeys left untouched.
    alignas(16) uint8 raw[sizeof(FxInfoNoise_c)];
    std::memset(raw, 0xAB, sizeof(raw));
    FxInfoNoise_c* noise = new (raw) FxInfoNoise_c();
    CHECK(interpCtorCalls == 1);
    CHECK(interpThis == &noise->m_interpInfo);
    CHECK(noise->m_type == 0x2001);
    CHECK(noise->m_interpInfo.m_numAttribs == 1);
    CHECK(noise->m_interpInfo.m_looped == 0);
    CHECK(noise->m_interpInfo.m_times == nullptr);
    CHECK(noise->m_interpInfo.m_numKeys == static_cast<int8>(0xAB));
    CHECK(getMemCalls == 1);
    CHECK(getMemPool == g_fxManStorage + 0x100);
    CHECK(getMemSize == 8 && getMemAlign == 4);
    CHECK(reinterpret_cast<uint8*>(noise->m_interpInfo.m_keys) ==
          poolBuffer);
    CHECK(raw[0x0A] == 0xAB); // m_timeModeParticle uninitialised

    // Load forwards the file; version is ignored.
    noise->Load(0x1234, 1);
    CHECK(interpLoadCalls == 1);
    CHECK(interpThis == &noise->m_interpInfo);
    CHECK(interpLoadFile == 0x1234);
    noise->Load(0x5678, 999);
    CHECK(interpLoadCalls == 2);
    CHECK(interpLoadFile == 0x5678);

    // GetValue, m_timeModeParticle == 0: interp time is a / d
    // (b ignored), vel perturbed by unit noise * values[0] * c
    // and restored to its original length 5; only vel in the
    // MovementInfo_t is touched.
    MovementInfo_t info;
    std::memset(static_cast<void*>(&info), 0xCD, sizeof(info));
    info.vel.x = 3.0f;
    info.vel.y = 4.0f;
    info.vel.z = 0.0f;
    noise->m_timeModeParticle = 0;
    interpValue = 2.0f;
    std::srand(12345);
    noise->GetValue(3.0f, 99.0f, 0.5f, 2.0f, 1, &info);
    CHECK(interpGetValCalls == 1);
    CHECK(interpThis == &noise->m_interpInfo);
    CHECK(interpGetValTime == 1.5f);
    const RwV3d expected = ExpectedVel({3.0f, 4.0f, 0.0f},
                                       2.0f * 0.5f, 12345);
    CHECK(Near(info.vel.x, expected.x));
    CHECK(Near(info.vel.y, expected.y));
    CHECK(Near(info.vel.z, expected.z));
    CHECK(Near(std::sqrt(info.vel.x * info.vel.x +
                         info.vel.y * info.vel.y +
                         info.vel.z * info.vel.z),
               5.0f));
    const uint8* bytes = reinterpret_cast<const uint8*>(&info);
    bool restUntouched = true;
    for (std::size_t i = 0; i < sizeof(info); ++i) {
        if (i >= 0x0C && i < 0x18)
            continue; // vel
        if (bytes[i] != 0xCD)
            restUntouched = false;
    }
    CHECK(restUntouched);

    // m_timeModeParticle != 0: interp time is b (a / d
    // ignored, even with d == 0); c == 0 leaves vel unchanged
    // up to the renormalise round-trip.
    noise->m_timeModeParticle = 1;
    info.vel.x = 0.0f;
    info.vel.y = 0.0f;
    info.vel.z = -2.0f;
    std::srand(777);
    noise->GetValue(5.0f, 0.25f, 0.0f, 0.0f, 0, &info);
    CHECK(interpGetValTime == 0.25f);
    CHECK(Near(info.vel.x, 0.0f) && Near(info.vel.y, 0.0f) &&
          Near(info.vel.z, -2.0f));

    // Zero old velocity: perturbation is normalised, then
    // rescaled by oldLength == 0, ending exactly zero.
    info.vel.x = info.vel.y = info.vel.z = 0.0f;
    std::srand(42);
    noise->GetValue(1.0f, 0.5f, 3.0f, 1.0f, 0, &info);
    CHECK(info.vel.x == 0.0f && info.vel.y == 0.0f &&
          info.vel.z == 0.0f);

    // NaN velocity: new length is NaN, which is not > 0, so
    // the vel normalise is skipped (last normalise is the
    // noise vector's), and vel stays NaN.
    info.vel.x = std::nan("");
    info.vel.y = 1.0f;
    info.vel.z = 0.0f;
    const int normalizeBefore = normalizeCalls;
    std::srand(9);
    noise->GetValue(1.0f, 0.5f, 1.0f, 1.0f, 0, &info);
    CHECK(normalizeCalls == normalizeBefore + 1);
    CHECK(lastNormalizeIn != &info.vel);
    CHECK(std::isnan(info.vel.x));

    // Dtor destroys m_interpInfo only.
    noise->~FxInfoNoise_c();
    CHECK(interpDtorCalls == 1);
    CHECK(interpThis == &noise->m_interpInfo);

    // Deleting through the base (D0 path) also destroys the
    // interp member exactly once.
    FxInfo_c* base = new FxInfoNoise_c();
    CHECK(base->m_type == 0x2001);
    const int dtorBefore = interpDtorCalls;
    delete base;
    CHECK(interpDtorCalls == dtorBefore + 1);

    if (failures == 0)
        std::printf("test_fx_info_noise: OK\n");
    return failures ? 1 : 0;
}
