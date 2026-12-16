#include "FxInfoDir.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoDir_c — see FxInfoDir.h. Reimplemented from the arm64
// disassembly at 0x43C080..0x43C164 and 0x43CC84..0x43CCD0 of
// the locked target. Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h (which pulls in duplicate FxSystem.h types) is
// not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

// RwV3dLength (RenderWare, 0x282104, external); declared the
// same way as in Animation/CutsceneMgr.cpp and Peds/IKChain.cpp.
float RwV3dLength(const RwV3d* vec) asm("_Z11RwV3dLengthPK5RwV3d");

namespace {
FxMemoryPool_c& FxMemPool() {
    return *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
}
} // namespace

// 0x43C080 (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (3 pointers = 0x18 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoDir_c::FxInfoDir_c() {
    m_type = 0x4040;
    m_interpInfo.m_numAttribs = 3;
    m_interpInfo.m_keys = reinterpret_cast<float**>(
        FxMemPool().GetMem(0x18, 4));
}

// 0x43CC84 (D2; D0 at 0x43CC98 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoDir_c::~FxInfoDir_c() {}

// 0x43C0E0: version is ignored; tail-call into the interp info.
void FxInfoDir_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43C0E8: interp time is a/d when m_timeModeParticle is 0,
// else b; c and flag are ignored. The 3 values land verbatim
// in RenderInfo_t::dirVec, hasDir is set, and useVel is set
// (never cleared) only when the direction length is < 0.001f.
void FxInfoDir_c::GetValue(float a, float b, float, float d,
                           uint8, void* out) {
    float values[3];
    m_interpInfo.GetVal(values,
                        m_timeModeParticle == 0 ? a / d : b);
    auto* info = static_cast<RenderInfo_t*>(out);
    info->hasDir = 1;
    info->dirVec.x = values[0];
    info->dirVec.y = values[1];
    info->dirVec.z = values[2];
    if (RwV3dLength(&info->dirVec) < 0.001f)
        info->useVel = 1;
}
