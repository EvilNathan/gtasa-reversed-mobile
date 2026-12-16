#pragma once

#include "../../core/Types.h"
#include "TaskAllocatorRetreat.h" // CTaskAllocatorRetreat base

// CTaskAllocatorPlayerCommandRetreat — original in
// Task/TaskAllocator/taskallocator.cpp (DWARF decl
// taskallocator.h:258, size 0x08). All 3 ledger symbols
// (AllocateTasks, D0 deleting dtor, GetType) are
// reimplemented here/in TaskAllocatorPlayerCommandRetreat.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): public CTaskAllocatorRetreat at
// 0x00 (itself a bare CTaskAllocator, defined in
// TaskAllocatorAttack.h) and no data members of its own, so
// the size stays 0x08 (vptr only; no member offsets to
// validate). Vtable
// _ZTV34CTaskAllocatorPlayerCommandRetreat @ 0x83BAB0
// (address point +0x10), slots TERAMATI from relocations: 0
// CTaskAllocator D2 (0x66AE14, hence no own D1/D2 symbol —
// the destructor is inline/empty here, as in the original),
// 1 own D0 (0x66AE18, weak), 2 AllocateTasks (0x669A74),
// 3 CTaskAllocator::ProcessGroup (0x66AD20), 4
// CTaskAllocator::IsFinished (0x6696F0), 5
// CTaskAllocator::Abort (0x66AD28), 6 GetType (0x66AE60,
// weak, returns 7; inline here as in the original).
//
// Behaviour is deliberately inert (quirks TERAMATI, same as
// the Retreat base): AllocateTasks is a bare `ret` — it
// ignores both `this` and intel (nullptr included) and
// allocates nothing, so a player-command retreat allocator
// never gives the group any task; the inherited
// ProcessGroup/IsFinished/Abort are the CTaskAllocator base
// bodies. The ctor (taskallocator.h:261, no arguments —
// DWARF formal parameters are `this` only) has no
// out-of-line symbol in the locked build (inlined
// everywhere, TERAMATI via nm), so it is defaulted inline
// here. D0 contains no member cleanup and no vptr store:
// it is only the inlined CTaskAllocator pool operator
// delete on CPools::ms_pTaskAllocatorPool (slot stride
// 0x30, free bit 0x80 set, free index only moves down —
// same arithmetic as the reversed base operator delete).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): the immediate base header
// TaskAllocatorRetreat.h is a sibling worker file (untracked
// at writing time) and must land with/before this class;
// CTaskAllocator itself is defined in TaskAllocatorAttack.h
// and again in TaskAllocatorKillThreatsBasic.h, and only
// forward-declared in Core/Pools.h,
// Peds/PedGroupIntelligence.h and Peds/GroupEventHandler.h.
// No other source/test file references
// CTaskAllocatorPlayerCommandRetreat yet (TERAMATI by grep
// at writing time).

class CPedGroupIntelligence;

class CTaskAllocatorPlayerCommandRetreat
    : public CTaskAllocatorRetreat {
public:
    // Inline (taskallocator.h:261, no out-of-line symbol).
    CTaskAllocatorPlayerCommandRetreat() = default;
    // Inline/empty (taskallocator.h:262): only the weak D0
    // 0x66AE18 exists (inlined pool operator delete); the
    // vtable D1/D2 slot is CTaskAllocator's D2.
    ~CTaskAllocatorPlayerCommandRetreat() override {}

    // 0x669A74 — bare `ret`, allocates nothing.
    void AllocateTasks(CPedGroupIntelligence* intel) override;
    int32 GetType() const override { return 7; } // 0x66AE60, weak
};
VALIDATE_SIZE(CTaskAllocatorPlayerCommandRetreat, 0x8);
