#include "FxInfoNoise.h"

#include <cmath>
#include <cstdlib>

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoNoise_c — see FxInfoNoise.h. Reimplemented from the
// arm64 disassembly at 0x43AEA4..0x43B094 and
// 0x43C7BC..0x43C804 of the locked target.
// Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

// External RenderWare helpers (0x281F68 / 0x282104, not
// reversed here); return of RwV3dNormalize is ignored, as in
// the original.
float RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
float RwV3dLength(const RwV3d* vec) asm("_Z11RwV3dLengthPK5RwV3d");

// 0x43AEA4 (C1/C2): m_interpInfo is constructed first (member
// order), then m_type/m_numAttribs are set and m_keys is
// pool-allocated (8 bytes, align 4, unchecked).
// m_timeModeParticle is left uninitialised.
FxInfoNoise_c::FxInfoNoise_c() {
    m_type = 0x2001;
    m_interpInfo.m_numAttribs = 1;
    FxMemoryPool_c& pool =
        *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
    m_interpInfo.m_keys =
        reinterpret_cast<int16**>(pool.GetMem(8, 4));
}

// 0x43C7BC (D2) / 0x43C7D0 (D0): only m_interpInfo is
// destroyed; the pool-allocated m_keys array is not freed.
FxInfoNoise_c::~FxInfoNoise_c() {}

// 0x43AF04: tail call; `version` is ignored.
void FxInfoNoise_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43AF0C: `flag` is ignored. Interp time is a / d when
// m_timeModeParticle == 0, else b, with the division
// evaluated either way (fdiv + fcsel eq). A random unit
// vector scaled by values[0] * c is added to
// MovementInfo_t::vel, which is then renormalised back to
// its original length (see header for the exact quirks).
void FxInfoNoise_c::GetValue(float a, float b, float c, float d,
                             uint8, void* out) {
    const float ratio = a / d;
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[1];
    m_interpInfo.GetVal(values, time);

    RwV3d noise;
    noise.x = std::fma(static_cast<float>(std::rand() % 10000),
                       0.0002f, -1.0f);
    noise.y = std::fma(static_cast<float>(std::rand() % 10000),
                       0.0002f, -1.0f);
    noise.z = std::fma(static_cast<float>(std::rand() % 10000),
                       0.0002f, -1.0f);
    RwV3dNormalize(&noise, &noise);
    const float scale = values[0] * c;
    noise.x *= scale;
    noise.y *= scale;
    noise.z *= scale;

    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    const float oldLength = RwV3dLength(&info->vel);
    info->vel.x += noise.x;
    info->vel.y += noise.y;
    info->vel.z += noise.z;
    if (RwV3dLength(&info->vel) > 0.0f)
        RwV3dNormalize(&info->vel, &info->vel);
    info->vel.x *= oldLength;
    info->vel.y *= oldLength;
    info->vel.z *= oldLength;
}
