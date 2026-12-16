#include "FxInfoUnderwater.h"

// FxInfoUnderwater_c — see FxInfoUnderwater.h. Reimplemented
// from the arm64 disassembly at 0x43BB8C..0x43BBE0 and
// 0x43CA8C..0x43CAD4 of the locked target.
// Status: reversed, NOT verified on device.

// 0x43BB8C (C1/C2): m_interpInfo is constructed first (member
// order), then m_type/m_numAttribs are set. With 0 attribs
// there is no m_keys pool allocation, unlike the siblings.
// m_timeModeParticle is left uninitialised.
FxInfoUnderwater_c::FxInfoUnderwater_c() {
    m_type = 0x2400;
    m_interpInfo.m_numAttribs = 0;
}

// 0x43CA8C (D2) / 0x43CAA0 (D0): only m_interpInfo is
// destroyed; nothing was pool-allocated, nothing is freed.
FxInfoUnderwater_c::~FxInfoUnderwater_c() {}

// 0x43BBCC: tail call; `version` is ignored. Forwarded even
// though m_numAttribs is 0.
void FxInfoUnderwater_c::Load(unsigned long long file, int32) {
    m_interpInfo.Load(file);
}

// 0x43BBD4: `this` and a/b/c/d/flag are all ignored; byte 1
// is stored unconditionally at out+0x29
// (MovementInfo_t::hasUnderwaterInfo). Nothing else in `out`
// is touched and the interp info is never read.
void FxInfoUnderwater_c::GetValue(float, float, float, float,
                                  uint8, void* out) {
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    info->hasUnderwaterInfo = 1;
}
