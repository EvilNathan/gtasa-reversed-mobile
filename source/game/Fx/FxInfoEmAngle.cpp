#include "FxInfoEmAngle.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoEmAngle_c — see FxInfoEmAngle.h. Reimplemented from
// the arm64 disassembly at 0x43AB5C..0x43AC04 and
// 0x43C654..0x43C69C of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// its FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43AB5C (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoEmAngle_c::FxInfoEmAngle_c() {
    m_type = 0x1020;
    m_interpInfo.m_numAttribs = 2;
    m_interpInfo.m_keys = reinterpret_cast<float**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x10, 4));
}

// 0x43C654 (D2) / 0x43C668 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoEmAngle_c::~FxInfoEmAngle_c() {}

// 0x43ABBC: `version` ignored (TERAMATI).
void FxInfoEmAngle_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43ABC4: only `a` (the interp time) is used; b/c/d/flag
// are ignored and only angle.x/y of `out` are written.
void FxInfoEmAngle_c::GetValue(float a, float b, float c, float d,
                               uint8 flag, void* out) {
    (void)b;
    (void)c;
    (void)d;
    (void)flag;
    float values[2]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, a);
    EmissionInfo_t* info = static_cast<EmissionInfo_t*>(out);
    info->angle.x = values[0];
    info->angle.y = values[1];
}
