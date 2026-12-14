#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventDraggedOutCar — original Event/Events.h:568 (DWARF,
// byte_size 0x30), bodies in Event/Events.cpp plus inline
// virtuals at 0x44CC98..0x44CDBC. All 13 ledger
// CEventDraggedOutCar symbols are reimplemented in
// EventDraggedOutCar.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV19CEventDraggedOutCar @ 0x82CFD0 (address point
// +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType (7), 3 GetEventPriority (40), 4 GetLifeTime
// (0), 5 Clone (inherited CEventEditableResponse::Clone),
// 6 AffectsPed, 7 AffectsPedGroup, 8/9 IsCriminalEvent /
// ReportCriminalEvent (inherited CEvent, so this event is NOT
// criminal), 10 HasEditableResponse (inherited), 11
// GetSourceEntity, 12 TakesPriorityOver (inherited),
// 13 GetLocalSoundLevel (100), 14 DoInformVehicleOccupants,
// 15 IsValid, 16 CanBeInterruptedBySameEvent (all inherited
// CEvent), 17 CloneEditable.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled externals for the ctor /
// dtor in Events/EventHandler.cpp, Task/TaskCarUtils.cpp and
// Task/TaskComplexEnterCar.cpp, and the weak inert stubs in
// tests/collision_stubs.cpp, tests/test_event_handler.cpp,
// tests/test_car_enter_exit.cpp and
// tests/test_task_complex_enter_car.cpp must be dropped in
// favour of this header.
//
// DWARF also declares inline getters GetVehicle /
// GetDraggingPed / GetWasDriver (Events.h:594-596) with no
// ledger symbols; not declared here, members are public.

class CVehicle;

class CEventDraggedOutCar : public CEventEditableResponse {
public:
    CPed* m_pDraggingPed; // 0x18
    CVehicle* m_pVehicle; // 0x20
    bool m_bWasDriver;    // 0x28
    // 0x29..0x2F tail padding

    // 0x443980. Param names pVehicle/pDraggingPed/bIsDriver
    // TERAMATI (DWARF). References are registered vehicle first,
    // then dragging ped, despite the member order (quirk
    // TERAMATI); the const params are stored as mutable
    // pointers.
    CEventDraggedOutCar(const CVehicle* pVehicle,
                        const CPed* pDraggingPed, const bool bIsDriver);
    ~CEventDraggedOutCar() override; // D1/D2 0x4439FC, D0 0x443A50

    int32 GetEventType() const override;     // 0x44CC98, 7
    int32 GetEventPriority() const override; // 0x44CCA0, 40
    int32 GetLifeTime() const override;      // 0x44CCA8, 0
    // 0x44CCC4. Through the plain ctor, so the editable fields
    // reset (task 200, facial -1, witnessed true, accumulated
    // time 0) instead of being copied; Clone() (inherited)
    // copies them over afterwards.
    CEvent* CloneEditable() const override;
    // 0x443AE8. Quirk TERAMATI: the ped argument is only asked
    // IsAlive; the result is whether m_pDraggingPed is non-null,
    // the argument is never compared to anything.
    bool AffectsPed(CPed* ped) const override;
    // 0x443B24. Quirk TERAMATI: `this` is not consulted at all;
    // true iff the group's membership leader (group+0x10) is
    // FindPlayerPed(-1). A null group is dereferenced unchecked
    // inside GetLeader (INFERENSI: +0x10 is passed as this).
    bool AffectsPedGroup(CPedGroup* group) const override;
    // 0x44CCB0. The dragging ped, not the vehicle (TERAMATI).
    CEntity* GetSourceEntity() const override;
    float GetLocalSoundLevel() const override; // 0x44CCB8, 100
};

VALIDATE_SIZE(CEventDraggedOutCar, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventDraggedOutCar, m_pDraggingPed, 0x18);
VALIDATE_OFFSET(CEventDraggedOutCar, m_pVehicle, 0x20);
VALIDATE_OFFSET(CEventDraggedOutCar, m_bWasDriver, 0x28);
#pragma GCC diagnostic pop
