#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventSexyPed — original Event/Events.h:1146 (DWARF,
// byte_size 0x20), bodies in Event/Events.cpp plus inline
// virtuals at 0x44D924..0x44DA14. All 11 ledger CEventSexyPed
// symbols are reimplemented in EventSexyPed.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Vtable _ZTV13CEventSexyPed @ 0x82D7C8 (address point +0x10),
// 18 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType (20), 3 GetEventPriority (4), 4 GetLifeTime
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
// those files from here): Peds/Population.cpp carries a local
// CEventSexyPed stand-in (derived from its own local CEvent,
// ctor/dtor only) and tests/test_population.cpp +
// tests/collision_stubs.cpp stub the ctor/dtor; replace the
// stand-in with an include of this header and drop the stubs.

class CEventSexyPed : public CEventEditableResponse {
public:
    CPed* m_pSexyPed; // 0x18 (DWARF Events.h:1172)

    // 0x4475E0. Registers a reference on pSexyPed when
    // non-null. Param name INFERENSI (DWARF leaves it unnamed).
    CEventSexyPed(CPed* pSexyPed);
    ~CEventSexyPed() override; // D1/D2 0x44761C, D0 0x447644

    int32 GetEventType() const override;     // 0x44D924, 20
    int32 GetEventPriority() const override; // 0x44D92C, 4
    int32 GetLifeTime() const override;      // 0x44D934, 0
    // 0x44D944. Through the plain ctor, so the editable fields
    // reset (task 200, facial -1, witnessed true, accumulated
    // time 0) instead of being copied; Clone() (inherited)
    // copies them over afterwards.
    CEvent* CloneEditable() const override;
    // 0x4476CC. See EventSexyPed.cpp for the exact gate order
    // and quirks (null m_pSexyPed affects a live ped; both
    // peds need a 1202/1215/1203 task of differing type).
    bool AffectsPed(CPed* ped) const override;
    CEntity* GetSourceEntity() const override; // 0x44D93C, m_pSexyPed

    // Inline getter declared in the original header
    // (Events.h:1164, DWARF); no ledger symbol.
    CPed* GetSexyPed() const { return m_pSexyPed; }
};

VALIDATE_SIZE(CEventSexyPed, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventSexyPed, m_pSexyPed, 0x18);
#pragma GCC diagnostic pop
