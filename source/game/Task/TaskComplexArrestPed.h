#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexArrestPed — original in Task/TaskPolice.cpp
// (DWARF decl Task/TaskPolice.h:51, size 0x40). All 12
// ledger symbols reimplemented in
// TaskComplexArrestPed.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 1101. Subtask types created here: 703 drag
// ped from car, 722 open driver door, 728 open passenger
// door, 829 wait until ped is out car, 907 seek entity
// (inline CTaskComplexSeekEntity<
// CEntitySeekPosCalculatorStandard>), 1000 kill ped on
// foot, 1003 destroy car, 1100 simple arrest ped (inline
// CTaskSimpleArrestPed). CreateSubTask(1302) is asked
// for by ControlSubTask to finish and builds nullptr.
// The DWARF statics ms_fArrestRange /
// ms_fArrestAssistRange are not referenced by any of
// these 12 functions (TERAMATI: no data loads besides
// vtables) and are not declared here, so this TU emits
// exactly the ledger symbols. GetTargetPed (DWARF :77)
// has no out-of-line symbol in the target (not in the
// ledger), so it is inline here; its body is INFERENSI
// (plain getter).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline subtasks (907 /
//   1100) get their vtable pointers from weak extern
//   references to the original vtable symbols, so host
//   tests link without stubbing them.

class CVehicle;

class CTaskComplexArrestPed : public CTaskComplex {
public:
    // Registers m_pTargetPed as a reference only when
    // non-null; m_bNewTarget and the three floats are
    // left as whatever the allocation contained (quirk,
    // TERAMATI).
    CTaskComplexArrestPed(CPed* targetPed);
    // 0x659014 (C1/C2)
    ~CTaskComplexArrestPed() override;
    // 0x659068 (D1/D2) / D0 0x6590A8

    CTask* Clone() const override;      // 0x65DA10
    int32 GetTaskType() const override; // 0x65DA6C, 1101
    // Tail-calls the subtask's MakeAbortable with the
    // same arguments; subtask dereferenced unchecked.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // 0x6590F0
    CTask* CreateNextSubTask(CPed* ped) override;
    // 0x659100
    CTask* CreateFirstSubTask(CPed* ped) override;
    // 0x659768
    CTask* ControlSubTask(CPed* ped) override;
    // 0x659884

    CPed* GetTargetPed() { return m_pTargetPed; }

public: // protected/private in the original (BELUM TERBUKTI)
    bool m_bNewTarget; // 0x18
    uint8 m_pad19[7];  // 0x19
    CPed* m_pTargetPed; // 0x20
    float m_fDistanceToTarget; // 0x28
    float m_fAttackRange;      // 0x2C
    float m_fArriveRange;      // 0x30
    uint8 m_pad34[4];          // 0x34
    const CVehicle* m_pVehicleAttemptedWithLockedDoor;
    // 0x38

    // Only 703/722/728/829/907/1000/1003/1100 are
    // built; anything else (incl. the 1302
    // ControlSubTask asks for) is nullptr.
    CTask* CreateSubTask(int32 type, CPed* ped);
    // 0x65949C
};
VALIDATE_SIZE(CTaskComplexArrestPed, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexArrestPed, m_bNewTarget, 0x18);
VALIDATE_OFFSET(CTaskComplexArrestPed, m_pTargetPed, 0x20);
VALIDATE_OFFSET(CTaskComplexArrestPed,
                m_fDistanceToTarget, 0x28);
VALIDATE_OFFSET(CTaskComplexArrestPed, m_fAttackRange,
                0x2C);
VALIDATE_OFFSET(CTaskComplexArrestPed, m_fArriveRange,
                0x30);
VALIDATE_OFFSET(CTaskComplexArrestPed,
                m_pVehicleAttemptedWithLockedDoor, 0x38);
#pragma GCC diagnostic pop
