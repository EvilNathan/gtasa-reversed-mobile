#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer

// CTaskSimplePause — original decl Task/TaskBasic.h:129
// (DWARF size 0x20), bodies weak/header-inline in TaskBasic.h.
// All 6 ledger symbols reimplemented in TaskSimplePause.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 202 (0xCA). The ctor (const int, TaskBasic.h:133)
// has no out-of-line symbol in the target — DWARF marks
// _ZN16CTaskSimplePauseC2Ei DW_INL_inlined and Clone inlines
// it (TERAMATI) — so it is defined inline here. DWARF also
// declares a static CreateTask (TaskBasic.h:174) but no such
// symbol is emitted in the target or listed in the ledger,
// so it is not defined here (why it is absent: BELUM
// TERBUKTI; Task.cpp's type-202 dispatch loads the pause
// time and builds the object inline instead, TERAMATI in
// this tree).
//
// Quirks kept (TERAMATI): the ctor zeroes the timer's
// start/duration/flags but leaves the pad bytes at
// 0x1A..0x1B untouched; Clone copies only m_iPauseTime and
// resets the timer; MakeAbortable ignores ped, priority and
// event entirely — it always re-arms the timer to
// (now, -1, active), does not clear m_bIsStopped, and
// returns true, so the next ProcessPed finishes at once
// (start-1 <= now, unsigned); ProcessPed ignores its ped
// argument, arms the timer with m_iPauseTime on the first
// run without clearing m_bIsStopped (a stopped-but-inactive
// timer then immediately restarts its start time, so the
// full pause must elapse again), and compares
// start+duration <= now as unsigned (wraparound counts as
// elapsed); Serialize saves the (virtual) task type and,
// only if it is 202, m_iPauseTime — on a foreign type it
// reports ClassSerializeError and saves nothing more.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h, CTaskTimer
//   from TaskComplexFollowNodeRoute.h (also defined in
//   TaskSimpleSay.h and others — include only one in a TU).
//   CPed/CEvent are forward-declared in TaskAttack.h and
//   never dereferenced here; externals are reached via asm
//   labels with the original mangled names. Do not include
//   TaskManager.h in the same TU.
// - Many TUs construct this class inline by raw offset with
//   an asm-label reference to _ZTV16CTaskSimplePause
//   (Task.cpp type-202 dispatch, Events/EventHandler.cpp,
//   and ~20 TaskComplex*.cpp); their layout agrees with
//   this header (size 0x20, timer zeroed, m_iPauseTime at
//   0x1C). Replace them with this header at dedupe.
// - The target vtable (0x82BF50) has CTaskSimple's D2 in
//   slot 0 and only a deleting D0 for this class (no D1/D2
//   symbol in the ledger, TERAMATI); defining the dtor
//   out-of-line here also emits weak D1/D2 and a Pause D1
//   in slot 0, plus _ZTI/_ZTS for this class (absent in
//   the target, TERAMATI from nm). Same known mismatch as
//   TaskSimpleSay.
// - Members are public here, matching the other task
//   headers in this tree (DWARF accessibility of the
//   members: BELUM TERBUKTI, no attribute recorded).

class CTaskSimplePause : public CTaskSimple {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row). Parameter name INFERENSI from the member
    // name; DWARF gives only (const int).
    CTaskSimplePause(const int32 pauseTime)
        : m_iPauseTime(pauseTime) {
        // Timer zeroed field by field; its pad bytes
        // (0x1A..0x1B) stay untouched (quirk, TERAMATI:
        // one 8-byte store at 0x10, one 2-byte store at
        // 0x18 in Clone's inlined ctor).
        m_timer.m_iStartTime = 0;
        m_timer.m_iDuration = 0;
        m_timer.m_bIsActive = 0;
        m_timer.m_bIsStopped = 0;
    }
    ~CTaskSimplePause() override; // D0 0x42485C

    CTask* Clone() const override;      // 0x424880, timer reset
    int32 GetTaskType() const override; // 0x4248D0, returns 202
    // Always true; ped/priority/event unused. Re-arms the
    // timer to (now, -1, active), m_bIsStopped preserved.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x4248D8
    // Saves type, then m_iPauseTime only if type is 202.
    void Serialize() override;            // 0x424900
    bool ProcessPed(CPed* ped) override;  // 0x4249D4, ped unused

    CTaskTimer m_timer;  // 0x10 (TaskBasic.h:182)
    int32 m_iPauseTime;  // 0x1C (TaskBasic.h:183)
};
VALIDATE_SIZE(CTaskSimplePause, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimplePause, m_timer, 0x10);
VALIDATE_OFFSET(CTaskSimplePause, m_iPauseTime, 0x1C);
#pragma GCC diagnostic pop
