#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask/CPed
                                        // fwd via TaskAttack.h

// CTaskComplexMoveBackAndJump — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:742, size 0x18, no members
// beyond CTaskComplex). All 12 ledger symbols reimplemented
// in TaskComplexMoveBackAndJump.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 511. Subtask chain (TERAMATI): first 411
// (CTaskSimpleHitWall, built inline in both
// CreateFirstSubTask and CreateSubTask; its ctor is inlined
// here as a CTaskSimpleRunAnim base construction plus the
// HitWall vtable pointer) -> 211 (CTaskComplexJump(0),
// built directly in CreateNextSubTask, not via
// CreateSubTask) -> nullptr for anything else. There is no
// 1302 finished marker and no CreateTask in the ledger for
// this class; Serialize saves only the task type.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU); CTask/CPed from TaskAttack.h.
// - Other externals via asm labels with the original
//   mangled names. The inline 411 subtask gets its vtable
//   pointer from a weak extern reference to the original
//   vtable symbol, so host tests link without stubbing it.

class CTaskComplexMoveBackAndJump : public CTaskComplex {
public:
    CTaskComplexMoveBackAndJump(); // 0x61F938 (C1/C2)
    ~CTaskComplexMoveBackAndJump() override;
    // 0x61F968 (D1/D2) / D0 0x61F96C

    CTask* Clone() const override;      // 0x621994
    int32 GetTaskType() const override; // 0x6219D0, returns 511
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x61F990
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x61FA68
    CTask* ControlSubTask(CPed* ped) override;     // 0x61FAC0
    void Serialize() override;                     // 0x6219D8

    // 411 -> HitWall (inline), 211 -> CTaskComplexJump(0),
    // anything else nullptr. (Access in the original
    // BELUM TERBUKTI.)
    CTask* CreateSubTask(int32 type) const; // 0x61F9E0
};
VALIDATE_SIZE(CTaskComplexMoveBackAndJump, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexMoveBackAndJump, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskComplexMoveBackAndJump, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
