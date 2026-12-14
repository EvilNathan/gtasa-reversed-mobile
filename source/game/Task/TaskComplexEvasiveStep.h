#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CVector;
                                        // CEntity/CPed fwd via
                                        // TaskAttack.h

// CTaskComplexEvasiveStep — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:111, size 0x30). All 14 ledger
// symbols reimplemented in TaskComplexEvasiveStep.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 502. Subtask chain (TERAMATI): first 902
// (AchieveHeading, built directly in CreateFirstSubTask, not
// via CreateSubTask) -> 501 (EvasiveStep, built inline; its
// ctor is inlined here) -> 1302 (finished marker,
// CreateSubTask returns nullptr for it). The heading is
// GetRadianAngleBetweenPoints(-m_vMoveDir.x, -m_vMoveDir.y,
// 0, 0) — negated, unlike the dive variant.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU); CTask/CEntity/CPed from TaskAttack.h.
// - The entity type tag Serialize reads at entity+0x5A
//   (low 3 bits: 2 vehicle, 3 ped, 4 object) is reached by
//   raw offset; other externals via asm labels with the
//   original mangled names. The inline 501 subtask gets its
//   vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.

class CTaskComplexEvasiveStep : public CTaskComplex {
public:
    CTaskComplexEvasiveStep(CEntity* targetEntity,
                            const CVector& moveDir);
    // 0x61B72C (C1/C2)
    ~CTaskComplexEvasiveStep() override;
    // 0x61B79C (D1/D2) / D0 0x61B7DC

    CTask* Clone() const override;      // 0x620708
    int32 GetTaskType() const override; // 0x620778, returns 502
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x61B8F4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x61B950
    CTask* ControlSubTask(CPed* ped) override;     // 0x61B9AC
    void Serialize() override;                     // 0x620780

    static CTask* CreateTask(); // 0x58618C

    // GetRadianAngleBetweenPoints(-m_vMoveDir.x,
    // -m_vMoveDir.y, 0, 0).
    float ComputeTargetHeading() const; // 0x61B824

public: // protected in the original (DWARF order)
    CVector m_vMoveDir;        // 0x18
    uint8 m_pad24[4];          // 0x24, untouched by ctor (quirk)
    CEntity* m_pTargetEntity;  // 0x28

    // 501 -> EvasiveStep, 902 -> AchieveHeading, anything
    // else nullptr. (Access in the original BELUM TERBUKTI.)
    CTask* CreateSubTask(int32 type) const; // 0x61B83C
};
VALIDATE_SIZE(CTaskComplexEvasiveStep, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEvasiveStep, m_vMoveDir, 0x18);
VALIDATE_OFFSET(CTaskComplexEvasiveStep, m_pTargetEntity, 0x28);
#pragma GCC diagnostic pop
