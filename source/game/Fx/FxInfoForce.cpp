#include "FxInfoForce.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoForce_c — see FxInfoForce.h. Reimplemented from the
// arm64 disassembly at 0x43B094..0x43B174 and
// 0x43C804..0x43C84C of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// its FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43B094 (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoForce_c::FxInfoForce_c() {
    m_type = 0x2002;
    m_interpInfo.m_numAttribs = 3;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x18, 4));
}

// 0x43C804 (D2) / 0x43C818 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoForce_c::~FxInfoForce_c() {}

// 0x43B0F4: `version` ignored (TERAMATI).
void FxInfoForce_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43B0FC: interp time is a / d when m_timeModeParticle
// == 0, else b (fcsel eq, TERAMATI; division evaluated either
// way, as in the original); `flag` is ignored and only
// MovementInfo_t::vel is accumulated into, scaled by c.
void FxInfoForce_c::GetValue(float a, float b, float c, float d,
                             uint8 flag, void* out) {
    (void)flag;
    const float ratio = a / d;
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[3]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    info->vel.x += values[0] * c;
    info->vel.y += values[1] * c;
    info->vel.z += values[2] * c;
}
