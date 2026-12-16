#pragma once

#include "../../core/Types.h"
#include "TaskComplexEnterCar.h" // CTaskComplexEnterCar (0x70)

// CTaskComplexOpenPassengerDoor — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:404, size 0x70, public base
// CTaskComplexEnterCar, no members of its own). All 9 ledger
// symbols reimplemented in TaskComplexOpenPassengerDoor.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 728. The ctor is EnterCar(vehicle, false, true,
// false, false) inlined (quitAfterOpeningDoor set) plus the
// int argument stored into the base m_iTargetSeat (0x2C).
// MakeAbortable/CreateNextSubTask/CreateFirstSubTask/
// ControlSubTask/CreateNextSubTask_AfterSimpleCarAlign are
// inherited from CTaskComplexEnterCar (vtable TERAMATI at
// 0x835FE8); the D1/D2 slot there points at the EnterCar D2
// body (0x5FD860, identical-code folded), so the empty
// derived dtor here is the same behaviour with its own
// symbol. Clone copies vehicle + seat through the ctor and
// then also copies m_iMoveState over the ctor default
// (quirk, TERAMATI); everything else resets.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplexEnterCar comes from TaskComplexEnterCar.h;
//   CTaskComplex/CTask from TaskComplexFollowNodeRoute.h /
//   TaskAttack.h via it. Do not include TaskManager.h in the
//   same TU (duplicate CTaskComplex).
// - CVehicle is forward-declared only (via the base header);
//   externals are reached via asm labels with the original
//   mangled names.
// - TaskComplexArrestPed.cpp already reaches this ctor and
//   Task.cpp CreateTask through local asm-label stand-ins;
//   those resolve to the definitions here.

class CTaskComplexOpenPassengerDoor
    : public CTaskComplexEnterCar {
public:
    // targetSeat is stored raw into the base m_iTargetSeat;
    // the vehicle reference is registered only when non-null
    // (TERAMATI).
    CTaskComplexOpenPassengerDoor(CVehicle* vehicle,
                                  int32 targetSeat);
    // 0x600A24 (C1/C2)
    ~CTaskComplexOpenPassengerDoor() override;
    // 0x5FD860 (D1/D2, folded with the base) / D0 0x600AC8

    CTask* Clone() const override;      // 0x60A2A0
    int32 GetTaskType() const override; // 0x60A35C, returns 728
    void Serialize() override;          // 0x60A364

    static CTask* CreateTask(); // 0x58825C

    // Declared in the original header (DWARF :423) but with
    // no out-of-line symbol and no inlined instance found in
    // the locked build, so the body is inline here too.
    // Polarity is INFERENSI (same pattern as
    // AchievedDragPedFromCar): the quitAfterOpeningDoor bit
    // starts set in the ctor and the base clears it once the
    // door has been opened, so achieved means the bit is
    // clear. BELUM TERBUKTI on device.
    bool AchievedOpenPassengerDoor() const {
        return !m_bQuitAfterOpeningDoor;
    }
};
VALIDATE_SIZE(CTaskComplexOpenPassengerDoor, 0x70);
