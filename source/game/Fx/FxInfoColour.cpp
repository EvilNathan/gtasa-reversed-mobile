#include "FxInfoColour.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoColour_c — see FxInfoColour.h. Reimplemented from the
// arm64 disassembly at 0x43BBE0..0x43BCB8 and
// 0x43CAD4..0x43CB1C of the locked target. Status: reversed,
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

// fcvtzs (float -> int32) + strb: truncate toward zero, NaN
// becomes 0, out-of-range saturates, then keep the low byte
// (TERAMATI at 0x43BC78..0x43BCA4). A plain C++ cast would be
// UB for NaN / out-of-range inputs.
uint8 TruncToByte(float value) {
    int32 truncated;
    if (!(value >= -2147483648.0f)) {
        // NaN also lands here; fcvtzs gives 0 for NaN and
        // INT32_MIN for anything below the range.
        truncated = (value == value) ? INT32_MIN : 0;
    } else if (value >= 2147483648.0f) {
        truncated = INT32_MAX;
    } else {
        truncated = static_cast<int32>(value);
    }
    return static_cast<uint8>(truncated);
}
} // namespace

// 0x43BBE0 (C1/C2): m_interpInfo is constructed first (zeroes
// m_looped/m_times/m_keys), then type/attribs are set and the
// m_keys array (4 pointers = 0x20 bytes, align 4) is taken
// from the global pool. m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised (TERAMATI).
FxInfoColour_c::FxInfoColour_c() {
    m_type = 0x4001;
    m_interpInfo.m_numAttribs = 4;
    m_interpInfo.m_keys =
        reinterpret_cast<uint16**>(FxMemPool().GetMem(0x20, 4));
}

// 0x43CAD4 (D2; D0 at 0x43CAE8 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoColour_c::~FxInfoColour_c() {}

// 0x43BC40: version is ignored; tail-call into the interp info.
void FxInfoColour_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43BC48: the interp time is a / d when m_timeModeParticle
// == 0, else b (fcsel eq, TERAMATI; computed unconditionally,
// then selected). `c` and
// `flag` are never used (TERAMATI). Only colour (out+0..3) is
// written, each channel truncated then wrapped to a byte.
void FxInfoColour_c::GetValue(float a, float b, float, float d,
                              uint8, void* out) {
    const float ratio = a / d;
    const float time = (m_timeModeParticle == 0) ? ratio : b;
    float values[4];
    m_interpInfo.GetVal(values, time);
    auto* info = static_cast<RenderInfo_t*>(out);
    info->colour.r = TruncToByte(values[0]);
    info->colour.g = TruncToByte(values[1]);
    info->colour.b = TruncToByte(values[2]);
    info->colour.a = TruncToByte(values[3]);
}
