#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexEnterCar — original in Task/TaskCar.cpp (DWARF
// decl Task/TaskCar.h:216, size 0x70). All 18 ledger symbols
// reimplemented in TaskComplexEnterCar.cpp from the arm64
// disassembly at 0x5FD7A0..0x6007E0 of the locked target
// build (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Abstract base of the AsDriver/AsPassenger family: the
// deleting destructor D0 (0x5FD8E8) is a bare `brk #1` trap
// and there is no C1 symbol (only the C2 base ctor, inlined
// into the derived ctors), so this class is never constructed
// or deleted directly in the original. Clone/GetTaskType
// stay pure in the ab39a4ce vtable (slots 2/5), which the
// canonical TaskAttack.h/TaskComplex copies now spell, so
// this TU emits no C1 and D0 traps. Serialize is inherited;
// CreateNextSubTask_AfterSimpleCarAlign is the one new
// virtual (vtable slot 13).
//
// Subtask types created/seen here: 200 none, 203 stand still,
// 208 fall and get up, 704 leave car, 715 enter boat, 719 car
// drive timed, 800 go to car door, 801 car align, 802 open
// door, 803 open locked door, 804 pick up bike, 805 close
// door from inside, 806 close door from outside, 807 car get
// in, 808 car shuffle, 810 wait for door, 811 set ped in as
// passenger, 812 set ped in as driver, 816 set ped out, 817
// (undragged passengers leave, then 812), 820 slow drag ped
// out, 829 wait until ped out, 1302 finished (CreateSubTask
// runs the quit cleanup and returns nullptr).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included in
//   the same TU. CTask/CTaskSimple come from TaskAttack.h
//   via it.
// - CPed/CVehicle/CEvent/CTaskUtilityLineUpPedWithCar are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names. The inline-
//   constructed subtasks/events (704/715/719/200 and the
//   leader events) get their vtable pointers from weak
//   extern references to the original vtable symbols, so
//   host tests link without stubbing them.
// - Core/Cam.cpp and Collision/Collision.cpp already reach
//   GetCameraStickModifier/GetCameraAvoidVehicle through
//   local stand-ins; tests/collision_stubs.cpp has a weak
//   stub for GetCameraAvoidVehicle that the real definition
//   here supersedes.

class CPed;
class CVehicle;
class CEvent;
class CTaskUtilityLineUpPedWithCar;

class CTaskComplexEnterCar : public CTaskComplex {
public:
    // m_iMoveState starts 6, m_fCruiseSpeed -1; the top
    // nibble of the flag byte, m_vTargetDoorPos and
    // m_iEnterCarStartTime are left as whatever the
    // allocation contained (quirk, TERAMATI). The vehicle
    // reference is registered only when non-null.
    CTaskComplexEnterCar(CVehicle* vehicle, bool asDriver,
                         bool quitAfterOpeningDoor,
                         bool quitAfterDraggingPedOut,
                         bool carryOnAfterFallingOff);
    // 0x5FD7A0 (C2 only)
    // Cleans up the vehicle reference, deletes the line-up
    // utility with the global operator delete, subtracts
    // m_nNumGettingInSet from the vehicle's getting-in count
    // and clears its getting-in flags (TERAMATI).
    ~CTaskComplexEnterCar() override; // 0x5FD860 / D0 0x5FD8E8

    // Priority 2 aborts the subtask, stands the ped still,
    // sets the ped out and closes the door from outside
    // (stack tasks, results ignored) and returns true; any
    // other priority only forwards to a type-800 subtask.
    // No vehicle also returns true; a null subtask is
    // dereferenced (quirk, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FDE48
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5FEAA8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5FDF94
    CTask* ControlSubTask(CPed* ped) override;     // 0x5FFC18
    // New virtual, slot 13. Also does the occupant LookAt
    // pass before returning (unless the vehicle flag byte
    // +0x569 bit 1 is set).
    virtual CTask* CreateNextSubTask_AfterSimpleCarAlign(
        CPed* ped); // 0x5FFEE0

