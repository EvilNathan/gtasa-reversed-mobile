#pragma once

#include "../../core/Types.h"
#include "TaskAllocatorAttack.h" // CTaskAllocator base definition

// CTaskAllocatorRetreat — original in
// Task/TaskAllocator/taskallocator.cpp (DWARF decl
// taskallocator.h:220, size 0x08). All 3 ledger symbols
// (AllocateTasks, D0 deleting dtor, GetType) are
// reimplemented here/in TaskAllocatorRetreat.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b38034
// 8bd661da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): public CTaskAllocator at 0x00 and
// no data members of its own, so the size stays the base
// 0x08 (vptr only; no member offsets to validate). Vtable
// _ZTV21CTaskAllocatorRetreat @ 0x83BA68 (address point
// +0x10), slots TERAMATI from relocations: 0
// CTaskAllocator D2 (0x66AE14, hence no own D1/D2 symbol —
// the destructor is inline/empty here, as in the original),
// 1 own D0 (0x66AD2C, weak), 2 AllocateTasks (0x669740),
// 3 CTaskAllocator::ProcessGroup (0x66AD20), 4
// CTaskAllocator::IsFinished (0x6696F0), 5
// CTaskAllocator::Abort (0x66AD28), 6 GetType (0x66AD74,
// weak, returns 2; inline here as in the original).
//
// Behaviour is deliberately inert (quirks TERAMATI):
// AllocateTasks is a bare `ret` — it ignores both `this` and
// intel (nullptr included) and allocates nothing, so a
// retreat allocator never gives the group any task; the
// inherited ProcessGroup/IsFinished/Abort are the base
// bodies. The ctor (taskallocator.h:223, no arguments) has
// no out-of-line symbol in the locked build (inlined
// everywhere, TERAMATI via nm), so it is defaulted inline
// here. D0 contains no member cleanup and no vptr store:
// it is only the inlined CTaskAllocator pool operator
// delete on CPools::ms_pTaskAllocatorPool (slot stride
// 0x30, free bit 0x80 set, free index only moves down —
// same arithmetic as the reversed base operator delete).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): CTaskAllocator is defined in
// TaskAllocatorAttack.h (reused as-is per assignment) and
// again in TaskAllocatorKillThreatsBasic.h, and only
// forward-declared in Core/Pools.h,
// Peds/PedGroupIntelligence.h and Peds/GroupEventHandler.h;
// TaskAllocator.h reuses the Attack.h definition. No other
// source/test file references CTaskAllocatorRetreat yet
// (TERAMATI by grep at writing time).

class CPedGroupIntelligence;

class CTaskAllocatorRetreat : public CTaskAllocator {
public:
    // Inline (taskallocator.h:223, no out-of-line symbol).
    CTaskAllocatorRetreat() = default;
    // Inline/empty (taskallocator.h:224): only the weak D0
    // 0x66AD2C exists (inlined pool operator delete); the
    // vtable D1/D2 slot is the base's D2.
    ~CTaskAllocatorRetreat() override {}

    // 0x669740 — bare `ret`, allocates nothing.
    void AllocateTasks(CPedGroupIntelligence* intel) override;
    int32 GetType() const override { return 2; } // 0x66AD74, weak
};
VALIDATE_SIZE(CTaskAllocatorRetreat, 0x8);
