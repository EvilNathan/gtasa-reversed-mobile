#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask / CTaskSimple
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer

// CTaskSimpleWaitForPizza — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:2028, size 0x20). All 10
// ledger rows (C1/C2, D1/D2, D0, ProcessPed, Clone,
// GetTaskType, MakeAbortable, Serialize) reimplemented in
// TaskSimpleWaitForPizza.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 239 (0xEF). ProcessPed ignores the ped: the
// first call arms m_timer for ms_iPizzaWaitTime (2000 ms,
// folded to an immediate in the original) and it returns
// true once start+duration <= CTimer::m_snTimeInMilliseconds
// (unsigned compare), i.e. the wait is over.
//
// Quirks kept (TERAMATI): arming the timer does not clear
// m_bIsStopped, so an inactive-but-stopped timer is armed
// and then immediately re-armed by the stopped branch
// (start reset to now, stopped cleared) in the same call;
// a stopped timer likewise resumes from now instead of
// keeping its old start; the deadline compare is unsigned,
// so a zero/negative duration finishes at once and the
// deadline wraps at 2^32 ms; Clone resets the timer via
// the ctor instead of copying it; Serialize saves only the
// task type, never the timer; MakeAbortable always returns
// true, ignoring all args. The ctor zeroes only
// 0x10..0x19; the tail padding 0x1A..0x1F is untouched.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h and CTaskTimer
//   from TaskComplexFollowNodeRoute.h (the identical
//   copies elsewhere must not be included in the same TU;
//   do not include TaskManager.h here).
// - Task.cpp constructs this class through an asm-label
//   extern ctor; that resolves to the definition here.
// - CPed is forward-declared only (via TaskAttack.h);
//   ProcessPed never dereferences it.

class CTaskSimpleWaitForPizza : public CTaskSimple {
public:
    // DWARF/nm: 0x75F0D4, value 2000 (TERAMATI from
    // .rodata). Public in the original (INFERENSI: the
    // DWARF member carries no accessibility attribute
    // read here); public here for the host tests.
    static const int32 ms_iPizzaWaitTime;

    CTaskSimpleWaitForPizza();            // 0x5F4C78 (C1/C2)
    ~CTaskSimpleWaitForPizza() override;  // 0x5F4CB0 / D0
                                          // 0x5F4CB4

    CTask* Clone() const override;      // 0x5FC2BC
    int32 GetTaskType() const override; // 0x5FC300, 239
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
                                        // 0x5FC308
    void Serialize() override;          // 0x5FC310
    bool ProcessPed(CPed* ped) override; // 0x5F4CD8

public: // private in the original (INFERENSI, as above);
        // public here for the host tests. Member name
        // m_timer is INFERENSI (gta-reversed naming); the
        // offset/type are TERAMATI.
    CTaskTimer m_timer; // 0x10
};
VALIDATE_SIZE(CTaskSimpleWaitForPizza, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleWaitForPizza, m_timer, 0x10);
#pragma GCC diagnostic pop
