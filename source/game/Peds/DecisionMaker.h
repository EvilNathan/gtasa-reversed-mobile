#pragma once

#include "DecisionMakerTypes.h"

// CDecisionMaker — original decl Peds/PedIntelligence.h:1002
// (DWARF, size 0x99C, MAX_NUM_DECISIONS = 41 at line 1008,
// m_decisions CDecision[41] at offset 0, line 1093). The single
// ledger row for this class, the default constructor at
// 0x3F8684, is reimplemented in DecisionMaker.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified
// on device. Claims TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Ponytail / conflict for coordinator dedupe: the class itself
// is already defined in DecisionMakerTypes.h (which holds it
// by value) and is reused here, not duplicated. That header's
// CDecision definition declares neither its constructor nor
// SetDefault, and Decision.h (the canonical CDecision home,
// where both are declared and reversed) cannot be included
// alongside it yet (redefinition). DecisionMaker.cpp therefore
// reaches the reversed CDecision constructor/SetDefault
// through asm-labelled declarations, the same pattern as
// DecisionMakerTypesFileLoader.cpp. When the coordinator
// dedupes CDecision into DecisionMakerTypes.h, the explicit
// per-element constructor loop in DecisionMaker.cpp must be
// removed: member-array construction then emits those calls
// itself, and keeping the loop would construct every element
// twice (final state unchanged, call count wrong).
//
// DWARF also declares a copy constructor (line 1020),
// ~CDecisionMaker, operator=, ClearDecisions, AddDecision,
// FlushDecision, AddEventResponse, SetDefault, HasResponse,
// From and MakeDecision, but none has a ledger symbol in this
// build (only _ZN14CDecisionMakerC2Ev exists in nm; the rest
// are inlined or dead). They are not declared here; their
// bodies are BELUM TERBUKTI. The SetDefault loop in the
// constructor body may be CDecisionMaker::SetDefault inlined
// (INFERENSI); the per-element CDecision::SetDefault calls
// themselves are TERAMATI.

VALIDATE_SIZE(CDecisionMaker, 0x99C);
VALIDATE_OFFSET(CDecisionMaker, m_decisions, 0x0);
