#pragma once

// CEventGunShotWhizzedBy derives from CEventGunShot (DWARF
// inheritance, vtable slots 8/9/11/12/13 are the CEventGunShot
// bodies), so reuse EventGunShot.h, which also brings in the
// canonical CEvent from Event.h. The canonical
// EventEditableResponse.h cannot be included alongside it: both
// declare CEventEditableResponse (the EventGunShot.h copy is not
// canonical). Integration conflict, same as EventGunAimedAt.h:
// dedupe into one header when integrating, do not edit those
// files from here.
#include "EventGunShot.h"

// CEventGunShotWhizzedBy — original Event/Events.h:3051 (DWARF,
// byte_size 0x40), bodies in Event/Events.cpp plus inline
// virtuals at 0x44EC70..0x44ED8C. All 11 ledger
// CEventGunShotWhizzedBy symbols are reimplemented in
// EventGunShotWhizzedBy.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// No instance members of its own (DWARF): layout is exactly the
// CEventGunShot layout. Vtable _ZTV22CEventGunShotWhizzedBy @
// 0x82E668 (address point +0x10), 18 slots TERAMATI from
// relocations: 0 ~D1/D2 (folded with CEventGunShot's at
// 0x4428A4), 1 ~D0, 2 GetEventType, 3 GetEventPriority,
// 4 GetLifeTime, 5 CEventEditableResponse::Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 CEventGunShot::IsCriminalEvent,
// 9 CEventGunShot::ReportCriminalEvent,
// 10 CEventEditableResponse::HasEditableResponse,
// 11 CEventGunShot::GetSourceEntity,
// 12 CEventGunShot::TakesPriorityOver,
// 13 CEventGunShot::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CanBeInterruptedBySameEvent, 17 CloneEditable.

class CEventGunShotWhizzedBy : public CEventGunShot {
public:
    // 0x85F94C, initial value 2.0f TERAMATI from .data.
    // AffectsPed compares the ped's 2D distance to the shot
    // line against this threshold.
    static float ms_fThresholdDist;

public:
    // 0x44B534. Parameter names TERAMATI from DWARF
    // (Events.cpp:7056); the bool is const in the original.
    CEventGunShotWhizzedBy(CEntity* pFiringEntity,
                           const CVector& vShotOrigin,
                           const CVector& vShotTarget,
                           const bool bIsSilent);
    ~CEventGunShotWhizzedBy() override; // D1/D2 0x4428A4, D0 0x44B5C0

    int32 GetEventType() const override;     // 0x44EC70, 49
    int32 GetEventPriority() const override; // 0x44EC78, 36
    int32 GetLifeTime() const override;      // 0x44EC80, 0
    CEvent* CloneEditable() const override;  // 0x44EC90
    bool AffectsPed(CPed* ped) const override; // 0x44B648
    bool CanBeInterruptedBySameEvent() const override; // 0x44EC88
};

VALIDATE_SIZE(CEventGunShotWhizzedBy, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited CEventGunShot members; no members of its own.
VALIDATE_OFFSET(CEventGunShotWhizzedBy, m_pFiringEntity, 0x18);
VALIDATE_OFFSET(CEventGunShotWhizzedBy, m_vShotOrigin, 0x20);
VALIDATE_OFFSET(CEventGunShotWhizzedBy, m_vShotTarget, 0x2C);
VALIDATE_OFFSET(CEventGunShotWhizzedBy, m_bSilent, 0x38);
#pragma GCC diagnostic pop
