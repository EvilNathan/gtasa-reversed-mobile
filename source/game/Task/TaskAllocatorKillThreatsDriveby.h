#pragma once

#include "TaskAllocatorAttack.h" // CTaskAllocator + CTaskTimer

// CTaskAllocatorKillThreatsDriveby — original in
// Task/TaskAllocator/taskallocator.cpp (DWARF decl
// taskallocator.h:320, size 0x20). All 8 ledger symbols
// reimplemented in TaskAllocatorKillThreatsDriveby.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// GetType returns 11. ProcessGroup re-runs AllocateTasks
// (virtually, slot 2) at most every 5000 ms via m_timer.
// AllocateTasks flushes the primary/secondary task pairs,
// then: if the threat ped has a BeInGroup task (type 243,
// slot 3) it assigns each own-group member the closest
// threat-group ped (KillPedGroupOnFoot on foot, GangDriveBy
// in a vehicle unless the member is the driver) and reports
// EGangFight (24); otherwise on-foot members get a
// KillPedOnFoot + LookAbout sequence, vehicle members a
// GangDriveBy at the threat ped, and EGangAttackingPed (23)
// is reported. Player members are skipped in both branches.
//
// Quirks kept (TERAMATI): ctor/dtor register/clean up the
// threat reference only when non-null and never null the
// member; the timer pad 0x1A..0x1F is untouched; a stopped
// timer is re-armed in place (start = now, stopped cleared)
// and then usually returns without allocating; the group id
// read from the threat's BeInGroup task (+0x18) indexes
// CPedGroups::ms_groups with no range check, and that
// recomputed element (not any returned pointer) is compared
// against the own group and passed on; ComputeClosestPeds
// is CTaskAllocatorKillThreatsBasic's static, although DWARF
// also declares a same-named member here (taskallocator.h:
// 343) with no out-of-line symbol — whether that declaration
// was an inline forwarder is BELUM TERBUKTI, so it is not
// declared here; the vehicle pointer (+0x708) is dereferenced
// for the driver (+0x5A0) with no null check; the stack
// CTaskSimpleNone and heap CTaskSimpleLookAbout are built as
// CTaskSimple/CTaskSimpleRunTimedAnim with the vtable pointer
// overwritten afterwards; D0 inlines the task-allocator pool
// slot free (stride 0x30) instead of calling
// CTaskAllocator::operator delete — the compiled D0 here
// calls that operator delete, whose body is not reversed
// yet, so exact equivalence is BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskAllocator/CTaskTimer are reused from
//   TaskAllocatorAttack.h (base dtor pure virtual, matching
//   the D0 `brk #1` trap at 0x66AD1C).
//   TaskAllocatorKillThreatsBasic.h carries a second
//   CTaskAllocator definition (non-pure dtor); the two
//   headers cannot be included in one TU. Dedupe into a
//   canonical TaskAllocator.h at integration.
// - CPed/CPedGroupIntelligence are forward-declared only
//   here; the .cpp includes Peds/PedGroups.h for the group
//   layout and reaches ped fields by raw offset.

class CPed;
class CPedGroupIntelligence;

class CTaskAllocatorKillThreatsDriveby : public CTaskAllocator {
public:
    CPed* m_pThreatPed;  // 0x08 (protected in DWARF)
    CTaskTimer m_timer;  // 0x10 (protected in DWARF)

    // Registers a reference on pThreatPed when non-null.
    explicit CTaskAllocatorKillThreatsDriveby(CPed* pThreatPed);
    // 0x66A740 (C1/C2)
    ~CTaskAllocatorKillThreatsDriveby() override;
    // 0x66A774 (D1/D2), D0 0x66A79C

    void AllocateTasks(CPedGroupIntelligence* intel) override;
    // slot 2, 0x66A8C8
    CTaskAllocator* ProcessGroup(
        CPedGroupIntelligence* intel) override; // slot 3, 0x66A81C
    int32 GetType() const override; // slot 6, 0x66AF08, returns 11
};
VALIDATE_SIZE(CTaskAllocatorKillThreatsDriveby, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskAllocatorKillThreatsDriveby, m_pThreatPed, 0x8);
VALIDATE_OFFSET(CTaskAllocatorKillThreatsDriveby, m_timer, 0x10);
#pragma GCC diagnostic pop
