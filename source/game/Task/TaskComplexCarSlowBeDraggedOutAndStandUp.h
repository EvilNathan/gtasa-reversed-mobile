#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexCarSlowBeDraggedOutAndStandUp — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1345, size 0x28). All 12 ledger
// symbols reimplemented in
// TaskComplexCarSlowBeDraggedOutAndStandUp.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 824. Subtask types created here: 206 get up and
// stand still, 704 leave car (only for certain vehicle model
// bytes, see .cpp), 816 car set ped out, 823 car slow be
// dragged out (inline-constructed, draggedBySelf=false); any
// other type yields nullptr.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included in
//   the same TU.
// - CPed/CVehicle/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtasks (816/823)
//   get their vtable pointers from weak extern references to
//   the original vtable symbols, so host tests link without
//   stubbing them.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexCarSlowBeDraggedOutAndStandUp
    : public CTaskComplex {
public:
    // The vehicle reference is registered only when non-null
    // (TERAMATI).
    CTaskComplexCarSlowBeDraggedOutAndStandUp(CVehicle* vehicle,
                                              int32 targetDoor);
    // 0x6143A8 (C1/C2)
    // Cleans up the vehicle reference when non-null.
    ~CTaskComplexCarSlowBeDraggedOutAndStandUp() override;
    // 0x61440C (D1/D2) / D0 0x61444C

    // Inline ctor with the stored fields (TERAMATI).
    CTask* Clone() const override;      // 0x617044
    int32 GetTaskType() const override; // 0x6170AC, returns 824
    // Only priority 2 aborts: tail-forwards to the subtask
    // (dereferenced without a null check, quirk) and returns
    // its result; otherwise false (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x614494
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x61462C
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x6146D8
    // Just returns m_pSubTask; ped is unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x614818

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iTargetDoor;        // 0x20

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x6144B4
};
VALIDATE_SIZE(CTaskComplexCarSlowBeDraggedOutAndStandUp, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexCarSlowBeDraggedOutAndStandUp,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexCarSlowBeDraggedOutAndStandUp,
                m_iTargetDoor, 0x20);
#pragma GCC diagnostic pop
