#pragma once

#include "Event.h" // canonical CEvent
#include "../Core/Vector.h"

// CEventBuildingCollision — original Event/Events.h:519 (DWARF,
// byte_size 0x38, inherits CEvent directly), bodies in
// Event/Events.cpp plus inline virtuals at 0x44C308, 0x44C558,
// 0x44C560, 0x44CB8C..0x44CC98. All 14 ledger
// CEventBuildingCollision symbols are reimplemented in
// EventBuildingCollision.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV23CEventBuildingCollision @ 0x82CF38 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime, 5 Clone,
// 6 AffectsPed, 7..11 base, 12 TakesPriorityOver, 13..15 base,
// 16 CanBeInterruptedBySameEvent. The inline getters declared in
// the original header (GetDamageImpulseMagnitude Events.h:537,
// GetBuilding :538, GetNormal :539, GetPosition :540,
// GetMoveState :542) emit no ledger symbols and are not declared
// here; nothing in this TU needs them.
//
// Integration note: Events/EventHandler.cpp already calls
// IsHeadOnCollision/CanTreatBuildingAsObject through asm-labelled
// externals with the same mangled names; no conflict.

class CBuilding;

class CEventBuildingCollision : public CEvent {
public:
    // Static constants, values TERAMATI from .rodata:
    // 0x7449AC / 0x7449B0 / 0x7449B4. Defined in the .cpp.
    static const float ms_fMaxTreatBuildingAsObjectSize;   // 6.0f
    static const float ms_fMaxTreatBuildingAsObjectHeight; // 2.0f
    static const float ms_fStraightAheadDotProduct;        // 0.866f

    // Protected in the original (DWARF); public here so
    // VALIDATE_OFFSET can name them. Access does not affect ABI.
    // m_iPieceType reuses the CEvent tail padding at 0x0E.
    uint16 m_iPieceType;       // 0x0E
    int16 m_iMoveState;        // 0x10
    float m_fImpulseMagnitude; // 0x14
    CBuilding* m_pBuilding;    // 0x18
    CVector m_vNormal;         // 0x20
    CVector m_vPos;            // 0x2C

    // 0x4435F4. Param names INFERENSI from the members they set;
    // moveState is truncated to int16 (strh, quirk TERAMATI).
    CEventBuildingCollision(uint16 pieceType, float impulseMagnitude,
                            const CBuilding* building,
                            const CVector& normal, const CVector& pos,
                            int32 moveState);
    ~CEventBuildingCollision() override; // D1/D2 0x44C308, D0 0x443650

    int32 GetEventType() const override;     // 0x44CB8C, 6
    int32 GetEventPriority() const override; // 0x44CB94, 59
    int32 GetLifeTime() const override;      // 0x44C558, 0
    CEvent* Clone() const override;          // 0x44CB9C
    bool AffectsPed(CPed* ped) const override; // 0x443720
    bool TakesPriorityOver(const CEvent& other) const override; // 0x4436D8
    bool CanBeInterruptedBySameEvent() const override; // 0x44C560, true

    // 0x443894. Static (no this in DWARF decl, Events.h:544).
    static bool CanTreatBuildingAsObject(const CBuilding& building);
    bool IsHeadOnCollision(const CPed& ped) const; // 0x443918
};

VALIDATE_SIZE(CEventBuildingCollision, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventBuildingCollision, m_iPieceType, 0xE);
VALIDATE_OFFSET(CEventBuildingCollision, m_iMoveState, 0x10);
VALIDATE_OFFSET(CEventBuildingCollision, m_fImpulseMagnitude, 0x14);
VALIDATE_OFFSET(CEventBuildingCollision, m_pBuilding, 0x18);
VALIDATE_OFFSET(CEventBuildingCollision, m_vNormal, 0x20);
VALIDATE_OFFSET(CEventBuildingCollision, m_vPos, 0x2C);
#pragma GCC diagnostic pop
