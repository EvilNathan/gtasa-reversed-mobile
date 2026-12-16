#include "FxInfoHeatHaze.h"

// FxInfoHeatHaze_c — see FxInfoHeatHaze.h. Reimplemented from
// the arm64 disassembly at 0x43BE5C..0x43BEB0 and
// 0x43CBAC..0x43CBF4 of the locked target.
// Status: reversed, NOT verified on device.

// 0x43BE5C (C1/C2): m_interpInfo is constructed first (member
// order), then m_type is set and m_numAttribs zeroed. No pool
// allocation (0 attribs); m_timeModeParticle is left
// uninitialised.
FxInfoHeatHaze_c::FxInfoHeatHaze_c() {
    m_type = 0x4008;
    m_interpInfo.m_numAttribs = 0;
}

// 0x43CBAC (D2) / 0x43CBC0 (D0): only m_interpInfo is
// destroyed; nothing is freed.
FxInfoHeatHaze_c::~FxInfoHeatHaze_c() {}

// 0x43BE9C: tail call; `version` is ignored. Runs even though
// m_numAttribs is 0.
void FxInfoHeatHaze_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43BEA4: every argument except `out` is ignored and
// m_interpInfo is never consulted; only hasHeatHaze
// (out+0x36) is set to 1.
void FxInfoHeatHaze_c::GetValue(float, float, float, float, uint8,
                                void* out) {
    RenderInfo_t* info = static_cast<RenderInfo_t*>(out);
    info->hasHeatHaze = 1;
}
