#pragma once

#include "../../core/Types.h"
#include "TaskAllocatorAttack.h" // CTaskAllocator base (reused, not redefined)

// CTaskAllocatorKillOnFoot — original in
// Task/TaskAllocator/taskallocator.cpp (DWARF decl
// taskallocator.h:135, size 0x18). All 7 ledger symbols
// (C1/C2 ctor, D1/D2/D0 dtor, AllocateTasks, GetType) are
// reimplemented in TaskAllocatorKillOnFoot.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// GetType returns 4. ProcessGroup/IsFinished/Abort are inherited
// from CTaskAllocator (base bodies not reversed here).
// AllocateTasks builds the non-leader member list, drops peds
// that don't listen when the leader is the player, and — only
// when the target exists and its current weapon is not melee —
// extracts the gun peds, computes cover points around the
// target (radius 30) and gives those peds an event-response
// sequence; the remaining peds get a plain SetTask sequence.
// Peds whose current task type is a fighting type (inlined
// TaskIsFighting) are skipped in both loops.
//
// Quirks kept (TERAMATI): a dead CPointList is emptied and never
// used; GetLeader is called twice; the target position is read
// twice (cover points, then distribution); a null/melee target
// still runs the second loop, building kill tasks against the
// possibly-null target; the look-about subtask (competence 2)
// only appears in the gun loop's single-target branch, the
// second loop uses competence 1 and no look-about; loop bounds
// re-read m_nMembers every iteration; ctor padding 0x14..0x17
// is left untouched and the dtor does not null m_pTarget.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - The CTaskAllocator base comes from TaskAllocatorAttack.h;
//   TaskAllocatorKillThreatsBasic.h/.hpp siblings carry their
//   own conflicting copy of the base — do not include both in
//   one TU.
// - TaskAllocatorAttack.cpp still builds this class on the
//   stack by raw offsets and calls AllocateTasks via asm label;
//   it can include this header at dedupe.
// - CPed/CPedGroupIntelligence are forward-declared here; the
//   .cpp includes Peds/PedGroupIntelligence.h (its CTask
//   forward declaration is compatible with the TaskAttack.h
//   chain) and reaches ped fields by raw offset. Inline-built
//   CTaskSimpleNone/CTaskSimpleLookAbout vtable pointers come
//   from weak extern references to the original vtable symbols,
//   so host tests link without stubbing them.

class CPed;
class CPedGroupIntelligence;

class CTaskAllocatorKillOnFoot : public CTaskAllocator {
public:
    // Registers a reference on pTarget when non-null.
    CTaskAllocatorKillOnFoot(CPed* pTarget,
                             int32 groupTargetID); // 0x668CD4 (C1/C2)
    // Cleans up the reference. D0 additionally frees the pool
    // slot via CTaskAllocator::operator delete (inlined pool
    // free in the locked build, TERAMATI).
    ~CTaskAllocatorKillOnFoot() override; // 0x668D04 / D0 0x668D2C

    void AllocateTasks(CPedGroupIntelligence* intel) override;
    // 0x668DEC
    int32 GetType() const override; // 0x66AEF0, returns 4

public: // protected in the original (DWARF)
    CPed* m_pTarget;       // 0x08
    int32 m_GroupTargetID; // 0x10
    // 0x14..0x17 padding (untouched by the ctor, quirk TERAMATI)
};
VALIDATE_SIZE(CTaskAllocatorKillOnFoot, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskAllocatorKillOnFoot, m_pTarget, 0x8);
VALIDATE_OFFSET(CTaskAllocatorKillOnFoot, m_GroupTargetID, 0x10);
#pragma GCC diagnostic pop
