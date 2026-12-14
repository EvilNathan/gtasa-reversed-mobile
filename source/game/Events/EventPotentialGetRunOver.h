#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventPotentialGetRunOver — original Event/Events.h:865 (DWARF,
// byte_size 0x20), bodies in Event/Events.cpp (ctor :3710) plus
// inline virtuals at 0x44D0C4..0x44D1D0. All 12 ledger
// CEventPotentialGetRunOver symbols are reimplemented in
// EventPotentialGetRunOver.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV25CEventPotentialGetRunOver @ 0x82D2E0 (address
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
// those files from here): Vehicles/CarCtrl.cpp carries a local
// stand-in declaration of this class with a 0x30 pad (real size
// 0x20); the weak inert ctor/dtor stubs in
// tests/collision_stubs.cpp and the strong stubs in
// tests/test_car_ctrl.cpp must be dropped in favour of this
// header.
//
// Member name is INFERENSI (DWARF member DIEs not read);
// offset/type are TERAMATI from the ctor/dtor disassembly.

class CVehicle;

class CEventPotentialGetRunOver : public CEventEditableResponse {
public:
    CVehicle* m_pVehicle; // 0x18

    CEventPotentialGetRunOver(CVehicle* vehicle); // 0x446820
    ~CEventPotentialGetRunOver() override; // D1/D2 0x44685C,
                                           // D0 0x446884

    int32 GetEventType() const override;     // 0x44D0C4, 12
    int32 GetEventPriority() const override; // 0x44D0CC, 51
    int32 GetLifeTime() const override;      // 0x44D0D4, 0
    // 0x44690C. False unless the ped IsAlive, ped+0x150 is null,
    // the ped in-vehicle flag (ped+0x585 bit 0, INFERENSI name)
    // is clear, m_pVehicle is non-null, and the vehicle type
    // field (vehicle+0x734) is not 5 (value TERAMATI, which
    // vehicle type 5 names is BELUM TERBUKTI).
    bool AffectsPed(CPed* ped) const override;
    // 0x44D0DC. Returns the vehicle's driver (vehicle+0x5A0),
    // not the vehicle itself (quirk TERAMATI); nullptr when
    // there is no vehicle (a null driver is returned as-is).
    CEntity* GetSourceEntity() const override;
    float GetLocalSoundLevel() const override; // 0x44D0F4, 100
    // 0x44D100. Pool-allocates and re-runs the plain ctor on the
    // same vehicle, so the editable-response fields reset
    // instead of being copied (quirk TERAMATI).
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventPotentialGetRunOver, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPotentialGetRunOver, m_pVehicle, 0x18);
#pragma GCC diagnostic pop
