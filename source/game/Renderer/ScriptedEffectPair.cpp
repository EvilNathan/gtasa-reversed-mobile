#include "ScriptedEffectPair.h"

// CScriptedEffectPair -- see ScriptedEffectPair.h. All 5
// ledger rows (3 unique functions) from the arm64
// disassembly of the locked target build. No external
// calls in any of them (TERAMATI). Status: reversed, NOT
// yet verified.

namespace {

// Shared Flush/ctor body: the two originals are
// byte-identical (0x6C09F8 vs 0x6C0A14, TERAMATI). The
// original stores -1 over SEVEN ints (one 32-bit store
// at 0x1C, 64-bit stores covering 0x00..0x17) and a zero
// byte at 0x20; m_iPartnerTask2 at 0x18 and the pad bytes
// at 0x21..0x23 are never touched (TERAMATI device A/B
// wave15 save_w15_0/save_w15_19: first diff @24 orig=00
// rev=ff), so they are not written here either.
void FlushPair(CScriptedEffectPair& pair) {
    pair.m_iEffect1 = -1;
    pair.m_iWaitingTask1 = -1;
    pair.m_iPartnerTask1 = -1;
    pair.m_iPartnerUseMode1 = -1;
    pair.m_iEffect2 = -1;
    pair.m_iWaitingTask2 = -1;
    pair.m_iPartnerUseMode2 = -1;
    pair.m_bUsePartnerImmediately = false;
}

} // namespace

// 0x6C09F8 (C1/C2)
CScriptedEffectPair::CScriptedEffectPair() { FlushPair(*this); }

// 0x6C0A14
void CScriptedEffectPair::Flush() { FlushPair(*this); }

// 0x6C0A30 (D1/D2): bare ret in the original.
CScriptedEffectPair::~CScriptedEffectPair() {}
