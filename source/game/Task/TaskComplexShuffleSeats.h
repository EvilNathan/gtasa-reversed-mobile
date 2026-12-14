#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexShuffleSeats — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1856, size 0x48). All 14 ledger
// rows (12 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in TaskComplexShuffleSeats.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 720. Subtask types created/seen here: 808 car
// shuffle, 811 set ped in as passenger, 812 set ped in as
// driver, 816 set ped out, 200 (only finishes the ped, see
// .cpp), 1302 (finished; likewise). Door ids: 8/9/10/11
// (10 = driver seat, INFERENSI from the seat pointers read).
//
// Quirks kept (TERAMATI): the ctor/Clone initialise only the
// vehicle, the line-up pointer (nullptr) and m_bIsAborting
// (false) — m_iStartDoor, m_iDestinationDoor and
// m_vTargetDoorPos are left as whatever the allocation
// contained, and m_vTargetDoorPos is never written by any
// function of this class. Clone therefore does not copy the
// doors. CreateTaskUtilityLineUpPedWithCar overwrites the
// line-up pointer without deleting the old one (leak).
// ControlSubTask calls the subtask's GetTaskType() and throws
// the result away. Serialize saves only the task type and
// the vehicle pool ref (or -1).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included in
//   the same TU.
// - CPed/CVehicle/CEvent/CTaskUtilityLineUpPedWithCar are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names.
// - DWARF declares a static CreateTask() (TaskCar.h:1881) but
//   the locked binary has no such symbol and the ledger has
//   no row for it (TERAMATI); declared only, not defined.

class CPed;
class CVehicle;
class CEvent;
class CTaskUtilityLineUpPedWithCar;

class CTaskComplexShuffleSeats : public CTaskComplex {
public:
    // Registers the vehicle reference only when non-null.
    CTaskComplexShuffleSeats(CVehicle* vehicle); // 0x607F54 (C1/C2)
    // Cleans up the vehicle reference; deletes the line-up
    // utility (its dtor + global operator delete).
    ~CTaskComplexShuffleSeats() override; // 0x607FAC / D0 0x608004

    // Inline ctor with only the vehicle (doors not copied).
    CTask* Clone() const override;      // 0x60C8EC
    int32 GetTaskType() const override; // 0x60C94C, returns 720
    // Only priority 2 is forwarded to the subtask; anything
    // else returns false without touching it.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x608064
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x6081BC
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x608334
    CTask* ControlSubTask(CPed* ped) override;        // 0x608470
    void Serialize() override;                        // 0x60C954

    static CTask* CreateTask(); // declared in DWARF, no body

public: // protected in the original (DWARF)
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x608084
    // Sets m_iStartDoor from the seat the ped occupies and
    // builds the line-up utility from the door-open position
    // relative to the ped. No null checks on vehicle/ped.
    void CreateTaskUtilityLineUpPedWithCar(CPed* ped); // 0x6083A4

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iStartDoor;         // 0x20, uninitialised by ctor
    int32 m_iDestinationDoor;   // 0x24, uninitialised by ctor
    // Union so the ctor leaves it untouched like the original
    // (CVector's default member initialisers would zero it).
    union {
        CVector m_vTargetDoorPos; // 0x28, never written here
    };
    CTaskUtilityLineUpPedWithCar*
        m_pTaskUtilityLineUpPedWithCar; // 0x38
    bool m_bIsAborting;                 // 0x40
};
VALIDATE_SIZE(CTaskComplexShuffleSeats, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexShuffleSeats, m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexShuffleSeats, m_iStartDoor, 0x20);
VALIDATE_OFFSET(CTaskComplexShuffleSeats, m_iDestinationDoor, 0x24);
VALIDATE_OFFSET(CTaskComplexShuffleSeats, m_vTargetDoorPos, 0x28);
VALIDATE_OFFSET(CTaskComplexShuffleSeats,
                m_pTaskUtilityLineUpPedWithCar, 0x38);
VALIDATE_OFFSET(CTaskComplexShuffleSeats, m_bIsAborting, 0x40);
#pragma GCC diagnostic pop
