#pragma once

#include "../../core/Types.h"
#include "TaskAllocatorAttack.h" // CTaskAllocatorAttack base (+ CTaskAllocator)

// CTaskAllocatorPlayerCommandAttack — original in
// Task/TaskAllocator/taskallocator.cpp (DWARF decl
// taskallocator.h:237, size 0x30). All 6 ledger symbols
// (C1/C2 ctor, D0 deleting dtor, AllocateTasks, ProcessGroup,
// GetType) are reimplemented in
// TaskAllocatorPlayerCommandAttack.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b38034
// 8bd661da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The base is CTaskAllocatorAttack (DWARF inheritance,
// vtable _ZTV33CTaskAllocatorPlayerCommandAttack @ 0x83B948,
// address point +0x10), NOT CTaskAllocator directly: slot 0
// ~D1/D2 points straight at CTaskAllocatorAttack's D2
// (0x66ACA0, hence no own D1/D2 symbol — the destructor is
// inline/empty here, as in the original), 1 own D0
// (0x66AD7C), 2 AllocateTasks (0x6697E0), 3 ProcessGroup
// (0x669A34), 4 CTaskAllocator::IsFinished, 5
// CTaskAllocator::Abort, 6 GetType (0x66AE0C, weak, returns
// 6; inline here as in the original). The single own member
// m_PedTypeToAttack sits at 0x2C, in the tail padding of the
// base (timer ends 0x2C), so the size stays the base 0x30 —
// also the task-allocator pool slot stride.
//
// The ctor forwards (pAttacked, GroupID, FindPlayerPed(-1))
// to CTaskAllocatorAttack, so the player ped becomes the
// originator. AllocateTasks branches on the sign of
// m_PedTypeToAttack: negative runs a stack
// CTaskAllocatorKillOnFoot against m_pTarget (and returns
// early, timer untouched, when m_pTarget is null); >= 0
// builds the non-leader member list, drops peds that don't
// listen / already attack that ped type, distributes the
// destination peds of that type over the members, and gives
// each member a sequence (optional leave-car, kill the
// assigned target ped with competence 2, stand still
// 999999/forever/8.0). Both paths arm the 3000 ms timer
// (m_bIsStopped left as-is). ProcessGroup calls
// CTaskAllocatorAttack::ProcessGroup (non-virtually, return
// value ignored — quirk TERAMATI, so it re-runs KillOnFoot
// via the base, not this class's AllocateTasks) and then
// returns nullptr when the virtual IsFinished() is true,
// else this.
//
// Quirks kept (TERAMATI): the local CPedList is emptied
// before the sign branch, even on the negative/null-target
// early return; GetLeader is called twice when a leader
// exists; the per-member target ped local is uninitialised
// before ReturnTargetPedForPed (which only writes it on a
// match, so a miss kills against stack garbage); the loop
// bound re-reads m_nMembers every iteration.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Core/Pools.h only forward-
// declares this class; Peds/GroupEventHandler.cpp and
// tests/collision_stubs.cpp reach the ctor via a weak
// asm-label stub (the strong definition here wins).

class CPed;
class CPedGroupIntelligence;

class CTaskAllocatorPlayerCommandAttack
    : public CTaskAllocatorAttack {
public:
    int32 m_PedTypeToAttack; // 0x2C (public in DWARF)

    // 0x669744 (C1/C2). Base gets FindPlayerPed(-1) as the
    // originator; m_PedTypeToAttack is stored after the base
    // ctor (and its reference registrations) ran.
    CTaskAllocatorPlayerCommandAttack(CPed* pAttacked,
                                      int32 GroupID,
                                      int32 PedTypeToAttack);
    // Inline/empty (taskallocator.h:243): only the weak D0
    // 0x66AD7C exists (base cleanup + pool operator delete);
    // the vtable D1/D2 slot is the base's D2.
    ~CTaskAllocatorPlayerCommandAttack() override {}

    void AllocateTasks(CPedGroupIntelligence* intel) override;
    // 0x6697E0
    // 0x669A34
    CTaskAllocator* ProcessGroup(CPedGroupIntelligence* intel) override;
    int32 GetType() const override { return 6; } // 0x66AE0C, weak

    // Inline (taskallocator.h:250, no out-of-line symbol);
    // non-const in DWARF.
    int32 GetPedTypeToAttack() { return m_PedTypeToAttack; }
};
VALIDATE_SIZE(CTaskAllocatorPlayerCommandAttack, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskAllocatorPlayerCommandAttack,
                m_PedTypeToAttack, 0x2C);
#pragma GCC diagnostic pop