    // Declared in the original header (DWARF) but only ever
    // inlined — no out-of-line symbol in the ledger, so the
    // bodies are inline here too (semantics INFERENSI from
    // the names/fields).
    void SetMoveState(int32 moveState) { m_iMoveState = moveState; }
    CVehicle* GetTargetVehicle() const { return m_pTargetVehicle; }
    int32 GetTargetDoor() const { return m_iTargetDoor; }
    int32 GetEnterCarStartTime() const {
        return m_iEnterCarStartTime;
    }

    // m_vTargetDoorPos once a door is chosen, else the
    // type-800 subtask's target (+0x48), else zero.
    CVector GetTargetPos(); // 0x5FD8EC
    void GetCameraStickModifier(CPed* ped, float dist,
                                float& a, float& b, float& c,
                                float& d); // 0x5FD968
    // The vehicle while the subtask type is one of
    // 203/704/715/719/801..805/807/808/811/812/816/817/820,
    // else nullptr.
    CVehicle* GetCameraAvoidVehicle(); // 0x5FDDB4

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle;            // 0x18
    uint8 m_bAsDriver : 1;                 // 0x20 bit0
    uint8 m_bQuitAfterOpeningDoor : 1;     // bit1
    uint8 m_bQuitAfterDraggingPedOut : 1;  // bit2
    uint8 m_bCarryOnAfterFallingOff : 1;   // bit3
    uint8 m_pad21[3];                      // 0x21
    int32 m_iTargetDoor;                   // 0x24
    int32 m_iTargetDoorOppositeToFlag;     // 0x28
    int32 m_iTargetSeat;                   // 0x2C
    int32 m_iDraggedPedDownTime;           // 0x30
    int32 m_iMoveState;                    // 0x34
    uint8 m_nNumGettingInSet;              // 0x38
    uint8 m_nCamMovementChoice;            // 0x39
    uint8 m_pad3A[2];                      // 0x3A
    // Anonymous union: the repo CVector zero-initialises,
    // the original leaves this untouched in the ctor.
    union { CVector m_vTargetDoorPos; };   // 0x3C
    CTaskUtilityLineUpPedWithCar*
        m_pTaskUtilityLineUpPedWithCar;    // 0x48
    bool m_bIsAborting;                    // 0x50
    uint8 m_pad51[7];                      // 0x51
    CPed* m_pDraggedPed;                   // 0x58
    uint8 m_nDoorFlagsSet;                 // 0x60
    uint8 m_pad61[3];                      // 0x61
    float m_fCruiseSpeed;                  // 0x64
    int32 m_iEnterCarStartTime;            // 0x68
    uint8 m_pad6C[4];                      // 0x6C

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5FE320
    // 10 only when entering as driver through door 8, else 0
    // (quirk, TERAMATI).
    int32 ComputeTargetDoorOppositeToFlag(); // 0x5FF9E0
    // The ped argument is unused (TERAMATI).
    void SetVehicleFlags(CPed* ped); // 0x5FFA04
    void PrepareVehicleForPedEnter(CPed* ped); // 0x5FFAA4
    void PreparePedForVehicleEnter(CPed* ped); // 0x5FFB20
    // Leaks any previous utility (quirk, TERAMATI).
    void CreateTaskUtilityLineUpPedWithCar(CPed* ped); // 0x5FFB84
};
VALIDATE_SIZE(CTaskComplexEnterCar, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEnterCar, m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_iTargetDoor, 0x24);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_iTargetDoorOppositeToFlag,
                0x28);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_iTargetSeat, 0x2C);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_iDraggedPedDownTime, 0x30);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_iMoveState, 0x34);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_nNumGettingInSet, 0x38);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_nCamMovementChoice, 0x39);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_vTargetDoorPos, 0x3C);
VALIDATE_OFFSET(CTaskComplexEnterCar,
                m_pTaskUtilityLineUpPedWithCar, 0x48);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_bIsAborting, 0x50);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_pDraggedPed, 0x58);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_nDoorFlagsSet, 0x60);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_fCruiseSpeed, 0x64);
VALIDATE_OFFSET(CTaskComplexEnterCar, m_iEnterCarStartTime, 0x68);
#pragma GCC diagnostic pop
