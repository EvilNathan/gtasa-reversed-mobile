#pragma once

#include "Event.h" // canonical CEvent
#include "../Core/Vector.h"

// CEventVehicleCollision — original Event/Events.h:300 (DWARF,
// byte_size 0x40, inherits CEvent directly, NOT
// CEventEditableResponse), bodies in Event/Events.cpp plus inline
// virtuals at 0x44C838..0x44C95C. All 11 ledger
// CEventVehicleCollision symbols are reimplemented in
// EventVehicleCollision.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV22CEventVehicleCollision @ 0x82CD70 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime, 5 Clone,
// 6 AffectsPed, 7..11 base, 12 TakesPriorityOver, 13..16 base.
// The inline getters declared in the original header
// (GetForceReaction Events.h:318, GetDamageImpulseMagnitude :319,
// GetVehicle :320, GetNormal :321, GetPos :322, GetMoveState
// :323, SetDirectionToWalkRoundCar :325,
// GetDirectionToWalkRoundCar :326) emit no ledger symbols and are
// not declared here; nothing in this TU needs them.
//
// Integration notes (do not edit those files from here):
// - Events/EventHandler.cpp already references
//   ms_fDamageThresholdSpeed / ms_fMaxPlayerImpulse through
//   asm-labelled externals with the same mangled names; the
//   definitions below satisfy them, no conflict.
// - tests/collision_stubs.cpp carries a weak stub for
//   ms_fMaxPlayerImpulse (the strong definition here wins);
//   tests/test_event_handler.cpp carries a strong asm stub for
//   it, which would collide if linked with this TU.

class CVehicle;

class CEventVehicleCollision : public CEvent {
public:
    // Static constants, values TERAMATI from .rodata:
    // 0x744994 / 0x744998 / 0x74499C / 0x7449A0. Defined in .cpp.
    static const float ms_fDamageThresholdSpeed;        // 0.05f
    static const float ms_fMaxPlayerImpulse;           // 20.0f
    static const float ms_fHighDamageImpulseThreshold; // 13.0f
    static const float ms_fLowDamageImpulseThreshold;  // 5.0f

    // Protected in the original (DWARF); public here so
    // VALIDATE_OFFSET can name them. Access does not affect ABI.
    // m_iPieceType reuses the CEvent tail padding at 0x0E.
    uint16 m_iPieceType;              // 0x0E
    uint16 m_nForceReaction;          // 0x10
    float m_fImpulseMagnitude;        // 0x14
    CVehicle* m_pVehicle;             // 0x18
    CVector m_vNormal;                // 0x20
    CVector m_vPos;                   // 0x2C
    int8 m_iMoveState;                // 0x38
    int8 m_iDirectionToWalkRoundCar;  // 0x39
    // 0x3A..0x3F tail padding

    // 0x442CA0. Param names INFERENSI from the members they set;
    // moveState (int) is truncated to int8 (strb, quirk TERAMATI)
    // and m_iDirectionToWalkRoundCar starts at 0. Note the
    // forceReaction parameter comes last but lands at 0x10.
    CEventVehicleCollision(uint16 pieceType, float impulseMagnitude,
                           const CVehicle* vehicle,
                           const CVector& normal, const CVector& pos,
                           int32 moveState, uint16 forceReaction);
    ~CEventVehicleCollision() override; // D1/D2 0x442D04, D0 0x442D2C

    int32 GetEventType() const override;     // 0x44C838, 1
    int32 GetEventPriority() const override; // 0x44C840, 58
    int32 GetLifeTime() const override;      // 0x44C848, 0
    CEvent* Clone() const override;          // 0x44C850
    bool AffectsPed(CPed* ped) const override; // 0x442DBC
    bool TakesPriorityOver(const CEvent& other) const override; // 0x442DB4
};

VALIDATE_SIZE(CEventVehicleCollision, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleCollision, m_iPieceType, 0xE);
VALIDATE_OFFSET(CEventVehicleCollision, m_nForceReaction, 0x10);
VALIDATE_OFFSET(CEventVehicleCollision, m_fImpulseMagnitude, 0x14);
VALIDATE_OFFSET(CEventVehicleCollision, m_pVehicle, 0x18);
VALIDATE_OFFSET(CEventVehicleCollision, m_vNormal, 0x20);
VALIDATE_OFFSET(CEventVehicleCollision, m_vPos, 0x2C);
VALIDATE_OFFSET(CEventVehicleCollision, m_iMoveState, 0x38);
VALIDATE_OFFSET(CEventVehicleCollision, m_iDirectionToWalkRoundCar, 0x39);
#pragma GCC diagnostic pop
