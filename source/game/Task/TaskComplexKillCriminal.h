#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexKillCriminal — original in Task/TaskPolice.cpp
// (DWARF decl Task/TaskPolice.h:157, size 0x38). All 14 ledger
// symbols reimplemented in TaskComplexKillCriminal.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1105. Subtask types created/handled here: 200
// (keep current), 700 enter car as passenger, 701 enter car
// as driver, 704 leave car, 709 simple car drive, 724 car
// drive mission, 1000 kill ped on foot, 1022 gang drive-by,
// 1302 (finished; CreateSubTask resets the criminal's
// decision maker and returns nullptr).
//
// Quirks kept (TERAMATI): the ctor drops the criminal
// (m_pCriminal = nullptr, no reference) when it is a player,
// ped type 6/18/19, ped type > 23, or char-created-by == 2;
// m_origDrivingMode/m_origMission/m_origCruiseSpeed are left
// as whatever the allocation contained; Clone passes
// bRandomise=false, dropping the flag; FindNextCriminalToKill
// never updates its best distance, so the last candidate
// closer than the current criminal (or any candidate when
// the threshold is 0) wins; MakeAbortable's refused events
// increment the int32 at event+0x8; several paths dereference
// m_pCopPed/m_pSubTask with no null check.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - Events/EventHandler.cpp reaches the ctor via an asm
//   label and tests/collision_stubs.cpp weak-stubs it; drop
//   those when this file is linked in.
// - CPed/CCopPed/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-built CEventAcquaintancePedHate
//   gets its vtable pointer from a weak extern reference to
//   the original vtable symbol, so host tests link without
//   stubbing it.

class CPed;
class CCopPed;
class CEvent;

class CTaskComplexKillCriminal : public CTaskComplex {
public:
    CTaskComplexKillCriminal(CPed* criminal,
                             bool randomise); // 0x65A70C (C1/C2)
    ~CTaskComplexKillCriminal() override; // 0x65A7D0 / D0 0x65A8EC

    CTask* Clone() const override;        // 0x65DACC
    int32 GetTaskType() const override;   // 0x65DB94, returns 1105
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x65A910
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x65B480
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x65AC90
    CTask* ControlSubTask(CPed* ped) override;        // 0x65BD10

    // Inlined at its call site in the locked build (load of
    // +0x18 at 0x65AE50, TERAMATI); no ledger symbol.
    CPed* GetCriminal() { return m_pCriminal; }
    // Declared in DWARF (TaskPolice.h:180) but no out-of-line
    // or inlined instance was found in the locked build;
    // body BELUM TERBUKTI, declared only.
    bool AddCriminalToKill(CPed* criminal);

    bool ChangeTarget(CPed* criminal); // 0x65AB28
    CTask* CreateSubTask(int32 type, CPed* ped,
                         bool force) const; // 0x65B25C
    CPed* FindNextCriminalToKill(CPed* ped,
                                 bool ignoreCurrent); // 0x65BA00

public: // member accessibility in DWARF is not recorded
    CPed* m_pCriminal;          // 0x18
    CCopPed* m_pCopPed;         // 0x20
    float m_timeToGetOutOfCar;  // 0x28, ctor 3.0f
    bool m_bRandomise;          // 0x2C
    bool m_bIAmFinished;        // 0x2D
    bool m_bCantGetInCar;       // 0x2E
    int8 m_origDrivingMode;     // 0x2F, untouched by ctor
    int8 m_origMission;         // 0x30, untouched by ctor
    uint8 m_origCruiseSpeed;    // 0x31, untouched by ctor
    bool m_bSetUp;              // 0x32
};
VALIDATE_SIZE(CTaskComplexKillCriminal, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_pCriminal, 0x18);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_pCopPed, 0x20);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_timeToGetOutOfCar,
                0x28);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_bRandomise, 0x2C);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_bIAmFinished, 0x2D);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_bCantGetInCar, 0x2E);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_origDrivingMode, 0x2F);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_origMission, 0x30);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_origCruiseSpeed, 0x31);
VALIDATE_OFFSET(CTaskComplexKillCriminal, m_bSetUp, 0x32);
#pragma GCC diagnostic pop
