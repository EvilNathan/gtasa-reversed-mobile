#include "FxInfoTrail.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoTrail_c — see FxInfoTrail.h. Reimplemented from the
// arm64 disassembly at 0x43BEB0..0x43BF80 and
// 0x43CBF4..0x43CC3C of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h (which pulls in duplicate FxSystem.h types) is
// not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

namespace {
FxMemoryPool_c& FxMemPool() {
    return *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
}
} // namespace

// 0x43BEB0 (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (2 pointers = 0x10 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoTrail_c::FxInfoTrail_c() {
    m_type = 0x4010;
    m_interpInfo.m_numAttribs = 2;
    m_interpInfo.m_keys = reinterpret_cast<uint16**>(
        FxMemPool().GetMem(0x10, 4));
}

// 0x43CBF4 (D2; D0 at 0x43CC08 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoTrail_c::~FxInfoTrail_c() {}

// 0x43BF10: version is ignored; tail-call into the interp info.
void FxInfoTrail_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43BF18: interp time is a / d when m_timeModeParticle == 0,
// otherwise b (fcsel eq picks a/d; the division is evaluated
// either way, as in the original); `c` and `flag` are ignored.
// trailId/trailTime are stored first, then trailId becomes 2
// only when values[1] > 0.1f (== 0.1f or NaN keeps 1).
void FxInfoTrail_c::GetValue(float a, float b, float, float d,
                             uint8, void* out) {
    const float ratio = a / d;
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[2];
    m_interpInfo.GetVal(values, time);
    auto* info = static_cast<RenderInfo_t*>(out);
    info->trailId = 1;
    info->trailTime = values[0];
    if (values[1] > 0.1f)
        info->trailId = 2;
}
