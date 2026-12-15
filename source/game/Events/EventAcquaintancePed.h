#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventAcquaintancePed — original Event/Events.h:1427 (DWARF,
// byte_size 0x20), bodies in Event/Events.cpp plus inline
// virtuals at 0x3C1154 (GetLifeTime), 0x3C11B0
// (GetSourceEntity) and 0x3C11C8 (CanBeInterruptedBySameEvent).
// All 10 ledger CEventAcquaintancePed symbols are
// reimplemented in EventAcquaintancePed.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Abstract base of the acquaintance events (Hate 36, Dislike
// 37, Like 38, Respect 39, HateBadlyLit; type ids TERAMATI
// from the derived GetEventType bodies). GetEventType,
// GetEventPriority and CloneEditable stay pure virtual here
// (DWARF Events.h:1434-1437), and the destructor is pure
// virtual too: D1/D2 @ 0x44C2E0 do the reference cleanup
// while D0 @ 0x448160 is a bare `brk #1` trap (TERAMATI
// pattern, pure-ness INFERENSI from that trap, as for CEvent).
//
// Vtable _ZTV21CEventAcquaintancePed @ 0x82DB68 (address point
// +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0
// trap, 2 GetEventType (__cxa_pure_virtual), 3 GetEventPriority
// (__cxa_pure_virtual), 4 GetLifeTime (0), 5
// CEventEditableResponse::Clone, 6 AffectsPed, 7
// AffectsPedGroup, 8 CEvent::IsCriminalEvent, 9
// CEvent::ReportCriminalEvent, 10
// CEventEditableResponse::HasEditableResponse, 11
// GetSourceEntity, 12 TakesPriorityOver, 13
// CEvent::GetLocalSoundLevel, 14 CEvent::DoInformVehicleOccupants,
// 15 CEvent::IsValid, 16 CanBeInterruptedBySameEvent (true),
// 17 CloneEditable (__cxa_pure_virtual).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): local CEventAcquaintancePed stand-ins
// in Core/Cheat.cpp, Vehicles/CarCtrl.cpp and
// Peds/Population.cpp (the latter with a CEventAcquaintancePedHate
// shell), asm-labelled ctor/dtor externals in Peds/Ped.cpp and
// Task/TaskComplexKillCriminal.cpp, and the weak C1/D1/C2/D2
// stubs in tests/collision_stubs.cpp must be dropped in favour
// of this header. Note those stand-ins derive from local
// CEvent copies, not from CEventEditableResponse.

class CEventAcquaintancePed : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:1457); public
    // here so VALIDATE_OFFSET and host tests can name it.
    CPed* m_pAcquaintancePed; // 0x18

    // 0x448124 (C2 only in the target; no C1 symbol). Registers
    // a reference on pAcquaintancePed when non-null. Param name
    // INFERENSI (DWARF leaves it unnamed).
    CEventAcquaintancePed(CPed* pAcquaintancePed);
    ~CEventAcquaintancePed() override = 0; // D1/D2 0x44C2E0,
                                           // D0 trap 0x448160

    int32 GetLifeTime() const override; // 0x3C1154, 0
    // 0x448334. See EventAcquaintancePed.cpp for the exact
    // gate order (null acquaintance / ped on fire / either
    // ped dead / same group all mean it does not affect).
    bool AffectsPed(CPed* ped) const override;
    // 0x448224. Like/Respect (38/39) get extra group gates;
    // GetEventType() is re-asked for every comparison (quirk).
    bool AffectsPedGroup(CPedGroup* group) const override;
    CEntity* GetSourceEntity() const override; // 0x3C11B0
    bool CanBeInterruptedBySameEvent() const override; // 0x3C11C8
    // 0x448164. Same type: only a player acquaintance beats a
    // non-player one, reading the other event's +0x18 ped
    // unchecked (quirk); different type: priority >= wins.
    bool TakesPriorityOver(const CEvent& other) const override;

    // Inline getter declared in the original header
    // (Events.h:1449, DWARF); no ledger symbol.
    CPed* GetAcquaintancePed() const { return m_pAcquaintancePed; }
};

VALIDATE_SIZE(CEventAcquaintancePed, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventAcquaintancePed, m_pAcquaintancePed, 0x18);
#pragma GCC diagnostic pop
