#pragma once

#include "Event.h" // canonical CEvent
#include "../Core/Vector.h"

// CEventObjectCollision — original Event/Events.h:479 (DWARF,
// byte_size 0x38, inherits CEvent directly), bodies in
// Event/Events.cpp plus inline virtuals at 0x44CA78..0x44CB8C.
// All 12 ledger CEventObjectCollision symbols are reimplemented
// in EventObjectCollision.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV21CEventObjectCollision @ 0x82CEA0 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime, 5 Clone,
// 6 AffectsPed, 7..11 base, 12 TakesPriorityOver, 13..16 base.
// The inline getters declared in the original header (GetObject
// Events.h:492, GetNormal :493, GetMoveState :494) emit no
// ledger symbols and are not declared here; nothing in this TU
// needs them.
//
// Integration note: Events/EventHandler.cpp already calls
// IsHeadOnCollision through an asm-labelled external with the
// same mangled name; no conflict.

class CObject;

class CEventObjectCollision : public CEvent {
public:
    // Static constant, value TERAMATI from .rodata 0x7449A8.
    // Defined in the .cpp.
    static const float ms_fStraightAheadDotProduct; // 0.9397f

    // Protected in the original (DWARF Events.h:510-515); public
    // here so VALIDATE_OFFSET can name them. Access does not
    // affect ABI. m_iPieceType reuses the CEvent tail padding
    // at 0x0E.
    uint16 m_iPieceType;       // 0x0E
    int16 m_iMoveState;        // 0x10
    float m_fImpulseMagnitude; // 0x14
    CObject* m_pObject;        // 0x18
    CVector m_vNormal;         // 0x20
    CVector m_vPos;            // 0x2C

    // 0x443424. Param names INFERENSI from the members they set;
    // moveState is truncated to int16 (strh, quirk TERAMATI).
    CEventObjectCollision(uint16 pieceType, float impulseMagnitude,
                          const CObject* object, const CVector& normal,
                          const CVector& pos, int32 moveState);
    ~CEventObjectCollision() override; // D1/D2 0x443480, D0 0x4434A8

    int32 GetEventType() const override;     // 0x44CA78, 5
    int32 GetEventPriority() const override; // 0x44CA80, 57
    int32 GetLifeTime() const override;      // 0x44CA88, 0
    CEvent* Clone() const override;          // 0x44CA90
    bool AffectsPed(CPed* ped) const override; // 0x443530
    bool TakesPriorityOver(const CEvent& other) const override; // 0x4435EC

    bool IsHeadOnCollision(const CPed& ped) const; // 0x443584
};

VALIDATE_SIZE(CEventObjectCollision, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventObjectCollision, m_iPieceType, 0xE);
VALIDATE_OFFSET(CEventObjectCollision, m_iMoveState, 0x10);
VALIDATE_OFFSET(CEventObjectCollision, m_fImpulseMagnitude, 0x14);
VALIDATE_OFFSET(CEventObjectCollision, m_pObject, 0x18);
VALIDATE_OFFSET(CEventObjectCollision, m_vNormal, 0x20);
VALIDATE_OFFSET(CEventObjectCollision, m_vPos, 0x2C);
#pragma GCC diagnostic pop
