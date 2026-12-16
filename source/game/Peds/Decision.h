#pragma once

#include "../../core/Types.h"

// CDecision — original decl Peds/PedIntelligence.h:886 (DWARF,
// size 0x3C), bodies in Peds/PedIntelligence.cpp. All 9 ledger
// rows for this class are reimplemented in Decision.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified on
// device. Claims TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICT for coordinator dedupe: Peds/DecisionMakerTypes.h
// already defines CDecision (and CDecisionMaker) with this exact
// layout/member names, because CDecisionMakerTypes holds them by
// value and no canonical header existed. This header is the
// canonical home now; including both headers in one TU is a
// redefinition error until the coordinator removes the CDecision
// definition from DecisionMakerTypes.h and includes this header
// there instead. Layout below is pinned identical to that
// definition (m_tasks/m_probs/m_bools, offsets 0x00/0x18/0x30).
// Knock-on: tests/test_decision_maker_types.cpp strong-stubs
// CDecision::operator=/Add/MakeDecision; those are reversed now,
// so its stubs should become weak when deduped.

class CDecision {
public:
    int32 m_tasks[6];     // 0x00 eTaskType[6] in DWARF
    uint8 m_probs[6][4];  // 0x18
    bool m_bools[6][2];   // 0x30

    CDecision(); // 0x5B93DC C1/C2
    void SetDefault(); // 0x5B9408
    // 0x5B9434 — 4th argument never read (TERAMATI).
    void Set(int32* tasks, float (*probs)[4], int32 (*bools)[2],
             float (*unused)[6]);
    void Add(int32 task, float* probs, int32* bools); // 0x5B9508
    void From(const CDecision& src);                  // 0x5B96FC
    // 0x5B9850 — parameter roles INFERENSI from the disassembly
    // and the CDecisionMakerTypes call sites: probs column is
    // sourceType (unchecked), bools column is inVehicle, the
    // next three ints exclude matching tasks, the last is a
    // preferred task chosen deterministically when present.
    void MakeDecision(int32 sourceType, bool inVehicle,
                      int32 excludeA, int32 excludeB,
                      int32 excludeC, int32 preferredTask,
                      int16& taskType,
                      int16& facialTaskType) const;
    bool HasResponse() const;                 // 0x5B9D54
    CDecision& operator=(const CDecision&);   // 0x5BF870
};

VALIDATE_SIZE(CDecision, 0x3C);
VALIDATE_OFFSET(CDecision, m_tasks, 0x0);
VALIDATE_OFFSET(CDecision, m_probs, 0x18);
VALIDATE_OFFSET(CDecision, m_bools, 0x30);
