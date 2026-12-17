#include "FxInfoColourRange.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoColourRange_c — see FxInfoColourRange.h. Reimplemented
// from the arm64 disassembly at 0x43C220..0x43C324 and
// 0x43CD14..0x43CD5C of the locked target.
// Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

namespace {

// fcvtzu w, s + strb in the original: truncate toward zero to
// uint32 with saturation (negative/NaN -> 0, huge ->
// 0xFFFFFFFF), then keep only the low byte, so in-range values
// above 255 wrap modulo 256.
uint8 ColourByte(float value) {
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 4294967296.0f) { // 2^32: saturates to 0xFFFFFFFF
        return 0xFF;
    }
    return static_cast<uint8>(static_cast<uint32>(value));
}

} // namespace

// 0x43C220 (C1/C2): m_interpInfo is constructed first (member
// order), then m_type/m_numAttribs are set and m_keys is
// pool-allocated (0x38 bytes, align 4, unchecked).
// m_timeModeParticle is left uninitialised.
FxInfoColourRange_c::FxInfoColourRange_c() {
    m_type = 0x4100;
    m_interpInfo.m_numAttribs = 7;
    FxMemoryPool_c& pool =
        *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
    m_interpInfo.m_keys =
        reinterpret_cast<uint16**>(pool.GetMem(0x38, 4));
}

// 0x43CD14 (D2) / 0x43CD28 (D0): only m_interpInfo is
// destroyed; the pool-allocated m_keys array is not freed.
FxInfoColourRange_c::~FxInfoColourRange_c() {}

// 0x43C280: tail call; `version` is ignored.
void FxInfoColourRange_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43C288: c and flag are ignored. The interp time is a / d
// when m_timeModeParticle == 0, else b (the division happens
// unconditionally in the original). Values interleave into
// RenderInfo_t::colour {v0, v2, v4, v6} and colour2
// {v1, v3, v5}; colour2.a is never written. colId is set to 1.
void FxInfoColourRange_c::GetValue(float a, float b, float, float d,
                                   uint8, void* out) {
    const float ratio = a / d;
    // fcsel eq: ratio when timeMode==0 (wave-2 fix; was inverted).
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[7];
    m_interpInfo.GetVal(values, time);
    RenderInfo_t* info = static_cast<RenderInfo_t*>(out);
    info->colour.r = ColourByte(values[0]);
    info->colour.g = ColourByte(values[2]);
    info->colour.b = ColourByte(values[4]);
    info->colour.a = ColourByte(values[6]);
    info->colour2.r = ColourByte(values[1]);
    info->colour2.g = ColourByte(values[3]);
    info->colour2.b = ColourByte(values[5]);
    // colour2.a deliberately untouched (TERAMATI quirk).
    info->colId = 1;
}
