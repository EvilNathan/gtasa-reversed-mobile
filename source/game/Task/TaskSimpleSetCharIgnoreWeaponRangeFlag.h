#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleSetCharIgnoreWeaponRangeFlag — original in
// Task/TaskAttack.cpp (DWARF decl Task/TaskAttack.h:1477, size
// 0x18). All 5 ledger symbols reimplemented in
// TaskSimpleSetCharIgnoreWeaponRangeFlag.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1033 (0x409). Vtable _ZTV... @ 0x8342F0, 11 slots
// TERAMATI from relocations: 0 CTaskSimple::~CTaskSimple (D2),
// 1 ~D0, 2 Clone, 3 CTaskSimple::GetSubTask,
// 4 CTaskSimple::IsSimpleTask, 5 GetTaskType, 6 CTask::StopTimer,
// 7 MakeAbortable, 8 CTask::Serialize, 9 ProcessPed,
// 10 CTaskSimple::SetPedPosition. No typeinfo symbol in the
// locked build (TERAMATI), and no Serialize override.
// The destructor is implicit in the original (DWARF artificial,
// vtable D1 slot = CTaskSimple's D2, only the deleting D0 exists
// as a symbol), so none is declared here either — declaring one
// would change that. The ctor (DWARF TaskAttack.h:1481, const
// Bool8) has no out-of-line symbol in the target and is not in
// the ledger (only inlined instances, e.g. inside Clone and
// Control/script12.cpp:5422), so it is defined inline here to
// match; Bool8 is a typedef of unsigned char (DWARF
// Core/dma.h:153), hence uint8 (mangling h), not bool (b).
//
// Quirks kept (TERAMATI): the ctor stores its uint8 argument raw
// (no &1 mask) and leaves the padding at 0x11..0x17 untouched;
// Clone copies the raw byte at 0x10, so a value >1 survives
// cloning; ProcessPed masks the byte with &1 before inserting
// it at bit 41 of the qword at ped+0x58C, loads and stores back
// unchanged the qword at ped+0x584 (stored before the 0x58C
// qword), does not null-check ped, and always returns true;
// MakeAbortable always returns false, ignoring
// ped/priority/event (so this task can never be aborted).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (its minimal
//   canonical copy); Task/Task.h carries a second CTask
//   definition — including both is a class redefinition.
//   CPed/CEvent are forward-declared in TaskAttack.h; the .cpp
//   reaches the ped flags by raw offset (noted there).
// - Member is public here, matching the other task headers in
//   this tree (DWARF shows m_bIgnoreRange at TaskAttack.h:1504,
//   after the public methods; its original access specifier is
//   BELUM TERBUKTI).

class CTaskSimpleSetCharIgnoreWeaponRangeFlag : public CTaskSimple {
public:
    uint8 m_bIgnoreRange; // 0x10 (DWARF Bool8)
    uint8 m_pad11[7];     // 0x11, untouched by ctor

    // Inline only in the original (see header comment); the
    // argument is stored raw, padding untouched (TERAMATI).
    CTaskSimpleSetCharIgnoreWeaponRangeFlag(uint8 ignoreRange)
        : m_bIgnoreRange(ignoreRange) {}
    // No destructor declared: implicit, see header comment.
    // D0 0x5EDCB0, D1 slot inherited from CTaskSimple.

    CTask* Clone() const override;      // 0x5EDCD4
    int32 GetTaskType() const override; // 0x5EDD1C, returns 1033
    // Always false (TERAMATI; all arguments unused).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5EDD24
    // Sets CPedFlags bIgnoreWeaponRange (word at ped+0x590
    // bit 9, i.e. bit 41 of the qword at ped+0x58C) from
    // (m_bIgnoreRange & 1) and returns true; ped is not
    // null-checked (TERAMATI).
    bool ProcessPed(CPed* ped) override; // 0x5ED43C
};
VALIDATE_SIZE(CTaskSimpleSetCharIgnoreWeaponRangeFlag, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSetCharIgnoreWeaponRangeFlag,
                m_bIgnoreRange, 0x10);
VALIDATE_OFFSET(CTaskSimpleSetCharIgnoreWeaponRangeFlag, m_pad11,
                0x11);
#pragma GCC diagnostic pop
