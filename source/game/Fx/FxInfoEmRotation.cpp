#include "FxInfoEmRotation.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoEmRotation_c — see FxInfoEmRotation.h. Reimplemented
// from the arm64 disassembly at 0x43ADFC..0x43AEA4 and
// 0x43C774..0x43C7BC of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// its FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43ADFC (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoEmRotation_c::FxInfoEmRotation_c() {
    m_type = 0x1200;
    m_interpInfo.m_numAttribs = 2;
    m_interpInfo.m_keys = reinterpret_cast<float**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x10, 4));
}

// 0x43C774 (D2) / 0x43C788 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoEmRotation_c::~FxInfoEmRotation_c() {}

// 0x43AE5C: `version` ignored (TERAMATI).
void FxInfoEmRotation_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43AE64: only `a` (the interp time) is used; b/c/d/flag
// are ignored and only rot[0]/rot[1] of `out` are written.
void FxInfoEmRotation_c::GetValue(float a, float b, float c, float d,
                                  uint8 flag, void* out) {
    (void)b;
    (void)c;
    (void)d;
    (void)flag;
    float values[2]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, a);
    EmissionInfo_t* info = static_cast<EmissionInfo_t*>(out);
    info->rot[0] = values[0];
    info->rot[1] = values[1];
}
