#include "FxInfoRotSpeed.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoRotSpeed_c — see FxInfoRotSpeed.h. Reimplemented from
// the arm64 disassembly at 0x43BA88..0x43BB38 and
// 0x43C9FC..0x43CA44 of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// its FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43BA88 (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoRotSpeed_c::FxInfoRotSpeed_c() {
    m_type = 0x2100;
    m_interpInfo.m_numAttribs = 4;
    m_interpInfo.m_keys = reinterpret_cast<float**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x20, 4));
}

// 0x43C9FC (D2) / 0x43CA10 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoRotSpeed_c::~FxInfoRotSpeed_c() {}

// 0x43BAE8: `version` ignored (TERAMATI).
void FxInfoRotSpeed_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43BAF0: interp time is a / d when m_timeModeParticle is
// zero, else b; the division runs either way (TERAMATI).
// c/flag are ignored and only rot[0..3] of `out` are written.
void FxInfoRotSpeed_c::GetValue(float a, float b, float c, float d,
                                uint8 flag, void* out) {
    (void)c;
    (void)flag;
    const float ratio = a / d;
    // fcsel eq: ratio when timeMode==0 (wave-2 fix; was inverted).
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[4]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    info->rot[0] = values[0];
    info->rot[1] = values[1];
    info->rot[2] = values[2];
    info->rot[3] = values[3];
}
