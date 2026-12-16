#pragma once

#include "../../core/Types.h"

// CDecisionSimple — original decl Peds/PedIntelligence.h:947
// (DWARF, size 0x34), bodies in Peds/PedIntelligence.cpp. All 3
// ledger rows for this class are reimplemented in
// DecisionSimple.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT verified on device. Claims TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF also declares a default ctor (line 951), copy ctor
// (961), dtor (966) and operator= (968), but none has a ledger
// symbol in this build (inlined/defaulted); they are not
// declared here and their bodies are BELUM TERBUKTI. No vtable:
// the class is non-polymorphic (TERAMATI, no _ZTV symbol).
//
// m_probs holds cumulative normalised probabilities after Set
// (see DecisionSimple.cpp), not the raw byte weights.

class CDecisionSimple {
public:
    int32 m_tasks[6]; // 0x00 eTaskType[6] in DWARF
    float m_probs[6]; // 0x18 cumulative, normalised
    int32 m_iSize;    // 0x30

    // 0x5B9BFC — size is stored unchecked: >6 overruns the
    // arrays (quirk TERAMATI), <1 stores only m_iSize.
    void Set(int32* tasks, uint8* probs, int32 size);
    // 0x5B9DA8 — six 200 tasks, cumulative probs all 1.0f.
    void SetDefault();
    // 0x5B9C7C — parameter roles INFERENSI from the
    // disassembly: preferredTask is chosen deterministically
    // when present (except -1, and except when its low 16 bits
    // are 200, which falls through to the random pick; quirks
    // TERAMATI), otherwise a rand()-weighted pick over the
    // cumulative m_probs. taskType/index are always
    // overwritten (200 / -1 when nothing is picked).
    void MakeDecision(int32 preferredTask, int16& taskType,
                      int32& index) const;
};

VALIDATE_SIZE(CDecisionSimple, 0x34);
VALIDATE_OFFSET(CDecisionSimple, m_tasks, 0x0);
VALIDATE_OFFSET(CDecisionSimple, m_probs, 0x18);
VALIDATE_OFFSET(CDecisionSimple, m_iSize, 0x30);
