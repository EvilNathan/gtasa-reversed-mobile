#include "EventPedToChase.h"

// CEventPedToChase reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x447938..0x447A24
// and 0x44DAF4..0x44DBD4. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Quirks kept (all TERAMATI):
// - AffectsPed is a bare tail-call to CPed::IsAlive(ped): it
//   never reads this/m_pPedToChase, so any live ped is
//   affected (the chased ped itself included, and even when
//   m_pPedToChase is null), and ped is not null-checked.
// - GetSourceEntity is not overridden, so the inherited
//   CEvent body returns nullptr despite the stored ped.
// - Clone goes through the plain ctor (accumulated time and
//   persistence reset, a fresh reference registered); a full
//   event pool makes CEvent::operator new return nullptr and
//   the inlined ctor then writes through it (same pattern as
//   CEventSexyPed).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
bool CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

CEventPedToChase::CEventPedToChase(CPed* pPedToChase)
    : m_pPedToChase(pPedToChase) {
    if (m_pPedToChase)
        ext::CEntity__RegisterReference(m_pPedToChase,
                                        &m_pPedToChase);
}

CEventPedToChase::~CEventPedToChase() {
    if (m_pPedToChase)
        ext::CEntity__CleanUpOldReference(m_pPedToChase,
                                          &m_pPedToChase);
}

int32 CEventPedToChase::GetEventType() const { return 25; }

int32 CEventPedToChase::GetEventPriority() const { return 1; }

int32 CEventPedToChase::GetLifeTime() const { return 0; }

CEvent* CEventPedToChase::Clone() const {
    return new CEventPedToChase(m_pPedToChase);
}

bool CEventPedToChase::AffectsPed(CPed* ped) const {
    return ext::CPed__IsAlive(ped);
}
