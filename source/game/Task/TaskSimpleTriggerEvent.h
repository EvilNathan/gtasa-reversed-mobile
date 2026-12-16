#pragma once

#include "../../core/Types.h"
#include "../Events/Event.h" // CEvent (canonical)
#include "TaskAttack.h"      // CTask, CTaskSimple, CPed fwd

// CTaskSimpleTriggerEvent — original decl Task/TaskBasic.h:2597
// (DWARF byte_size 0x18; the DWARF class DIE carries no
// inheritance/member children in the locked build, TERAMATI,
// so the public CTaskSimple base and the member below are
// INFERENSI from the vtable/Clone/dtor disassembly). All 6
// ledger symbols are reimplemented in
// TaskSimpleTriggerEvent.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 252 (0xFC). The task owns one heap CEvent at
// 0x10 (name m_pEvent is INFERENSI; BELUM TERBUKTI original
// spelling): the dtor deletes it (null-checked, TERAMATI),
// Clone stores m_pEvent->Clone() (virtual slot 5, TERAMATI)
// and ProcessPed hands *m_pEvent to the ped's event group.
// The ctor (TaskBasic.h:2601, CEvent*) has no out-of-line
// symbol — DWARF marks it DW_INL_inlined, and Clone inlines
// it as CTaskSimple C2 + event store + vptr store
// (TERAMATI) — so it is inline here and has no ledger row.
// Ownership transfer at construction is INFERENSI from the
// deleting dtor; other ctor call sites were not examined
// (BELUM TERBUKTI).
//
// Ledger symbols (6/6):
// - ProcessPed 0x5F6A9C (40 bytes, strong): ped+0x538 is
//   CPed::m_pPedIntelligence and +0xC8 inside it is
//   CEventGroup m_eventGroup (offsets TERAMATI; field names
//   from Ped.h/PedIntelligence.h); calls
//   CEventGroup::Add(*m_pEvent, false) (PLT resolved to
//   _ZN11CEventGroup3AddER6CEventb), ignores its return and
//   returns true. Quirks kept: m_pEvent is not nulled or
//   released, so a second ProcessPed adds the event again,
//   and true is returned even when Add rejects the event.
//   Neither ped, intelligence nor m_pEvent is null-checked.
// - ~CTaskSimpleTriggerEvent D2 0x5F9EF8 / D0 0x5F9F3C
//   (weak): vptr store, if (m_pEvent) delete it via CEvent
//   vtable slot 1 (deleting dtor), then CTaskSimple D2;
//   D0 then tail-jumps to CTask::operator delete. No D1
//   symbol exists in the target (TERAMATI from nm).
// - Clone 0x5F9F88 (weak): CTask::operator new(0x18), then
//   m_pEvent->Clone() BEFORE the CTaskSimple C2 runs on the
//   allocation, then the cloned event is stored at 0x10.
//   Quirks kept: neither the allocation nor m_pEvent is
//   null-checked (a null event crashes in Clone although
//   the dtor tolerates it), and m_pParent is not copied
//   (the base ctor resets it).
// - GetTaskType 0x5F9FE8 (weak): returns 252.
// - MakeAbortable 0x5F9FF0 (weak): w0 = 0; ret — always
//   false, ped/priority/event all ignored (quirk kept: the
//   task can never be aborted through this path).
//
// Vtable _ZTV23CTaskSimpleTriggerEvent @ 0x835BC0 (address
// point +0x10), 11 slots TERAMATI from relocations:
// 0 own D2, 1 own D0, 2 Clone, 3 CTaskSimple::GetSubTask,
// 4 CTaskSimple::IsSimpleTask, 5 GetTaskType,
// 6 CTask::StopTimer, 7 MakeAbortable, 8 CTask::Serialize,
// 9 ProcessPed, 10 CTaskSimple::SetPedPosition. Serialize
// is not overridden, so only the task type id is saved
// (the event is lost on save/load, INFERENSI). The target
// has no _ZTI/_ZTS for this class (TERAMATI from nm).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (non-pure
//   form); do not include TaskManager.h in the same TU.
//   CEvent is the canonical Events/Event.h definition
//   (pure-virtual dtor), which the deleting dtor and Clone
//   here rely on for vtable slots 1 and 5.
// - No other TU in the repo references this class yet
//   (TERAMATI from grep); tests/collision_stubs.cpp carries
//   a weak inert stub for CEventGroup::Add, which the real
//   EventGroup.cpp definition must win over at integration.
// - Defining the dtor out-of-line here also emits a D1 and
//   _ZTI/_ZTS for this class, none of which exist in the
//   target (TERAMATI), as in the sibling task TUs.

class CTaskSimpleTriggerEvent : public CTaskSimple {
public:
    CEvent* m_pEvent; // 0x10, owned (name INFERENSI)

    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row); takes ownership of event (INFERENSI).
    CTaskSimpleTriggerEvent(CEvent* event) : m_pEvent(event) {}
    ~CTaskSimpleTriggerEvent() override; // D2 0x5F9EF8, D0 0x5F9F3C

    // Fresh task holding m_pEvent->Clone(); m_pParent not
    // copied, null event not checked (quirks). 0x5F9F88
    CTask* Clone() const override;
    int32 GetTaskType() const override; // 0x5F9FE8, returns 252
    // Always false; ped/priority/event ignored. 0x5F9FF0
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // Adds *m_pEvent to the ped's event group (not
    // persistent), keeps ownership, always returns true.
    // 0x5F6A9C
    bool ProcessPed(CPed* ped) override;
};
VALIDATE_SIZE(CTaskSimpleTriggerEvent, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleTriggerEvent, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleTriggerEvent, m_pEvent, 0x10);
#pragma GCC diagnostic pop
