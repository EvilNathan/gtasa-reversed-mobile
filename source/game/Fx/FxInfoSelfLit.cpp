#include "FxInfoSelfLit.h"

// FxInfoSelfLit_c — see FxInfoSelfLit.h. Reimplemented from
// the arm64 disassembly at 0x43C324..0x43C374 and
// 0x43CD5C..0x43CDA4 of the locked target.
// Status: reversed, NOT verified on device.

// 0x43C324 (C1/C2): m_interpInfo is constructed first (member
// order), then m_type/m_numAttribs are set. No m_keys pool
// allocation (attribs 0); m_timeModeParticle is left
// uninitialised.
FxInfoSelfLit_c::FxInfoSelfLit_c() {
    m_type = 0x4200;
    m_interpInfo.m_numAttribs = 0;
}

// 0x43CD5C (D2) / 0x43CD70 (D0): only m_interpInfo is
// destroyed; nothing is freed.
FxInfoSelfLit_c::~FxInfoSelfLit_c() {}

// 0x43C364: bare `ret`; file and version are ignored and
// m_interpInfo.Load is never called.
void FxInfoSelfLit_c::Load(unsigned long long, int32) {}

// 0x43C368: a/b/c/d/flag and `this` are ignored; only
// RenderInfo_t::isSelfLit (out+0x37) is set to 1.
void FxInfoSelfLit_c::GetValue(float, float, float, float, uint8,
                               void* out) {
    RenderInfo_t* info = static_cast<RenderInfo_t*>(out);
    info->isSelfLit = 1;
}
