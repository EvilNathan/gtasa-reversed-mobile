#include "FxInfoEmSize.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoEmSize_c — see FxInfoEmSize.h. Reimplemented from the
// arm64 disassembly at 0x43A934..0x43AA04 and
// 0x43C57C..0x43C5C4 of the locked target. Status: reversed,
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

// 0x43A934 (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (7 pointers = 0x38 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoEmSize_c::FxInfoEmSize_c() {
    m_type = 0x1004;
    m_interpInfo.m_numAttribs = 7;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        FxMemPool().GetMem(0x38, 4));
}

// 0x43C57C (D2; D0 at 0x43C590 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoEmSize_c::~FxInfoEmSize_c() {}

// 0x43A994: version is ignored; tail-call into the interp info.
void FxInfoEmSize_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43A99C: only `a` is used, as the interp time; the other
// floats and the flag are ignored. Values map interleaved:
// [0]=radius, [1/3/5]=sizeMin.x/y/z, [2/4/6]=sizeMax.x/y/z.
void FxInfoEmSize_c::GetValue(float a, float, float, float,
                              uint8, void* out) {
    float values[7];
    m_interpInfo.GetVal(values, a);
    auto* info = static_cast<EmissionInfo_t*>(out);
    info->radius = values[0];
    info->sizeMin.x = values[1];
    info->sizeMax.x = values[2];
    info->sizeMin.y = values[3];
    info->sizeMax.y = values[4];
    info->sizeMin.z = values[5];
    info->sizeMax.z = values[6];
}
