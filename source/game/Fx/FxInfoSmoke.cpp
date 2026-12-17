#include "FxInfoSmoke.h"

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoSmoke_c — see FxInfoSmoke.h. Reimplemented from the
// arm64 disassembly at 0x43C460..0x43C534 and
// 0x43CDEC..0x43CE34 of the locked target.
// Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included. Same pattern as FxInfoManager.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

namespace {

// fcvtzs w, s + strb in the original: truncate toward zero to
// int32 with saturation (NaN -> 0, huge -> INT32_MAX, very
// negative -> INT32_MIN), then keep only the low byte, so
// in-range values wrap modulo 256 (128 -> -128, -257 -> -1).
int8 SmokeTypeByte(float value) {
    if (!(value == value)) { // NaN
        return 0;
    }
    if (value >= 2147483648.0f) { // 2^31: saturates to INT32_MAX
        return static_cast<int8>(0xFF);
    }
    if (value <= -2147483648.0f) { // saturates to INT32_MIN
        return 0;
    }
    return static_cast<int8>(
        static_cast<uint8>(static_cast<int32>(value)));
}

} // namespace

// 0x43C460 (C1/C2): m_interpInfo is constructed first (member
// order), then m_type/m_numAttribs are set and m_keys is
// pool-allocated (0x40 bytes, align 4, unchecked).
// m_timeModeParticle is left uninitialised.
FxInfoSmoke_c::FxInfoSmoke_c() {
    m_type = 0x8001;
    m_interpInfo.m_numAttribs = 8;
    FxMemoryPool_c& pool =
        *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
    m_interpInfo.m_keys =
        reinterpret_cast<uint16**>(pool.GetMem(0x40, 4));
}

// 0x43CDEC (D2) / 0x43CE00 (D0): only m_interpInfo is
// destroyed; the pool-allocated m_keys array is not freed.
FxInfoSmoke_c::~FxInfoSmoke_c() {}

// 0x43C4C0: tail call; `version` is ignored.
void FxInfoSmoke_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43C4C8: c and flag are ignored. The interp time is a / d
// when m_timeModeParticle == 0, else b (the division happens
// unconditionally in the original). v0 -> smokeType (fcvtzs +
// low byte), v1..v7 copied raw to smokeRed..smokeTime.
void FxInfoSmoke_c::GetValue(float a, float b, float, float d,
                             uint8, void* out) {
    const float ratio = a / d;
    // fcsel eq: ratio when timeMode==0 (wave-2 fix; was inverted).
    const float time = m_timeModeParticle == 0 ? ratio : b;
    float values[8];
    m_interpInfo.GetVal(values, time);
    RenderInfo_t* info = static_cast<RenderInfo_t*>(out);
    info->smokeType = SmokeTypeByte(values[0]);
    info->smokeRed = values[1];
    info->smokeGreen = values[2];
    info->smokeBlue = values[3];
    info->smokeAlpha = values[4];
    info->smokeBright = values[5];
    info->smokeSize = values[6];
    info->smokeTime = values[7];
}
