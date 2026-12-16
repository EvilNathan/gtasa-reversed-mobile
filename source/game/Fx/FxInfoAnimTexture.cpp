#include "FxInfoAnimTexture.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoAnimTexture_c — see FxInfoAnimTexture.h.
// Reimplemented from the arm64 disassembly at
// 0x43C164..0x43C220 and 0x43CCCC..0x43CD14 of the locked
// target. Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// its FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43C164 (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoAnimTexture_c::FxInfoAnimTexture_c() {
    m_type = 0x4080;
    m_interpInfo.m_numAttribs = 1;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x8, 4));
}

// 0x43CCCC (D2) / 0x43CCE0 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoAnimTexture_c::~FxInfoAnimTexture_c() {}

// 0x43C1C4: `version` ignored (TERAMATI).
void FxInfoAnimTexture_c::Load(unsigned long long file,
                               int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43C1CC: time is a / d when m_timeModeParticle == 0, else
// b (the division is evaluated either way, as in the
// original); c and `flag` are ignored and only
// hasAnimTextures/currTexId of `out` are written.
void FxInfoAnimTexture_c::GetValue(float a, float b, float c,
                                   float d, uint8 flag,
                                   void* out) {
    (void)c;
    (void)flag;
    const float ratio = a / d; // computed unconditionally
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[1]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);
    RenderInfo_t* info = static_cast<RenderInfo_t*>(out);
    info->hasAnimTextures = 1;
    info->currTexId =
        static_cast<int8>(static_cast<int32>(values[0]));
}
