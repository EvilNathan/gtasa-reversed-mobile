#pragma once

#include "Event.h" // canonical CEvent

// CEventCopCarBeingStolen — original Event/Events.h:2704
// (DWARF, byte_size 0x20), bodies in Event/Events.cpp plus
// inline virtuals at 0x44E6E4..0x44E7E0. All 10 ledger
// CEventCopCarBeingStolen symbols are reimplemented in
// EventCopCarBeingStolen.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// The base is CEvent directly, NOT CEventEditableResponse
// (TERAMATI: DWARF inheritance, 17-slot vtable, Clone rather
// than CloneEditable, members starting at 0x10), so
// EventEditableResponse.h is deliberately not included.
//
// Vtable _ZTV23CEventCopCarBeingStolen @ 0x82E218 (address
// point +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2,
// 1 ~D0, 2 GetEventType (16), 3 GetEventPriority (38),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed, and slots 7..16
// all inherited CEvent bodies (AffectsPedGroup,
// IsCriminalEvent — inherited false, so this event is NOT
// criminal, quirk TERAMATI — ReportCriminalEvent,
// HasEditableResponse, GetSourceEntity — inherited nullptr,
// neither criminal nor vehicle is the source entity —
// TakesPriorityOver, GetLocalSoundLevel,
// DoInformVehicleOccupants, IsValid,
// CanBeInterruptedBySameEvent).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled externals for the ctor /
// dtor in Task/TaskSimpleCarDrive.cpp and
// Task/TaskComplexEnterCar.cpp, and the weak inert stubs in
// tests/collision_stubs.cpp, tests/test_task_simple_car_drive.cpp
// and tests/test_task_complex_enter_car.cpp must be dropped in
// favour of this header.
//
// DWARF also declares inline getters GetCriminal /
// GetTargetVehicle (Events.h:2723-2724) with no ledger
// symbols; not declared here, members are public (originally
// protected, DWARF Events.h:2728-2729).

class CVehicle;

class CEventCopCarBeingStolen : public CEvent {
public:
    CPed* m_pCriminal;           // 0x10
    CVehicle* m_pTargetVehicle;  // 0x18

    // 0x44AB74. Param names pCriminal/pTargetVehicle TERAMATI
    // (DWARF). References are registered criminal first, then
    // target vehicle, each null-checked; the vehicle member is
    // re-read after the first call.
    CEventCopCarBeingStolen(CPed* pCriminal,
                            CVehicle* pTargetVehicle);
    ~CEventCopCarBeingStolen() override; // D1/D2 0x44ABE0,
                                         // D0 0x44AC34

    int32 GetEventType() const override;     // 0x44E6E4, 16
    int32 GetEventPriority() const override; // 0x44E6EC, 38
    int32 GetLifeTime() const override;      // 0x44E6F4, 0
    // 0x44E6FC. Through the plain ctor, so accumulated time
    // resets to 0 and persistence to false instead of being
    // copied (quirk TERAMATI).
    CEvent* Clone() const override;
    // 0x44ACCC. True iff m_pCriminal and m_pTargetVehicle are
    // non-null, both the criminal and the ped argument are
    // alive, the ped is a cop (m_nPedType ped+0x720 == 6,
    // PEDTYPE_COP), the ped's m_pMyVehicle (ped+0x708) is
    // m_pTargetVehicle, and the ped is in a vehicle
    // (ped+0x585 bit 0). Quirk TERAMATI: the criminal is never
    // compared to the ped argument.
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventCopCarBeingStolen, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventCopCarBeingStolen, m_pCriminal, 0x10);
VALIDATE_OFFSET(CEventCopCarBeingStolen, m_pTargetVehicle, 0x18);
#pragma GCC diagnostic pop
