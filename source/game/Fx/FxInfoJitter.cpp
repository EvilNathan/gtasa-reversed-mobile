#include "FxInfoJitter.h"

#include <cstdlib> // std::rand (libc rand, PLT rand@LIBC)

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoJitter_c — see FxInfoJitter.h. Reimplemented from the
// arm64 disassembly at 0x43B8FC..0x43BA88 and
// 0x43C9B4..0x43C9FC of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// its FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// RwV3dNormalize (0x281F68, reversed in Fx/Fx.cpp); declared
// here with its exact mangling, not redefined.
float RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");

// 0x43B8FC (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoJitter_c::FxInfoJitter_c() {
    m_type = 0x2080;
    m_interpInfo.m_numAttribs = 1;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x8, 4));
}

// 0x43C9B4 (D2) / 0x43C9C8 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoJitter_c::~FxInfoJitter_c() {}

// 0x43B95C: `version` ignored (TERAMATI).
void FxInfoJitter_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43B964: interp time is a / d when
// m_timeModeParticle == 0, else b (fcsel eq at 0x43B994;
// division evaluated either
// way, as in the original); `flag` is ignored. A random
// direction (three rand() draws, each
// (rand() % 10000) * 0.0002f - 1.0f, normalised in place) is
// scaled by values[0] * c and accumulated into
// MovementInfo_t::pos. GetVal runs before the rand() draws
// (TERAMATI).
void FxInfoJitter_c::GetValue(float a, float b, float c, float d,
                              uint8 flag, void* out) {
    (void)flag;
    const float ratio = a / d;
    const float time = m_timeModeParticle == 0 ? ratio : b; // wave-2 fix: was inverted
    float values[1]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);
    RwV3d vec;
    vec.x = static_cast<float>(std::rand() % 10000) * 0.0002f - 1.0f;
    vec.y = static_cast<float>(std::rand() % 10000) * 0.0002f - 1.0f;
    vec.z = static_cast<float>(std::rand() % 10000) * 0.0002f - 1.0f;
    RwV3dNormalize(&vec, &vec);
    const float scale = values[0] * c;
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    info->pos.x += vec.x * scale;
    info->pos.y += vec.y * scale;
    info->pos.z += vec.z * scale;
}
