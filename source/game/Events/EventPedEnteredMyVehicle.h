#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventPedEnteredMyVehicle — original Event/Events.h:1034
// (DWARF, byte_size 0x30), bodies in Event/Events.cpp plus
// inline virtuals at 0x44D670..0x44D788. All 12 ledger
// CEventPedEnteredMyVehicle symbols are reimplemented in
// EventPedEnteredMyVehicle.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Vtable _ZTV25CEventPedEnteredMyVehicle @ 0x82D5F8 (address
// point +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2,
// 1 ~D0, 2 GetEventType (17), 3 GetEventPriority (39),
// 4 GetLifeTime (0), 5 Clone (inherited
// CEventEditableResponse::Clone), 6 AffectsPed,
// 7 AffectsPedGroup (inherited CEvent), 8/9 IsCriminalEvent /
// ReportCriminalEvent (inherited CEvent, so this event is NOT
// criminal), 10 HasEditableResponse (inherited),
// 11 GetSourceEntity, 12 TakesPriorityOver (inherited),
// 13 GetLocalSoundLevel (60), 14 DoInformVehicleOccupants,
// 15 IsValid, 16 CanBeInterruptedBySameEvent (all inherited
// CEvent), 17 CloneEditable.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled externals for the ctor /
// dtor in Task/TaskCarUtils.cpp, and the weak inert stubs in
// tests/collision_stubs.cpp and tests/test_car_enter_exit.cpp
// must be dropped in favour of this header.
//
// DWARF also declares inline getters GetVehicle /
// GetPedThatEnteredVehicle / GetTargetDoor (Events.h:1051-1053)
// with no ledger symbols; not declared here, members are
// public (originally protected, DWARF Events.h:1061-1063).

class CVehicle;

class CEventPedEnteredMyVehicle : public CEventEditableResponse {
public:
    CPed* m_pPedThatEnteredVehicle; // 0x18
    CVehicle* m_pVehicle;           // 0x20
    int32 m_iTargetDoor;            // 0x28
    // 0x2C..0x2F tail padding

    // 0x44726C. Param names pPedThatEnteredVehicle/pVehicle/
    // iTargetDoor TERAMATI (DWARF). Quirk TERAMATI: both
    // references are registered unconditionally, ped first
    // then vehicle, with no null check (unlike the dtor), so a
    // null ped/vehicle is passed as `this` to
    // CEntity::RegisterReference; the const params are stored
    // as mutable pointers. The vehicle member is re-read after
    // the first call.
    CEventPedEnteredMyVehicle(const CPed* pPedThatEnteredVehicle,
                              const CVehicle* pVehicle,
                              const int iTargetDoor);
    // D1/D2 0x4472CC, D0 0x447320. Null-checked cleanup, ped
    // first then vehicle (vehicle re-read after ped cleanup).
    ~CEventPedEnteredMyVehicle() override;

    int32 GetEventType() const override;     // 0x44D670, 17
    int32 GetEventPriority() const override; // 0x44D678, 39
    int32 GetLifeTime() const override;      // 0x44D680, 0
    // 0x44D69C. Through the plain ctor, so the editable fields
    // reset (task 200, facial -1, witnessed true, accumulated
    // time 0) instead of being copied; Clone() (inherited)
    // copies them over afterwards.
    CEvent* CloneEditable() const override;
    // 0x4473B8. True iff the ped argument is alive, has a
    // non-null m_pMyVehicle (ped+0x708), is in a vehicle
    // (ped+0x585 bit 0), that vehicle is m_pVehicle, and
    // m_pPedThatEnteredVehicle is non-null. Quirk TERAMATI:
    // the entered ped is never compared to the argument.
    bool AffectsPed(CPed* ped) const override;
    // 0x44D688. The entered ped, not the vehicle (TERAMATI).
    CEntity* GetSourceEntity() const override;
    float GetLocalSoundLevel() const override; // 0x44D690, 60
};

VALIDATE_SIZE(CEventPedEnteredMyVehicle, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPedEnteredMyVehicle,
                m_pPedThatEnteredVehicle, 0x18);
VALIDATE_OFFSET(CEventPedEnteredMyVehicle, m_pVehicle, 0x20);
VALIDATE_OFFSET(CEventPedEnteredMyVehicle, m_iTargetDoor, 0x28);
#pragma GCC diagnostic pop
