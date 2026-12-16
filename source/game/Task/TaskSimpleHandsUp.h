#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunTimedAnim.h" // CTaskSimpleRunTimedAnim base

// CTaskSimpleHandsUp — original decl Task/TaskAnims.h:416
// (DWARF size 0x40, public CTaskSimpleRunTimedAnim base at
// 0x00, no members of its own). All 4 ledger symbols are
// reimplemented in TaskSimpleHandsUp.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348
// bd661da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The whole class is one header line in the original
// (TERAMATI, DWARF): an inline ctor(int) forwarding fixed
// constants to the CTaskSimpleRunTimedAnim long ctor
// (animGroup 0, animID 142, blendDelta 4.0f,
// blendOutDelta -4.0f, taskType 413, name "HandsUp",
// holdLastFrame false; only the duration argument varies),
// plus Clone/Serialize/IsInterruptable overrides and a
// CreateTask declaration with no out-of-line symbol.
// Enum names for group 0 / anim 142 are BELUM TERBUKTI, so
// the numeric values are kept. GetTaskType (returns the
// uint16 m_iTaskType at 0x3C), ProcessPed and MakeAbortable
// are inherited from CTaskSimpleRunTimedAnim/
// CTaskSimpleAnim (TERAMATI vtable below); IsInterruptable
// is a new virtual at slot 11 and always returns false,
// ped ignored, not even null-checked (TERAMATI).
//
// Ledger symbols (4/4, all weak, TERAMATI):
// - ~CTaskSimpleHandsUp D0 0x424DC4 (36 bytes): calls
//   CTaskSimpleAnim D2, then tail-jumps to
//   CTask::operator delete. No own D1/D2 symbol exists;
//   vtable slot 0 points at CTaskSimpleAnim D2 (0x5D8E6C)
//   — the implicit derived dtor was folded into the base
//   one (INFERENSI: identical-body ICF; the slot target
//   itself is TERAMATI). Like CTaskSimpleRunTimedAnim, no
//   destructor is declared here either.
// - Clone 0x424DE8 (100 bytes): CTask::operator new(0x40),
//   then the inline ctor with m_iDuration (0x2C) as the
//   only carried-over field. Everything else resets to
//   the ctor constants: m_pParent/m_pAnim to nullptr,
//   timer zeroed, holdLastFrame false, task type 413 even
//   if m_iTaskType was mutated (quirks TERAMATI). The
//   allocation result is not null-checked (quirk
//   TERAMATI; the pool operator new can return nullptr).
// - Serialize 0x424E54 (212 bytes): saves GetTaskType()
//   (virtual slot 5) as int32, then — only if a second
//   virtual GetTaskType() still equals 413 — saves
//   m_iDuration as int32; otherwise tail-calls
//   ClassSerializeError(413, GetTaskType()) with a third
//   virtual call. Each save is fenced (AddDataFence when
//   UseDataFence is set) and goes through a malloc'd
//   4-byte buffer (TERAMATI). Nothing else is saved; the
//   rest is reconstructed from the ctor constants on load
//   (TERAMATI in CTask::CreateTask case 413).
// - IsInterruptable 0x424F28 (8 bytes): w0 = 0; ret.
// The ctor (TaskAnims.h:416) has no out-of-line symbol in
// the target — DWARF marks _ZN18CTaskSimpleHandsUpC2Ei
// DW_INL_inlined at every call site (TERAMATI) — so it is
// inline here and has no ledger row. Its parameter name
// is INFERENSI (no DWARF name recorded).
//
// Vtable _ZTV18CTaskSimpleHandsUp @ 0x82C090 (size 0x70,
// address point +0x10), 12 slots TERAMATI from
// relocations: 0 CTaskSimpleAnim D2 (0x5D8E6C), 1 own D0
// (0x424DC4), 2 Clone, 3 CTaskSimple::GetSubTask, 4
// CTaskSimple::IsSimpleTask, 5
// CTaskSimpleRunTimedAnim::GetTaskType (0x424E4C), 6
// CTask::StopTimer, 7 CTaskSimpleAnim::MakeAbortable, 8
// Serialize, 9 CTaskSimpleRunTimedAnim::ProcessPed, 10
// CTaskSimple::SetPedPosition, 11 IsInterruptable. The
// target has no _ZTI/_ZTS for this class (TERAMATI, nm).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskSimpleRunTimedAnim/CTaskSimpleAnim come from
//   TaskSimpleRunTimedAnim.h (which carries the
//   TaskSimplePlayHandSignalAnim.h copy of
//   CTaskSimpleAnim); do not include TaskSimpleAnim.h in
//   the same TU (ODR clash, see that header). CPed stays
//   forward-declared and is never dereferenced here.
// - Events/EventHandler.cpp, Task/Task.cpp (CreateTask
//   case 413), Task/TaskComplexReactToGunAimedAt.cpp and
//   Task/TaskComplexPresentIDToCop.cpp still construct
//   this task inline via the CTaskSimpleRunTimedAnim ctor
//   plus an asm-labelled _ZTV18CTaskSimpleHandsUp store;
//   their constants agree with this header (0/142/4.0f/
//   -4.0f/413/"HandsUp"/false). Replace them with this
//   header at dedupe. tests/collision_stubs.cpp carries a
//   weak inert stub for _ZTV18CTaskSimpleHandsUp; the
//   real vtable emitted here must win over it once this
//   TU joins the library.
// - IsInterruptable is declared only on this class (and
//   independently on sibling one-line subclasses such as
//   CTaskSimpleCower), not on any base header, matching
//   the original slot-11 placement (TERAMATI DWARF
//   vtable_elem_location 0xB). Callers must go through
//   the derived type. BELUM TERBUKTI: whether the
//   original bases declare it somewhere the DWARF class
//   dump does not show — the vtable size (0x70) says no.
// - The implicit destructor here also emits D1/D2 and a
//   CTaskSimpleHandsUp D1 in vtable slot 0, plus
//   _ZTI/_ZTS for this class, none of which exist in the
//   target (TERAMATI). Same known mismatch as
//   CTaskSimpleRunTimedAnim/CTaskSimpleNone, from the
//   non-pure TaskAttack.h base chain.

class CTaskSimpleHandsUp : public CTaskSimpleRunTimedAnim {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row); fixed constants TERAMATI from Clone and
    // every inlined call site.
    explicit CTaskSimpleHandsUp(int32 duration)
        : CTaskSimpleRunTimedAnim(static_cast<AssocGroupId>(0),
                                  static_cast<AnimationId>(142),
                                  4.0f, -4.0f, duration, 413,
                                  "HandsUp", false) {}
    // No destructor declared: implicit, see header comment.
    // D0 0x424DC4, D1 slot inherited from CTaskSimpleAnim.

    // Fresh copy carrying only m_iDuration; see header.
    CTask* Clone() const override; // 0x424DE8
    // Type word, then duration; ClassSerializeError on a
    // foreign (overridden) task type. 0x424E54
    void Serialize() override;
    // Always false; ped ignored. 0x424F28
    virtual bool IsInterruptable(const CPed* ped) const;

    // DWARF decl Task/TaskAnims.h:416, but no out-of-line
    // symbol in the target and not in the ledger (only
    // inlined instances may exist); declared only, body
    // BELUM TERBUKTI.
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleHandsUp, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited layout pinned at the offsets
// this class's bodies touch.
VALIDATE_OFFSET(CTaskSimpleHandsUp, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleHandsUp, m_iDuration, 0x2C);
VALIDATE_OFFSET(CTaskSimpleHandsUp, m_iTaskType, 0x3C);
#pragma GCC diagnostic pop
