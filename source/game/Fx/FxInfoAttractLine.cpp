#include "FxInfoAttractLine.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoAttractLine_c — see FxInfoAttractLine.h.
// Reimplemented from the arm64 disassembly at
// 0x43B3A8..0x43B544 and 0x43C8DC..0x43C924 of the locked
// target. Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h (which pulls in duplicate FxSystem.h types) is
// not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

// RenderWare vector helpers (0x282104 / 0x281F68); declared
// locally with asm labels, same pattern as FxSystem.cpp.
float RwV3dLength(const RwV3d* vec) asm("_Z11RwV3dLengthPK5RwV3d");
float RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");

namespace {
FxMemoryPool_c& FxMemPool() {
    return *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
}
} // namespace

// 0x43B3A8 (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (7 pointers = 0x38 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoAttractLine_c::FxInfoAttractLine_c() {
    m_type = 0x2010;
    m_interpInfo.m_numAttribs = 7;
    m_interpInfo.m_keys = reinterpret_cast<int16**>(
        FxMemPool().GetMem(0x38, 4));
}

// 0x43C8DC (D2; D0 at 0x43C8F0 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoAttractLine_c::~FxInfoAttractLine_c() {}

// 0x43B408: version is ignored; tail-call into the interp info.
void FxInfoAttractLine_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43B410: interp time is a / d when m_timeModeParticle == 0,
// else b (division evaluated either way, as in the original);
// `flag` is ignored. values[0..2]/[3..5] are the line segment
// endpoints, values[6] the strength. pos is projected onto
// the segment (parameter clamped to [0, 1], NaN from a
// degenerate line clamping to 0 via the fmaxnm/fminnm pair);
// vel is pulled toward the closest point by strength * c,
// but only when the distance exceeds 0.1f.
void FxInfoAttractLine_c::GetValue(float a, float b, float c,
                                   float d, uint8, void* out) {
    const float ratio = a / d;
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[7]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);

    auto* info = static_cast<MovementInfo_t*>(out);
    const RwV3d lineDir{values[3] - values[0],
                        values[4] - values[1],
                        values[5] - values[2]};
    // Dot product accumulated in the original's order:
    // y term first, then x, then z (fmadd chain).
    float dot = lineDir.y * (info->pos.y - values[1]);
    dot = lineDir.x * (info->pos.x - values[0]) + dot;
    dot = lineDir.z * (info->pos.z - values[2]) + dot;
    float lenSq = lineDir.y * lineDir.y;
    lenSq = lineDir.x * lineDir.x + lenSq;
    lenSq = lineDir.z * lineDir.z + lenSq;

    // fmaxnm(t, 0) then fminnm(t, 1): NaN becomes 0.
    float t = dot / lenSq;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;

    RwV3d delta{lineDir.x * t + values[0] - info->pos.x,
                lineDir.y * t + values[1] - info->pos.y,
                lineDir.z * t + values[2] - info->pos.z};
    const float length = RwV3dLength(&delta);
    if (length > 0.0f)
        RwV3dNormalize(&delta, &delta);
    if (length > 0.1f) {
        const float scale = values[6] * c;
        info->vel.x += delta.x * scale;
        info->vel.y += delta.y * scale;
        info->vel.z += delta.z * scale;
    }
}
