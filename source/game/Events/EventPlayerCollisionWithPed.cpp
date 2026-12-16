// CEventPlayerCollisionWithPed reversed from the locked
// arm64 libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5BF9C4..0x5BFA4C. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Behaviour (TERAMATI):
// - No own members; size 0x40 equals the
//   CEventPedCollisionWithPed base. The ctor (inline-only in
//   the original, no ledger symbol) forwards all seven
//   arguments to the base ctor.
// - D1/D2 are the shared base body 0x443118 (vtable slot 0);
//   D0 (0x5BF9C4) calls that body then tail-calls
//   CEvent::operator delete (pool free). The defaulted
//   destructor below reproduces both.
// - GetEventType (0x5BF9E8) returns 4, overriding the base's
//   2; priority (60), life time (0), AffectsPed and
//   TakesPriorityOver stay the base's (vtable slots 3/4/6/12).
// - Clone (0x5BF9F0) allocates 0x40 via CEvent::operator new
//   and re-constructs from the stored fields (piece type
//   zero-extended from 0x0E, impulse at 0x10, other ped at
//   0x18, normal at 0x20, pos at 0x2C, both move states
//   sign-extended from int16 at 0x38/0x3A), so the CEvent
//   base fields reset instead of being copied (quirk); a
//   full pool returns nullptr from operator new and the
//   inlined ctor then writes through it (same pattern as
//   sibling events).

#include "EventPlayerCollisionWithPed.h"

CEventPlayerCollisionWithPed::CEventPlayerCollisionWithPed(
    uint16 pieceType, float impulseMagnitude,
    const CPed* otherPed, const CVector& normal,
    const CVector& pos, int32 pedMoveState,
    int32 otherPedMoveState)
    : CEventPedCollisionWithPed(pieceType, impulseMagnitude,
                                otherPed, normal, pos,
                                pedMoveState, otherPedMoveState) {}

CEventPlayerCollisionWithPed::~CEventPlayerCollisionWithPed() =
    default;

// 0x5BF9E8
int32 CEventPlayerCollisionWithPed::GetEventType() const {
    return 4;
}

// 0x5BF9F0 — re-construction from stored fields, see above.
CEvent* CEventPlayerCollisionWithPed::Clone() const {
    return new CEventPlayerCollisionWithPed(
        m_iPieceType, m_fImpulseMagnitude, m_pOtherPed, m_vNormal,
        m_vPos, m_iPedMoveState, m_iOtherPedMoveState);
}
