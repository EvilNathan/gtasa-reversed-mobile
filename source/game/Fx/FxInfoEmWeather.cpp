#include "FxInfoEmWeather.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoEmWeather_c — see FxInfoEmWeather.h. Reimplemented from
// the arm64 disassembly at 0x43AD5C..0x43ADFC and
// 0x43C72C..0x43C774 of the locked target. Status: reversed,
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

// 0x43AD5C (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (4 pointers = 0x20 bytes, align 4) is taken from
// the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoEmWeather_c::FxInfoEmWeather_c() {
    m_type = 0x1100;
    m_interpInfo.m_numAttribs = 4;
    m_interpInfo.m_keys =
        reinterpret_cast<float**>(FxMemPool().GetMem(0x20, 4));
}

// 0x43C72C (D2; D0 at 0x43C740 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoEmWeather_c::~FxInfoEmWeather_c() {}

// 0x43ADBC: version is ignored; tail-call into the interp info.
void FxInfoEmWeather_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43ADC4: only `a` is used (interp time); b/c/d/flag are
// never read. The 4 values land in weather (out+0x58) and
// nothing else in `out` is written (TERAMATI).
void FxInfoEmWeather_c::GetValue(float a, float, float, float,
                                 uint8, void* out) {
    float values[4]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, a);
    auto* info = static_cast<EmissionInfo_t*>(out);
    info->weather[0] = values[0];
    info->weather[1] = values[1];
    info->weather[2] = values[2];
    info->weather[3] = values[3];
}
