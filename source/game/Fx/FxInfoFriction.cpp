#include "FxInfoFriction.h"

#include <cmath> // powf (original calls powf@LIBC via PLT)

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoFriction_c — see FxInfoFriction.h. Reimplemented from
// the arm64 disassembly at 0x43B174..0x43B258 and
// 0x43C84C..0x43C894 of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43B174 (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoFriction_c::FxInfoFriction_c() {
    m_type = 0x2004;
    m_interpInfo.m_numAttribs = 1;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x8, 4));
}

// 0x43C84C (D2) / 0x43C860 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoFriction_c::~FxInfoFriction_c() {}

// 0x43B1D4: `version` ignored (TERAMATI).
void FxInfoFriction_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43B1DC: time is a / d when m_timeModeParticle == 0, else
// b; vel is scaled by powf(values[0], c * 50.0f). `flag` is
// ignored and only vel of `out` is written.
void FxInfoFriction_c::GetValue(float a, float b, float c, float d,
                                uint8 flag, void* out) {
    (void)flag;
    const float ratio = a / d; // computed unconditionally
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[1]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);
    const float scale = powf(values[0], c * 50.0f);
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    info->vel.x *= scale;
    info->vel.y *= scale;
    info->vel.z *= scale;
}
