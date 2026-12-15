#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventSeenPanickedPed — original Event/Events.h:3187 (DWARF,
// byte_size 0x20), bodies in Event/Events.cpp plus inline
// virtuals at 0x44ED8C..0x44EE7C. All 11 ledger
// CEventSeenPanickedPed symbols are reimplemented in
// EventSeenPanickedPed.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV21CEventSeenPanickedPed @ 0x82E708 (address point
// +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType (65), 3 GetEventPriority (13), 4 GetLifeTime
// (0), 5 CEventEditableResponse::Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent,
// 10 CEventEditableResponse::HasEditableResponse,
// 11 GetSourceEntity, 12 CEvent::TakesPriorityOver,
// 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent, 17 CloneEditable.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): Task/TaskComplexSmartFleeEntity.cpp
// carries asm-label externals for the ctor/dtor,
// tests/test_task_complex_smart_flee_entity.cpp stubs them,
// and tests/collision_stubs.cpp has weak inert ctor/dtor
// stubs; replace/drop those in favour of this header and the
// real definitions.

class CEventSeenPanickedPed : public CEventEditableResponse {
public:
    CPed* m_pPanickedPed; // 0x18 (DWARF Events.h:3210)

    // 0x44B944. Registers a reference on pPanickedPed when
    // non-null. Param name INFERENSI (DWARF leaves it unnamed).
    CEventSeenPanickedPed(CPed* pPanickedPed);
    ~CEventSeenPanickedPed() override; // D1/D2 0x44B980, D0 0x44B9A8

    int32 GetEventType() const override;     // 0x44ED8C, 65
    int32 GetEventPriority() const override; // 0x44ED94, 13
    int32 GetLifeTime() const override;      // 0x44ED9C, 0
    // 0x44EDAC. Through the plain ctor, so the editable fields
    // reset (task 200, facial -1, witnessed true, accumulated
    // time 0) instead of being copied; Clone() (inherited)
    // copies them over afterwards.
    CEvent* CloneEditable() const override;
    // 0x44BA30. See EventSeenPanickedPed.cpp for the exact
    // gate order and quirks (player peds never affected, the
    // panicked ped's current event only needs a non-null
    // source entity, strict squared distance < 100).
    bool AffectsPed(CPed* ped) const override;
    CEntity* GetSourceEntity() const override; // 0x44EDA4, m_pPanickedPed
};

VALIDATE_SIZE(CEventSeenPanickedPed, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventSeenPanickedPed, m_pPanickedPed, 0x18);
#pragma GCC diagnostic pop
