#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask/CTaskSimple, CTaskSimpleFight

// CTaskSimpleFightingControl — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:253, size 0x38). All 10
// ledger symbols reimplemented in TaskSimpleFightingControl.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Drives the secondary CTaskSimpleFight (task type 1016):
// ProcessPed creates it (command 0, idle period
// FIGHT_CONTROL_TIME_TO_IDLE) when the secondary slot is
// empty, aborts a non-fight secondary and ends, otherwise
// picks the fight command — 11/12 attack when
// m_nNextAttackTime has passed (12 when the current weapon
// slot's int32 at ped+0x730+slot*0x20 is 0 and the extra
// melee combo byte ped+0x8FD is not 4), 2 block while
// m_nBlockCounter runs down, 0 idle, or CalcMoveCommand's
// 3/7/8/9/10 — then overwrites m_fAttackRange with the
// fight task's combo range, schedules the next attack, and
// feeds target+command into the fight task (ControlFight
// inlined). ProcessPed returns true only when finished or
// targetless. GetTaskType is 1019.
//
// Quirks kept (TERAMATI): the ctor never writes byte +0x11
// or bytes +0x34..0x37; m_nComboSet and m_fAttackAngle are
// stored but never read by any of these functions (the
// heading gate uses the FIGHTING_MAX_HEADING_DIFF global);
// Clone resets finished/combo/freq/timers through the ctor;
// MakeAbortable calls the event's GetEventType (vtable
// slot 2) up to six times and delegates to the secondary
// task unchecked; ProcessPed reads the secondary task's
// combo byte before its null check in the tail.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CTaskSimpleFight come from
//   TaskAttack.h (already reversed).
//   TaskComplexKillPedOnFootMelee.cpp and
//   TaskComplexDestroyCarMelee.cpp build this task inline
//   via a weak vtable extern — point them at this header.
// - CPed/CEntity/CEvent are forward-declared only (via
//   TaskAttack.h); the .cpp reaches their fields by raw
//   offset (each offset noted) and other externals via asm
//   labels with the original mangled names.
// - The FIGHT_CONTROL_* / FIGHTING_MAX_HEADING_DIFF globals
//   are declared extern here; no reversed TU defines them
//   yet (originally TaskAttack.cpp file-scope data).
// - SetAttackOffset is declared in DWARF
//   (TaskAttack.h:270) but has no out-of-line symbol in the
//   locked build (inlined); its body is INFERENSI / BELUM
//   TERBUKTI, so it is declared only, not defined.

class CTaskSimpleFightingControl : public CTaskSimple {
public:
    static uint32 DEFAULT_FIGHT_ATTACK_PERIOD; // 0x88CD5C, 2000

    bool m_bIsFinished;       // 0x10, ctor false
    uint8 m_pad11;            // 0x11 (untouched by ctor)
    int16 m_nComboSet;        // 0x12, ctor 0, never read here
    uint8 m_pad14[4];         // 0x14
    CEntity* m_pTargetEntity; // 0x18
    float m_fAttackAngle;     // 0x20, never read here
    float m_fAttackRange;     // 0x24, overwritten by ProcessPed
    float m_fAttackFreq;      // 0x28, ctor 1.0f
    uint32 m_nNextAttackTime; // 0x2C, ctor 0
    uint32 m_nBlockCounter;   // 0x30, ctor 0
    uint8 m_pad34[4];         // 0x34 (untouched by ctor)

    CTaskSimpleFightingControl(CEntity* target, float angle,
                               float range); // 0x5DCED0
    ~CTaskSimpleFightingControl() override;   // 0x5DCF40 / D0 0x5DCF80

    CTask* Clone() const override;      // 0x5EDDE0
    int32 GetTaskType() const override; // 0x5EDE5C, returns 1019
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5DCFC8
    bool ProcessPed(CPed* ped) override;              // 0x5DD1A0

    void SetAttackOffset(float angle, float range); // DWARF only

    // 0/3/7/8/9/10 move commands, -1 for none (TERAMATI).
    // Heading error beyond FIGHTING_MAX_HEADING_DIFF returns
    // 0 and pushes m_nNextAttackTime out by one time step.
    int16 CalcMoveCommand(CPed* ped); // 0x5DD5B4
};
VALIDATE_SIZE(CTaskSimpleFightingControl, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleFightingControl, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleFightingControl, m_nComboSet, 0x12);
VALIDATE_OFFSET(CTaskSimpleFightingControl, m_pTargetEntity, 0x18);
VALIDATE_OFFSET(CTaskSimpleFightingControl, m_fAttackAngle, 0x20);
VALIDATE_OFFSET(CTaskSimpleFightingControl, m_fAttackRange, 0x24);
VALIDATE_OFFSET(CTaskSimpleFightingControl, m_fAttackFreq, 0x28);
VALIDATE_OFFSET(CTaskSimpleFightingControl, m_nNextAttackTime, 0x2C);
VALIDATE_OFFSET(CTaskSimpleFightingControl, m_nBlockCounter, 0x30);
#pragma GCC diagnostic pop
