#pragma once

#include <cstddef>

#include "TaskAllocatorKillThreatsBasic.h" // base class + layout

// CTaskAllocatorKillThreatsBasicRandomGroup — original in
// Task/TaskAllocator/taskallocator.cpp (DWARF decl
// taskallocator.h:300, size 0x20). All 3 ledger symbols
// (AllocateTasks, D0 deleting dtor, GetType) are
// reimplemented here/in
// TaskAllocatorKillThreatsBasicRandomGroup.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): public
// CTaskAllocatorKillThreatsBasic at 0x00 and no data members
// of its own, so the size stays the base 0x20 (m_pThreatPed
// 0x08, m_timer 0x10, both inherited; no new member offsets
// to validate). Vtable
// _ZTV41CTaskAllocatorKillThreatsBasicRandomGroup @
// 0x83BAF8 (address point +0x10), slots TERAMATI from
// relocations: 0 CTaskAllocatorKillThreatsBasic D2
// (0x66ACF4, hence no own D1/D2 symbol — the destructor is
// implicit here, as in the original), 1 own D0 (0x66AE68,
// weak), 2 AllocateTasks (0x66A38C), 3
// CTaskAllocatorKillThreatsBasic::ProcessGroup (0x669B2C,
// inherited: 5000 ms timer, virtual AllocateTasks), 4
// CTaskAllocator::IsFinished (0x6696F0), 5
// CTaskAllocator::Abort (0x66AD28), 6 GetType (0x66AEE8,
// weak, returns 10; inline here as in the original). The
// ctor (taskallocator.h:304, CPed*) has no out-of-line
// symbol in the locked build: every call site inlines it as
// the base ctor plus a vptr store (TERAMATI, e.g.
// 0x5AFC10), so it is inline here too.
//
// AllocateTasks differs from the base only in the per-member
// task choice (TERAMATI): a member whose current weapon is
// melee while the threat ped's is not gets a
// CTaskComplexSeekCoverUntilTargetDead (group id in the
// group branch, threat ped in the no-group branch) instead
// of the kill task/sequence. The weapon is the inlined
// CPed::GetWeapon (signed-byte index at ped+0x8DC into the
// 0x20-stride array at ped+0x730, quirk TERAMATI) and the
// threat's weapon is re-read for every melee member.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - The true base is CTaskAllocatorKillThreatsBasic, so this
//   header includes TaskAllocatorKillThreatsBasic.h, which
//   carries its own CTaskAllocator definition; it cannot be
//   included in one TU with TaskAllocatorAttack.h's
//   CTaskAllocator definition. Dedupe into a canonical
//   TaskAllocator.h at integration (then this class keeps
//   deriving from KillThreatsBasic unchanged).
// - CPed/CPedGroupIntelligence are forward-declared only
//   here; the .cpp includes Peds/PedGroups.h for the group
//   layout and reaches ped fields by raw offset.

class CPed;
class CPedGroupIntelligence;

class CTaskAllocatorKillThreatsBasicRandomGroup
    : public CTaskAllocatorKillThreatsBasic {
public:
    // Inline (taskallocator.h:304, no out-of-line symbol):
    // base ctor registers the threat reference and zeroes
    // the timer.
    explicit CTaskAllocatorKillThreatsBasicRandomGroup(
        CPed* pThreatPed)
        : CTaskAllocatorKillThreatsBasic(pThreatPed) {}
    // Implicit dtor (taskallocator.h:309): only the weak D0
    // 0x66AE68 exists (base cleanup + inlined pool operator
    // delete, stride 0x30); the vtable D1/D2 slot is the
    // base's D2.

    // Placement form (host tests / stack construction only);
    // the base header declares only the pool operator new.
    using CTaskAllocatorKillThreatsBasic::operator new;
    static void* operator new(std::size_t, void* ptr) noexcept {
        return ptr;
    }

    void AllocateTasks(CPedGroupIntelligence* intel) override;
    // slot 2, 0x66A38C
    int32 GetType() const override { return 10; }
    // slot 6, 0x66AEE8, weak
};
VALIDATE_SIZE(CTaskAllocatorKillThreatsBasicRandomGroup, 0x20);
