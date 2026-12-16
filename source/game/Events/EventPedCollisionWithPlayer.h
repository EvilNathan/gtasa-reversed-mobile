#pragma once

#include "EventPedCollisionWithPed.h" // canonical base

// CEventPedCollisionWithPlayer — original Event/Events.h:445
// (DWARF, byte_size 0x40, inherits CEventPedCollisionWithPed).
// All 3 ledger symbols are reimplemented in
// EventPedCollisionWithPlayer.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// No members of its own: byte_size equals the base size
// (0x40) and Clone allocates 0x40, calls only the base
// constructor and stores the vptr (TERAMATI). Everything else
// is inherited from CEventPedCollisionWithPed.
//
// Vtable _ZTV28CEventPedCollisionWithPlayer @ 0x833020
// (address point +0x10), 17 slots TERAMATI from relocations:
// 0 CEventPedCollisionWithPed::~D2 (0x443118, folded, hence
// no D1/D2 ledger symbols), 1 ~D0 (own, 0x5BFA4C), 2
// GetEventType (own, 0x5BFA70, returns 3), 3
// CEventPedCollisionWithPed::GetEventPriority (60), 4
// CEventPedCollisionWithPed::GetLifeTime (0), 5 Clone (own,
// 0x5BFA78), 6 CEventPedCollisionWithPed::AffectsPed, 7
// CEvent::AffectsPedGroup, 8 CEvent::IsCriminalEvent, 9
// CEvent::ReportCriminalEvent, 10 CEvent::HasEditableResponse,
// 11 CEvent::GetSourceEntity, 12
// CEventPedCollisionWithPed::TakesPriorityOver, 13
// CEvent::GetLocalSoundLevel, 14
// CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid, 16
// CEvent::CanBeInterruptedBySameEvent. The 3 own symbols are
// weak (W) in the target, i.e. defined inline in the original
// header (INFERENSI from the weak binding plus DWARF decl
// lines 448/452/453 in Events.h); they are defined out-of-line
// here, like the sibling events.
//
// The constructor is inline in the original (Events.h:448,
// DWARF DW_INL_inlined at the call sites in
// Peds/PedIntelligence.cpp and inside Clone, hence no C1/C2
// ledger symbols) and is kept inline here; it only forwards
// to the base, which registers a reference on a non-null
// other ped. Its parameter types are TERAMATI from the
// mangled name _ZN28CEventPedCollisionWithPlayerC2EtfPK4CPed
// RK7CVectorS5_ii, identical to the base constructor's.

class CEventPedCollisionWithPlayer
    : public CEventPedCollisionWithPed {
public:
    // Inline, Events.h:448. Param names INFERENSI from the
    // base members they set.
    CEventPedCollisionWithPlayer(uint16 pieceType,
                                 float impulseMagnitude,
                                 const CPed* otherPed,
                                 const CVector& normal,
                                 const CVector& pos,
                                 int32 pedMoveState,
                                 int32 otherPedMoveState)
        : CEventPedCollisionWithPed(pieceType, impulseMagnitude,
                                    otherPed, normal, pos,
                                    pedMoveState,
                                    otherPedMoveState) {}
    // D0 0x5BFA4C; D1/D2 folded with the base's at 0x443118.
    ~CEventPedCollisionWithPlayer() override;

    int32 GetEventType() const override; // 0x5BFA70, 3
    // 0x5BFA78. Goes through the parameter ctor, so the CEvent
    // base fields reset (accumulated time / persistent are NOT
    // copied, quirk TERAMATI); a full event pool makes the
    // original construct on nullptr (operator new is noexcept
    // and unchecked).
    CEvent* Clone() const override;
};

VALIDATE_SIZE(CEventPedCollisionWithPlayer, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPedCollisionWithPlayer, m_iPieceType, 0xE);
VALIDATE_OFFSET(CEventPedCollisionWithPlayer,
                m_fImpulseMagnitude, 0x10);
VALIDATE_OFFSET(CEventPedCollisionWithPlayer, m_pOtherPed, 0x18);
VALIDATE_OFFSET(CEventPedCollisionWithPlayer, m_vNormal, 0x20);
VALIDATE_OFFSET(CEventPedCollisionWithPlayer, m_vPos, 0x2C);
VALIDATE_OFFSET(CEventPedCollisionWithPlayer, m_iPedMoveState,
                0x38);
VALIDATE_OFFSET(CEventPedCollisionWithPlayer,
                m_iOtherPedMoveState, 0x3A);
#pragma GCC diagnostic pop
