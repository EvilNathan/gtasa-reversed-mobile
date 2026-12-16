#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskAttack.h"     // CTask, CTaskSimple

// CTaskSimpleThrowControl — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:544, size 0x30). All 9
// ledger rows (C1/C2 and D1/D2 share bodies) reimplemented
// in TaskSimpleThrowControl.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1021 (0x3FD). Control task for the secondary
// throw task (CTaskSimpleThrowProjectile, type 1018/0x3FA):
// ProcessPed forces the ped move state to 1
// (PEDMOVE_STILL, name from Peds/Ped.h), aborts a foreign
// secondary task in slot 0, creates the throw task once
// (m_bStartedThrowTask), turns the ped toward the target
// entity position (or m_vecTargetPos when there is no
// target), and keeps the throw task's target position
// synced from m_vecTargetPos while it runs.
//
// Quirks kept (TERAMATI): MakeAbortable ignores priority
// entirely and delegates to the secondary task unchecked
// whenever GetTaskThrow() is non-null, else returns true;
// ProcessPed re-fetches the secondary task for every use
// and dereferences GetTaskThrow() unchecked once
// m_bStartedThrowTask is set; a zero m_vecTargetPos with a
// target still turns toward the target but never syncs a
// position into the throw task; a throw task that already
// exists without m_bStartedThrowTask never gets its
// position synced and ProcessPed never finishes from it.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (already
//   reversed); CVector from Core/Vector.h. The original
//   decl lives in Task/TaskAttack.h alongside
//   CTaskSimpleFight; this class is split into its own
//   header here. CTaskSimpleThrowProjectile (created by
//   ProcessPed) comes from TaskSimpleThrowProjectile.h.
// - CPed/CEntity/CEvent are forward-declared only; the
//   .cpp reaches their fields by raw offset (each offset
//   noted) and externals via asm labels with the original
//   mangled names. Serialize is not overridden (inherits
//   CTask::Serialize, vtable slot 8).

class CPed;
class CEntity;
class CEvent;

class CTaskSimpleThrowControl : public CTaskSimple {
public:
    bool m_bIsFinished;       // 0x10
    bool m_bStartedThrowTask; // 0x11
    uint8 m_pad12[6];         // 0x12, untouched by the ctor
    CEntity* m_pTargetEntity; // 0x18
    CVector m_vecTargetPos;   // 0x20
    uint8 m_pad2C[4];         // 0x2C

    // A null targetPos leaves m_vecTargetPos zeroed; the
    // target reference is registered before the position
    // copy (order TERAMATI).
    CTaskSimpleThrowControl(CEntity* target,
                            const CVector* targetPos); // 0x5E14E8
    ~CTaskSimpleThrowControl() override; // 0x5E1560/D0 0x5E15A0

    CTask* Clone() const override;      // 0x5EE4B8
    int32 GetTaskType() const override; // 0x5EE53C, returns 1021
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E15E8
    bool ProcessPed(CPed* ped) override;              // 0x5E1658
};
VALIDATE_SIZE(CTaskSimpleThrowControl, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleThrowControl, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleThrowControl, m_bStartedThrowTask,
                0x11);
VALIDATE_OFFSET(CTaskSimpleThrowControl, m_pTargetEntity, 0x18);
VALIDATE_OFFSET(CTaskSimpleThrowControl, m_vecTargetPos, 0x20);
#pragma GCC diagnostic pop
