#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexStealCar — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:786, size 0x38). All 12 ledger
// symbols reimplemented in TaskComplexStealCar.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 702. Subtask types created/seen here: 202 pause
// (inline ctor), 701 enter car as driver (inline ctor), 726
// car drive mission flee scene (inline ctor), 827 set ped as
// auto driver (external ctor), 1302 (finished; CreateSubTask
// returns nullptr but sets a flag bit on the ped, quirk).
// CreateFirstSubTask arms m_timer for 10000 ms (immediate in
// the binary; whether that equals ms_iStealCarTime is BELUM
// TERBUKTI) and passes a null ped to CreateSubTask (quirk).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h; the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU.
// - CPed/CVehicle are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed subtasks (202/701/726) get their
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them. Existing callers (EventHandler.cpp,
//   TaskComplexFleeAnyMeans.cpp) declare the ctor via asm
//   label; they can include this header at dedupe.

class CPed;
class CVehicle;

class CTaskComplexStealCar : public CTaskComplex {
public:
    // Declared in DWARF (TaskCar.h:790); no ledger symbol and
    // never odr-used here, so no definition is emitted. The
    // 10000 ms in CreateFirstSubTask is an immediate.
    static const int32 ms_iStealCarTime;

    // Timer start/duration/active/stopped and the original
    // driver are zeroed; timer pad bytes 0x2A..0x2F are left
    // uninitialised (quirk, TERAMATI). The vehicle reference
    // is registered only when non-null.
    CTaskComplexStealCar(CVehicle* targetVehicle);
    // 0x60252C (C1/C2)
    ~CTaskComplexStealCar() override; // 0x602588 / D0 0x6025D8

    // Inline ctor with only the target vehicle; timer and
    // original driver start zeroed, not copied (TERAMATI).
    CTask* Clone() const override;      // 0x60AEB0
    int32 GetTaskType() const override; // 0x60AF14, returns 702
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x602630
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6029C0
    CTask* ControlSubTask(CPed* ped) override;     // 0x6029FC
    void Serialize() override;                     // 0x60AF1C

    // Declared in DWARF (TaskCar.h:808) but no ledger symbol:
    // always inlined in the original (INFERENSI).
    CVehicle* GetTargetVehicle() const { return m_pTargetVehicle; }
    // Declared in DWARF (TaskCar.h:815) but no ledger symbol;
    // declared only, not defined here (BELUM TERBUKTI where
    // the original body lives).
    static CTask* CreateTask();

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    CTaskTimer m_timer;         // 0x20
    CPed* m_pOriginalDriver;    // 0x30

protected:
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x6027DC
};
VALIDATE_SIZE(CTaskComplexStealCar, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexStealCar, m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexStealCar, m_timer, 0x20);
VALIDATE_OFFSET(CTaskComplexStealCar, m_pOriginalDriver, 0x30);
#pragma GCC diagnostic pop
