#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleAnim — original in Task/TaskAnims.cpp (DWARF decl
// Task/TaskAnims.h:103, size 0x20). All 6 ledger symbols
// (C2, D0, D1/D2 sharing one body, MakeAbortable,
// FinishRunAnimCB) reimplemented in TaskSimpleAnim.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Abstract base for the anim tasks: the vtable (0x833510)
// leaves Clone (slot 2), GetTaskType (slot 5) and ProcessPed
// (slot 9) as __cxa_pure_virtual, only the base ctor C2
// exists (no C1), and the deleting destructor D0 is a lone
// `brk #1` trap — unreachable for a complete object
// (TERAMATI). MakeAbortable blends the anim out (or blends
// in anim id 3 on the ped clump) unless the interrupting
// event carries a task of type 401; priority 2 forces a
// -1000 blend-out and clears m_bHoldLastFrame first.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskSimplePlayHandSignalAnim.h still carries its own
//   inline definition of this class (same layout); including
//   both headers in one TU is an ODR clash. Point it (and
//   TaskSimpleRunAnim.h, which includes it for the base) at
//   this header and drop the inline copy + its
//   TaskSimpleAnimDetail externals when integrating.
// - CTask/CTaskSimple come from TaskAttack.h, where Clone/
//   GetTaskType/ProcessPed are non-pure; they are redeclared
//   pure here to match this class's vtable (TERAMATI).
//   CPed/CEvent/CAnimBlendAssociation are forward-declared
//   only; the .cpp reaches their fields by raw offset (each
//   offset noted) and other externals via asm labels with
//   the original mangled names.
// - tests/collision_stubs.cpp has weak inert stubs for C2,
//   MakeAbortable, FinishRunAnimCB and the vtable/typeinfo;
//   the real definitions here are strong and win at link
//   time.

class CTaskSimpleAnim : public CTaskSimple {
public:
    // bHoldLastFrame (DWARF name) lands in flag bit2, bits
    // 0/1 are cleared, bits 3..7 keep whatever the allocation
    // contained (TERAMATI quirk). 0x5D75A8, C2 only.
    explicit CTaskSimpleAnim(bool bHoldLastFrame);
    ~CTaskSimpleAnim() override; // D1/D2 0x5D8E6C, D0 0x5D75F0

    // Pure in the original vtable (TERAMATI, see header).
    CTask* Clone() const override = 0;
    int32 GetTaskType() const override = 0;
    bool ProcessPed(CPed* ped) override = 0;

    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5D75F4
    // Ignores the association, nulls m_pAnim and sets
    // m_bIsFinished on data (no null check, TERAMATI).
    static void FinishRunAnimCB(CAnimBlendAssociation* association,
                                void* data); // 0x5D7758

public: // protected in the original (DWARF)
    CAnimBlendAssociation* m_pAnim; // 0x10
    uint8 m_bIsFinished : 1;        // 0x18 bit0
    uint8 m_bDontInterrupt : 1;     // bit1
    uint8 m_bHoldLastFrame : 1;     // bit2
    uint8 m_bDontBlendOut : 1;      // bit3
    uint8 m_bRunInSequence : 1;     // bit4
    uint8 m_bOffsetAtEnd : 1;       // bit5
    uint8 m_bOffsetAvailable : 1;   // bit6
    // bit7 + 0x19..0x1F tail padding; derived members reuse
    // 0x1C (TERAMATI from the derived layouts).
};
VALIDATE_SIZE(CTaskSimpleAnim, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleAnim, m_pAnim, 0x10);
#pragma GCC diagnostic pop
