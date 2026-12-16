#include "EventPedCollisionWithPlayer.h"

// CEventPedCollisionWithPlayer reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5BFA4C..0x5BFAD4. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// ~D0 calls CEventPedCollisionWithPed::~D2 (reference cleanup
// on a non-null m_pOtherPed) then tail-calls
// CEvent::operator delete; the defaulted destructor below
// reproduces that. Clone allocates 0x40 via
// CEvent::operator new (pool, size ignored there), runs the
// base ctor on the fields at +0x0E (piece type), +0x10
// (impulse), +0x18 (other ped), +0x20 (normal), +0x2C (pos)
// and +0x38/+0x3A (move states, sign-extended from int16)
// and stores this class's vptr; a full pool returning nullptr
// is dereferenced unchecked by the base ctor call (quirk
// TERAMATI, same as the sibling events). Because Clone goes
// through the parameter ctor, the CEvent base fields
// (accumulated time / persistent) reset instead of being
// copied (quirk TERAMATI).

CEventPedCollisionWithPlayer::~CEventPedCollisionWithPlayer() =
    default;

int32 CEventPedCollisionWithPlayer::GetEventType() const {
    return 3;
}

CEvent* CEventPedCollisionWithPlayer::Clone() const {
    return new CEventPedCollisionWithPlayer(
        m_iPieceType, m_fImpulseMagnitude, m_pOtherPed, m_vNormal,
        m_vPos, m_iPedMoveState, m_iOtherPedMoveState);
}
