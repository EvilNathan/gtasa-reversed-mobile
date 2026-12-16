#include "EventAcquaintancePedHate.h"

// CEventAcquaintancePedHate reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x3C0428 (GetEventPriority), 0x3C11D0..0x3C1240 (~D0,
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

CEventAcquaintancePedHate::~CEventAcquaintancePedHate() = default;

int32 CEventAcquaintancePedHate::GetEventType() const {
    return 36;
}

int32 CEventAcquaintancePedHate::GetEventPriority() const {
    return 26;
}

CEvent* CEventAcquaintancePedHate::CloneEditable() const {
    return new CEventAcquaintancePedHate(m_pAcquaintancePed);
}
