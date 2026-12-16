#include "FxInfoSize.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoSize_c — see FxInfoSize.h. Reimplemented from the
// arm64 disassembly at 0x43BCB8..0x43BDB0 and
// 0x43CB1C..0x43CB64 of the locked target. Status: reversed,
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

// 0x43BCB8 (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (4 pointers = 0x20 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoSize_c::FxInfoSize_c() {
    m_type = 0x4002;
    m_interpInfo.m_numAttribs = 4;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        FxMemPool().GetMem(0x20, 4));
}

// 0x43CB1C (D2; D0 at 0x43CB30 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoSize_c::~FxInfoSize_c() {}

// 0x43BD18: version <= 104 (signed) downgrades to 2 attribs
// (size only, no sizeBias); then tail-call into the interp
// info. The version register is passed through to the callee,
// which takes no such parameter.
void FxInfoSize_c::Load(unsigned long long file, int32 version) {
    if (version <= 104)
        m_interpInfo.m_numAttribs = 2;
    m_interpInfo.Load(file);
}

// 0x43BD30: interp time is a / d when m_timeModeParticle is
// zero, else b (division computed either way, TERAMATI); the
// third float and the flag are ignored. values[0/1] ->
// size.x/y always; sizeBias.x/y take values[2/3] only when
// m_numAttribs == 4 exactly, else both are zeroed.
void FxInfoSize_c::GetValue(float a, float b, float, float d,
                            uint8, void* out) {
    float values[16]; // original stack buffer room (TERAMATI)
    const float ratio = a / d;
    m_interpInfo.GetVal(values,
                        m_timeModeParticle == 0 ? ratio : b);
    auto* info = static_cast<RenderInfo_t*>(out);
    info->size.x = values[0];
    info->size.y = values[1];
    if (m_interpInfo.m_numAttribs == 4) {
        info->sizeBias.x = values[2];
        info->sizeBias.y = values[3];
    } else {
        info->sizeBias.x = 0.0f;
        info->sizeBias.y = 0.0f;
    }
}
