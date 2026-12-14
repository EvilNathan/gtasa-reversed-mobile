#pragma once

#include "Event.h" // canonical CEvent

// CEventGroupEvent — original Event/Events.h:828 (DWARF,
// byte_size 0x20), bodies in Event/Events.cpp at
// 0x446604..0x446820 plus inline virtuals at 0x44CFC0..0x44D0C4.
// All 13 ledger CEventGroupEvent symbols are reimplemented in
// EventGroupEvent.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV16CEventGroupEvent @ 0x82D248 (address point +0x10),
// 17 slots TERAMATI from relocations: 0/1 ~D2/~D0 (0x44663C /
// 0x446694), 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 5 Clone, 6 AffectsPed, 7 AffectsPedGroup, 8..12 inherited
// CEvent (IsCriminalEvent, ReportCriminalEvent,
// HasEditableResponse, GetSourceEntity, TakesPriorityOver),
// 13 GetLocalSoundLevel, 14..16 inherited CEvent
// (DoInformVehicleOccupants, IsValid,
// CanBeInterruptedBySameEvent). No new virtual slots.
//
// DWARF also declares inline-only GetDistressedPed (h:846),
// GetBaseEvent (h:847), GetBaseEventPriority (h:848) and
// GetBaseEventType (h:849); they have no ledger symbols (inlined
// everywhere, INFERENSI) and are not declared here.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): local CEventGroupEvent forward
// declarations / asm-labelled ctor+dtor externals in
// Events/EventHandler.cpp, Peds/PlayerPed.cpp, Peds/PedGroup.cpp,
// Peds/PedGroupIntelligence.{h,cpp}, Peds/GroupEventHandler.h,
// Task/TaskComplex{GangLeader,LeaveCar,EnterCar}.cpp and weak
// inert stubs for the ctor/dtor/BaseEventTakesPriorityOverBaseEvent
// in tests/collision_stubs.cpp must give way to this header and
// the real definitions.

class CEventGroupEvent : public CEvent {
public:
    // Protected in the original (DWARF h:859-860); public here so
    // VALIDATE_OFFSET and host tests can name them. Access does
    // not affect ABI.
    CPed* m_pDistressedPed; // 0x10
    CEvent* m_pEvent;       // 0x18 (owned; deleted by dtor)

    CEventGroupEvent(CPed* ped, CEvent* event); // 0x446604
    ~CEventGroupEvent() override; // D1/D2 0x44663C, D0 0x446694

    int32 GetEventType() const override;     // 0x44CFC0, 47
    int32 GetEventPriority() const override; // 0x44CFC8, 41
    int32 GetLifeTime() const override;      // 0x44CFD0, 0
    CEvent* Clone() const override;          // 0x44CFD8
    bool AffectsPed(CPed* ped) const override; // 0x446730, always false
    bool AffectsPedGroup(CPedGroup* group) const override; // 0x446738
    float GetLocalSoundLevel() const override; // 0x44D0B8, 100.0f

    // 0x446748. Non-virtual. See .cpp for the special-type set.
    bool BaseEventTakesPriorityOverBaseEvent(
        const CEventGroupEvent& other) const;
};

VALIDATE_SIZE(CEventGroupEvent, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventGroupEvent, m_pDistressedPed, 0x10);
VALIDATE_OFFSET(CEventGroupEvent, m_pEvent, 0x18);
#pragma GCC diagnostic pop
