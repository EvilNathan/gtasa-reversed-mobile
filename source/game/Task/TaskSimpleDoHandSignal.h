#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleDoHandSignal — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:473, size 0x18). All 9 ledger
// rows (7 unique addresses; C1/C2 and D1/D2 alias)
// reimplemented in TaskSimpleDoHandSignal.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1214. ProcessPed: off-screen ped finishes at once
// (true) without touching m_initialised or the secondary
// task. On screen it queries secondary slot 4 of the ped's
// task manager: a type-426 (CTaskComplexPlayHandSignalAnim)
// secondary keeps this task running (false) once initialised,
// and also before that; a different secondary is made
// abortable (priority 1) and this task keeps running until
// the slot clears or turns 426; with no secondary and not yet
// initialised it creates the 426 task (anim -1, blend 4.0),
// installs it in slot 4, sets m_initialised and keeps running.
// Once initialised, a missing/other secondary finishes (true).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (the Task.h copy
//   must not be included in the same TU).
// - TaskComplexSignalAtPed.cpp still constructs this task
//   inline by raw offsets with a weak vtable reference, and
//   TaskComplexPartnerGreet.cpp declares the ctor as an
//   external; point both at this header when integrating.
//   tests/collision_stubs.cpp has a weak inert ctor stub.
// - CPed is forward-declared only; the .cpp reaches the ped
//   intelligence pointer by raw offset and other externals
//   via asm labels with the original mangled names.

class CTaskSimpleDoHandSignal : public CTaskSimple {
public:
    // Only m_initialised is cleared; the padding bytes at
    // 0x11..0x17 keep whatever the allocation contained
    // (quirk, TERAMATI).
    CTaskSimpleDoHandSignal();           // 0x62DEFC
    ~CTaskSimpleDoHandSignal() override; // 0x62DF30 / D0 0x62DF34

    // Copies m_initialised as a raw byte (TERAMATI).
    CTask* Clone() const override;      // 0x62DF58
    int32 GetTaskType() const override; // 0x631254, returns 1214
    // Always returns true, arguments never read (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x62DFA4
    bool ProcessPed(CPed* ped) override;              // 0x62DFAC

public: // access in the original BELUM TERBUKTI (DWARF member)
    uint8 m_initialised; // 0x10 (bool8 in DWARF)
    uint8 m_pad11[7];    // 0x11
};
VALIDATE_SIZE(CTaskSimpleDoHandSignal, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDoHandSignal, m_initialised, 0x10);
#pragma GCC diagnostic pop
