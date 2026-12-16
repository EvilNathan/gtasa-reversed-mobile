#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexKillPedFromBoat — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:1446, size 0x20). All 10 ledger
// symbols reimplemented in TaskComplexKillPedFromBoat.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1032. The ped stands still (subtask 203) while the
// player target has a wanted level; once the wanted level hits
// 0 the subtask is aborted back to stand-still, and while the
// kill-on-foot subtask (1000) runs the ped may speak
// (CAudioEngine::SayPedless event 52, lines 173/175).
//
// Quirks kept (TERAMATI): CreateNextSubTask ignores the ped
// entirely (no flag set, unlike CreateFirstSubTask which sets
// bit21 of the ped qword at +0x584); ControlSubTask dereferences
// m_pSubTask with no null check; the speech branch checks the
// in-water byte only when the target is not in a vehicle or has
// no vehicle pointer — a target in a non-boat vehicle
// (vehicle+0x22C != 3, INFERENSI boat) gets no line even in
// water; ped type, target and IsPlayer are re-tested (and
// IsPlayer re-called) for the wanted-level check after the
// speech branch.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - Vehicles/CarAI.cpp carries a local stand-in declaration of
//   this class (derived from CTask there) and
//   tests/collision_stubs.cpp weak-stubs the ctor; replace /
//   drop those when this file is linked in.
// - CPed is forward-declared only; the .cpp reaches its fields
//   by raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names. The
//   inline-built CTaskComplexKillPedOnFoot gets its vtable
//   pointer from a weak extern reference to the original
//   vtable symbol, so host tests link without stubbing it.

class CPed;

class CTaskComplexKillPedFromBoat : public CTaskComplex {
public:
    explicit CTaskComplexKillPedFromBoat(CPed* target);
    // 0x5ED0BC (C1/C2)
    ~CTaskComplexKillPedFromBoat() override; // 0x5ED10C / D0 0x5ED14C

    CTask* Clone() const override;      // 0x5EF4E4
    int32 GetTaskType() const override; // 0x5EF53C, returns 1032
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5ED194
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5ED1D0
    CTask* ControlSubTask(CPed* ped) override;     // 0x5ED21C

public: // member accessibility in DWARF is not recorded
    CPed* m_pTargetPed; // 0x18
};
VALIDATE_SIZE(CTaskComplexKillPedFromBoat, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexKillPedFromBoat, m_pTargetPed, 0x18);
#pragma GCC diagnostic pop
