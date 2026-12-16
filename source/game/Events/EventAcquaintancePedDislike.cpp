#include "EventAcquaintancePedDislike.h"

// CEventAcquaintancePedDislike reversed from the locked
// arm64 libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5BF2F8 (GetEventPriority), 0x5BF400..0x5BF470 (~D0,
// GetEventType, CloneEditable) and the inline ctor sites.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// ~D0 calls CEventAcquaintancePed::~D2 (reference cleanup)
// then tail-calls CEvent::operator delete; the defaulted
// destructor below reproduces that. CloneEditable allocates
// 0x20 via CEvent::operator new (pool, size ignored there),
// runs the base ctor on m_pAcquaintancePed (+0x18) and stores
// this class's vptr; a full pool returning nullptr is
// dereferenced unchecked by the base ctor call (quirk
// TERAMATI, same as the sibling events).

CEventAcquaintancePedDislike::~CEventAcquaintancePedDislike() =
    default;

int32 CEventAcquaintancePedDislike::GetEventType() const {
    return 37;
}

int32 CEventAcquaintancePedDislike::GetEventPriority() const {
    return 24;
}

CEvent* CEventAcquaintancePedDislike::CloneEditable() const {
    return new CEventAcquaintancePedDislike(m_pAcquaintancePed);
}
