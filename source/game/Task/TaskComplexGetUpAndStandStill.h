#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask
                                        // via TaskAttack.h

// CTaskComplexGetUpAndStandStill — original in
// Task/TaskJumpFall.cpp (DWARF decl Task/TaskJumpFall.h:68,
// size 0x18, i.e. no members beyond CTaskComplex). All 12
// ledger rows (10 distinct bodies; C1/C2 and D1/D2 are
// aliases) reimplemented in
// TaskComplexGetUpAndStandStill.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 206. CreateFirstSubTask builds a
// CTaskSimpleGetUp (205, size 0x20, ctor inlined);
// CreateNextSubTask only continues to a
// CTaskSimpleStandStill (203, size 0x28) when the subtask
// is a GetUp with m_bHasPedGotUp (+0x10, DWARF
// TaskJumpFall.h:57) set, otherwise it returns nullptr
// (so a GetUp that ends without the ped having got up
// ends the whole task instead of standing still —
// quirk, TERAMATI). The stand-still is
// constructed with (0, false, false, 8.0f) — time 0, not
// the 1 used by the go-to-point variant (TERAMATI).
// CreateNextSubTask dereferences the subtask without a
// null check (quirk, TERAMATI). Serialize saves only the
// task type; there are no fields. DWARF also declares a
// public static CreateTask (TaskJumpFall.h:91) but the
// target has no out-of-line symbol for it and it is not
// in the ledger, so it is declared only below; its body
// (presumably just `new` of this class, INFERENSI) is
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU. CTask comes from
//   TaskAttack.h via it.
// - CPed is forward-declared only (via TaskAttack.h);
//   other externals are reached via asm labels with the
//   original mangled names. The inline-constructed GetUp
//   subtask gets its vtable pointer from a weak extern
//   reference to the original vtable symbol, so host
//   tests link without stubbing it.
// - EventHandler.cpp, TaskComplexLeaveCar.cpp and
//   TaskComplexCarSlowBeDraggedOutAndStandUp.cpp
//   reference this ctor via asm labels;
//   tests/collision_stubs.cpp has a weak stub for it that
//   the real definition here supersedes.

class CTaskComplexGetUpAndStandStill : public CTaskComplex {
public:
    CTaskComplexGetUpAndStandStill(); // 0x643E70 (C1/C2)
    ~CTaskComplexGetUpAndStandStill() override;
    // 0x643EA0 (D1/D2) / D0 0x643EA4

    CTask* Clone() const override;      // 0x64CBC4
    int32 GetTaskType() const override; // 0x64CC00, 206
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x643F48
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x643FB4
    CTask* ControlSubTask(CPed* ped) override;     // 0x643FF8
    void Serialize() override;                     // 0x64CC08

    static CTask* CreateTask(); // declared only, see above

    // 203 -> StandStill(0, false, false, 8.0f),
    // 205 -> GetUp, anything else nullptr. Private in
    // the original (DWARF TaskJumpFall.h:98, no
    // accessibility attribute); kept public here like
    // the sibling task classes so host tests can pin
    // every branch (access does not affect the ABI).
    CTask* CreateSubTask(int32 type); // 0x643EC8
};
VALIDATE_SIZE(CTaskComplexGetUpAndStandStill, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGetUpAndStandStill, m_pSubTask,
                0x10);
#pragma GCC diagnostic pop
