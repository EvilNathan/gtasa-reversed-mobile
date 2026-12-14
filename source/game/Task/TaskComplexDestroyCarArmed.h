#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (m_vec*Pos)
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex
                                        // (via TaskAttack.h: CTask)

// CTaskComplexDestroyCarArmed — original in
// Task/TaskAttack.cpp (DWARF decl Task/TaskAttack.h:1139,
// size 0x78). All 13 ledger symbols (11 unique addresses:
// ctor C1/C2 and dtor D1/D2 share bodies) reimplemented in
// TaskComplexDestroyCarArmed.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1005. Subtask types created here: 202 pause
// (inline ctor, duration 100, no stand-still processing
// unlike the melee/kill-ped variants), 903 go to point and
// stand still (real ctor, only when m_bUsingAttackPoint),
// 907 seek entity (inline ctor), 1020 gun control (inline
// ctor; throw control instead when the weapon-info byte at
// +0x19 bit0 is set). CreateNextSubTask also reacts to
// 1021 like 1020; anything else ends the task (CreateNext)
// or is kept unchanged (Control).
//
// Quirks kept (TERAMATI): m_bNewTarget is NOT initialised
// by the ctor (bytes 0x18..0x1F stay allocation garbage,
// Clone does not copy it either); CreateFirstSubTask
// returns nullptr for a null vehicle BEFORE clearing
// m_bNewTarget, and computes the weapon info once only to
// discard it (CalculateSearchPositionAndRanges recomputes
// it); ControlSubTask checks m_bNewTarget before the
// vehicle health, and switches 903/907 to gun control with
// no MakeAbortable check (after SetMoveState(1));
// CreateNextSubTask for 1020/1021 with ped flag +0x586
// bit5 clear seeks unconditionally (no distance test),
// while 202 with the bit set re-enters gun control only
// when strictly inside the weapon-info +0x04 range;
// MakeAbortable forwards only priorities 1 and 2, with no
// null check on the subtask. m_nShootTimer,
// m_nLastAttackTime, m_fDistanceToAttackPoint and
// m_nAttackPointIndex are only initialised here, never
// read/written by this class (who sets them: BELUM
// TERBUKTI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - TaskComplexDestroyCar.cpp builds this class inline
//   field by field with a weak extern reference to its
//   vtable; replace that with this header/ctor at dedupe.
// - CPed/CVehicle/CEvent are forward-declared only; the
//   .cpp reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline-built subtasks
//   (202/907/1020) get their vtable pointers from weak
//   extern references to the original vtable symbols, so
//   host tests link without stubbing them.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexDestroyCarArmed : public CTaskComplex {
public:
    // Registers a reference on targetVehicle when
    // non-null. Everything from m_vecAttackerPos through
    // m_bUsingAttackPoint starts zeroed and
    // m_nAttackPointIndex at -1, but m_bNewTarget is left
    // uninitialised (quirk, TERAMATI).
    CTaskComplexDestroyCarArmed(CVehicle* targetVehicle,
                                uint32 duckingConditions,
                                uint32 timeToDuck,
                                uint32 percentageDuckChance);
    // 0x5EAF84 (C1/C2)
    ~CTaskComplexDestroyCarArmed() override;
    // 0x5EB01C / D0 0x5EB05C

    // Only the ctor arguments survive the clone (TERAMATI).
    CTask* Clone() const override;      // 0x5EF298
    int32 GetTaskType() const override; // 0x5EF328, 1005
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // 0x5EB0A4
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5EB0C8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5EB6B0
    CTask* ControlSubTask(CPed* ped) override;     // 0x5EB844

    // m_vecAttackerPos = ped position, m_vecTargetPos =
    // vehicle position (no null check, TERAMATI),
    // m_vecToTarget/m_fDistanceToTarget from the delta;
    // with half = 0.5f * weaponInfo[+0x08] (field name
    // BELUM TERBUKTI): m_fArriveRange = max(half * 0.9f,
    // 0.8f), m_fAttackRange = half * 1.1f.
    void CalculateSearchPositionAndRanges(CPed* ped);
    // 0x5EB398

public: // protected in the original (DWARF)
    bool m_bNewTarget;               // 0x18, uninit by ctor
    uint8 m_pad19[7];                // 0x19
    CVehicle* m_pTargetVehicle;      // 0x20
    CVector m_vecAttackerPos;        // 0x28
    CVector m_vecTargetPos;          // 0x34
    CVector m_vecToTarget;           // 0x40
    float m_fAttackRange;            // 0x4C
    int32 m_nShootTimer;             // 0x50
    float m_fArriveRange;            // 0x54
    uint32 m_nLastAttackTime;        // 0x58
    float m_fDistanceToTarget;       // 0x5C
    float m_fDistanceToAttackPoint;  // 0x60
    bool m_bUsingAttackPoint;        // 0x64
    uint8 m_pad65[3];                // 0x65
    int32 m_nAttackPointIndex;       // 0x68
    uint32 m_nDuckingConditions;     // 0x6C
    uint32 m_nTimeToDuck;            // 0x70
    uint32 m_nPercentageDuckChance;  // 0x74

protected:
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5EB490
};
VALIDATE_SIZE(CTaskComplexDestroyCarArmed, 0x78);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_bNewTarget,
                0x18);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_vecAttackerPos, 0x28);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_vecTargetPos,
                0x34);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_vecToTarget,
                0x40);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_fAttackRange,
                0x4C);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_nShootTimer,
                0x50);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_fArriveRange,
                0x54);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_nLastAttackTime, 0x58);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_fDistanceToTarget, 0x5C);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_fDistanceToAttackPoint, 0x60);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_bUsingAttackPoint, 0x64);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_nAttackPointIndex, 0x68);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_nDuckingConditions, 0x6C);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_nTimeToDuck,
                0x70);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed,
                m_nPercentageDuckChance, 0x74);
#pragma GCC diagnostic pop
