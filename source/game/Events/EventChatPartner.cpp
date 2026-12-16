#include "EventChatPartner.h"

#include <cstddef>
#include <cstdint>

// CEventChatPartner reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x4474B8..0x4475E0
// and 0x44D83C..0x44D924. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Behaviour (TERAMATI):
// - Ctor zeroes the CEvent fields (m_iAccumulatedTime,
//   m_bIsPersistent), stores m_bIsLeader (masked to bit 0) in
//   the base tail padding at 0x0D and m_pOtherPed at 0x10,
//   then tail-calls CEntity::RegisterReference when the
//   partner is non-null.
// - Dtor tail-calls CEntity::CleanUpOldReference when the
//   partner is non-null; D0 then frees the event-pool slot
//   (CEvent::operator delete inlined).
// - AffectsPed: ped->IsAlive() tested by bit 0 only; dead
//   ped -> false. Otherwise the result is exactly
//   m_pOtherPed != nullptr. The other ped's aliveness,
//   ped == m_pOtherPed and m_bIsLeader are never consulted
//   (quirks), and ped is passed to IsAlive with no null
//   check.
// - Clone goes through the plain ctor (accumulated time and
//   persistence reset, fresh reference registered); a full
//   event pool makes CEvent::operator new return nullptr and
//   the inlined ctor then writes through it (same pattern as
//   CEventSexyPed/CEventDeadPed).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// Result tested by bit 0 only (tbz w0, #0, TERAMATI).
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

CEventChatPartner::CEventChatPartner(const bool bIsLeader,
                                     CPed* pOtherPed)
    : m_bIsLeader(bIsLeader), m_pOtherPed(pOtherPed) {
    if (m_pOtherPed)
        ext::CEntity__RegisterReference(m_pOtherPed, &m_pOtherPed);
}

CEventChatPartner::~CEventChatPartner() {
    if (m_pOtherPed)
        ext::CEntity__CleanUpOldReference(m_pOtherPed, &m_pOtherPed);
}

int32 CEventChatPartner::GetEventType() const { return 19; }

int32 CEventChatPartner::GetEventPriority() const { return 5; }

int32 CEventChatPartner::GetLifeTime() const { return 0; }

CEvent* CEventChatPartner::Clone() const {
    return new CEventChatPartner(m_bIsLeader, m_pOtherPed);
}

bool CEventChatPartner::AffectsPed(CPed* ped) const {
    const uintptr_t alive =
        reinterpret_cast<uintptr_t>(ext::CPed__IsAlive(ped));
    if ((alive & 1) == 0)
        return false;
    return m_pOtherPed != nullptr;
}
