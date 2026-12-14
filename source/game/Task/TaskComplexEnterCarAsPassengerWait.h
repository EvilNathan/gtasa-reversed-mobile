#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexEnterCarAsPassengerWait — original in
// Task/TaskCar.cpp (DWARF decl Task/TaskCar.h:609, size
// 0x38). All 13 ledger symbols (11 bodies; C1/C2 and D1/D2
// share addresses) reimplemented in
// TaskComplexEnterCarAsPassengerWait.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., verified before starting). Status:
// reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 718. Direct CTaskComplex subclass. The ped
// waits for m_pWaitForPed to get in (833 wait-until-ped-in-
// car, or 903 go-to-point-and-stand-still beside the car
// while waiting), then enters as passenger (712 timed
// enter, time -1, carry set); a ped already a passenger of
// the target vehicle instead sits in it (719 car drive
// timed). After 712, if the ped is still not in a vehicle,
// it faces the car and stands still (244 sequence), then
// retries 712, counting failures in m_iEnterCarFails; once
// the pre-increment count exceeds 14 it finishes (1302,
// nullptr). ControlSubTask plays a one-shot ped sample
// (35 when waiting for the player, 40 when the group leader
// is the player and has an active 807 task) and retargets
// a 903 subtask as the vehicle moves. There are no
// MakeAbortable/StopTimer overrides (not in the ledger),
// so the base slots are inherited (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtasks (712 /
//   719) get their vtable pointers from weak extern
//   references to the original vtable symbols, so host
//   tests link without stubbing them.
// - Events/GroupEventHandler.cpp already reaches this ctor
//   and dtor through asm labels; switch it to this header
//   at dedupe. tests/collision_stubs.cpp carries weak inert
//   stubs for this ctor/dtor (integration must drop them).

class CPed;
class CVehicle;

class CTaskComplexEnterCarAsPassengerWait : public CTaskComplex {
public:
    // Both references are registered only when non-null
    // (TERAMATI). m_iEnterCarFails and m_bPlayedSample
    // start 0; the pad bytes at 0x2D..0x2F and 0x35..0x37
    // stay uninitialised (quirk, TERAMATI).
    CTaskComplexEnterCarAsPassengerWait(CVehicle* vehicle,
                                        CPed* waitForPed,
                                        bool forceFrontSeat,
                                        int32 moveState);
    // 0x601558 (C1/C2)
    ~CTaskComplexEnterCarAsPassengerWait() override;
    // 0x6015F8 / D0 0x601648

    // Declared in the original header (DWARF line 630) but
    // only ever inlined — no out-of-line symbol in the
    // ledger, so the body is inline here too (semantics
    // INFERENSI from the name/field).
    CVehicle* GetTargetVehicle() const { return m_pTargetVehicle; }

    // Inline ctor with the stored fields; the fail count
    // and played-sample flag reset (TERAMATI).
    CTask* Clone() const override;      // 0x60A968
    int32 GetTaskType() const override; // 0x60AA04, returns 718
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6016A0
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x601A70
    CTask* ControlSubTask(CPed* ped) override;     // 0x601AF4
    void Serialize() override;                     // 0x60AA0C

    static CTask* CreateTask(); // 0x587A24

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    CPed* m_pWaitForPed;        // 0x20
    int32 m_iEnterCarFails;     // 0x28
    bool m_bForceFrontSeat;     // 0x2C
    uint8 m_pad2D[3];           // 0x2D
    int32 m_iMoveState;         // 0x30
    bool m_bPlayedSample;       // 0x34
    uint8 m_pad35[3];           // 0x35

    // 244 / 712 / 719 / 833 / 903 as above; other types
    // (including 1302) nullptr. 0x60177C, const in the
    // original.
    CTask* CreateSubTask(int32 type, CPed* ped) const;
};
VALIDATE_SIZE(CTaskComplexEnterCarAsPassengerWait, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerWait,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerWait,
                m_pWaitForPed, 0x20);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerWait,
                m_iEnterCarFails, 0x28);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerWait,
                m_bForceFrontSeat, 0x2C);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerWait,
                m_iMoveState, 0x30);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerWait,
                m_bPlayedSample, 0x34);
#pragma GCC diagnostic pop
