#include "FxInfoColourBright.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoColourBright_c — see FxInfoColourBright.h.
// Reimplemented from the arm64 disassembly at
// 0x43C374..0x43C460 and 0x43CDA4..0x43CE0C of the locked
// target. Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h (which pulls in duplicate FxSystem.h types) is
// not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

namespace {
FxMemoryPool_c& FxMemPool() {
    return *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
}

// fcvtzu (float -> uint32) + strb: truncate toward zero, NaN
// and negatives become 0, out-of-range saturates to
// UINT32_MAX, then keep the low byte (TERAMATI at
// 0x43C40C..0x43C444). A plain C++ cast would be UB for NaN /
// out-of-range inputs.
uint8 TruncToByteUnsigned(float value) {
    uint32 truncated;
    if (!(value > 0.0f)) {
        // NaN, negatives and zero all land here; fcvtzu
        // gives 0 for every one of them.
        truncated = 0;
    } else if (value >= 4294967296.0f) {
        truncated = UINT32_MAX;
    } else {
        truncated = static_cast<uint32>(value);
    }
    return static_cast<uint8>(truncated);
}
} // namespace

// 0x43C374 (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (5 pointers = 0x28 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoColourBright_c::FxInfoColourBright_c() {
    m_type = 0x4400;
    m_interpInfo.m_numAttribs = 5;
    m_interpInfo.m_keys =
        reinterpret_cast<uint16**>(FxMemPool().GetMem(0x28, 4));
}

// 0x43CDA4 (D2; D0 at 0x43CDB8 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoColourBright_c::~FxInfoColourBright_c() {}

// 0x43C3D4: version is ignored; tail-call into the interp info.
void FxInfoColourBright_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43C3DC: the interp time is a / d when
// m_timeModeParticle == 0, else b (ratio computed
// unconditionally, then selected by fcsel eq). `c` and `flag`
// are never used (TERAMATI). colour (out+0..3), colour2.a
// (out+7) and colId = 2 (out+8) are written; each channel is
// truncated unsigned then wrapped to a byte.
void FxInfoColourBright_c::GetValue(float a, float b, float,
                                    float d, uint8, void* out) {
    const float ratio = a / d;
    const float time = (m_timeModeParticle == 0) ? ratio : b;
    float values[5];
    m_interpInfo.GetVal(values, time);
    auto* info = static_cast<RenderInfo_t*>(out);
    info->colour.r = TruncToByteUnsigned(values[0]);
    info->colour.g = TruncToByteUnsigned(values[1]);
    info->colour.b = TruncToByteUnsigned(values[2]);
    info->colour.a = TruncToByteUnsigned(values[3]);
    info->colour2.a = TruncToByteUnsigned(values[4]);
    info->colId = 2;
}
