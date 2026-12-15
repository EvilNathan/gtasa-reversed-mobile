#pragma once

#include "Event.h" // canonical CEvent
#include "../Core/Vector.h"

// CEventPedCollisionWithPed — original Event/Events.h:403
// (DWARF, byte_size 0x40, inherits CEvent directly, NOT
// CEventEditableResponse), bodies in Event/Events.cpp plus
// inline virtuals at 0x44C95C..0x44CA78. All 11 ledger
// CEventPedCollisionWithPed symbols are reimplemented in
// EventPedCollisionWithPed.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Vtable _ZTV25CEventPedCollisionWithPed @ 0x82CE08 (address
// point +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2,
// 1 ~D0, 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 5 Clone, 6 AffectsPed, 7..11 base, 12 TakesPriorityOver,
// 13..16 base. The inline getters declared in the original
// header (GetNormal Events.h:418, GetPedMoveState :420,
// GetOtherPed :422, GetOtherPedMoveState :423) emit no ledger
// symbols and are not declared here; nothing in this TU needs
// them.
//
// Integration note: Events/EventHandler.cpp already reads
// ms_fPedBrushKnockdown through an asm-labelled external with
// the same mangled name; the definition in the .cpp satisfies
// it, no conflict.

class CPed;

class CEventPedCollisionWithPed : public CEvent {
public:
    // Static constant, value TERAMATI from .rodata 0x7449A4.
    // Defined in the .cpp; not read by this class's own bodies
    // (the event handler reads it, INFERENSI).
    static const float ms_fPedBrushKnockdown; // 1.5f

    // Protected in the original (DWARF Events.h:435-441);
    // public here so VALIDATE_OFFSET can name them. Access
    // does not affect ABI. m_iPieceType reuses the CEvent tail
    // padding at 0x0E (0x0D stays a gap).
    uint16 m_iPieceType;        // 0x0E
    float m_fImpulseMagnitude;  // 0x10
    // 0x14..0x17 padding
    CPed* m_pOtherPed;          // 0x18
    CVector m_vNormal;          // 0x20
    CVector m_vPos;             // 0x2C
    int16 m_iPedMoveState;      // 0x38
    int16 m_iOtherPedMoveState; // 0x3A
    // 0x3C..0x3F tail padding

    // 0x4430B8. Param names INFERENSI from the members they
    // set; both move states are truncated to int16 (strh,
    // quirk TERAMATI). RegisterReference is only called for a
    // non-null other ped.
    CEventPedCollisionWithPed(uint16 pieceType,
                              float impulseMagnitude,
                              const CPed* otherPed,
                              const CVector& normal,
                              const CVector& pos, int32 pedMoveState,
                              int32 otherPedMoveState);
    ~CEventPedCollisionWithPed() override; // D1/D2 0x443118,
                                           // D0 0x443140

    int32 GetEventType() const override;     // 0x44C95C, 2
    int32 GetEventPriority() const override; // 0x44C964, 60
    int32 GetLifeTime() const override;      // 0x44C96C, 0
    // 0x44C974. Goes through the parameter ctor, so the CEvent
    // base fields reset (accumulated time / persistent are NOT
    // copied, quirk TERAMATI); a full event pool makes the
    // original construct on nullptr (operator new is noexcept
    // and unchecked).
    CEvent* Clone() const override;
    bool AffectsPed(CPed* ped) const override; // 0x443228
    bool TakesPriorityOver(const CEvent& other) const override;
    // 0x4431C8
};

VALIDATE_SIZE(CEventPedCollisionWithPed, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_iPieceType, 0xE);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_fImpulseMagnitude, 0x10);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_pOtherPed, 0x18);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_vNormal, 0x20);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_vPos, 0x2C);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_iPedMoveState, 0x38);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_iOtherPedMoveState, 0x3A);
#pragma GCC diagnostic pop
