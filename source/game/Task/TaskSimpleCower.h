#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunAnim.h" // CTaskSimpleRunAnim base

// CTaskSimpleCower — original decl Task/TaskAnims.h:410
// (DWARF size 0x30, public CTaskSimpleRunAnim base at 0x00,
// no members of its own). All 4 ledger symbols are
// reimplemented in TaskSimpleCower.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348
// bd661da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The cower anim task: the inline ctor (DWARF
// DW_INL_inlined at every call site, no C1/C2 symbol, no
// ledger row) forwards group 0, anim 143, blend 4.0f, task
// type 412 (0x19C), name "Cower", holdLastFrame false to
// the CTaskSimpleRunAnim long ctor (TERAMATI in Clone and
// at the inlined call sites). Clone therefore rebuilds a
// fresh default cower: `this` is never read, so a mutated
// group/anim/blend/type/parent is not carried over (quirk
// TERAMATI). IsInterruptable (new virtual, vtable slot 11)
// always returns false, ped ignored. Serialize writes only
// the virtual task type and then re-checks it against the
// hard-coded 412 (ClassSerializeError on mismatch; a
// mutated m_iTaskType is what gets written, quirk
// TERAMATI). GetTaskType/ProcessPed/MakeAbortable are
// inherited from CTaskSimpleRunAnim/CTaskSimpleAnim
// (TERAMATI vtable); the destructor is implicit/artificial
// in the original (DWARF; vtable slot 0 = CTaskSimpleAnim
// D2 0x5D8E6C, only the deleting D0 0x424C90 exists), so
// none is declared here either.
//
// Ledger symbols (4/4, all weak, TERAMATI):
// - ~CTaskSimpleCower D0 0x424C90 (36 bytes): calls
//   CTaskSimpleAnim D2, then tail-jumps to
//   CTask::operator delete.
// - Clone 0x424CB4 (88 bytes): CTask::operator new(0x30),
//   inlined ctor above, vptr store. The allocation result
//   is not null-checked before the base ctor writes
//   through it (quirk TERAMATI; the pool operator new can
//   return nullptr, see Task.h).
// - Serialize 0x424D14 (168 bytes): see above; GetTaskType
//   is called through vtable slot 5 up to three times.
// - IsInterruptable 0x424DBC (8 bytes): w0 = 0; ret.
// Vtable _ZTV16CTaskSimpleCower @ 0x82C020 (size 0x70,
// address point +0x10), 12 slots TERAMATI from relocations:
// 0 CTaskSimpleAnim D2, 1 own D0, 2 Clone,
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
// - Task/Task.cpp (save-load factory case 412),
//   TaskComplexEvasiveCower.cpp, TaskComplexReactToGun
//   AimedAt.cpp and Events/EventHandler.cpp still build
//   this task by raw RunAnim ctor + asm-labelled vtable
//   overwrite; their constants agree with the ctor below.
//   Point them at this header at dedupe.
//   tests/collision_stubs.cpp carries a weak inert stub
//   for _ZTV16CTaskSimpleCower; the real vtable emitted
//   here must win over it once this TU joins the library.
// - Defining Clone/Serialize/IsInterruptable out-of-line
//   here also emits _ZTI/_ZTS and D1/D2 for this class,
//   none of which exist in the target (TERAMATI). Same
//   known mismatch as the other inline task classes from
//   the non-pure TaskAttack.h base. BELUM TERBUKTI:
//   whether any TU relies on slot 0 being CTaskSimpleAnim's
//   D2 specifically.

class CTaskSimpleCower : public CTaskSimpleRunAnim {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row): group 0, anim 143, blend 4.0f, type 412,
    // name "Cower" (never read by the base ctor), no hold.
    CTaskSimpleCower()
        : CTaskSimpleRunAnim(static_cast<AssocGroupId>(0),
                             static_cast<AnimationId>(143),
                             4.0f, 412, "Cower", false) {}
    // No destructor declared: implicit, see header comment.
    // D0 0x424C90, D1 slot inherited from CTaskSimpleAnim.

    // Fresh default-constructed copy; `this` never read.
    CTask* Clone() const override; // 0x424CB4
    void Serialize() override;     // 0x424D14
    // New virtual (slot 11): always false, ped ignored.
    virtual bool IsInterruptable(const CPed* ped) const; // 0x424DBC

    // DWARF decl Task/TaskAnims.h:410, but no out-of-line
    // symbol in the target and not in the ledger (the
    // save-load factory builds case 412 inline instead);
    // declared only, body BELUM TERBUKTI.
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleCower, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited layout (see TaskSimpleRunAnim.h).
VALIDATE_OFFSET(CTaskSimpleCower, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleCower, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleCower, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleCower, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleCower, m_iTaskType, 0x28);
#pragma GCC diagnostic pop
