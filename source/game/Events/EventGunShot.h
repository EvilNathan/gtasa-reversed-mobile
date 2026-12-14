#pragma once

#include "Event.h" // canonical CEvent
#include "../Core/Vector.h"

// CEventGunShot — original Event/Events.h:257 (DWARF, byte_size
// 0x40), bodies in Event/Events.cpp plus inline virtuals at
// 0x44C708..0x44C838. All 16 ledger CEventGunShot symbols are
// reimplemented in EventGunShot.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CEventEditableResponse is not reversed yet and has no canonical
// header; it is declared here only as far as the CEventGunShot
// layout/vtable needs it (DWARF Events.h:218, size 0x18, member
// offsets and CloneEditable slot 17 TERAMATI). Integration
// conflict: Events/EventDamage.h carries its own copy of this
// declaration (plus a non-canonical CEvent); dedupe both into one
// header when integrating, do not edit those files from here.
//
// Inline getters declared in the original header (GetFiringEntity
// Events.h:281, GetPos :282, ...) emit no symbols and are not
// declared here; nothing in this TU needs them.

class CEventEditableResponse : public CEvent {
public:
    bool m_bWitnessedFirstHand; // 0x0D
    int16 m_iTaskType;          // 0x0E (200 = no response)
    int16 m_iFacialTaskType;    // 0x10

    CEventEditableResponse(); // 0x442208, external (not reversed)
    ~CEventEditableResponse() override; // D1/D2 0x44C380, external

    CEvent* Clone() const override;            // slot 5, external
    bool HasEditableResponse() const override; // slot 10, external
    virtual CEvent* CloneEditable() const;     // slot 17, external
};

VALIDATE_SIZE(CEventEditableResponse, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventEditableResponse, m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventEditableResponse, m_iTaskType, 0xE);
VALIDATE_OFFSET(CEventEditableResponse, m_iFacialTaskType, 0x10);
#pragma GCC diagnostic pop

class CEventGunShot : public CEventEditableResponse {
public:
    // 0x85F944, initial value -1.0f TERAMATI from .data. While
    // <= 0, AffectsPed falls back to the ped-stats range / 45.0f.
    static float ms_fGunShotSenseRangeForRiot2;

    // Protected in the original (DWARF); public here so
    // VALIDATE_OFFSET can name them. Access does not affect ABI.
    CEntity* m_pFiringEntity; // 0x18
    CVector m_vShotOrigin;    // 0x20
    CVector m_vShotTarget;    // 0x2C
    bool m_bSilent;           // 0x38

public:
    // 0x442854. Param names INFERENSI from the members they set.
    CEventGunShot(CEntity* firingEntity, CVector shotOrigin,
                  CVector shotTarget, bool silent);
    ~CEventGunShot() override; // D1/D2 0x4428A4, D0 0x4428CC

    int32 GetEventType() const override;     // 0x44C708, 15
    int32 GetEventPriority() const override; // 0x44C710, 35
    int32 GetLifeTime() const override;      // 0x44C718, 0
    CEvent* CloneEditable() const override;  // 0x44C74C
    bool AffectsPed(CPed* ped) const override;            // 0x442A38
    bool IsCriminalEvent() const override;                // 0x442C60
    void ReportCriminalEvent(CPed* ped) const override;   // 0x442C9C
    CEntity* GetSourceEntity() const override;            // 0x44C720
    bool TakesPriorityOver(const CEvent& other) const override; // 0x442954
    float GetLocalSoundLevel() const override;            // 0x44C728
    bool CanBeInterruptedBySameEvent() const override;    // 0x44C744
};

VALIDATE_SIZE(CEventGunShot, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventGunShot, m_pFiringEntity, 0x18);
VALIDATE_OFFSET(CEventGunShot, m_vShotOrigin, 0x20);
VALIDATE_OFFSET(CEventGunShot, m_vShotTarget, 0x2C);
VALIDATE_OFFSET(CEventGunShot, m_bSilent, 0x38);
#pragma GCC diagnostic pop
