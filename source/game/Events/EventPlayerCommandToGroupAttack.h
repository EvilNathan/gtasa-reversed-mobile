#pragma once

#include "EventPlayerCommandToGroup.h" // canonical base

// CEventPlayerCommandToGroupAttack — original
// Event/Events.h:3304 (DWARF, byte_size 0x20), ctor decl
// h:3308, CloneEditable inlined-ctor call site h:3320. All 5
// ledger CEventPlayerCommandToGroupAttack symbols are
// reimplemented in EventPlayerCommandToGroupAttack.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// No own members: size equals the base 0x20 and
// CloneEditable allocates exactly 0x20 (TERAMATI). The ctor
// has no ledger symbol: in the original it is inline-only
// (DWARF DW_INL_inlined, linkage
// _ZN32CEventPlayerCommandToGroupAttackC2EP4CPed, seen
// inlined in CloneEditable at 0x5B4244, in
// Peds/PedGroup.cpp:3545 and in Peds/PlayerPed.cpp:5285);
// it is defined out-of-line here so CloneEditable and
// callers can use it. It forwards GROUP_COMMAND_ATTACK (0)
// and the ped to the base ctor (TERAMATI from CloneEditable:
// w1 = 0, x2 = m_pPed).
//
// Vtable _ZTV32CEventPlayerCommandToGroupAttack @ 0x832688
// (address point +0x10), 18 slots TERAMATI from relocations:
// 0 ~D1/D2 (shared CEventPlayerCommandToGroup D2 body
// 0x44C358), 1 ~D0 (0x5B4218), 2 GetEventType (71),
// 3 GetEventPriority (44), 4 base GetLifeTime,
// 5 CEventEditableResponse::Clone, 6 base AffectsPed,
// 7 AffectsPedGroup (0x44BED4), 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent,
// 10 CEventEditableResponse::HasEditableResponse,
// 11 base GetSourceEntity, 12 base TakesPriorityOver,
// 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent, 17 CloneEditable.
// No new slots. The event-type name for 71 is BELUM TERBUKTI
// (no enum name read from DWARF here).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled vtable externals in
// Peds/PlayerPed.cpp and Peds/PedGroup.cpp (which poke this
// vtable directly instead of constructing the class) and
// weak vtable stubs in tests/collision_stubs.cpp,
// tests/test_player_ped.cpp, tests/test_ped_group.cpp and
// tests/test_bike.cpp must give way to this header and the
// real definitions.

class CEventPlayerCommandToGroupAttack
    : public CEventPlayerCommandToGroup {
public:
    // Inline in the original (h:3308, no ledger symbol);
    // forwards GROUP_COMMAND_ATTACK and ped to the base.
    CEventPlayerCommandToGroupAttack(CPed* ped);
    ~CEventPlayerCommandToGroupAttack() override;
    // D1/D2 shared base body 0x44C358, D0 0x5B4218.

    int32 GetEventType() const override;     // 0x5B423C, 71
    int32 GetEventPriority() const override; // 0x5B40E8, 44
    // 0x44BED4. False at once when the base check fails
    // (members not queried). Otherwise true iff at least one
    // member 0..6 exists whose CPedFlags byte at CPed+0x58C
    // has bit 5 clear — bDoesntListenToPlayerGroupCommands
    // (flag word +0x8 of m_nPedFlags at 0x584, bit 5; name
    // TERAMATI from Ped.h DWARF layout). Null members are
    // skipped; the scan stops at the first listening member.
    // So a group where every present member ignores player
    // group commands (or no member exists) yields false even
    // though the base check passed (quirk TERAMATI).
    bool AffectsPedGroup(CPedGroup* group) const override;
    // 0x5B4244. Re-constructs with m_pPed only: m_iType is
    // reset to GROUP_COMMAND_ATTACK even if mutated, and the
    // accumulated/editable fields reset via the base ctor
    // instead of being copied (quirks TERAMATI;
    // CEventEditableResponse::Clone then copies the editable
    // fields over the clone). The ped reference is
    // re-registered by the base ctor.
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventPlayerCommandToGroupAttack, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPlayerCommandToGroupAttack, m_iType, 0x14);
VALIDATE_OFFSET(CEventPlayerCommandToGroupAttack, m_pPed, 0x18);
#pragma GCC diagnostic pop
