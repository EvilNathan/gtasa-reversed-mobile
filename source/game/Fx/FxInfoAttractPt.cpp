#include "FxInfoAttractPt.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoAttractPt_c — see FxInfoAttractPt.h. Reimplemented
// from the arm64 disassembly at 0x43B258..0x43B3A8 and
// 0x43C894..0x43C8DC of the locked target. Status: reversed,
// NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only
// its FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as
// FxInfoManager.cpp).
extern uint8 g_fxMan[] asm("g_fxMan");

// RenderWare vector helpers (0x282104 / 0x281F68, external,
// not reversed in this TU). Return value of RwV3dNormalize is
// ignored by the original; its type is INFERENSI (not in the
// mangling).
float RwV3dLength(const RwV3d* vec);
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);

// 0x43B258 (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoAttractPt_c::FxInfoAttractPt_c() {
    m_type = 0x2008;
    m_interpInfo.m_numAttribs = 4;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100)
            ->GetMem(0x20, 4));
}

// 0x43C894 (D2) / 0x43C8A8 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoAttractPt_c::~FxInfoAttractPt_c() {}

// 0x43B2B8: `version` ignored (TERAMATI).
void FxInfoAttractPt_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43B2C0: `flag` ignored; only MovementInfo_t::vel is ever
// written, and only when the distance to the attract point
// exceeds 0.1f. QUIRK (TERAMATI): the scale uses values[0]
// (the point's x), values[3] is never read.
void FxInfoAttractPt_c::GetValue(float a, float b, float c, float d,
                                 uint8 flag, void* out) {
    (void)flag;
    const float ratio = a / d; // computed unconditionally
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[4]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    RwV3d diff;
    diff.x = values[0] - info->pos.x;
    diff.y = values[1] - info->pos.y;
    diff.z = values[2] - info->pos.z;
    const float len = RwV3dLength(&diff);
    if (len > 0.0f)
        RwV3dNormalize(&diff, &diff);
    if (len > 0.1f) {
        const float scale = values[0] * c;
        info->vel.x += diff.x * scale;
        info->vel.y += diff.y * scale;
        info->vel.z += diff.z * scale;
    }
}
