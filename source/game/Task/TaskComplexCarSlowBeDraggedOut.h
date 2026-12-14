#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexCarSlowBeDraggedOut — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1297, size 0x30). All 15 ledger
// symbols reimplemented in TaskComplexCarSlowBeDraggedOut.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 823. Subtask types created here (all inline-
// constructed CTaskSimple subclasses): 816 car set ped out,
// 821 car slow be dragged out, 822 car set ped slow dragged
// out, 834 car fall out; any other type yields nullptr.
// DWARF also declares ComputeVehicleGetOutFlag (uint32), but
// it has no symbol in the binary/ledger — it survives only
// inlined into PrepareVehicleForPedExit/CreateFirstSubTask,
// so it is replicated as a file-local helper, not defined.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included in
//   the same TU.
// - CPed/CVehicle/CEvent/CTaskUtilityLineUpPedWithCar are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names. The inline-
//   constructed subtasks get their vtable pointers from weak
//   extern references to the original vtable symbols, so host
//   tests link without stubbing them.

class CPed;
class CVehicle;
class CEvent;
class CTaskUtilityLineUpPedWithCar;

class CTaskComplexCarSlowBeDraggedOut : public CTaskComplex {
public:
    // m_pTaskUtilityLineUpPedWithCar starts nullptr; the
    // vehicle reference is registered only when non-null
    // (TERAMATI).
    CTaskComplexCarSlowBeDraggedOut(CVehicle* vehicle,
                                    int32 targetDoor,
                                    bool draggedBySelf);
    // 0x613C3C (C1/C2)
    // Cleans up the vehicle reference and deletes the line-up
    // utility with the global operator delete.
    ~CTaskComplexCarSlowBeDraggedOut() override; // 0x613CAC / D0 0x613D04

    // Inline ctor with the stored fields; the bool byte is
    // copied raw, so values > 1 survive (quirk, TERAMATI),
    // while the line-up utility resets to nullptr.
    CTask* Clone() const override;      // 0x616FC8
    int32 GetTaskType() const override; // 0x61703C, returns 823
    // Only priority 2 aborts: forwards to the subtask, then
    // runs a stack CTaskSimpleCarSetPedSlowDraggedOut's
    // ProcessPed; both results are ignored, returns true.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x613D64
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x613FB4
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x6140A4
    // Just returns m_pSubTask; ped is unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x6143A0

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iTargetDoor;        // 0x20
    bool m_bDraggedBySelf;      // 0x24
    CTaskUtilityLineUpPedWithCar*
        m_pTaskUtilityLineUpPedWithCar; // 0x28

    CTask* CreateSubTask(int32 type); // 0x613E2C
    // mallocs (global operator new) a line-up utility for a
    // zero vector and stores it, leaking any previous one
    // (quirk, TERAMATI); the ped argument is unused.
    void CreateTaskUtilityLineUpPedWithCar(CPed* ped); // 0x614350
    // Only when m_iTargetDoor is 10: sets bits in the vehicle
    // byte at +0x5A (0x48 if the driver is a player, else
    // 0x20, low 3 bits preserved). Ped is unused (TERAMATI).
    void PrepareVehicleForPedExit(CPed* ped); // 0x614270
    // Re-rotates the ped matrix to (0, 0, heading) keeping
    // its position, then SetPedState(ped, 0) (TERAMATI).
    void PreparePedForVehicleExit(CPed* ped); // 0x6142D4
};
VALIDATE_SIZE(CTaskComplexCarSlowBeDraggedOut, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexCarSlowBeDraggedOut, m_pTargetVehicle,
                0x18);
VALIDATE_OFFSET(CTaskComplexCarSlowBeDraggedOut, m_iTargetDoor,
                0x20);
VALIDATE_OFFSET(CTaskComplexCarSlowBeDraggedOut, m_bDraggedBySelf,
                0x24);
VALIDATE_OFFSET(CTaskComplexCarSlowBeDraggedOut,
                m_pTaskUtilityLineUpPedWithCar, 0x28);
#pragma GCC diagnostic pop
