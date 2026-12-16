#include "FxInfoFloat.h"

// FxInfoFloat_c — see FxInfoFloat.h. Reimplemented from the
// arm64 disassembly at 0x43BB38..0x43BB8C and
// 0x43CA44..0x43CA8C of the locked target. Status: reversed,
// NOT verified on device.

// 0x43BB38 (C1/C2): m_interpInfo is constructed by the member
// initialiser order; m_timeModeParticle and
// m_interpInfo.m_numKeys stay uninitialised and, with 0
// attribs, no m_keys pool allocation happens (TERAMATI).
FxInfoFloat_c::FxInfoFloat_c() {
    m_type = 0x2200;
    m_interpInfo.m_numAttribs = 0;
}

// 0x43CA44 (D2) / 0x43CA58 (D0): empty; m_interpInfo's dtor
// runs implicitly, pool memory is not freed.
FxInfoFloat_c::~FxInfoFloat_c() {}

// 0x43BB78: `version` ignored (TERAMATI); forwarded even
// though m_numAttribs is 0.
void FxInfoFloat_c::Load(unsigned long long file, int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43BB80: a/b/c/d/flag ignored; only
// MovementInfo_t::hasFloatInfo (+0x28) is set to 1.
void FxInfoFloat_c::GetValue(float a, float b, float c, float d,
                             uint8 flag, void* out) {
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    (void)flag;
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    info->hasFloatInfo = 1;
}
