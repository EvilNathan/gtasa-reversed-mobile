#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/
// CAnimBlendAssociation/AssocGroupId forward declarations

// CTaskSimpleStealthKill — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:1410, size 0x38). All 11 ledger
// symbols reimplemented in TaskSimpleStealthKill.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1027. One instance runs on the attacker
// (m_bAttacker true, anim 348) and a paired one on the victim
// (anim 349, then 350 on the second ManageAnim, which also
// posts the stealth-kill CEventDamage to the victim's event
// group). m_pOtherPed is the other party in both cases and is
// reference-registered. If the anim group is not loaded yet,
// ManageAnim only advances m_nWaitForAnimCounter and finishes
// the task once it reaches 10001 (quirk kept). Clone copies
// only attacker/other/group; finished/animAdded/anim/wait are
// fresh (quirk kept). The four getters below are DWARF-declared
// inline in the original (no ledger rows, no target symbols),
// so they are defined inline here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (which also
//   forward-declares CPed/CEvent/CAnimBlendAssociation and the
//   AssocGroupId enum); the .cpp reaches their fields by raw
//   offset (each offset noted) and other externals via asm
//   labels with the original mangled names.
//   TaskComplexFollowNodeRoute.h is not needed here: this is a
//   simple task, no CTaskComplex/CTaskTimer/CPointRoute use.
// - EventHandler.cpp and TaskSimplePlayerOnFoot.cpp still
//   construct this task through a local asm-label declaration;
//   point them at this header when integrating.

class CTaskSimpleStealthKill : public CTaskSimple {
public:
    // bAttacker is stored as a single byte; padding at
    // 0x11..0x17, 0x26..0x27 and 0x34..0x37 is left untouched
    // by the ctor (quirk, TERAMATI).
    CTaskSimpleStealthKill(bool bAttacker, CPed* pPed,
                           AssocGroupId nAnimGroup); // 0x5ECB3C
    ~CTaskSimpleStealthKill() override; // 0x5ECBB4, D0 0x5ECC0C

    CTask* Clone() const override;      // 0x5EF460
    int32 GetTaskType() const override; // 0x5EF4DC, returns 1027
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5ECC6C
    bool ProcessPed(CPed* ped) override;              // 0x5ECD50

    // Registered as the association's finish callback. Sets
    // m_bIsFinished only when (animId | 2) == 350, i.e. anim
    // 348 or 350 (quirk, TERAMATI); m_pAnim is always cleared.
    static void FinishAnimStealthKillCB(
        CAnimBlendAssociation* association, void* data); // 0x5ED09C

    // Inline in the original (DWARF TaskAttack.h:1428..1431;
    // DWARF return types carry a top-level const on
    // GetIsAttacker/GetAnimGroup, dropped here, mangling is
    // unchanged).
    bool GetIsAttacker() const { return m_bAttacker; }
    const CPed* GetOtherPed() const { return m_pOtherPed; }
    AssocGroupId GetAnimGroup() const { return m_nAnimGroup; }
    CAnimBlendAssociation* GetCurrentAnim() const {
        return m_pAnim;
    }

    void ManageAnim(CPed* ped); // 0x5ECEA4

public: // access in the original BELUM TERBUKTI (DWARF members)
    bool m_bAttacker;               // 0x10
    uint8 m_pad11[7];               // 0x11
    CPed* m_pOtherPed;              // 0x18
    AssocGroupId m_nAnimGroup;      // 0x20
    bool m_bIsFinished;             // 0x24
    bool m_bAnimAdded;              // 0x25
    uint8 m_pad26[2];               // 0x26
    CAnimBlendAssociation* m_pAnim; // 0x28
    uint32 m_nWaitForAnimCounter;   // 0x30
    uint8 m_pad34[4];               // 0x34
};
VALIDATE_SIZE(CTaskSimpleStealthKill, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleStealthKill, m_bAttacker, 0x10);
VALIDATE_OFFSET(CTaskSimpleStealthKill, m_pOtherPed, 0x18);
VALIDATE_OFFSET(CTaskSimpleStealthKill, m_nAnimGroup, 0x20);
VALIDATE_OFFSET(CTaskSimpleStealthKill, m_bIsFinished, 0x24);
VALIDATE_OFFSET(CTaskSimpleStealthKill, m_bAnimAdded, 0x25);
VALIDATE_OFFSET(CTaskSimpleStealthKill, m_pAnim, 0x28);
VALIDATE_OFFSET(CTaskSimpleStealthKill, m_nWaitForAnimCounter,
                0x30);
#pragma GCC diagnostic pop
