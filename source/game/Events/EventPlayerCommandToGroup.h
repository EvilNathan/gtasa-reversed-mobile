#pragma once

#include "EventEditableResponse.h" // canonical base

// CEventPlayerCommandToGroup — original Event/Events.h:3271
// (DWARF, byte_size 0x20), bodies in Event/Events.cpp at
// 0x44BD64..0x44BED4 and 0x44C358, inline virtuals at
// 0x44C6E8..0x44C6FC. All 9 ledger
// CEventPlayerCommandToGroup symbols are reimplemented in
// EventPlayerCommandToGroup.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. The Attack/Gather subclasses are separate ledger
// classes and are not declared here.
//
// Abstract: GetEventType (slot 2), GetEventPriority (slot 3)
// and CloneEditable (slot 17) stay pure virtual, so the
// deleting destructor D0 @ 0x44BDA4 is a bare `brk #1` trap
// (TERAMATI). Vtable _ZTV26CEventPlayerCommandToGroup @
// 0x82E840 (address point +0x10), 18 slots TERAMATI from
// relocations: 0/1 ~D2/~D0, 2/3 __cxa_pure_virtual,
// 4 GetLifeTime, 5 CEventEditableResponse::Clone,
// 6 AffectsPed, 7 AffectsPedGroup,
// 8 CEvent::IsCriminalEvent, 9 CEvent::ReportCriminalEvent,
// 10 CEventEditableResponse::HasEditableResponse,
// 11 GetSourceEntity, 12 TakesPriorityOver,
// 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent,
// 17 __cxa_pure_virtual (CloneEditable).
//
// DWARF also declares inline-only GetCommandType (h:3295) and
// GetSourcePed (h:3296); they have no ledger symbols (inlined
// everywhere, INFERENSI) and are not declared here.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled ctor/dtor externals in
// Peds/PlayerPed.cpp and Peds/PedGroup.cpp (which also poke
// the Attack/Gather vtables directly) and weak inert stubs
// for the ctor/dtor in tests/collision_stubs.cpp,
// tests/test_player_ped.cpp and tests/test_ped_group.cpp must
// give way to this header and the real definitions.

class CEventPlayerCommandToGroup
    : public CEventEditableResponse {
public:
    // DWARF Events.h:3275-3279, anonymous enum.
    enum {
        GROUP_COMMAND_ATTACK = 0,
        GROUP_COMMAND_RETREAT = 1,
        GROUP_COMMAND_GATHER = 2,
    };

    // Protected in the original (DWARF h:3300-3301); public
    // here so VALIDATE_OFFSET and host tests can name them.
    // m_iType reuses the base tail padding at 0x14.
    int32 m_iType; // 0x14
    CPed* m_pPed;  // 0x18 (registered reference)

    CEventPlayerCommandToGroup(int32 type, CPed* ped);
    // 0x44BD64. m_iType is stored unchecked (any int, quirk
    // TERAMATI); a non-null ped is reference-registered.
    ~CEventPlayerCommandToGroup() override;
    // D1/D2 0x44C358, D0 trap 0x44BDA4 (abstract class).

    int32 GetLifeTime() const override;      // 0x44C6E8, 0
    bool AffectsPed(CPed* ped) const override;
    // 0x44C6F0, always false (quirk TERAMATI).
    bool AffectsPedGroup(CPedGroup* group) const override;
    // 0x44BDA8. See .cpp: player-led group whose members
    // 0..6 all share the leader's area-code byte.
    CEntity* GetSourceEntity() const override; // 0x44C6F8
    bool TakesPriorityOver(const CEvent& other) const override;
    // 0x44BECC, always true (quirk TERAMATI).
};

VALIDATE_SIZE(CEventPlayerCommandToGroup, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPlayerCommandToGroup, m_iType, 0x14);
VALIDATE_OFFSET(CEventPlayerCommandToGroup, m_pPed, 0x18);
#pragma GCC diagnostic pop
