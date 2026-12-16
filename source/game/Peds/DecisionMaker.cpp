// CDecisionMaker body — see DecisionMaker.h. Address is the
// locked arm64 build (SHA-256 12527bfd...c6af11); status
// reversed, not verified. TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.

#include "DecisionMaker.h"

// Reversed CDecision bodies (Decision.cpp), reached through
// asm labels because Decision.h cannot be included alongside
// DecisionMakerTypes.h yet (see header note). The constructor
// call site in the original resolves through the PLT/GOT to
// the C1 symbol (GOT slot 0x847028), not C2, even though
// these are member subobjects; C1 and C2 share one body at
// 0x5B93DC (TERAMATI).
void Decision_Ctor(CDecision* decision)
    asm("_ZN9CDecisionC1Ev");
void Decision_SetDefault(CDecision* decision)
    asm("_ZN9CDecision10SetDefaultEv");

// 0x3F8684 (376 bytes, weak symbol, C2 only — no C1 in nm).
// Two passes over all 41 decisions, quirk preserved: first
// every element is constructed (compiler-unrolled calls at
// offsets 0x00, 0x3C, ..., 0x960 in the original; the explicit
// loop here stands in for the member-array construction that
// the DecisionMakerTypes.h CDecision definition, lacking a
// declared constructor, cannot emit — see header note), then
// a second loop calls CDecision::SetDefault on each element
// again (offset loop until 0x99C in the original), even though
// the CDecision constructor already defaults the element
// identically. Nothing else is touched: no vtable (the class
// has none), no other member exists.
CDecisionMaker::CDecisionMaker() {
    for (int32 i = 0; i < 41; ++i)
        Decision_Ctor(&m_decisions[i]);
    for (int32 i = 0; i < 41; ++i)
        Decision_SetDefault(&m_decisions[i]);
}
