#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (m_vecLosBlocked*)
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex
                                        // (via TaskAttack.h: CTask)

// CTaskComplexKillPedOnFootArmed — original in
// Task/TaskAttack.cpp (DWARF decl Task/TaskAttack.h:980, size
// 0x70). All 14 ledger symbols (12 unique addresses: ctor C1/C2
// and dtor D1/D2 share bodies) reimplemented in
// TaskComplexKillPedOnFootArmed.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1002. Subtask types created here: 202 pause, 203
// stand still, 415 duck, 900 go to point (cover), 901/907 seek
// entity, 903 go to point and stand still (cover side point),
// 1020 gun control (or throw control when the weapon-info byte
// at +0x19 bit0 is set). CreateNextSubTask also reacts to
// subtask types 900..907 and 1020..1022.
//
// Quirks kept (TERAMATI): LineOfSightClearForAttack computes
// the weapon info and discards it, and dereferences the target
// without a null check on the recompute path; several paths
// recompute the weapon info only to discard it; the seek
// subtask built with a computed radius leaves its +0x30 float
// as allocation garbage and keeps the high nibble of its +0x5C
// byte; Clone copies only m_bAimImmediate besides the ctor
// arguments; IsPedInLeaderFiringLine never reads `this`;
// ControlSubTask returns nullptr (not the subtask) when the
// target is missing/dead, before the duck-secondary flagging.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical CTaskComplex copy in TaskManager.h must not be
//   included in the same TU).
// - TaskComplexKillPedOnFoot.cpp builds this class inline
//   field by field with a weak extern reference to its vtable;
//   replace that with this header/ctor at dedupe.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   Inline-built subtasks (202/901/907/1020) get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

class CTaskComplexKillPedOnFootArmed : public CTaskComplex {
public:
    // Values INFERENSI from the bit/competence comparisons
    // (ducking bits 0/1/2, competence 0/1/2; DWARF enum at
    // TaskAttack.h:984, enumerator names BELUM TERBUKTI).
    enum {
        NO_DUCKING = 0,
        DUCK_WHEN_PLAYER_SHOOTING = 1,
        DUCK_WHEN_I_SHOOT = 2,
        DUCK_RANDOMLY = 4,
    };
    enum {
        COMPETENCE_CRAP = 0,
        COMPETENCE_AVERAGE = 1,
        COMPETENCE_GOOD = 2,
    };

    // competence is stored truncated to int8. Registers a
    // reference on target when non-null. The LOS-blocked
    // positions start at (0, 0, -9999).
    CTaskComplexKillPedOnFootArmed(CPed* target,
                                   uint32 duckingConditions,
                                   uint32 timeToDuck,
                                   uint32 percentageDuckChance,
                                   int32 competence);
    // 0x5E5A40 (C1/C2)
    ~CTaskComplexKillPedOnFootArmed() override;
    // 0x5E5AEC / D0 0x5E5B2C

    CTask* Clone() const override;        // 0x5EEC48
    int32 GetTaskType() const override;   // 0x5EECFC, 1002
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E5B74
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5E6818
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5E5C0C
    CTask* ControlSubTask(CPed* ped) override;     // 0x5E769C

    // Declared in DWARF (TaskAttack.h:1008-1010) but inlined
    // at every call site in the locked build; bodies INFERENSI
    // from the byte writes. No ledger symbols.
    void SetAimImmediate(const bool aim) {
        m_bAimImmediate = aim ? 1 : 0;
    }
    void SetShotFiredByPlayerFlag(bool shot) {
        m_bShotFiredByPlayerFlag = shot;
    }

    // Cached line-of-sight test (see .cpp). No null check on
    // the target on the recompute path (quirk, TERAMATI).
    bool LineOfSightClearForAttack(CPed* ped); // 0x5E5E84
    // Never reads `this` (quirk, TERAMATI).
    bool IsPedInLeaderFiringLine(CPed* ped) const; // 0x5E74C0

public: // protected in the original (DWARF)
    CPed* m_pTargetPed;               // 0x18
    uint32 m_nShootTimer;             // 0x20
    uint32 m_nLastAttackTime;         // 0x24
    uint32 m_nTimeOfLastRoll;         // 0x28
    uint32 m_nDuckingConditions;      // 0x2C
    uint32 m_nTimeToDuck;             // 0x30
    uint32 m_nPercentageDuckChance;   // 0x34
    uint32 m_nDuckTimer;              // 0x38
    uint32 m_nStrafeTimer;            // 0x3C
    int8 m_nCompetence;               // 0x40
    uint8 m_StrafeDirection;          // 0x41
    bool m_bStrafeBack;               // 0x42
    bool m_bShotFiredByPlayerFlag;    // 0x43
    bool m_bNewTarget;                // 0x44
    uint8 m_bAimImmediate;            // 0x45 (DWARF bool8)
    CVector m_vecLosBlockedOurPos;    // 0x48
    CVector m_vecLosBlockedTargetPos; // 0x54
    uint32 m_nLosBlockedTime;         // 0x60
    uint32 m_nLosClearTime;           // 0x64
    int32 m_iNeedToMoveInCloserTime;  // 0x68

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5E618C
};
VALIDATE_SIZE(CTaskComplexKillPedOnFootArmed, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_pTargetPed,
                0x18);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_nShootTimer,
                0x20);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_nLastAttackTime, 0x24);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_nTimeOfLastRoll, 0x28);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_nDuckingConditions, 0x2C);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_nTimeToDuck,
                0x30);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_nPercentageDuckChance, 0x34);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_nDuckTimer,
                0x38);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_nStrafeTimer,
                0x3C);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_nCompetence,
                0x40);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_StrafeDirection, 0x41);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_bStrafeBack,
                0x42);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_bShotFiredByPlayerFlag, 0x43);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_bNewTarget,
                0x44);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_bAimImmediate,
                0x45);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_vecLosBlockedOurPos, 0x48);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_vecLosBlockedTargetPos, 0x54);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_nLosBlockedTime, 0x60);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed, m_nLosClearTime,
                0x64);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootArmed,
                m_iNeedToMoveInCloserTime, 0x68);
#pragma GCC diagnostic pop
