#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarSetPedInAsDriver — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:784, size 0x38). All 9 ledger
// symbols reimplemented in
// TaskSimpleCarSetPedInAsDriver.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., ctor 0x61109C, dtor 0x611110/D0
// 0x611150, ProcessPed 0x611198, Clone/GetTaskType/
// MakeAbortable 0x616B48..0x616BE4). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI. Member names/types/offsets are DWARF
// (TaskCarAccessories.h:828-839).
//
// Task type 812 (0x32C). Quirks kept as read (TERAMATI):
// - MakeAbortable always returns false, touches nothing.
// - Clone copies only 0x30..0x32 (warping/door-flags/
//   getting-in) after the inline ctor; m_bIsFinished and
//   m_pAnim restart zeroed, never copied.
// - ProcessPed always returns true and never reads or
//   writes m_bIsFinished / m_pAnim.
// - ProcessPed dereferences m_pTargetVehicle unchecked
//   almost everywhere (driver slot +0x5A0 first); the one
//   null check is the trailing law-enforcement block.
//   RegisterReference on the ped's vehicle slot is also
//   called unchecked, even for a null vehicle.
// - A different current driver is warped out (stack
//   CTaskSimpleCarSetPedOut, switchOffEngine + warping
//   true) only when none of task types 704/824/705/826
//   is active on that driver (checked in that order,
//   short-circuit).
// - The follow-up CTaskSimpleCarDrive (0x78) is installed
//   at task-manager slot 4 with the utility pointer
//   nulled when warping (m_bWarpingInToCar read before
//   the allocation) and its last bool false.
// - IsPlayer is re-queried four separate times; the
//   vehicle byte +0x5A rewrite is skipped entirely for a
//   non-player when (byte & 0xF8) == 0x10 and ped byte
//   +0x548 != 2 (name BELUM TERBUKTI).
// - The DWARF inline setters below have no symbol in the
//   binary/ledger (inlined at every call site); bodies are
//   INFERENSI from the member names.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/
//   CVehicle/CEvent/CAnimBlendAssociation are
//   forward-declared there. The .cpp reaches ped/vehicle
//   fields by raw offset (each offset noted) and
//   externals via asm labels with the original mangled
//   names; it reuses TaskSimpleCarSetPedOut.h for the
//   stack eviction task.
// - Other TUs reach this class via asm labels / local
//   stand-ins with the same mangled names (Core/Pools.cpp,
//   Task/TaskCarUtils.cpp, TaskComplexEnterCar.cpp,
//   TaskComplexShuffleSeats.cpp,
//   TaskComplexEnterCarAsDriverTimed.cpp,
//   TaskComplexEnterBoatAsDriver.cpp); replace those with
//   this header at dedupe.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarSetPedInAsDriver : public CTaskSimple {
public:
    bool m_bIsFinished;                    // 0x10
    uint8 m_pad11[7];                      // 0x11
    CAnimBlendAssociation* m_pAnim;        // 0x18
    CVehicle* m_pTargetVehicle;            // 0x20
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x28
    bool m_bWarpingInToCar;                // 0x30
    uint8 m_nDoorFlagsToClear;             // 0x31
    uint8 m_nNumGettingInToClear;          // 0x32
    uint8 m_pad33[5];                      // 0x33

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the rest starts zeroed.
    CTaskSimpleCarSetPedInAsDriver(
        CVehicle* vehicle,
        CTaskUtilityLineUpPedWithCar* utility); // 0x61109C
    ~CTaskSimpleCarSetPedInAsDriver() override; // 0x611110

    CTask* Clone() const override;      // 0x616B48
    int32 GetTaskType() const override; // 0x616BD4, 812
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x616BDC
    bool ProcessPed(CPed* ped) override;              // 0x611198

    // DWARF-declared inline setters, no binary symbol;
    // bodies INFERENSI from member names.
    void SetIsWarpingPedIntoCar() { m_bWarpingInToCar = true; }
    void SetDoorFlagsToClear(uint8 flags) {
        m_nDoorFlagsToClear = flags;
    }
    void SetNumGettingInToClear(uint8 num) {
        m_nNumGettingInToClear = num;
    }
};
VALIDATE_SIZE(CTaskSimpleCarSetPedInAsDriver, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsDriver, m_bIsFinished,
                0x10);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsDriver, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsDriver, m_pTargetVehicle,
                0x20);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsDriver, m_pUtility, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsDriver, m_bWarpingInToCar,
                0x30);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsDriver,
                m_nDoorFlagsToClear, 0x31);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsDriver,
                m_nNumGettingInToClear, 0x32);
#pragma GCC diagnostic pop
