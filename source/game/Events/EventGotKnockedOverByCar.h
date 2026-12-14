#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventGotKnockedOverByCar — original Event/Events.h:2928
// (DWARF, byte_size 0x20), bodies in Event/Events.cpp (ctor
// :6862) plus inline virtuals at 0x44E8C0..0x44E9B4. All 12
// ledger CEventGotKnockedOverByCar symbols are reimplemented in
// EventGotKnockedOverByCar.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Vtable _ZTV25CEventGotKnockedOverByCar @ 0x82E3F0 (address
// point +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2,
// 1 ~D0, 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 5 CEventEditableResponse::Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent,
// 10 CEventEditableResponse::HasEditableResponse,
// 11 GetSourceEntity, 12 CEvent::TakesPriorityOver,
// 13 GetLocalSoundLevel, 14 CEvent::DoInformVehicleOccupants,
// 15 CEvent::IsValid, 16 CEvent::CanBeInterruptedBySameEvent,
// 17 CloneEditable.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): Events/EventHandler.cpp carries
// asm-labelled externals for this class's ctor/dtor; the weak
// inert ctor/dtor stubs in tests/collision_stubs.cpp and the
// strong stubs in tests/test_event_handler.cpp must be dropped
// in favour of this header.
//
// Member name is INFERENSI (DWARF member DIEs not read);
// offset/type are TERAMATI from the ctor/dtor disassembly.

class CVehicle;

class CEventGotKnockedOverByCar : public CEventEditableResponse {
public:
    CVehicle* m_pVehicle; // 0x18

    CEventGotKnockedOverByCar(CVehicle* vehicle); // 0x44B024
    ~CEventGotKnockedOverByCar() override; // D1/D2 0x44B060,
                                           // D0 0x44B088

    int32 GetEventType() const override;     // 0x44E8C0, 43
    int32 GetEventPriority() const override; // 0x44E8C8, 37
    int32 GetLifeTime() const override;      // 0x44E8D0, 0
    // 0x44B110. False with no vehicle (checked first, before
    // either ped query); otherwise false for a player ped
    // (IsAlive is not even called then, quirk TERAMATI), else
    // exactly ped->IsAlive().
    bool AffectsPed(CPed* ped) const override;
    // 0x44B154. Returns the vehicle's driver (vehicle+0x5A0),
    // not the vehicle itself (quirk TERAMATI); nullptr when
    // there is no vehicle (a null driver is returned as-is).
    CEntity* GetSourceEntity() const override;
    float GetLocalSoundLevel() const override; // 0x44E8D8, 55
    // 0x44E8E4. Pool-allocates and re-runs the plain ctor on
    // the same vehicle, so the editable-response fields reset
    // instead of being copied (quirk TERAMATI).
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventGotKnockedOverByCar, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventGotKnockedOverByCar, m_pVehicle, 0x18);
#pragma GCC diagnostic pop
