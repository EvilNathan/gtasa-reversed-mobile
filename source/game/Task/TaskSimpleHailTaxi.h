#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunAnim.h" // CTaskSimpleRunAnim base

// CTaskSimpleHailTaxi — original decl Task/TaskAnims.h:411
// (DWARF size 0x30, public CTaskSimpleRunAnim base at 0x00,
// no members of its own). All 4 ledger symbols are
// reimplemented in TaskSimpleHailTaxi.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348
// bd661da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The hail-taxi anim task: the inline ctor (DWARF
// DW_INL_inlined at every call site, no C1/C2 symbol, no
// ledger row) forwards group 0, anim 13, blend 4.0f, task
// type 229 (0xE5), name "HailTaxi", holdLastFrame false
// to the CTaskSimpleRunAnim long ctor (TERAMATI in Clone).
// Clone therefore rebuilds a fresh default task: `this` is
// never read, so a mutated group/anim/blend/type/parent is
// not carried over (quirk TERAMATI). IsInterruptable (new
// virtual, vtable slot 11) always returns false, ped
// ignored. Serialize writes only the virtual task type and
// then re-checks it against the hard-coded 229 (a mutated
// m_iTaskType is what gets written, quirk TERAMATI); unlike
// CTaskSimpleCower, both AddDataFence and ClassSerializeError
// are inlined here — the fence writes
// (uint16)(currentSaveFenceCount + DataFence) and increments
// the counter, and the error path is a sprintf into a stack
// buffer whose result is discarded (quirks TERAMATI).
// GetTaskType/ProcessPed/MakeAbortable are inherited from
// CTaskSimpleRunAnim/CTaskSimpleAnim (TERAMATI vtable); the
// destructor is implicit/artificial in the original (INFERENSI;
// vtable slot 0 = CTaskSimpleAnim D2 0x5D8E6C, only the
// deleting D0 0x58B564 exists), so none is declared here
// either.
//
// Ledger symbols (4/4, all weak, TERAMATI):
// - ~CTaskSimpleHailTaxi D0 0x58B564 (36 bytes): calls
//   CTaskSimpleAnim D2, then tail-jumps to
//   CTask::operator delete.
// - Clone 0x58B588 (88 bytes): CTask::operator new(0x30),
//   inlined ctor above, vptr store. The allocation result
//   is not null-checked before the base ctor writes
//   through it (quirk TERAMATI; the pool operator new can
//   return nullptr, see Task.h).
// - Serialize 0x58B5E0 (296 bytes): see above; GetTaskType
//   is called through vtable slot 5 up to three times.
// - IsInterruptable 0x58B708 (8 bytes): w0 = 0; ret.
// Vtable _ZTV19CTaskSimpleHailTaxi @ 0x831220 (size
// 0x70, address point +0x10), 12 slots TERAMATI from
// relocations: 0 CTaskSimpleAnim D2, 1 own D0, 2 Clone,
// 3 CTaskSimple::GetSubTask, 4 CTaskSimple::IsSimpleTask,
// 5 CTaskSimpleRunAnim::GetTaskType, 6 CTask::StopTimer,
// 7 CTaskSimpleAnim::MakeAbortable, 8 Serialize,
// 9 CTaskSimpleRunAnim::ProcessPed,
// 10 CTaskSimple::SetPedPosition, 11 IsInterruptable.
// The target has no _ZTI/_ZTS for this class (TERAMATI
// from nm).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleRunAnim/CTaskSimpleAnim come via
//   TaskSimpleRunAnim.h -> TaskSimplePlayHandSignalAnim.h
//   (its inline CTaskSimpleAnim copy); do not include
//   TaskSimpleAnim.h in the same TU (ODR clash, see that
//   header's conflict note). CTask/CTaskSimple from
//   TaskAttack.h via the same chain.
// - Task/Task.cpp (save-load factory case 229) still
//   builds this task by raw RunAnim ctor + asm-labelled
//   vtable overwrite; its constants agree with the ctor
//   below. Point it at this header at dedupe.
//   tests/collision_stubs.cpp
//   carries a weak inert stub for
//   _ZTV19CTaskSimpleHailTaxi; the real vtable emitted
//   here must win over it once this TU joins the library.
// - Defining Clone/Serialize/IsInterruptable out-of-line
//   here also emits _ZTI/_ZTS for this class, none of
//   which exist in the target (TERAMATI). Same
//   known mismatch as the other inline task classes from
//   the non-pure TaskAttack.h base. BELUM TERBUKTI:
//   whether any TU relies on slot 0 being CTaskSimpleAnim's
//   D2 specifically.

class CTaskSimpleHailTaxi : public CTaskSimpleRunAnim {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row): group 0, anim 13, blend 4.0f, type 229,
    // name "HailTaxi" (never read by the base ctor), no
    // hold.
    CTaskSimpleHailTaxi()
        : CTaskSimpleRunAnim(static_cast<AssocGroupId>(0),
                             static_cast<AnimationId>(13),
                             4.0f, 229, "HailTaxi", false) {}
    // No destructor declared: implicit, see header comment.
    // D0 0x58B564, D1 slot inherited from CTaskSimpleAnim.

    // Fresh default-constructed copy; `this` never read.
    CTask* Clone() const override; // 0x58B588
    void Serialize() override;     // 0x58B5E0
    // New virtual (slot 11): always false, ped ignored.
    virtual bool IsInterruptable(const CPed* ped) const; // 0x58B708

    // DWARF decl Task/TaskAnims.h:411, but no out-of-line
    // symbol in the target and not in the ledger (the
    // save-load factory builds case 229 inline instead);
    // declared only, body BELUM TERBUKTI.
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleHailTaxi, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited layout (see TaskSimpleRunAnim.h).
VALIDATE_OFFSET(CTaskSimpleHailTaxi, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleHailTaxi, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleHailTaxi, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleHailTaxi, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleHailTaxi, m_iTaskType, 0x28);
#pragma GCC diagnostic pop
