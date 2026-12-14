#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexDestroyCar — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:1046, size 0x38). All 14
// ledger symbols reimplemented in TaskComplexDestroyCar.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1003. Subtask types created/seen here: 208
// (finished -> 1302), 703/704 leave car (-> melee/armed by
// current weapon), 1004 destroy car melee (inline ctor),
// 1005 destroy car armed (inline ctor), 1008 (finished ->
// 1302), 1302 (finished; CreateSubTask returns nullptr).
// CreateNextSubTask passes a null ped to CreateSubTask
// (quirk, TERAMATI; harmless for 1004/1005/1302).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be included
//   in the same TU. CTaskComplexLeaveCar (already reversed)
//   is included only by the .cpp.
// - CPed/CVehicle/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtasks
//   (1004/1005) get their vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexDestroyCar : public CTaskComplex {
public:
    // m_bNewTarget is NOT initialised by the ctor (quirk,
    // TERAMATI); CreateFirstSubTask clears it. The vehicle
    // reference is registered only when non-null.
    CTaskComplexDestroyCar(CVehicle* targetVehicle,
                           uint32 duckingConditions,
                           uint32 timeToDuck,
                           uint32 percentageDuckChance);
    // 0x5E9B80 (C1/C2)
    ~CTaskComplexDestroyCar() override; // 0x5E9C20 / D0 0x5E9C60

    // Inline ctor with the stored fields; m_bNewTarget is
    // not copied either (quirk, TERAMATI).
    CTask* Clone() const override;      // 0x5EF010
    int32 GetTaskType() const override; // 0x5EF07C, returns 1003
    // Only priorities 1 and 2 are forwarded to the subtask
    // (no null check on it, TERAMATI); anything else fails.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E9BFC
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5E9CA8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5E9E74
    CTask* ControlSubTask(CPed* ped) override;     // 0x5E9FAC
    void Serialize() override;                     // 0x5EF084

    static CTask* CreateTask(); // 0x58A9A0

    // Declared in DWARF (TaskAttack.h:1067) but no ledger
    // symbol: always inlined in the original (INFERENSI).
    CVehicle* GetTargetVehicle() { return m_pTargetVehicle; }

public: // protected in the original (DWARF)
    bool m_bNewTarget;              // 0x18
    uint8 m_pad19[7];               // 0x19
    CVehicle* m_pTargetVehicle;     // 0x20
    uint32 m_nDuckingConditions;    // 0x28
    uint32 m_nTimeToDuck;           // 0x2C
    uint32 m_nPercentageDuckChance; // 0x30
    uint8 m_pad34[4];               // 0x34

protected:
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5E9D54
};
VALIDATE_SIZE(CTaskComplexDestroyCar, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDestroyCar, m_bNewTarget, 0x18);
VALIDATE_OFFSET(CTaskComplexDestroyCar, m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskComplexDestroyCar, m_nDuckingConditions,
                0x28);
VALIDATE_OFFSET(CTaskComplexDestroyCar, m_nTimeToDuck, 0x2C);
VALIDATE_OFFSET(CTaskComplexDestroyCar,
                m_nPercentageDuckChance, 0x30);
#pragma GCC diagnostic pop
