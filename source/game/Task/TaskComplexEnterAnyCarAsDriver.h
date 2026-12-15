#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexEnterAnyCarAsDriver — original in
// Task/TaskCar.cpp (DWARF decl Task/TaskCar.h:1826, size
// 0x18, no members of its own; public CTaskComplex base).
// All 11 ledger symbols (9 bodies; C1/C2 and D1/D2 share
// addresses) reimplemented in
// TaskComplexEnterAnyCarAsDriver.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 717. CreateFirstSubTask (TERAMATI): asks the
// vehicle scanner inside the ped intelligence
// (ped+0x538, scanner at +0x180; names INFERENSI) for the
// closest vehicle; if there is none or it is not stealable
// (CCarEnterExit::IsVehicleStealable, bit 0 only), it scans
// the scanner's 16-entry vehicle array (intelligence+0x190)
// itself and picks the stealable vehicle with the smallest
// squared distance to the ped (initial best FLT_MAX, a
// candidate must be strictly closer, so ties keep the
// earlier entry). With a vehicle it returns an inline-
// constructed CTaskComplexEnterCarAsDriver (0x70); without
// one a CTaskSimpleNone (0x10). CreateNextSubTask always
// returns nullptr (finished) and ControlSubTask returns
// m_pSubTask unchanged; both ignore the ped (quirks,
// TERAMATI). Serialize saves only the task type. There is
// no MakeAbortable override (not in the ledger/DWARF), so
// the CTaskComplex slot is inherited (TERAMATI). DWARF also
// declares a static CreateTask (:1849) but it has no
// out-of-line symbol in the ledger/binary (TERAMATI), so it
// is not defined here; its load-side body is BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - CPed is forward-declared only; the .cpp reaches
//   ped/intelligence/entity fields by raw offset (each
//   offset noted) and other externals via asm labels with
//   the original mangled names. Task.cpp and
//   TaskComplexCarDrive.cpp inline-construct this class
//   (weak vtable reference + raw writes); switch them to
//   this header/ctor at dedupe. The inline-constructed
//   EnterCarAsDriver/SimpleNone subtasks get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing
//   them.

class CPed;

class CTaskComplexEnterAnyCarAsDriver : public CTaskComplex {
public:
    CTaskComplexEnterAnyCarAsDriver(); // 0x607D58 (C1/C2)
    ~CTaskComplexEnterAnyCarAsDriver() override;
    // 0x607D88 (D1/D2) / D0 0x607D8C

    CTask* Clone() const override;      // 0x60C800
    int32 GetTaskType() const override; // 0x60C83C, returns 717
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x607DB0
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x607DB8
    CTask* ControlSubTask(CPed* ped) override;     // 0x607F4C
    void Serialize() override;                     // 0x60C844
};
VALIDATE_SIZE(CTaskComplexEnterAnyCarAsDriver, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEnterAnyCarAsDriver, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskComplexEnterAnyCarAsDriver, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
