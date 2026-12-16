#include "EventPedToFlee.h"

// CEventPedToFlee reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x447A24..0x447B0C
// and 0x44DBD4..0x44DCB0. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Quirks kept:
// - AffectsPed is a bare tail call to CPed::IsAlive(ped)
//   (0x59AFC8): the event's own m_pPedToFlee plays no part,
//   so any alive ped is "affected" and a dead ped never is,
//   whoever the fleeing ped is; ped is not null-checked.
// - GetSourceEntity is NOT overridden (vtable slot 11 is
//   CEvent::GetSourceEntity), so it returns nullptr even
//   though m_pPedToFlee is set.
// - Clone goes through the plain ctor (accumulated time and
//   persistence reset, not copied); the original inlines the
//   event-pool allocation (stride 0x58) and, on a full pool,
//   writes through the nullptr CEvent::operator new returns
//   (same pattern as CEventSeenPanickedPed).
// - D0 inlines the pool-slot release (no operator delete
//   call); the C++ deleting destructor over the inherited
//   CEvent::operator delete reproduces the observable
//   behaviour (INFERENSI).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
bool CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

CEventPedToFlee::CEventPedToFlee(CPed* pPedToFlee)
    : m_pPedToFlee(pPedToFlee) {
    if (m_pPedToFlee)
        ext::CEntity__RegisterReference(m_pPedToFlee,
                                        &m_pPedToFlee);
}

CEventPedToFlee::~CEventPedToFlee() {
    if (m_pPedToFlee)
        ext::CEntity__CleanUpOldReference(m_pPedToFlee,
                                          &m_pPedToFlee);
}

int32 CEventPedToFlee::GetEventType() const { return 26; }

int32 CEventPedToFlee::GetEventPriority() const { return 2; }

int32 CEventPedToFlee::GetLifeTime() const { return 0; }

CEvent* CEventPedToFlee::Clone() const {
    return new CEventPedToFlee(m_pPedToFlee);
}

bool CEventPedToFlee::AffectsPed(CPed* ped) const {
    return ext::CPed__IsAlive(ped);
}
