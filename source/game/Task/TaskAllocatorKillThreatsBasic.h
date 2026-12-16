#pragma once

#include <cstddef>

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer (+ CTask via TaskAttack.h)

// CTaskAllocatorKillThreatsBasic — original in
// Task/TaskAllocator/taskallocator.cpp (DWARF decl
// taskallocator.h:274, size 0x20). All 9 ledger symbols
// reimplemented in TaskAllocatorKillThreatsBasic.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348b
// d661da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CTaskAllocator (DWARF taskallocator.h:39, size 0x08, vptr
// only) is defined here because no canonical header for it
// exists yet; its own ledger rows (ctor inlined everywhere,
// operator new/delete, ProcessGroup/IsFinished/Abort, D0/D2)
// are NOT reversed here and stay external. Vtable slot order
// TERAMATI from DWARF vtable_elem_location: 0/1 ~dtor,
// 2 AllocateTasks (pure), 3 ProcessGroup, 4 IsFinished,
// 5 Abort, 6 GetType (pure). This class overrides the dtor,
// AllocateTasks, ProcessGroup and GetType (returns 9);
// IsFinished/Abort are inherited from the base.
//
// Quirks kept (TERAMATI): the ctor zeroes only the timer's
// start/duration/active/stopped (pad 0x1A..0x1F untouched);
// ProcessGroup re-arms a stopped timer in place (start = now,
// stopped cleared) and then usually returns without
// allocating because duration + now > now; AllocateTasks
// passes &CPedGroups::ms_groups[groupId] (not the pointer
// GetPedsGroup returned) as the threat group, with no
// groupId range check; ComputeClosestPeds is a greedy
// assignment over squared distances with FLT_MAX sentinels,
// then a fallback ped fills only slots whose own member
// exists (dead/player members included) and is still null.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Other headers forward-declare CTaskAllocator only
//   (Pools.h, PedGroupIntelligence.h, GroupEventHandler.h);
//   replace those with this header (or a future canonical
//   TaskAllocator.h holding the base) at dedupe.
// - CTask/CTaskSimple/CTaskTimer come from the TaskAttack.h
//   chain via TaskComplexFollowNodeRoute.h; Task.h carries a
//   second CTask definition and must not be included in the
//   same TU. CPed/CPedGroup/CPedGroupIntelligence are
//   forward-declared only here; the .cpp includes
//   Peds/PedGroups.h for the CPedGroup layout (its CPedGroup
//   copy conflicts with Peds/PedGroup.h — include only one).

class CPed;
class CPedGroup;
class CPedGroupIntelligence;

class CTaskAllocator {
public:
    CTaskAllocator() {}        // inlined in the locked build
    virtual ~CTaskAllocator(); // D2 0x66AE14, D0 0x66AD1C, external

    // Pool allocation (external, not yet reversed).
    static void* operator new(std::size_t size); // 0x668C08
    static void operator delete(void* ptr);      // 0x668C8C

    virtual void AllocateTasks(CPedGroupIntelligence* intel) = 0; // slot 2
    virtual CTaskAllocator* ProcessGroup(
        CPedGroupIntelligence* intel); // slot 3, 0x66AD20, external
    virtual bool IsFinished(
        CPedGroupIntelligence* intel); // slot 4, 0x6696F0, external
    virtual void Abort();              // slot 5, 0x66AD28, external
    virtual int32 GetType() const = 0; // slot 6
};
VALIDATE_SIZE(CTaskAllocator, 0x8);

class CTaskAllocatorKillThreatsBasic : public CTaskAllocator {
public:
    CPed* m_pThreatPed;  // 0x08 (protected in DWARF)
    CTaskTimer m_timer;  // 0x10 (protected in DWARF)

    // Registers a reference on pThreatPed when non-null.
    explicit CTaskAllocatorKillThreatsBasic(CPed* pThreatPed);
    // 0x669A78 (C1/C2)
    ~CTaskAllocatorKillThreatsBasic() override;
    // 0x66ACF4 (D1/D2), D0 0x669AAC

    void AllocateTasks(CPedGroupIntelligence* intel) override;
    // slot 2, 0x669BD8
    CTaskAllocator* ProcessGroup(
        CPedGroupIntelligence* intel) override; // slot 3, 0x669B2C
    int32 GetType() const override;             // slot 6, 0x66AF00, returns 9

    // Static (no this in DWARF). Fills closestPeds[8] (one per
    // own-group member slot) with the greedily closest living
    // other-group peds; see the .cpp for the exact algorithm.
    static void ComputeClosestPeds(CPedGroup& group,
                                   CPedGroup& threatGroup,
                                   CPed** closestPeds); // 0x669E94
};
VALIDATE_SIZE(CTaskAllocatorKillThreatsBasic, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskAllocatorKillThreatsBasic, m_pThreatPed, 0x8);
VALIDATE_OFFSET(CTaskAllocatorKillThreatsBasic, m_timer, 0x10);
#pragma GCC diagnostic pop
