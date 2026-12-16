#pragma once

// CTaskSimpleGoTo — original in Task/TaskGoTo.cpp (DWARF decl
// Task/TaskGoTo.h:40, size 0x28, no member DIEs, so member
// names are INFERENSI; offsets/types/sizes are TERAMATI).
// All 7 ledger symbols reimplemented in TaskSimpleGoTo.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class declaration itself already lives in
// TaskSimpleGoToPointFine.h (declared minimally there so the
// Fine layout/vtable match); it is reused as-is below, not
// redefined. Layout (TERAMATI, VALIDATE_SIZE/OFFSET there):
// vptr 0x00, m_pParent 0x08, m_nMoveState 0x10 (eMoveState,
// INFERENSI), m_vecTarget 0x14, m_fRadius 0x20, m_nFlags
// 0x24, bytes 0x25..0x27 untouched by every function here
// (BELUM TERBUKTI whether members or padding). No new
// virtuals: Clone/GetTaskType/MakeAbortable/ProcessPed stay
// pure in the original (the deleting destructor at 0x6316D8
// is a bare `brk #1` trap, TERAMATI), so the class is
// abstract there. m_nFlags low nibble accumulates the
// HasCircledTarget quadrant bits, bit 4 (0x10) is the IK
// look-at latch, bits 6..7 survive the ctor mask (quirk,
// TERAMATI); bit 5 is used by subclasses (INFERENSI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Including this header also brings the
//   CTaskSimpleGoToPointFine declaration. At dedupe, move
//   the CTaskSimpleGoTo declaration into this header and
//   have TaskSimpleGoToPointFine.h include it instead.
// - Other TUs reach the ctor/dtor/HasCircledTarget/SetUpIK/
//   QuitIK/ms_fTargetRadius and the vtable through asm labels
//   (TaskComplexTrackEntity, TaskSimpleGoToPointFine,
//   TaskSimpleGoToPoint, the TaskComplex* IK users, ...);
//   replace those with this header at dedupe. The strong
//   ms_fTargetRadius definition now lives in
//   TaskSimpleGoTo.cpp (0x760A10, value 0.5f TERAMATI); test
//   TUs that define it strong will collide at dedupe.
// - CTask/CTaskSimple come from TaskAttack.h, which declares
//   the pure slots non-pure, so this TU emits a real deleting
//   D0 and vtable references to the bodiless slots instead of
//   the original trap/pure slots (same documented conflict
//   as TaskSimple.cpp).
// - CPed/CEntity stay forward-declared; the .cpp reaches
//   their fields by raw offset (each offset noted there).

#include "TaskSimpleGoToPointFine.h"
