#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexWaitAtAttractor -- original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:1843, size 0x28; Clone and
// GetTaskType were header-defined there, DWARF call line 1850).
// All 10 ledger symbols (8 distinct addresses; C1/C2 and D1/D2
// share bodies) reimplemented in
// TaskComplexWaitAtAttractor.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 234 (0xEA). A ped that arrived at an attractor but
// is not at the head of its queue waits with this task (call
// site TERAMATI in Peds/PedAttractor.cpp: the int argument is
// CPedAttractor::GetQueueSlot(ped)). CreateFirstSubTask always
// builds a CTaskSimpleStandStill(10000, false, false, 8.0f),
// inline-constructed; CreateNextSubTask always returns nullptr,
// so the wait ends only when the task is replaced/aborted from
// outside (INFERENSI from the two bodies).
//
// Quirks kept (TERAMATI): m_pAttractor and m_iSlot are stored
// and cloned but never read by any function of this class --
// CreateFirstSubTask ignores the ped, the attractor and the
// slot entirely (the stand-still duration is the literal
// 10000, not derived from the slot), and CreateNextSubTask
// does no attractor-manager bookkeeping at all. There is no
// MakeAbortable override: vtable slot 7 is
// CTaskComplex::MakeAbortable (vtable relocations TERAMATI).
// The inline stand-still construction writes the two bools
// with one strh and, like the out-of-line
// CTaskSimpleStandStill ctor, leaves the padding at
// +0x22..+0x23 (and this class's own +0x24..+0x27) untouched.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU); CTask/CTaskSimple from TaskAttack.h via it.
// - CPed/CPedAttractor are forward-declared only (the complete
//   CPedAttractor is in Peds/PedAttractorManager.h, not
//   included to avoid its include web; this class never
//   dereferences it). Peds/PedAttractor.cpp still constructs
//   this class through a local asm-label stand-in with the
//   same size/arguments; replace it with this header at
//   dedupe. The inline-constructed subtask gets its vtable
//   pointer from a weak extern reference to the original
//   vtable symbol, so host tests link without stubbing it.
// - Member names are INFERENSI (m_pAttractor as in
//   CTaskComplexGoToAttractor, m_iSlot from the queue-slot
//   argument); the exact DWARF member names are BELUM
//   TERBUKTI. Offsets/types are TERAMATI.

class CPed;
class CPedAttractor;

class CTaskComplexWaitAtAttractor : public CTaskComplex {
public:
    // Parameter names INFERENSI from the call site / member
    // destinations (TERAMATI stores); DWARF leaves them
    // unnamed.
    CTaskComplexWaitAtAttractor(CPedAttractor* attractor,
                                int32 slot); // 0x5F4260 (C1/C2)
    ~CTaskComplexWaitAtAttractor() override; // 0x5F42A8 / D0 0x5F42AC

    CTask* Clone() const override;      // 0x5FBF38
    int32 GetTaskType() const override; // 0x5FBF90, returns 234
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F42D0
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F42D8
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F4330

public: // protected in the original (INFERENSI, as siblings)
    CPedAttractor* m_pAttractor; // 0x18
    int32 m_iSlot;               // 0x20
    uint8 m_pad24[4];            // 0x24
};
VALIDATE_SIZE(CTaskComplexWaitAtAttractor, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWaitAtAttractor, m_pAttractor, 0x18);
VALIDATE_OFFSET(CTaskComplexWaitAtAttractor, m_iSlot, 0x20);
#pragma GCC diagnostic pop
