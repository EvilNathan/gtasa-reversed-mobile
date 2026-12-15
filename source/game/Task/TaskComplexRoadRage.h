#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexRoadRage — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:1186, size 0x20). All 12
// ledger symbols (10 unique addresses; C1/C2 and D1/D2 share)
// reimplemented in TaskComplexRoadRage.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1031. Subtask types created here: 302 shake fist,
// 701 enter car as driver, 704 leave car, 907 seek entity
// (standard calculator, inline ctor), 920 turn to face
// entity, 1000 kill ped on foot, 1003 destroy car; 1302 is
// only passed to CreateSubTask, which returns nullptr for it.
// CalculateSearchPositionAndRanges is declared in DWARF
// (TaskAttack.h:1208) but has no ledger symbol in the locked
// build (TERAMATI); it is not defined here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included in
//   the same TU.
// - EventHandler.cpp reaches the ctor via an asm label and
//   tests/collision_stubs.cpp weak-stubs it; replace those
//   with this header at dedupe.
// - CPed/CVehicle/CEntity/CEvent are forward-declared only;
//   the .cpp reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline-constructed subtask
//   (907) gets its vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

class CPed;
class CVehicle;
class CEntity;
class CEvent;

class CTaskComplexRoadRage : public CTaskComplex {
public:
    // Registers a reference on targetPed when non-null.
    CTaskComplexRoadRage(CPed* targetPed); // 0x5EBAE4 (C1/C2)
    ~CTaskComplexRoadRage() override; // 0x5EBB34 / D0 0x5EBB74

    CTask* Clone() const override;      // 0x5EF330
    int32 GetTaskType() const override; // 0x5EF388, returns 1031
    // Forwards to the subtask with no null check on it
    // (quirk, TERAMATI); priority/event pass through.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5EBBBC
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5EBFC4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5EBBCC
    CTask* ControlSubTask(CPed* ped) override;     // 0x5EC0D8

public: // protected in the original (DWARF)
    CPed* m_pTargetPed; // 0x18

protected:
    // Declared in DWARF but no ledger symbol (see header
    // note); declaration only, never defined here.
    void CalculateSearchPositionAndRanges(CPed* ped);
    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x5EBD1C
};
VALIDATE_SIZE(CTaskComplexRoadRage, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexRoadRage, m_pTargetPed, 0x18);
#pragma GCC diagnostic pop
