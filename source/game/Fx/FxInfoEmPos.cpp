#include "FxInfoEmPos.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoEmPos_c — see FxInfoEmPos.h. Reimplemented from the
// arm64 disassembly at 0x43ACAC..0x43AD5C and
// 0x43C6E4..0x43C72C of the locked target. Status: reversed,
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

// 0x43ACAC (C1/C2): m_interpInfo is constructed first, then
// type/attribs are set and the m_keys array (3 pointers =
// 0x18 bytes, align 4) is taken from the global pool.
// m_timeModeParticle and m_interpInfo.m_numKeys stay
// uninitialised (TERAMATI).
FxInfoEmPos_c::FxInfoEmPos_c() {
    m_type = 0x1080;
    m_interpInfo.m_numAttribs = 3;
    m_interpInfo.m_keys = reinterpret_cast<float**>(
        FxMemPool().GetMem(0x18, 4));
}

// 0x43C6E4 (D2; D0 at 0x43C6F8 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoEmPos_c::~FxInfoEmPos_c() {}

// 0x43AD0C: version is ignored; tail-call into the interp info.
void FxInfoEmPos_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43AD14: only `a` is used, as the interp time; the other
// floats and the flag are ignored. The 3 values land verbatim
// in EmissionInfo_t::pos (out+0x44/0x48/0x4C).
void FxInfoEmPos_c::GetValue(float a, float, float, float,
                             uint8, void* out) {
    float values[3];
    m_interpInfo.GetVal(values, a);
    auto* info = static_cast<EmissionInfo_t*>(out);
    info->pos.x = values[0];
    info->pos.y = values[1];
    info->pos.z = values[2];
}
