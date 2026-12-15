#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/
// CAnimBlendAssociation forward declarations

// CTaskSimpleArrestPed — original in Task/TaskPolice.cpp
// (DWARF decl Task/TaskPolice.h:16, size 0x28). All 11
// ledger symbols (9 unique addresses; C1=C2, D1=D2)
// reimplemented in TaskSimpleArrestPed.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 1100. The cop (the ped ProcessPed /
// StartAnim is called with) plays anim 139 of group 0
// blended in over delta 4.0; the arrested ped is put in
// ped state 63 and the cop in state 49 (state names BELUM
// TERBUKTI). ProcessPed returns false on every path,
// including when m_bIsFinished is already set (quirk,
// TERAMATI). GetTargetPed (DWARF TaskPolice.h:40) has no
// out-of-line symbol in the target (not in the ledger), so
// it is inline here; its body is INFERENSI (plain getter,
// returning const CPed* per DWARF).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; the
//   identical CTaskComplex copy in TaskManager.h /
//   TaskComplexFollowNodeRoute.h is not needed here and
//   must not be included in the same TU as TaskManager.h.
// - CPed/CEvent/CAnimBlendAssociation are forward-declared
//   only (via TaskAttack.h); the .cpp reaches their fields
//   by raw offset (each offset noted) and externals via
//   asm labels with the original mangled names.
// - TaskComplexArrestPed.cpp / TaskComplexPolicePursuit.cpp
//   still build this task inline through its vtable; they
//   can include this header at dedupe.

class CTaskSimpleArrestPed : public CTaskSimple {
public:
    CPed* m_pArrestedPed;          // 0x10
    bool m_bIsFinished;            // 0x18
    uint8 m_pad19[7];              // 0x19
    CAnimBlendAssociation* m_pAnim; // 0x20

    // Registers m_pArrestedPed as a reference only when
    // non-null (TERAMATI).
    CTaskSimpleArrestPed(CPed* arrestedPed); // 0x658C0C (C1/C2)
    ~CTaskSimpleArrestPed() override;        // 0x658C64 (D1/D2) / D0 0x658CF8

    CTask* Clone() const override;      // 0x65D9A8
    int32 GetTaskType() const override; // 0x65DA08, returns 1100
    // Priority 2 kills the anim (blend delta -1000, finish
    // callback reset to the default, m_pAnim cleared) and
    // aborts. A damage event (type 9) that killed and was
    // witnessed first hand resets the arrested ped's state
    // (50 in vehicle, else 0) and clears flag bit 6 at
    // arrested+0x58C, then aborts; any other event does
    // not. The ped argument is never read (quirk, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x658D1C
    bool ProcessPed(CPed* ped) override;              // 0x658EE4

    // Finish/delete callback: finishes the task and clears
    // m_pAnim. The anim argument is not read (TERAMATI).
    // StartAnim registers it via SetDeleteCallback, not
    // SetFinishCallback (TERAMATI, despite the name).
    static void FinishAnimArrestPedCB(
        CAnimBlendAssociation* anim, void* data); // 0x658DD8
    void StartAnim(CPed* ped);                    // 0x658DE8

    const CPed* GetTargetPed() const { return m_pArrestedPed; }
};
VALIDATE_SIZE(CTaskSimpleArrestPed, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleArrestPed, m_pArrestedPed, 0x10);
VALIDATE_OFFSET(CTaskSimpleArrestPed, m_bIsFinished, 0x18);
VALIDATE_OFFSET(CTaskSimpleArrestPed, m_pAnim, 0x20);
#pragma GCC diagnostic pop
