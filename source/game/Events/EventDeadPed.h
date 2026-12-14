#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventDeadPed — original Event/Events.h:790 (DWARF, byte_size
// 0x28), bodies in Event/Events.cpp plus inline virtuals at
// 0x44CEB0..0x44CFBC. All 12 ledger CEventDeadPed symbols are
// reimplemented in EventDeadPed.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV13CEventDeadPed @ 0x82D1A8 (address point +0x10),
// 18 slots (DWARF vtable_elem_location TERAMATI): 0 ~D1/D2,
// 1 ~D0, 2 GetEventType (11), 3 GetEventPriority (15),
// 4 GetLifeTime (0), 5 Clone (inherited
// CEventEditableResponse::Clone), 6 AffectsPed, 7..10 inherited,
// 11 GetSourceEntity, 12 inherited, 13 GetLocalSoundLevel (60),
// 14..16 inherited, 17 CloneEditable.
//
// Member names/offsets and the two statics are DWARF TERAMATI
// (Events.h:812-823). The statics are const float in .rodata
// (ms_fNoticeDeadPedRange 20.0 @ 0x7449CC,
// ms_fNoticeStealthDeadPedRange 8.0 @ 0x7449D0); AffectsPed
// compares squared distance against their folded squares
// 400.0 / 64.0 literals, never loading the statics (TERAMATI).
//
// No integration conflicts found: no other TU in source/ or
// tests/ declares or stubs CEventDeadPed (checked 2026-12-15).

class CEventDeadPed : public CEventEditableResponse {
public:
    static const float ms_fNoticeDeadPedRange;        // 20.0
    static const float ms_fNoticeStealthDeadPedRange; // 8.0

    CPed* m_pDeadPed;   // 0x18
    bool m_bHasDrowned; // 0x20
    int32 m_iTimeOfDeath; // 0x24

    // 0x4463E0. Param names pDeadPed/bHasDrowned/iTimeOfDeath
    // TERAMATI (DWARF). Registers a reference on pDeadPed when
    // non-null.
    CEventDeadPed(CPed* pDeadPed, const bool bHasDrowned,
                  const int32 iTimeOfDeath);
    ~CEventDeadPed() override; // D1/D2 0x446428, D0 0x446450

    int32 GetEventType() const override;     // 0x44CEB0, 11
    int32 GetEventPriority() const override; // 0x44CEB8, 15
    int32 GetLifeTime() const override;      // 0x44CEC0, 0
    // 0x44CEDC. Through the plain ctor, so the editable fields
    // reset (task 200, facial -1, witnessed true, accumulated
    // time 0) instead of being copied; Clone() (inherited)
    // copies them over afterwards.
    CEvent* CloneEditable() const override;
    // 0x4464D8. See EventDeadPed.cpp for the exact gate order.
    // Quirks TERAMATI: m_bHasDrowned/m_iTimeOfDeath are never
    // consulted (the dead ped's own in-water flag gates instead),
    // and a stealth-killed dead ped additionally needs the ped
    // facing it (dot >= 0) within the smaller range.
    bool AffectsPed(CPed* ped) const override;
    CEntity* GetSourceEntity() const override; // 0x44CEC8, m_pDeadPed
    float GetLocalSoundLevel() const override; // 0x44CED0, 60

    // Inline getters declared in the original header
    // (Events.h:804-806, DWARF); no ledger symbols.
    CPed* GetDeadPed() const { return m_pDeadPed; }
    bool HasDrowned() const { return m_bHasDrowned; }
    int32 GetTimeOfDeath() const { return m_iTimeOfDeath; }
};

VALIDATE_SIZE(CEventDeadPed, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventDeadPed, m_pDeadPed, 0x18);
VALIDATE_OFFSET(CEventDeadPed, m_bHasDrowned, 0x20);
VALIDATE_OFFSET(CEventDeadPed, m_iTimeOfDeath, 0x24);
#pragma GCC diagnostic pop
