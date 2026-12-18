#include "ScriptedEffectPairs.h"

#include <cstring>

// CScriptedEffectPairs -- see ScriptedEffectPairs.h. All 6
// ledger rows (4 unique functions) from the arm64
// disassembly of the locked target build. No external
// calls in any of them (TERAMATI). Status: reversed, NOT
// yet verified.

namespace {

// Shared Flush/ctor body: the two originals are
// byte-identical (0x6C09A0 vs 0x6C0A34, TERAMATI). Pad
// bytes untouched; m_iNoOfPairs stored last, as there.
void FlushPairs(CScriptedEffectPairs& pairs) {
    for (CScriptedEffectPair& pair : pairs.m_pairs) {
        pair.m_iEffect1 = -1;
        pair.m_iWaitingTask1 = -1;
        pair.m_iPartnerTask1 = -1;
        pair.m_iPartnerUseMode1 = -1;
        pair.m_iEffect2 = -1;
        pair.m_iWaitingTask2 = -1;
        pair.m_iPartnerTask2 = 0; // INFERENSI r17 diff @28 orig=00
        pair.m_iPartnerUseMode2 = -1;
        pair.m_bUsePartnerImmediately = false;
    }
    pairs.m_iNoOfPairs = 0;
}

} // namespace

// 0x6C09A0
void CScriptedEffectPairs::Flush() { FlushPairs(*this); }

// 0x6C0A34 (C1/C2)
CScriptedEffectPairs::CScriptedEffectPairs() {
    FlushPairs(*this);
}

// 0x6C0A8C (D1/D2): bare ret in the original.
CScriptedEffectPairs::~CScriptedEffectPairs() {}

// 0x6C0B9C
void CScriptedEffectPairs::AddPair(
    const CScriptedEffectPair& pair) {
    // Only > 3 is rejected; a negative count indexes before
    // m_pairs, exactly as the original's madd does (quirk).
    if (m_iNoOfPairs > 3)
        return;
    CScriptedEffectPair& dst = *reinterpret_cast<
        CScriptedEffectPair*>(
        reinterpret_cast<char*>(m_pairs) +
        m_iNoOfPairs *
            static_cast<int32>(sizeof(CScriptedEffectPair)));
    dst.m_iEffect1 = pair.m_iEffect1;
    dst.m_iWaitingTask1 = pair.m_iWaitingTask1;
    dst.m_iPartnerTask1 = pair.m_iPartnerTask1;
    dst.m_iPartnerUseMode1 = pair.m_iPartnerUseMode1;
    dst.m_iEffect2 = pair.m_iEffect2;
    dst.m_iWaitingTask2 = pair.m_iWaitingTask2;
    dst.m_iPartnerTask2 = pair.m_iPartnerTask2;
    dst.m_iPartnerUseMode2 = pair.m_iPartnerUseMode2;
    // Bool byte copied verbatim (ldrb/strb), pad bytes not
    // copied at all (TERAMATI).
    std::memcpy(&dst.m_bUsePartnerImmediately,
                &pair.m_bUsePartnerImmediately, 1);
    ++m_iNoOfPairs;
}
