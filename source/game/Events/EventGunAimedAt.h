#pragma once

// CEventEditableResponse has no canonical header yet; reuse the
// declaration in EventGunShot.h (which also brings in the
// canonical CEvent from Event.h) instead of adding a third copy.
// Integration conflict: Events/EventDamage.h carries its own
// CEvent + CEventEditableResponse copies; dedupe all of them into
// one header when integrating, do not edit those files from here.
#include "EventGunShot.h"

// CEventGunAimedAt — original Event/Events.h:1721 (DWARF,
// byte_size 0x20), bodies in Event/Events.cpp plus inline
// virtuals at 0x44E0D8..0x44E1C8. All 15 ledger
// CEventGunAimedAt symbols are reimplemented in
// EventGunAimedAt.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV16CEventGunAimedAt @ 0x82DD40 (address point
// +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 5 CEventEditableResponse::Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 IsCriminalEvent,
// 9 ReportCriminalEvent, 10 CEventEditableResponse::
// HasEditableResponse, 11 GetSourceEntity, 12 TakesPriorityOver,
// 13 CEvent::GetLocalSoundLevel, 14 CEvent::DoInformVehicle-
// Occupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent, 17 CloneEditable.
//
// Inline GetAggressorPed (Events.h:1741) emits no symbol and is
// not declared here; nothing in this TU needs it.

class CVehicle;

class CEventGunAimedAt : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:1749); public
    // here so VALIDATE_OFFSET can name it. Access does not
    // affect ABI.
    CPed* m_pAggressorPed; // 0x18

public:
    CEventGunAimedAt(CPed* aggressorPed); // 0x449524
    ~CEventGunAimedAt() override; // D1/D2 0x449560, D0 0x449588

    int32 GetEventType() const override;     // 0x44E0D8, 31
    int32 GetEventPriority() const override; // 0x44E0E0, 50
    int32 GetLifeTime() const override;      // 0x44E0E8, 0
    CEvent* CloneEditable() const override;  // 0x44E0F8
    bool AffectsPed(CPed* ped) const override;            // 0x4496C4
    bool IsCriminalEvent() const override;                // 0x44990C
    void ReportCriminalEvent(CPed* ped) const override;   // 0x449938
    CEntity* GetSourceEntity() const override;            // 0x44E0F0
    bool TakesPriorityOver(const CEvent& other) const override; // 0x449610

    // 0x4497BC. Static (no this in DWARF decl, Events.h:1742).
    static void AddGunAimedAtEventToVehicleOccupants(
        const CVehicle& vehicle, CPed* aggressorPed);
};

VALIDATE_SIZE(CEventGunAimedAt, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventGunAimedAt, m_pAggressorPed, 0x18);
#pragma GCC diagnostic pop
