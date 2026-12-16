#include "FxInfoEmLife.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoEmLife_c — see FxInfoEmLife.h. Reimplemented from the
// arm64 disassembly at 0x43AC04..0x43ACAC and
// 0x43C69C..0x43C6E4 of the locked target.
// Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43AC04 (C1/C2): m_interpInfo is constructed first (member
// order), then m_type/m_numAttribs are set and m_keys is
// pool-allocated (0x10 bytes, align 4, unchecked).
// m_timeModeParticle is left uninitialised.
FxInfoEmLife_c::FxInfoEmLife_c() {
    m_type = 0x1040;
    m_interpInfo.m_numAttribs = 2;
    FxMemoryPool_c& pool =
        *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
    m_interpInfo.m_keys =
        reinterpret_cast<uint16**>(pool.GetMem(0x10, 4));
}

// 0x43C69C (D2) / 0x43C6B0 (D0): only m_interpInfo is
// destroyed; the pool-allocated m_keys array is not freed.
FxInfoEmLife_c::~FxInfoEmLife_c() {}

// 0x43AC64: tail call; `version` is ignored.
void FxInfoEmLife_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43AC6C: only `a` (interp time) is used; b/c/d/flag are
// ignored. The two values land in EmissionInfo_t::life
// (out+0x3C/+0x40); nothing else in `out` is touched.
void FxInfoEmLife_c::GetValue(float a, float, float, float, uint8,
                              void* out) {
    float values[2];
    m_interpInfo.GetVal(values, a);
    EmissionInfo_t* info = static_cast<EmissionInfo_t*>(out);
    info->life.x = values[0];
    info->life.y = values[1];
}
