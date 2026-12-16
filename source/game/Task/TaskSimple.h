#pragma once

#include "TaskAttack.h" // canonical CTask/CTaskSimple (see below)

// CTaskSimple — original decl Task/Task.h:274 (DWARF size 0x10,
// no members of its own; vptr at 0x00, inherited
// CTask::m_pParent at 0x08), bodies Task/Task.cpp plus three
// weak header-inline bodies in Task.h. All 7 ledger
// CTaskSimple symbols are reimplemented in TaskSimple.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// This header deliberately does NOT redefine the class: the
// canonical CTask/CTaskSimple definitions live in TaskAttack.h
// and are reused as-is; this file only pins the layout and
// documents the reversed bodies. Do not include TaskManager.h
// in the same TU as this header's implementation (it pulls its
// own task-class web).
//
// Ledger symbols (7/7, TERAMATI):
// - C2 ctor 0x5D74E8 (20 bytes, Task.cpp:75; no C1 in the
//   locked build): stores _ZTV11CTaskSimple + 0x10 as vptr and
//   nullptr into m_pParent in one stp; the CTask ctor is
//   inlined, there is no call.
// - D1/D2 dtor 0x5D7348 (4 bytes, a bare ret, shared with
//   CTask's D1/D2): touches nothing, does not even reset the
//   vptr. D0 0x5D74FC (4 bytes) is a bare `brk #1` trap.
// - GetSubTask 0x3CCF1C (weak, Task.h:284): returns nullptr
//   unconditionally (m_pParent is not consulted).
// - IsSimpleTask 0x3CCF24 (weak, Task.h:286): returns true.
// - SetPedPosition 0x3CCF4C (weak, Task.h:298): returns
//   false, ped argument unused, nothing is written. The
//   return type is bool (TaskAttack.h declaration; the
//   mangled name carries no return type, and the body writes
//   w0 = 0 — bool vs a wider integer return is BELUM
//   TERBUKTI from the body alone, INFERENSI bool from the
//   canonical declaration and derived overrides).
// The three weak bodies were inline in the original Task.h
// (INFERENSI from weakness + DWARF line info inside Task.h);
// here they are weak out-of-line definitions in TaskSimple.cpp
// because the canonical class definition cannot be reopened.
//
// Vtable _ZTV11CTaskSimple @ 0x833430 (size 0x68, address
// point +0x10), 11 slots TERAMATI from relocations:
// 0 ~D1/D2 (0x5D7348, via the CTaskD2 alias), 1 ~D0 trap
// (0x5D74FC), 2 Clone (__cxa_pure_virtual), 3 GetSubTask,
// 4 IsSimpleTask, 5 GetTaskType (pure), 6 CTask::StopTimer,
// 7 MakeAbortable (pure), 8 CTask::Serialize, 9 ProcessPed
// (pure), 10 SetPedPosition. So in the locked build the class
// is abstract: Clone/GetTaskType/MakeAbortable/ProcessPed are
// pure, there is no C1, no ProcessPed body, and D0 traps.
// The locked build also has no _ZTI/_ZTS for CTask or
// CTaskSimple (TERAMATI from nm; the original was built
// without RTTI for these, INFERENSI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskAttack.h declares Clone/GetTaskType/MakeAbortable
//   (on CTask) and ProcessPed (on CTaskSimple) non-pure, and
//   ~CTask/~CTaskSimple non-pure. Defining the ctor/dtor
//   against that definition therefore emits a C1, a real
//   deleting D0 (calling CTask::operator delete) instead of
//   the locked trap, a vptr reset in the dtor, RTTI, and
//   vtable references to CTask::Clone/GetTaskType/
//   MakeAbortable and CTaskSimple::ProcessPed, none of which
//   have bodies in the locked build. This is a known,
//   documented mismatch of the canonical header, not of the
//   bodies below; it resolves when TaskAttack.h's CTask block
//   is replaced by the pure-virtual form (see Task.h, which
//   already carries that form for CTask — including Task.h
//   together with TaskAttack.h is a class redefinition).
//   BELUM TERBUKTI: whether any TU relies on CTaskSimple
//   being instantiable through the TaskAttack.h definition.
// - Task.h (CTask, pure-virtual form) and TaskComplex.h
//   already document the same dedupe from their side.
// - Other TUs forward-declare CTaskSimple or construct
//   derived tasks through local stand-ins/asm-label ctor
//   calls; their layout (size 0x10, m_pParent at 0x08)
//   agrees with the pin below.

VALIDATE_SIZE(CTaskSimple, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimple, m_pParent, 0x8);
#pragma GCC diagnostic pop
