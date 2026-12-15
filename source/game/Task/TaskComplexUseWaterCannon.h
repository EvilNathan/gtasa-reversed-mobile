#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTask

// CTaskComplexUseWaterCannon — original in
// Task/TaskEmergencyServices.cpp (DWARF decl
// Task/TaskEmergencyServices.h:389, size 0x20). All 11
// ledger symbols reimplemented in
// TaskComplexUseWaterCannon.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 109. CreateFirstSubTask builds a 709
// CTaskSimpleCarDrive on the ped's vehicle
// (ped+0x708). While that subtask runs, ControlSubTask
// calls CAutomobile::FireTruckControl(m_pFire) on the
// vehicle when the vehicle m_info byte (+0x5A) has
// status bits (b & 0xF8) == 0x18 (status 3, name BELUM
// TERBUKTI) and the fire's active bit (byte 0 bit 0)
// is set; otherwise it replaces the subtask with an
// inline-constructed CTaskSimpleCarDriveTimed (0x88).
// ExtinguishFire does the same check/call and returns
// false only when FireTruckControl was called (return
// meaning INFERENSI). CreateNextSubTask just calls the
// subtask's GetTaskType, discards it and returns
// nullptr (quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex/CTask come from
//   TaskComplexFollowNodeRoute.h; do not include
//   TaskManager.h or TaskSimpleCarDrive.h (second
//   CTaskTimer) in one TU. The .cpp reaches the
//   car-drive ctors and FireTruckControl via asm
//   labels, and the timed task's vtable via a weak
//   extern reference to the original vtable symbol.
// - CPed/CFire/CVehicle are forward-declared only
//   here; the .cpp reaches ped/vehicle/fire fields by
//   raw offset (each offset noted).
// - Member name m_pFire is INFERENSI (sibling naming);
//   offset 0x18 and size 0x20 are TERAMATI. No
//   Serialize override symbol exists in the ledger.

class CPed;
class CFire;

class CTaskComplexUseWaterCannon : public CTaskComplex {
public:
    CTaskComplexUseWaterCannon(CFire* fire); // 0x6243B8 (C1/C2)
    ~CTaskComplexUseWaterCannon() override;
    // 0x6243F0 / D0 0x6243F4

    CTask* Clone() const override; // 0x624EAC (weak in orig)
    int32 GetTaskType() const override; // 0x624EF4, 109 (weak)
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x624418
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62443C
    CTask* ControlSubTask(CPed* ped) override;     // 0x624478

    // Accessibility in the original BELUM TERBUKTI;
    // public here so host tests can call it.
    bool ExtinguishFire(CPed* ped); // 0x62451C

public: // private in the original (INFERENSI)
    CFire* m_pFire; // 0x18
};
VALIDATE_SIZE(CTaskComplexUseWaterCannon, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseWaterCannon, m_pFire, 0x18);
#pragma GCC diagnostic pop
