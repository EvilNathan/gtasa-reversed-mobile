#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskSimpleUseGun.h" // CTask/CTaskSimple, bool8, CTaskSimpleUseGun

// CTaskSimpleGunControl — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:421, size 0x50). All 12
// ledger symbols reimplemented in TaskSimpleGunControl.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Drives the secondary CTaskSimpleUseGun (task type 1017):
// creates it (command 1) or resets it on the first frame when
// m_nFiringTask < 6, then each ProcessPed picks the UseGun
// command (m_nFiringTask 0..6 switch, reloading forces 4,
// pistol-whip 5, finished/duration expiry 6), schedules
// m_nNextAttackTime from DEFAULT_GUN_ATTACK_PERIOD (2000,
// doubled for weapon type 2), faces the target and either
// feeds move control or ends the duration out of weapon
// range. ProcessPed returns true only when finished.
//
// Quirks kept (TERAMATI): the ctor never writes
// m_bAimImmediate (+0x4A) or the pads — Clone copies
// m_bAimImmediate explicitly after constructing; Serialize
// saves only task type, target type/ref (vehicle 2 / ped 3
// only; other types save no ref) and the two vectors, and
// CreateTask rebuilds with firing task 1, burst 1,
// duration -1; MakeAbortable never touches this task's own
// fields, writes the secondary task's countdown/fired flag
// through GetTaskSecondary(0) unchecked, and calls
// GetTaskDuck twice before ForceStopMove.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CTaskSimpleUseGun come from
//   TaskSimpleUseGun.h (already reversed). EventHandler.cpp,
//   TaskComplexWaitForBackup.cpp and
//   TaskComplexGoToPointAiming.cpp declare this ctor via asm
//   labels and TaskComplexKillPedOnFootArmed.cpp /
//   TaskComplexDestroyCarArmed.cpp reference the vtable via
//   a weak extern — point them at this header.
// - CPed/CEntity/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names.
// - SetAimImmediate/GetFiringTask/IsLineOfSightBlocked are
//   declared in DWARF (TaskAttack.h:444-447) but have no
//   out-of-line symbols in the locked build (inlined); their
//   bodies are INFERENSI / BELUM TERBUKTI, so they are
//   declared only, not defined.

class CPed;
class CEntity;
class CEvent;

class CTaskSimpleGunControl : public CTaskSimple {
public:
    static uint32 DEFAULT_GUN_ATTACK_PERIOD; // 0x88CD88, 2000

    bool m_bIsFinished;       // 0x10
    uint8 m_pad11[7];         // 0x11 (untouched by ctor)
    CEntity* m_pTargetEntity; // 0x18
    CVector m_vecTargetPos;   // 0x20
    CVector m_vecMoveTarget;  // 0x2C
    int32 m_nDuration;        // 0x38
    int16 m_nBurstLength;     // 0x3C
    int8 m_nFiringTask;       // 0x3E
    uint8 m_pad3F;            // 0x3F (untouched by ctor)
    float m_fAttackFreq;      // 0x40, ctor 1.0f
    uint32 m_nNextAttackTime; // 0x44, ctor 0
    bool m_bFirstTime;        // 0x48, ctor true
    bool m_bBlockedLOS;       // 0x49, ctor false
    bool8 m_bAimImmediate;    // 0x4A, NOT written by ctor
    uint8 m_pad4B[5];         // 0x4B (untouched by ctor)

    // Null targetPos/moveTarget leave the zeroed vectors.
    CTaskSimpleGunControl(CEntity* target,
                          const CVector* targetPos,
                          const CVector* moveTarget,
                          int8 firingTask, int16 burstLength,
                          int32 duration); // 0x5E0228
    ~CTaskSimpleGunControl() override;     // 0x5E02F4 / D0 0x5E0334

    CTask* Clone() const override;       // 0x5EE168
    int32 GetTaskType() const override;  // 0x5EE24C, returns 1020
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E037C
    bool ProcessPed(CPed* ped) override; // 0x5E0474
    void Serialize() override;           // 0x5EE254

    void SetAimImmediate(bool aimImmediate); // DWARF only
    int8 GetFiringTask();                    // DWARF only
    bool IsLineOfSightBlocked();             // DWARF only

    // Same firing task keeps m_nNextAttackTime; a changed one
    // zeroes it. Null entity/vectors leave the old values;
    // a non-null entity is re-registered even if unchanged
    // (quirks, TERAMATI).
    void ChangeFiringTask(int8 firingTask, CEntity* entity,
                          CVector* targetPos,
                          CVector* moveTarget); // 0x5E0DA4

    static CTask* CreateTask(); // 0x58ACB8
};
VALIDATE_SIZE(CTaskSimpleGunControl, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleGunControl, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_pTargetEntity, 0x18);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_vecTargetPos, 0x20);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_vecMoveTarget, 0x2C);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_nDuration, 0x38);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_nBurstLength, 0x3C);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_nFiringTask, 0x3E);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_fAttackFreq, 0x40);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_nNextAttackTime, 0x44);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_bFirstTime, 0x48);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_bBlockedLOS, 0x49);
VALIDATE_OFFSET(CTaskSimpleGunControl, m_bAimImmediate, 0x4A);
#pragma GCC diagnostic pop
