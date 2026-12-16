#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleDuckToggle — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:276, size 0x18). All 10
// ledger rows reimplemented in TaskSimpleDuckToggle.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 1306 (0x51A). m_nToggleType holds
// the nested enum below (DWARF TaskBasic.h:279): AUTO=-1,
// OFF=0, ON=1; the ctor stores any int verbatim and
// ProcessPed treats values outside {-1,0,1} as a no-op
// that still returns true (TERAMATI).
//
// ProcessPed summary (TERAMATI): OFF/AUTO first ask
// CPedIntelligence::GetTaskDuck(false) and, when a duck
// task exists, MakeAbortable(ped, 0, nullptr) it through
// vtable slot 7, then fall into the use-gun anim clear.
// When no such duck exists, AUTO (but not OFF) continues
// into the ON path: the simplest active task is kept
// only if its GetTaskType() is 415 (CTaskSimpleDuck);
// then GetTaskDuck(true) decides — no secondary duck:
// abort the kept task with priority 1 and install a new
// CTaskSimpleDuck(4, 0, -1) as secondary task slot 1;
// secondary duck already control type 4: do nothing;
// otherwise AbortBecauseOfOtherDuck on the kept task,
// SetControlType(4) on the secondary duck, and only if
// that returns false abort it too and install the new
// duck. Every path returns true.
//
// Quirks kept (TERAMATI): GetTaskDuck /
// GetSimplestActiveTask / GetTaskUseGun are each called
// again instead of reusing the checked pointer (up to
// three GetSimplestActiveTask calls in one pass); the
// installed duck is constructed with length 0 and
// shot-whizzing counter -1, not 0xFFFF length; Serialize
// dispatches GetTaskType() virtually three times on the
// error path (twice on success).
//
// CreateTask is declared in DWARF (TaskBasic.h:300) but
// has no out-of-line symbol in the locked build — its
// body is inlined into CTask::CreateTask (case 1306
// reads one int32 and constructs this class, TERAMATI
// in Task.cpp) — so it is declared only, keeping the
// 10 ledger symbols exact.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h.
//   CPed/CEvent are forward-declared there; the .cpp
//   reaches CPed fields by raw offset (each noted).
//   Externals are reached via asm labels with the
//   original mangled names. Task.cpp still constructs
//   this class through an extern C1 label.

class CTaskSimpleDuckToggle : public CTaskSimple {
public:
    enum {
        TOGGLE_DUCK_AUTO = -1,
        TOGGLE_DUCK_OFF = 0,
        TOGGLE_DUCK_ON = 1,
    };

    int32 m_nToggleType; // 0x10
    uint8 m_pad14[4];    // 0x14

    CTaskSimpleDuckToggle(int32 toggleType); // 0x5EFA24 (C1/C2)
    ~CTaskSimpleDuckToggle() override; // 0x5EFA5C / D0 0x5EFA60

    CTask* Clone() const override;      // 0x5FA680
    int32 GetTaskType() const override; // 0x5FA6C8, returns 1306
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FA6D0
    void Serialize() override;        // 0x5FA6D8
    bool ProcessPed(CPed* ped) override; // 0x5EFA84

    // Declared in DWARF, no out-of-line symbol (see above).
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleDuckToggle, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDuckToggle, m_nToggleType, 0x10);
#pragma GCC diagnostic pop
