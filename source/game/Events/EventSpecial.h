#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventSpecial — original Event/Events.h:2907 (DWARF,
// byte_size 0x18, public inheritance from
// CEventEditableResponse at offset 0), bodies in
// Event/Events.cpp (ctor definition Events.cpp:6846 per DWARF)
// plus inline virtuals at 0x44E7FC..0x44E8BC. All 10 ledger
// CEventSpecial symbols are reimplemented in EventSpecial.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// No own members (DWARF class children are only the
// inheritance and the six declared functions, Events.h:
// 2911-2918): size stays the CEventEditableResponse 0x18.
//
// Vtable _ZTV13CEventSpecial @ 0x82E350 (address point +0x10),
// 18 slots TERAMATI from relocations: 0 ~D1/D2 (0x44C380,
// shared empty body), 1 ~D0 (0x44AFD4), 2 GetEventType (42),
// 3 GetEventPriority (52), 4 GetLifeTime (0), 5 Clone
// (inherited CEventEditableResponse::Clone), 6 AffectsPed,
// 7..9 inherited CEvent bodies, 10 HasEditableResponse
// (inherited), 11..16 inherited CEvent bodies,
// 17 CloneEditable. No new slots.
//
// No integration conflicts found: no other TU in source/ or
// tests/ declares or stubs CEventSpecial (checked 2026-12-16).

class CEventSpecial : public CEventEditableResponse {
public:
    // No own members: size stays 0x18.

    // 0x44AFB0. Base ctors inlined: accumulated time 0, not
    // persistent, witnessed first hand, task type 200, facial
    // task type -1 (the packed qword at +0x08 and the 0xFFFF
    // halfword at +0x10, TERAMATI).
    CEventSpecial();
    ~CEventSpecial() override; // D1/D2 0x44C380, D0 0x44AFD4

    int32 GetEventType() const override;     // 0x44E7FC, 42
    int32 GetEventPriority() const override; // 0x44E804, 52
    int32 GetLifeTime() const override;      // 0x44E80C, 0
    // 0x44E81C. Plain new + ctor, so every inherited field
    // resets instead of being copied (quirk TERAMATI); the
    // inherited Clone() copies the editable fields over
    // afterwards. A full event pool makes CEvent::operator new
    // return nullptr and the inlined ctor then writes through
    // it (same pattern as CEventDeadPed::CloneEditable).
    CEvent* CloneEditable() const override;
    // 0x44E814. Unconditionally true: the ped argument is not
    // even read, so nullptr is affected too (quirk TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventSpecial, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventSpecial, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventSpecial, m_bIsPersistent, 0xC);
VALIDATE_OFFSET(CEventSpecial, m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventSpecial, m_iTaskType, 0xE);
VALIDATE_OFFSET(CEventSpecial, m_iFacialTaskType, 0x10);
#pragma GCC diagnostic pop
