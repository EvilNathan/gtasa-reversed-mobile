#include "EventAcquaintancePedLike.h"

// CEventAcquaintancePedLike reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5BF2F0 (GetEventPriority) and 0x5BF390..0x5BF400 (~D0,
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

CEventAcquaintancePedLike::~CEventAcquaintancePedLike() = default;

int32 CEventAcquaintancePedLike::GetEventType() const {
    return 38;
}

int32 CEventAcquaintancePedLike::GetEventPriority() const {
    return 22;
}

CEvent* CEventAcquaintancePedLike::CloneEditable() const {
    return new CEventAcquaintancePedLike(m_pAcquaintancePed);
}
