#include "FxInfoWind.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoWind_c — see FxInfoWind.h. Reimplemented from the
// arm64 disassembly at 0x43B7F8..0x43B8FC and
// 0x43C96C..0x43C9B4 of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// m_windDir (+0x58), m_windStrength (+0x60) and its
// FxMemoryPool_c (+0x100) are touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp; FxManager.h defines its own
// FxMemoryPool_c, which would clash with FxMemoryPool.h).
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43B7F8 (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoWind_c::FxInfoWind_c() {
    m_type = 0x2040;
    m_interpInfo.m_numAttribs = 1;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x8, 4));
}

// 0x43C96C (D2) / 0x43C980 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoWind_c::~FxInfoWind_c() {}

// 0x43B858: `version` ignored (TERAMATI).
void FxInfoWind_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43B860: interp time is a / d when m_timeModeParticle
// == 0, else b (the division is evaluated either way, as in
// the original); `flag` is ignored and only
// MovementInfo_t::vel is accumulated into, scaled by
// *m_windStrength * values[0] * c along *m_windDir. The
// m_windDir pointer is reloaded per component (TERAMATI).
void FxInfoWind_c::GetValue(float a, float b, float c, float d,
                            uint8 flag, void* out) {
    (void)flag;
    const float ratio = a / d;
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[1]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);
    RwV3d* windDir = *reinterpret_cast<RwV3d**>(g_fxMan + 0x58);
    float* windStrength =
        *reinterpret_cast<float**>(g_fxMan + 0x60);
    const float scale = (*windStrength * values[0]) * c;
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    info->vel.x += windDir->x * scale;
    info->vel.y +=
        (*reinterpret_cast<RwV3d**>(g_fxMan + 0x58))->y * scale;
    info->vel.z +=
        (*reinterpret_cast<RwV3d**>(g_fxMan + 0x58))->z * scale;
}
