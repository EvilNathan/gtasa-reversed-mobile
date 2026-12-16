#pragma once

#include "EventPlayerCommandToGroup.h" // canonical base

// CEventPlayerCommandToGroupGather — original
// Event/events.h:3330 (DWARF, byte_size 0x20), ctor decl
// h:3334, CloneEditable inlined-ctor call site h:3346. All 4
// ledger CEventPlayerCommandToGroupGather symbols are
// reimplemented in EventPlayerCommandToGroupGather.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// No own members: size equals the base 0x20 and
// CloneEditable allocates exactly 0x20 (TERAMATI). The ctor
// has no ledger symbol: in the original it is inline-only
// (DWARF DW_INL_inlined, linkage
// _ZN32CEventPlayerCommandToGroupGatherC2EP4CPed, seen
// inlined in CloneEditable at 0x5C9BD0 and in
// Peds/PlayerPed.cpp:5289); it is defined out-of-line here
// so CloneEditable and callers can use it. It forwards
// GROUP_COMMAND_GATHER (2) and the ped to the base ctor
// (TERAMATI from CloneEditable: w1 = 2, x2 = m_pPed).
//
// Vtable _ZTV32CEventPlayerCommandToGroupGather @ 0x833300
// (address point +0x10), 18 slots TERAMATI from relocations:
// 0 ~D1/D2 (shared CEventPlayerCommandToGroup D2 body
// 0x44C358), 1 ~D0 (0x5C9BA4), 2 GetEventType (76),
// 3 GetEventPriority (45), 4 base GetLifeTime,
// 5 CEventEditableResponse::Clone, 6 base AffectsPed,
// 7 base AffectsPedGroup (0x44BDA8 — unlike the Attack
// sibling, Gather does not override it, TERAMATI),
// 8 CEvent::IsCriminalEvent, 9 CEvent::ReportCriminalEvent,
// 10 CEventEditableResponse::HasEditableResponse,
// 11 base GetSourceEntity, 12 base TakesPriorityOver,
// 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent, 17 CloneEditable.
// No new slots. The event-type name for 76 is BELUM TERBUKTI
// (no enum name read from DWARF here).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): the asm-labelled vtable external in
// Peds/PlayerPed.cpp (which pokes this vtable directly
// instead of constructing the class) and weak vtable stubs
// in tests/collision_stubs.cpp, tests/test_player_ped.cpp
// and tests/test_bike.cpp must give way to this header and
// the real definitions.

class CEventPlayerCommandToGroupGather
    : public CEventPlayerCommandToGroup {
public:
    // Inline in the original (h:3334, no ledger symbol);
    // forwards GROUP_COMMAND_GATHER and ped to the base.
    CEventPlayerCommandToGroupGather(CPed* ped);
    ~CEventPlayerCommandToGroupGather() override;
    // D1/D2 shared base body 0x44C358, D0 0x5C9BA4.

    int32 GetEventType() const override;     // 0x5C9BC8, 76
    int32 GetEventPriority() const override; // 0x5C99AC, 45
    // 0x5C9BD0. Re-constructs with m_pPed only: m_iType is
    // reset to GROUP_COMMAND_GATHER even if mutated, and the
    // accumulated/editable fields reset via the base ctor
    // instead of being copied (quirks TERAMATI;
    // CEventEditableResponse::Clone then copies the editable
    // fields over the clone). The ped reference is
    // re-registered by the base ctor.
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventPlayerCommandToGroupGather, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPlayerCommandToGroupGather, m_iType, 0x14);
VALIDATE_OFFSET(CEventPlayerCommandToGroupGather, m_pPed, 0x18);
#pragma GCC diagnostic pop
