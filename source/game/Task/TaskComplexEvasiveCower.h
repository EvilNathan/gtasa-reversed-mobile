#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CVector;
                                        // CTask/CEntity fwd via
                                        // TaskAttack.h

// CTaskComplexEvasiveCower — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:780, size 0x30). All 14 ledger
// symbols reimplemented in TaskComplexEvasiveCower.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 512. No MakeAbortable override (vtable slot 7 is
// CTaskComplex::MakeAbortable, TERAMATI). Subtask chain:
// first 902 (AchieveHeading, built directly, not via
// CreateSubTask), then 902 -> 412 (Cower) -> 1302 (finished
// marker, CreateSubTask returns nullptr for it). The 412
// subtask is built inline: CTaskSimpleRunAnim base ctor
// (group 0, anim 143, 4.0f, 412, "Cower", false) with the
// vtable pointer then overwritten by CTaskSimpleCower's.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU); CTask/CEntity from TaskAttack.h.
// - CPed is forward-declared only; externals are reached via
//   asm labels with the original mangled names. The inline
//   Cower subtask gets its vtable pointer from a weak extern
//   reference to the original vtable symbol, so host tests
//   link without stubbing it.

class CPed;

class CTaskComplexEvasiveCower : public CTaskComplex {
public:
    CTaskComplexEvasiveCower(CEntity* targetEntity,
                             const CVector& moveDir);
    // 0x61FAC8 (C1/C2)
    ~CTaskComplexEvasiveCower() override;
    // 0x61FB38 (D1/D2) / D0 0x61FB78

    CTask* Clone() const override;      // 0x621A80
    int32 GetTaskType() const override; // 0x621AF0, returns 512
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x61FC8C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x61FCE8
    CTask* ControlSubTask(CPed* ped) override;     // 0x61FD44
    void Serialize() override;                     // 0x621AF8

    static CTask* CreateTask(); // 0x586AE8

    // GetRadianAngleBetweenPoints(-m_vMoveDir.x,
    // -m_vMoveDir.y, 0, 0): heading away from the move dir.
    float ComputeTargetHeading() const; // 0x61FBC0

public: // access in the original BELUM TERBUKTI
    CVector m_vMoveDir;       // 0x18 (DWARF name/offset)
    uint8 m_pad24[4];         // 0x24, untouched by ctor (quirk)
    CEntity* m_pTargetEntity; // 0x28 (DWARF name/offset)

    // 412 -> Cower, 902 -> AchieveHeading, anything else
    // nullptr.
    CTask* CreateSubTask(int32 type) const; // 0x61FBD8
};
VALIDATE_SIZE(CTaskComplexEvasiveCower, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEvasiveCower, m_vMoveDir, 0x18);
VALIDATE_OFFSET(CTaskComplexEvasiveCower, m_pTargetEntity,
                0x28);
#pragma GCC diagnostic pop
