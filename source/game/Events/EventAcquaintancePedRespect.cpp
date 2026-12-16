#include "EventAcquaintancePedRespect.h"

// CEventAcquaintancePedRespect reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5BF2E8 (GetEventPriority), 0x5BF320..0x5BF390 (~D0,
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

CEventAcquaintancePedRespect::
    ~CEventAcquaintancePedRespect() = default;

int32 CEventAcquaintancePedRespect::GetEventType() const {
    return 39;
}

int32 CEventAcquaintancePedRespect::GetEventPriority() const {
    return 23;
}

CEvent* CEventAcquaintancePedRespect::CloneEditable() const {
    return new CEventAcquaintancePedRespect(m_pAcquaintancePed);
}
