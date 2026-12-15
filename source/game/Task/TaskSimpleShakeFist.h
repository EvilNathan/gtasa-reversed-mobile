#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/CAnimBlendAssociation fwd

// CTaskSimpleShakeFist — original in Task/TaskSecondary.cpp
// (DWARF decl Task/TaskSecondary.h:144, size 0x20). All 12 ledger
// symbols reimplemented in TaskSimpleShakeFist.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 302. ProcessPed starts anim 144 of group 0 at blend
// 4.0f on the ped clump (ped+0x20) the first time it runs and
// returns false until FinishAnimShakeFistCB (registered as the
// association's delete callback, not finish callback — TERAMATI)
// marks the task finished. MakeAbortable only succeeds for
// priority 1 or 2; other priorities still write -1.0f into the
// association float at +0x34 but keep the callback and m_pAnim
// (quirk kept). Clone does not copy state: the clone is a fresh
// task (quirk kept). Serialize writes only the task type.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted) and
//   other externals via asm labels with the original mangled
//   names.
// - EventHandler.cpp, TaskComplexKillPedOnFootMelee.cpp,
//   TaskComplexRoadRage.cpp and TaskGangHassleVehicle.cpp still
//   construct this task through a local asm-label declaration;
//   point them at this header when integrating.
// - CreateTask is declared in DWARF (TaskSecondary.h:171) but has
//   no symbol in the target and no ledger row, so it is declared
//   only, not defined (BELUM TERBUKTI whether it ever existed).

class CTaskSimpleShakeFist : public CTaskSimple {
public:
    CTaskSimpleShakeFist();  // 0x65DC78
    ~CTaskSimpleShakeFist() override; // 0x65DCB0, D0 0x65DCF8

    CTask* Clone() const override;      // 0x6617FC, fresh task
    int32 GetTaskType() const override; // 0x661840, returns 302
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x65DD48
    bool ProcessPed(CPed* ped) override;              // 0x65DDC0
    void Serialize() override;                        // 0x661848

    static void FinishAnimShakeFistCB(
        CAnimBlendAssociation* association, void* data); // 0x65DEA4
    static CTask* CreateTask(); // DWARF only, no target symbol

    void StartAnim(CPed* ped); // 0x65DE40

public: // access in the original BELUM TERBUKTI (DWARF members)
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
};
VALIDATE_SIZE(CTaskSimpleShakeFist, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleShakeFist, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleShakeFist, m_pAnim, 0x18);
#pragma GCC diagnostic pop
