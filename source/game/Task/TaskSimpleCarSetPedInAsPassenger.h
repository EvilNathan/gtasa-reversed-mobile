#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

class CTaskUtilityLineUpPedWithCar;

// CTaskSimpleCarSetPedInAsPassenger — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:720, size 0x40). All 9 ledger
// symbols reimplemented in
// TaskSimpleCarSetPedInAsPassenger.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., ctor 0x6108DC, dtor 0x610958/D0
// 0x610998, ProcessPed 0x6109E0, Clone/GetTaskType/
// MakeAbortable 0x616A98..0x616B48). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read
// from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI. Member names/types/offsets are DWARF
// (TaskCarAccessories.h:764-776).
//
// Task type 811 (0x32B). Quirks kept as read (TERAMATI):
// - MakeAbortable always returns false, touches nothing.
// - Clone copies m_bWarpingInToCar/m_nDoorFlagsToClear/
//   m_nNumGettingInToClear after the inline ctor zeroed
//   them, but not m_bIsFinished/m_pAnim (reset to
//   false/nullptr by the ctor).
// - ProcessPed always returns true. If the ped is already
//   in a vehicle (ped byte +0x585 bit 0, INFERENSI
//   in-vehicle) and m_pParent is set, the parent's vtable
//   slot 5 (GetTaskType) is called and the result
//   discarded.
// - The ped's vehicle slot (ped+0x708) is repointed to
//   m_pTargetVehicle and RegisterReference is called on
//   it unconditionally, even when m_pTargetVehicle is
//   null (later dereferences then fault, as in the
//   original).
// - A player ped triggers ClearAdrenaline and, once per
//   vehicle (flag qword vehicle+0x568 bit 17), a crime
//   report (type 6) against FindPlayerPed(-1).
// - Seat eviction: unless vehicle+0x568 bit 9 is set or
//   the computed passenger index is -1, an occupant of
//   the target seat other than the ped itself is warped
//   out with a stack CTaskSimpleCarSetPedOut (switch off
//   engine + warping-out set) unless it has an active
//   task of type 704/824/705/826 (names BELUM TERBUKTI).
//   Index -1 (or bit 9 set) still adds the ped via the
//   no-index AddPassenger overload.
// - m_bWarpingInToCar copies the vehicle position onto
//   the ped and skips the utility ProcessPed call;
//   otherwise m_pUtility is dereferenced unchecked.
// - Ped flag qword +0x584 bit 13 is cleared when vehicle
//   flag bit 9 is set and set when it is clear (inverse
//   of the seat-eviction gate, same vehicle bit).
// - A CTaskSimpleCarDrive(vehicle, utility, false) is
//   always installed at task-manager slot 4.
// - m_bIsFinished/m_pAnim are never touched by
//   ProcessPed. DWARF declares StartAnim and the three
//   setters below with external linkage but the locked
//   build has no symbol for any of them (inlined at every
//   call site, INFERENSI); setter bodies are INFERENSI
//   from the member names, StartAnim is declared only.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/
//   CVehicle/CEvent/CAnimBlendAssociation are
//   forward-declared there, CTaskUtilityLineUpPedWithCar
//   above. The .cpp reaches ped/vehicle fields by raw
//   offset (each offset noted) and externals via asm
//   labels with the original mangled names, except the
//   already-reversed CTaskSimpleCarSetPedOut /
//   CTaskSimpleCarDrive, which it uses through their
//   headers.
// - Other TUs reach this class via asm labels / local
//   stand-ins with the same mangled names (Core/Pools.cpp,
//   TaskCarUtils.cpp, TaskComplexEnterCar.cpp,
//   TaskComplexEnterCarAsPassengerTimed.cpp,
//   TaskComplexLeaveCarAsPassengerWait.cpp,
//   TaskComplexShuffleSeats.cpp); replace those with this
//   header at dedupe.

class CTaskSimpleCarSetPedInAsPassenger : public CTaskSimple {
public:
    bool m_bIsFinished;                    // 0x10
    uint8 m_pad11[7];                      // 0x11
    CAnimBlendAssociation* m_pAnim;        // 0x18
    CVehicle* m_pTargetVehicle;            // 0x20
    int32 m_iTargetDoor;                   // 0x28
    uint8 m_pad2C[4];                      // 0x2C
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x30
    bool m_bWarpingInToCar;                // 0x38
    uint8 m_nDoorFlagsToClear;             // 0x39
    uint8 m_nNumGettingInToClear;          // 0x3A
    uint8 m_pad3B[5];                      // 0x3B

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); 0x38..0x3A start zeroed.
    CTaskSimpleCarSetPedInAsPassenger(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* utility); // 0x6108DC
    ~CTaskSimpleCarSetPedInAsPassenger() override; // 0x610958 / D0 0x610998

    CTask* Clone() const override;      // 0x616A98
    int32 GetTaskType() const override; // 0x616B38, returns 811
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x616B40
    bool ProcessPed(CPed* ped) override;              // 0x6109E0

    // DWARF-declared, no binary symbol; bodies INFERENSI
    // from member names.
    void SetIsWarpingPedIntoCar() { m_bWarpingInToCar = true; }
    void SetDoorFlagsToClear(uint8 flags) {
        m_nDoorFlagsToClear = flags;
    }
    void SetNumGettingInToClear(uint8 num) {
        m_nNumGettingInToClear = num;
    }
    // DWARF-declared (TaskCarAccessories.h:771), no symbol
    // in the locked build; declared only, body
    // BELUM TERBUKTI.
    void StartAnim(const CPed* ped);
};
VALIDATE_SIZE(CTaskSimpleCarSetPedInAsPassenger, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsPassenger,
                m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsPassenger, m_pAnim,
                0x18);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsPassenger,
                m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsPassenger,
                m_iTargetDoor, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsPassenger,
                m_pUtility, 0x30);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsPassenger,
                m_bWarpingInToCar, 0x38);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsPassenger,
                m_nDoorFlagsToClear, 0x39);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInAsPassenger,
                m_nNumGettingInToClear, 0x3A);
#pragma GCC diagnostic pop
