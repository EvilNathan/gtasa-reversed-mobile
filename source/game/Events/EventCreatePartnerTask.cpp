// CEventCreatePartnerTask reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5B40F0..0x5B4218 (inline virtuals). Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed always returns true; the ped argument and
//    m_pPartner are never looked at, not even for null/alive.
//  - Clone goes through the parameter ctor, resetting
//    m_iAccumulatedTime/m_bIsPersistent; m_isLeader is copied
//    as a raw uint8 (values other than 0/1 survive) and a
//    fresh reference is registered on the partner.
//  - Ctor/dtor register/clean up the m_pPartner reference
//    only when non-null; the reference slot is &m_pPartner
//    itself. D0 then frees the event-pool slot
//    (CEvent::operator delete).
//
// CPed stays opaque; external functions are called through
// asm-labelled externals, like the other reversed classes.

#include "EventCreatePartnerTask.h"

namespace ext {

// CEntity::CleanUpOldReference(CEntity**), 0x4F3E0C.
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");

} // namespace ext

// D1/D2 0x5B40F8, D0 0x5B4138 (then CEvent::operator delete).
CEventCreatePartnerTask::~CEventCreatePartnerTask() {
    if (m_pPartner)
        ext::CEntity__CleanUpOldReference(m_pPartner, &m_pPartner);
}

// 0x5B4180
int32 CEventCreatePartnerTask::GetEventType() const { return 70; }

// 0x5B40F0
int32 CEventCreatePartnerTask::GetEventPriority() const { return 6; }

// 0x5B4188
int32 CEventCreatePartnerTask::GetLifeTime() const { return 0; }

// 0x5B4190
CEvent* CEventCreatePartnerTask::Clone() const {
    return new CEventCreatePartnerTask(m_type, m_pPartner,
                                       m_isLeader, m_meetDist);
}

// 0x5B4210
bool CEventCreatePartnerTask::AffectsPed(CPed* /*ped*/) const {
    return true;
}
