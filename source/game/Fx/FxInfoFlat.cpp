#include "FxInfoFlat.h"

#include "../Maths/Matrix.h" // RwMatrixUpdate declaration
#include "FxMemoryPool.h"    // canonical FxMemoryPool_c owner

// FxInfoFlat_c — see FxInfoFlat.h. Reimplemented from the
// arm64 disassembly at 0x43BF80..0x43C080 and
// 0x43CC3C..0x43CC84 of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// its FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// 0x43BF80 (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoFlat_c::FxInfoFlat_c() {
    m_type = 0x4020;
    m_interpInfo.m_numAttribs = 9;
    m_interpInfo.m_keys = reinterpret_cast<float**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x48, 4));
}

// 0x43CC3C (D2) / 0x43CC50 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoFlat_c::~FxInfoFlat_c() {}

// 0x43BFE0: `version` ignored (TERAMATI).
void FxInfoFlat_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43BFE8: interp time is a / d when m_timeModeParticle is
// 0, else b; c and flag are ignored. Only isFlat and
// flatMat.right/up/at of `out` are written, then
// RwMatrixUpdate(&flatMat) runs (result ignored).
void FxInfoFlat_c::GetValue(float a, float b, float c, float d,
                            uint8 flag, void* out) {
    (void)c;
    (void)flag;
    const float ratio = a / d; // computed either way (TERAMATI)
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[9]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);
    RenderInfo_t* info = static_cast<RenderInfo_t*>(out);
    info->isFlat = 1;
    info->flatMat.right.x = values[0];
    info->flatMat.right.y = values[1];
    info->flatMat.right.z = values[2];
    info->flatMat.up.x = values[3];
    info->flatMat.up.y = values[4];
    info->flatMat.up.z = values[5];
    info->flatMat.at.x = values[6];
    info->flatMat.at.y = values[7];
    info->flatMat.at.z = values[8];
    RwMatrixUpdate(&info->flatMat);
}
