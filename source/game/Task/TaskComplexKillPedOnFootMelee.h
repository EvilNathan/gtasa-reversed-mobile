#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (m_vecTargetPos)
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex
                                        // (via TaskAttack.h: CTask)

// CTaskComplexKillPedOnFootMelee — original in
// Task/TaskAttack.cpp (DWARF decl Task/TaskAttack.h:935, size
// 0x48). All 13 ledger symbols (11 unique addresses: ctor C1/C2
// and dtor D1/D2 share bodies) reimplemented in
// TaskComplexKillPedOnFootMelee.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1001. Subtask types created here: 202 pause, 203
// stand still (2000 ms), 244 sequence (turn to face target +
// shake fist), 907 seek entity, 1019 fighting control, 1302
// (nullptr). CreateNextSubTask/ControlSubTask also react to
// subtask types 202/203/244/907/1019; anything else ends the
// task (CreateNext) or is kept unchanged (Control).
//
// Quirks kept (TERAMATI): MakeAbortable forwards to
// m_pSubTask with no null check; Clone copies only the target
// (every other field is ctor-fresh); CreateFirstSubTask
// computes the weapon info (skill hardcoded 1) and discards
// it, and still registers the interesting event and clears
// m_bNewTarget when the target is null; ControlSubTask calls
// ped->Say(89, ...) unconditionally before any check; the
// arrive-range distance test is <= in CreateNext/CreateFirst
// but >= (keep subtask) in Control, so exact equality fights
// in one and waits in the other; CalculateSearchPosition-
// AndRanges dereferences the secondary task without a null
// check whenever a fighting task exists; m_pauseTimer is
// reset to -1 by most CreateSubTask types but left untouched
// by 202 (which instead stamps it when it was -1) and by
// unknown types.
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
//   Inline-built subtasks (202/907/1019) get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

class CTaskComplexKillPedOnFootMelee : public CTaskComplex {
public:
    // Registers a reference on target when non-null.
    // m_nAttackPointIndex/m_pauseTimer start at -1,
    // m_nLastAttackTime at 0 (r5 Clone device A/B).
    CTaskComplexKillPedOnFootMelee(CPed* target);
    // 0x5E4B8C (C1/C2)
    ~CTaskComplexKillPedOnFootMelee() override;
    // 0x5E4BF0 / D0 0x5E4C30

    CTask* Clone() const override;        // 0x5EEBD4
    int32 GetTaskType() const override;   // 0x5EEC40, 1001
    // Forwards to m_pSubTask, no null check (quirk, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E4C78
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5E4C88
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5E53F0
    CTask* ControlSubTask(CPed* ped) override;     // 0x5E5554

    // m_fAttackRange = 8; m_fArriveRange = the current combo
    // set's fGroupRange (combo index from the fighting task,
    // clamped below at 4); m_vecTargetPos = target position
    // when a target exists (TERAMATI).
    void CalculateSearchPositionAndRanges(CPed* ped);
    // 0x5E50BC

    // Declared in DWARF (TaskAttack.h:959) but inlined at
    // every call site in the locked build; body INFERENSI
    // from the byte write. No ledger symbol.
    void SetShotFiredByPlayerFlag(bool shot) {
        m_bShotFiredByPlayerFlag = shot;
    }

public: // protected in the original (DWARF)
    CPed* m_pTargetPed;           // 0x18
    CVector m_vecTargetPos;       // 0x20
    float m_fArriveRange;         // 0x2C
    float m_fAttackRange;         // 0x30
    float m_fAttackAngle;         // 0x34
    int32 m_nAttackPointIndex;    // 0x38
    uint32 m_nLastAttackTime;     // 0x3C
    bool m_bShotFiredByPlayerFlag; // 0x40
    bool m_bNewTarget;            // 0x41
    int32 m_pauseTimer;           // 0x44

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5E5168
};
VALIDATE_SIZE(CTaskComplexKillPedOnFootMelee, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee, m_pTargetPed,
                0x18);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee, m_vecTargetPos,
                0x20);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee, m_fArriveRange,
                0x2C);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee, m_fAttackRange,
                0x30);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee, m_fAttackAngle,
                0x34);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee,
                m_nAttackPointIndex, 0x38);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee,
                m_nLastAttackTime, 0x3C);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee,
                m_bShotFiredByPlayerFlag, 0x40);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee, m_bNewTarget,
                0x41);
VALIDATE_OFFSET(CTaskComplexKillPedOnFootMelee, m_pauseTimer,
                0x44);
#pragma GCC diagnostic pop
