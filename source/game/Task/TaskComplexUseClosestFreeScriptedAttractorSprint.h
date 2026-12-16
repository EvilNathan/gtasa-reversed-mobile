#pragma once

#include "../../core/Types.h"
#include "TaskComplexUseClosestFreeScriptedAttractor.h" // base

// CTaskComplexUseClosestFreeScriptedAttractorSprint --
// original in Task/TaskBasic.h (DWARF decl line 3021,
// size 0x20, public base
// CTaskComplexUseClosestFreeScriptedAttractor). All 4
// ledger symbols reimplemented here/in
// TaskComplexUseClosestFreeScriptedAttractorSprint.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read
// from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 262 (0x106). The ctor is inline-only in the
// original (DWARF TaskBasic.h:3025, no out-of-line ledger
// symbol; inlined into Clone at header line 3035): it
// passes false to the base ctor (whose bool is ignored
// and which sets m_iMoveState=4) and then overwrites
// m_iMoveState with 7, so the inherited
// CreateFirstSubTask builds the sprinting UseEffect
// subtask. No members of its own; layout is the base
// layout (m_iMoveState at 0x18, pad 0x1C untouched).
//
// Quirks kept (TERAMATI): Clone ignores the source
// object's m_iMoveState entirely -- the clone always
// sprints (7) even if the source was mutated. Serialize
// saves the virtual GetTaskType() and only then checks
// it against 262, calling GetTaskType() a third time for
// the error argument.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - Base class and CTaskComplex come from
//   TaskComplexUseClosestFreeScriptedAttractor.h /
//   TaskComplexFollowNodeRoute.h; the identical
//   CTaskComplex copy in TaskManager.h must not be
//   included in the same TU.

class CTaskComplexUseClosestFreeScriptedAttractorSprint
    : public CTaskComplexUseClosestFreeScriptedAttractor {
public:
    // Inline in the original; see header note.
    CTaskComplexUseClosestFreeScriptedAttractorSprint()
        : CTaskComplexUseClosestFreeScriptedAttractor(false) {
        m_iMoveState = 7;
    }
    // Weak in the original (header-defined); defined weak
    // out-of-line in the .cpp. The defaulted dtor also
    // emits D1/D2, which the target folds into the base
    // D2 (integration conflict, as in the Run sibling).
    ~CTaskComplexUseClosestFreeScriptedAttractorSprint()
        override; // D0 0x45A6DC
    CTask* Clone() const override;      // 0x45A700
    int32 GetTaskType() const override; // 0x45A748, 262
    void Serialize() override;          // 0x45A750
};
VALIDATE_SIZE(CTaskComplexUseClosestFreeScriptedAttractorSprint,
              0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseClosestFreeScriptedAttractorSprint,
                m_iMoveState, 0x18);
#pragma GCC diagnostic pop
