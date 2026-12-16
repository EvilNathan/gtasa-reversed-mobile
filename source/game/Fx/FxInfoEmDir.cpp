#include "FxInfoEmDir.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoEmDir_c — see FxInfoEmDir.h. Reimplemented from the
// arm64 disassembly at 0x43AAAC..0x43AB5C and
// 0x43C60C..0x43C654 of the locked target. Status: reversed,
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

// 0x43AAAC (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (3 pointers = 0x18 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoEmDir_c::FxInfoEmDir_c() {
    m_type = 0x1010;
    m_interpInfo.m_numAttribs = 3;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        FxMemPool().GetMem(0x18, 4));
}

// 0x43C60C (D2; D0 at 0x43C620 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoEmDir_c::~FxInfoEmDir_c() {}

// 0x43AB0C: version is ignored; tail-call into the interp info.
void FxInfoEmDir_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43AB14: only `a` is used, as the interp time; the other
// floats and the flag are ignored. The 3 values land verbatim
// in EmissionInfo_t::dir (out+0x28/0x2C/0x30), unnormalised.
void FxInfoEmDir_c::GetValue(float a, float, float, float,
                             uint8, void* out) {
    float values[3];
    m_interpInfo.GetVal(values, a);
    auto* info = static_cast<EmissionInfo_t*>(out);
    info->dir.x = values[0];
    info->dir.y = values[1];
    info->dir.z = values[2];
}
