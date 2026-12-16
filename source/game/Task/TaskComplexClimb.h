#pragma once

#include "../../core/Types.h"
#include "TaskComplexJump.h" // CTaskComplexJump; CTaskComplex
                             // canonical via
                             // TaskComplexFollowNodeRoute.h
                             // (never TaskManager.h in one TU)

// CTaskComplexClimb — original declared in Task/TaskJumpFall.h
// (DWARF decl line 646, size 0x20). All 4 ledger symbols
// reimplemented in TaskComplexClimb.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// A CTaskComplexJump with forceClimb forced to 1 and task
// type 267 (0x10B): the ctor is inline in the original (DWARF
// DW_INL_inlined, no C1/C2 symbol; inlined at script10.cpp:4960
// and in Clone at TaskJumpFall.h:659) and does nothing but
// CTaskComplexJump(1) (TERAMATI at both call sites: alloc
// 0x20, Jump C2 with w1=1, then the Climb vtable pointer).
// No members beyond the base (size equals the base size;
// Clone/Serialize touch no other field — a member hiding in
// the base padding 0x1D..0x1F is BELUM TERBUKTI). The dtor is
// implicit (INFERENSI: no D1/D2 symbol, the vtable D1 slot
// points straight at CTaskComplexJump D2); only the deleting
// D0 is emitted, weak, like Clone/GetTaskType/Serialize.
// Every other virtual is inherited from CTaskComplexJump
// (MakeAbortable/CreateNextSubTask/CreateFirstSubTask/
// ControlSubTask) or CTaskComplex/CTask (vtable 0x82BD40,
// TERAMATI), so the jump-then-climb flow is the base's.
//
// Quirks kept (TERAMATI): Clone ignores this entirely — the
// clone is always a fresh CTaskComplexClimb(), so a modified
// m_nForceClimb, a set m_bUsePlayerLaunchForce (the script
// call site sets byte 0x1C after construction) and any
// subtask are all dropped; Serialize saves only the task
// type, not m_nForceClimb (unlike CTaskComplexJump), and
// calls GetTaskType virtually up to three times.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplexJump comes from TaskComplexJump.h, which
//   brings the canonical CTaskComplex from
//   TaskComplexFollowNodeRoute.h; the identical copy in
//   TaskManager.h must not be included in the same TU.
// - tests/collision_stubs.cpp carries a weak inert stub of
//   CTaskComplexJump C1 that the reversed definition
//   supersedes; nothing there names CTaskComplexClimb yet.

class CTaskComplexClimb : public CTaskComplexJump {
public:
    // Inline in the original (see header note); defining it
    // out-of-line would emit C1/C2 symbols the original
    // does not have.
    CTaskComplexClimb() : CTaskComplexJump(1) {}
    ~CTaskComplexClimb() override = default; // D0 0x3FDD90

    CTask* Clone() const override;       // 0x3FDDB4
    int32 GetTaskType() const override;  // 0x3FDE04, returns 267
    void Serialize() override;           // 0x3FDE0C, type only
};
VALIDATE_SIZE(CTaskComplexClimb, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexClimb, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskComplexClimb, m_pSubTask, 0x10);
VALIDATE_OFFSET(CTaskComplexClimb, m_nForceClimb, 0x18);
VALIDATE_OFFSET(CTaskComplexClimb, m_bUsePlayerLaunchForce,
                0x1C);
#pragma GCC diagnostic pop
