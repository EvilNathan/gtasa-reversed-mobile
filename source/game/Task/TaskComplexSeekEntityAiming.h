#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                        // TaskAttack.h: CTask)

// CTaskComplexSeekEntityAiming — original in
// Task/TaskSeekEntity.cpp (DWARF decl Task/TaskSeekEntity.h:
// 1160, size 0x28). All 12 ledger rows (9 unique addresses;
// C1/C2 and D1/D2 alias) reimplemented in
// TaskComplexSeekEntityAiming.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 933. CreateFirstSubTask seeks the target entity
// (inline CTaskComplexSeekEntity<
// CEntitySeekPosCalculatorStandard>, move state 6, target
// radius = m_fSeekRadius); when that 907 subtask finishes,
// CreateNextSubTask stands still 2000 ms (203), and when the
// stand-still finishes it seeks again — the two alternate
// while the target exists, otherwise CreateNextSubTask
// returns nullptr (task ends). ControlSubTask measures the
// 2D (x/y only) squared distance to the target: while
// seeking (907) inside m_fAimRadius it keeps/creates the
// secondary-0 gun task (1017, command 1; command 6 when
// outside), and while standing still (203) it aborts the
// subtask once the target is at/beyond m_fSeekRadius.
//
// Quirks kept (TERAMATI): ControlSubTask dereferences
// m_pTargetEntity and m_pSubTask with no null check and
// ignores z in the distance; CreateNextSubTask never uses
// its ped argument; Serialize of a target whose entity type
// (byte +0x5A, low 3 bits) is not 2/3/4 saves the type but
// no pool reference, and CreateTask then restores a null
// target without consuming a reference value.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - CPed/CEntity are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline SeekEntity subtask gets its
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CTaskComplexSeekEntityAiming : public CTaskComplex {
public:
    // Registers a reference on targetEntity when non-null.
    CTaskComplexSeekEntityAiming(CEntity* targetEntity,
                                 float seekRadius,
                                 float aimRadius);
    // 0x663A48 (C1/C2)
    ~CTaskComplexSeekEntityAiming() override;
    // 0x663AB0 (D1/D2) / D0 0x663AF0

    CTask* Clone() const override;    // 0x664A9C
    int32 GetTaskType() const override; // 0x664B04, returns 933
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x663B38
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x663C4C
    CTask* ControlSubTask(CPed* ped) override;     // 0x663D14
    void Serialize() override;                     // 0x664B0C

    static CTask* CreateTask(); // 0x58A760

public: // protected in the original (DWARF)
    CEntity* m_pTargetEntity; // 0x18
    float m_fSeekRadius;      // 0x20
    float m_fAimRadius;       // 0x24
};
VALIDATE_SIZE(CTaskComplexSeekEntityAiming, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSeekEntityAiming, m_pTargetEntity,
                0x18);
VALIDATE_OFFSET(CTaskComplexSeekEntityAiming, m_fSeekRadius,
                0x20);
VALIDATE_OFFSET(CTaskComplexSeekEntityAiming, m_fAimRadius,
                0x24);
#pragma GCC diagnostic pop
