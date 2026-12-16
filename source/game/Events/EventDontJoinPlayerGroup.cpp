#include "EventDontJoinPlayerGroup.h"

// CEventDontJoinPlayerGroup reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5C99A4, 0x5C99B4..0x5C99F4, 0x5C9AEC..0x5C9BA4 and the
// inlined ctor at 0x5C9B64 (Clone) / 0x5C8258
// (CPlayerPed::MakeThisPedJoinOurGroup). Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Behaviour (TERAMATI):
// - Ctor (inline-only in the original, no ledger symbol)
//   zeroes the CEvent fields via CEvent::CEvent, stores
//   m_pPed at 0x10, then registers a reference on it when
//   non-null (null check present in the Clone inlining).
// - Dtor cleans up the old reference when m_pPed is
//   non-null, then tail-calls CEvent::~CEvent; D0 then frees
//   the event-pool slot (CEvent::operator delete).
// - AffectsPed always returns true without examining ped
//   (nullptr included) or m_pPed (quirk).
// - Clone goes through the plain ctor (accumulated time and
//   persistence reset, fresh reference registered); a full
//   event pool makes CEvent::operator new return nullptr and
//   the inlined ctor then writes through it (same pattern as
//   CEventChatPartner::Clone).

namespace ext {

// Asm-labelled externals, original mangled names. Both
// already reversed elsewhere (ledger); CPed stays opaque in
// this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C

} // namespace ext

CEventDontJoinPlayerGroup::CEventDontJoinPlayerGroup(CPed* pPed)
    : m_pPed(pPed) {
    if (m_pPed)
        ext::CEntity__RegisterReference(m_pPed, &m_pPed);
}

CEventDontJoinPlayerGroup::~CEventDontJoinPlayerGroup() {
    if (m_pPed)
        ext::CEntity__CleanUpOldReference(m_pPed, &m_pPed);
}

int32 CEventDontJoinPlayerGroup::GetEventType() const {
    return 94;
}

int32 CEventDontJoinPlayerGroup::GetEventPriority() const {
    return 43;
}

int32 CEventDontJoinPlayerGroup::GetLifeTime() const {
    return 0;
}

CEvent* CEventDontJoinPlayerGroup::Clone() const {
    return new CEventDontJoinPlayerGroup(m_pPed);
}

bool CEventDontJoinPlayerGroup::AffectsPed(CPed* ped) const {
    (void)ped; // never examined (quirk TERAMATI)
    return true;
}
