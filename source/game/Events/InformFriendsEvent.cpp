// CInformFriendsEvent bodies — see InformFriendsEvent.h.
// Addresses are the locked arm64 build (SHA-256
// 12527bfd...c6af11); status reversed, not verified. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CPed fields reached by DWARF offset so this TU stays free of
// that layout: +0x538 m_pPedIntelligence, whose CEventGroup
// sits at +0xC8 (cf. Peds/Ped.h, Peds/PedIntelligence.h, and
// the same access in InformFriendsEventQueue.cpp).

#include "InformFriendsEvent.h"

#include <cstddef>

// Externals, asm-labelled with the original mangled names.
// CEntity/CEventGroup/CTimer are already reversed elsewhere;
// the asm labels keep this TU free of their layouts.
void Entity_RegisterReference(void* entity, void* slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void Entity_CleanUpOldReference(void* entity, void* slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// Original signature Add(CEvent&, bool) — bool mangling 'b';
// the event pointer is passed unchecked (possibly null, quirk
// TERAMATI), so it is declared as a pointer here to keep that
// path defined.
void* EventGroup_Add(void* group, CEvent* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern uint32 Timer_m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// 0x441608 (C1/C2). Null ped/event, m_informTime = -1; the
// 0x14..0x17 tail padding is not written.
CInformFriendsEvent::CInformFriendsEvent()
    : m_pPedToInform(nullptr), m_pEvent(nullptr), m_informTime(-1) {}

// 0x441618 (D1/D2). Byte-for-byte the Flush() logic inlined:
// destroying a queued entry cleans up the ped reference,
// deletes the event and stamps m_informTime = -1.
CInformFriendsEvent::~CInformFriendsEvent() {
    Flush();
}

// 0x441668.
void CInformFriendsEvent::Flush() {
    if (m_pPedToInform) {
        Entity_CleanUpOldReference(m_pPedToInform, &m_pPedToInform);
        m_pPedToInform = nullptr;
    }
    if (m_pEvent) {
        // Virtual deleting destructor (vtable slot 1, +0x8).
        delete m_pEvent;
        m_pEvent = nullptr;
    }
    m_informTime = -1;
}

// 0x4416B8.
void CInformFriendsEvent::Set(CPed* ped, CEvent* event,
                              const int32 delay) {
    // A stale ped reference / queued event is overwritten
    // without CleanUpOldReference / delete (quirk TERAMATI).
    m_pPedToInform = ped;
    if (ped)
        Entity_RegisterReference(ped, &m_pPedToInform);
    m_pEvent = event;
    // 32-bit wrapping add of the unsigned timer and the signed
    // delay, stored back as int32 (TERAMATI add w8, w8, w19).
    m_informTime = static_cast<int32>(
        Timer_m_snTimeInMilliseconds + static_cast<uint32>(delay));
}

// 0x441710.
void CInformFriendsEvent::Process() {
    if (!m_pPedToInform) {
        // Orphan event is deleted whatever m_informTime says
        // (quirk TERAMATI); the ped half of Flush() is a no-op
        // here, exactly as in the target's separate path.
        Flush();
        return;
    }
    // Unsigned compare: only strictly past times fire, so
    // m_informTime == now waits and -1 effectively never fires
    // (quirk TERAMATI, cmp + b.hs).
    if (static_cast<uint32>(m_informTime) >=
        Timer_m_snTimeInMilliseconds)
        return;
    void* intelligence = *reinterpret_cast<void**>(
        reinterpret_cast<char*>(m_pPedToInform) + 0x538);
    // No null check on m_pEvent (quirk TERAMATI); Add's return
    // value is ignored, and the just-added event is then
    // deleted by the Flush() below (quirk TERAMATI). Flush()
    // re-reads both fields, so a ped/event swapped in during
    // Add is the one cleaned up / deleted.
    EventGroup_Add(static_cast<char*>(intelligence) + 0xC8, m_pEvent,
                   false);
    Flush();
}
