#include "FxInfoSpriteRect.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoSpriteRect_c — see FxInfoSpriteRect.h. Reimplemented
// from the arm64 disassembly at 0x43BDAC..0x43BE5C and
// 0x43CB64..0x43CBAC of the locked target. Status: reversed,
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

// 0x43BDAC (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (4 pointers = 0x20 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoSpriteRect_c::FxInfoSpriteRect_c() {
    m_type = 0x4004;
    m_interpInfo.m_numAttribs = 4;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        FxMemPool().GetMem(0x20, 4));
}

// 0x43CB64 (D2; D0 at 0x43CB78 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoSpriteRect_c::~FxInfoSpriteRect_c() {}

// 0x43BE0C: version is ignored; tail-call into the interp info.
void FxInfoSpriteRect_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43BE14: interp time is a / d when m_timeModeParticle is
// zero, else b (the division is computed either way); c
// and the flag are ignored. The 4 values land in
// RenderInfo_t::spriteRect, nothing else is touched.
void FxInfoSpriteRect_c::GetValue(float a, float b, float,
                                  float d, uint8, void* out) {
    float values[4];
    const float ratio = a / d;
    // fcsel eq: ratio when timeMode==0 (wave-2 fix; was inverted).
    m_interpInfo.GetVal(values,
                        m_timeModeParticle == 0 ? ratio : b);
    auto* info = static_cast<RenderInfo_t*>(out);
    info->spriteRect.x = values[0];
    info->spriteRect.y = values[1];
    info->spriteRect.z = values[2];
    info->spriteRect.w = values[3];
}
