#include "FxInfoEmRate.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoEmRate_c — see FxInfoEmRate.h. Reimplemented from the
// arm64 disassembly at 0x43A804..0x43A934 and
// 0x43C534..0x43C57C of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h (which pulls in duplicate FxSystem.h types) is
// not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

namespace {
FxMemoryPool_c& FxMemPool() {
    return *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
}
} // namespace

// 0x43A804 (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (1 pointer = 8 bytes, align 4) is taken from
// the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoEmRate_c::FxInfoEmRate_c() {
    m_type = 0x1001;
    m_interpInfo.m_numAttribs = 1;
    m_interpInfo.m_keys =
        reinterpret_cast<float**>(FxMemPool().GetMem(8, 4));
}

// 0x43C534 (D2; D0 at 0x43C548 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoEmRate_c::~FxInfoEmRate_c() {}

// 0x43A864: version is ignored; tail-call into the interp info.
void FxInfoEmRate_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43A86C: GetVal(&value, a) runs unconditionally, even when
// flag == 0 discards the value; `b` is never used (TERAMATI).
void FxInfoEmRate_c::GetValue(float a, float, float c, float d,
                              uint8 flag, void* out) {
    float value;
    m_interpInfo.GetVal(&value, a);
    auto* info = static_cast<EmissionInfo_t*>(out);
    if (flag != 0) {
        info->count = value * c;
        return;
    }
    const float diff = a - c;
    if (diff >= 0.0f) {
        info->count = m_interpInfo.GetVal(0, a, c);
    } else {
        // NaN diff also lands here (fcmp/b.ge is false for NaN).
        // The first integral is stored to count before the
        // second call, and its delta is (a - c) + c, not `a`.
        info->count = m_interpInfo.GetVal(0, d, -diff);
        info->count += m_interpInfo.GetVal(0, a, diff + c);
    }
}
