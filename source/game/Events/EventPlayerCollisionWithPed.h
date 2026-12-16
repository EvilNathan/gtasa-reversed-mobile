#pragma once

#include "EventPedCollisionWithPed.h" // canonical base

// CEventPlayerCollisionWithPed — original Event/Events.h:462
// (DWARF, byte_size 0x40, public inheritance from
// CEventPedCollisionWithPed at offset 0, no own members).
// All 3 ledger CEventPlayerCollisionWithPed symbols are
// reimplemented in EventPlayerCollisionWithPed.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The ctor (Events.h:465, DWARF params nPieceType /
// fImpulseMagnitude / pOtherPed / vNormal / vPos /
// iPedMoveState / iOtherPedMoveState, all const-qualified in
// DWARF; top-level const does not affect mangling) has no
// ledger symbol: in the original it is inline-only
// (DW_INL_inlined, linkage
// _ZN28CEventPlayerCollisionWithPedC2EtfPK4CPedRK7CVectorS5_ii,
// seen inlined in Clone at Events.h:470 and in
// Peds/PedIntelligence.cpp:3454/3512); it is defined
// out-of-line here so Clone and callers can use it. It only
// forwards every argument to the base ctor (TERAMATI from
// Clone: the base ctor is called with this class's fields
// and the vptr is then overwritten with this class's).
//
// Vtable _ZTV28CEventPlayerCollisionWithPed @ 0x832F88
// (address point +0x10), 17 slots TERAMATI from relocations:
// 0 base ~D1/D2 (0x443118), 1 ~D0 (0x5BF9C4),
// 2 GetEventType (own, 4), 3 base GetEventPriority (60),
// 4 base GetLifeTime (0), 5 Clone (own), 6 base AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent,
// 10 CEvent::HasEditableResponse, 11 CEvent::GetSourceEntity,
// 12 base TakesPriorityOver, 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent. No new slots.
// The event-type name for 4 is BELUM TERBUKTI (no enum name
// read from DWARF here).

class CEventPlayerCollisionWithPed
    : public CEventPedCollisionWithPed {
public:
    // Inline in the original (Events.h:465, no ledger
    // symbol); forwards all arguments to the base, which
    // registers the other-ped reference and truncates both
    // move states to int16.
    CEventPlayerCollisionWithPed(uint16 pieceType,
                                float impulseMagnitude,
                                const CPed* otherPed,
                                const CVector& normal,
                                const CVector& pos,
                                int32 pedMoveState,
                                int32 otherPedMoveState);
    ~CEventPlayerCollisionWithPed() override;
    // D1/D2 shared base body 0x443118, D0 0x5BF9C4.

    int32 GetEventType() const override; // 0x5BF9E8, 4
    // 0x5BF9F0. Allocates 0x40 via CEvent::operator new and
    // re-constructs through the (inlined) ctor from the
    // stored fields, so the CEvent base fields reset
    // (accumulated time / persistent are NOT copied, quirk
    // TERAMATI) and the other-ped reference is re-registered
    // by the base ctor; a full event pool makes the original
    // construct on nullptr (operator new is noexcept and
    // unchecked, same pattern as the base Clone).
    CEvent* Clone() const override;
};

VALIDATE_SIZE(CEventPlayerCollisionWithPed, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPlayerCollisionWithPed, m_iPieceType, 0xE);
VALIDATE_OFFSET(CEventPlayerCollisionWithPed,
                m_fImpulseMagnitude, 0x10);
VALIDATE_OFFSET(CEventPlayerCollisionWithPed, m_pOtherPed, 0x18);
VALIDATE_OFFSET(CEventPlayerCollisionWithPed, m_vNormal, 0x20);
VALIDATE_OFFSET(CEventPlayerCollisionWithPed, m_vPos, 0x2C);
VALIDATE_OFFSET(CEventPlayerCollisionWithPed, m_iPedMoveState,
                0x38);
VALIDATE_OFFSET(CEventPlayerCollisionWithPed,
                m_iOtherPedMoveState, 0x3A);
#pragma GCC diagnostic pop
