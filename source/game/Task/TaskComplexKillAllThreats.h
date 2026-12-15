#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexKillAllThreats — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:1345, size 0x28). All 11 ledger
// symbols reimplemented in TaskComplexKillAllThreats.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1014. The three ctor args are the ducking settings
// forwarded verbatim to every CTaskComplexKillPedOnFoot subtask
// (task type 1000) this task creates for the closest threat ped
// found by a fresh CPedAcquaintanceScanner. CreateFirstSubTask
// falls back to a CTaskSimpleStandStill(0, false, false, 8.0f)
// when no threat is found; CreateNextSubTask returns nullptr
// instead, and also nullptr whenever the current subtask is not
// a KillPedOnFoot (type != 1000) — it dereferences m_pSubTask
// without a null check (quirk, TERAMATI). ControlSubTask just
// returns m_pSubTask, ignoring the ped. GetNextThreatPed ignores
// `this` entirely (the ducking settings play no part in the
// scan; quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU);
//   CTask/CTaskSimple from TaskAttack.h.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   ped+0x538 by raw offset and other externals via asm labels
//   with the original mangled names. The inline-built
//   KillPedOnFoot subtask gets its vtable pointer from a weak
//   extern reference to the original vtable symbol, so host
//   tests link without stubbing it.

class CPed;

class CTaskComplexKillAllThreats : public CTaskComplex {
public:
    CTaskComplexKillAllThreats(uint32 duckingConditions,
                               uint32 timeToDuck,
                               uint32 percentageDuckChance);
    // 0x5EC2E4 (C1/C2)
    ~CTaskComplexKillAllThreats() override; // 0x5EC330 / D0 0x5EC334

    CTask* Clone() const override;    // 0x5EF390
    int32 GetTaskType() const override; // 0x5EF3E8, returns 1014
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5EC358
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5EC4D4
    CTask* ControlSubTask(CPed* ped) override;     // 0x5EC5F4

    // Closest threat ped for `ped`, or nullptr. Does not read
    // any member (TERAMATI).
    CPed* GetNextThreatPed(CPed& ped) const; // 0x5EC480

public: // protected in the original (DWARF)
    uint32 m_nDuckingConditions;    // 0x18
    uint32 m_nTimeToDuck;           // 0x1C
    uint32 m_nPercentageDuckChance; // 0x20
    uint32 m_pad24;                 // 0x24 (never written)
};
VALIDATE_SIZE(CTaskComplexKillAllThreats, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexKillAllThreats, m_nDuckingConditions,
                0x18);
VALIDATE_OFFSET(CTaskComplexKillAllThreats, m_nTimeToDuck, 0x1C);
VALIDATE_OFFSET(CTaskComplexKillAllThreats,
                m_nPercentageDuckChance, 0x20);
#pragma GCC diagnostic pop
