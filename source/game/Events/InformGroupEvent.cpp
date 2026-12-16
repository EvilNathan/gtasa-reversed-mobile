// CInformGroupEvent bodies — see InformGroupEvent.h.
// Addresses are the locked arm64 build (SHA-256
// 12527bfd...c6af11); status reversed, not verified. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.

#include "InformGroupEvent.h"

#include "EventGroupEvent.h" // stack event built by Process

// Externals, asm-labelled with the original mangled names.
void Entity_RegisterReference(void* entity, void* slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void Entity_CleanUpOldReference(void* entity, void* slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// CPedGroups::GetPedsGroup(const CPed*) 0x5AE408 and
// GetGroupId(CPedGroup*) 0x5B17D8; asm-labelled to keep this
// TU free of the CPedGroup layout (only +0x60, the
// m_intelligence member, is reached, TERAMATI).
void* PedGroups_GetPedsGroup(const CPed* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
int32 PedGroups_GetGroupId(void* group)
    asm("_ZN10CPedGroups10GetGroupIdEP9CPedGroup");
// CPedGroupIntelligence::AddEvent(CEvent&) 0x5ACE10; the bool
// result is ignored by Process (TERAMATI).
bool PedGroupIntelligence_AddEvent(void* intelligence, CEvent* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
extern uint32 Timer_m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// bool[8] in DWARF (PedGroups.h); indexed with no upper-bound
// check in the target (quirk TERAMATI).
extern bool PedGroups_ms_activeGroups[]
    asm("_ZN10CPedGroups15ms_activeGroupsE");

// 0x441AD8 (C1/C2). m_pPedWhoInformedGroup is NOT initialised
// (quirk TERAMATI): it keeps whatever the storage held.
CInformGroupEvent::CInformGroupEvent()
    : m_pPedWhoInformed(nullptr),
      m_pEvent(nullptr),
      m_informTime(-1) {}

// 0x441AEC (D1/D2). Byte-identical to Flush() below, as in
// the target; the group pointer is not cleared.
CInformGroupEvent::~CInformGroupEvent() {
    Flush();
}

// 0x441B3C.
void CInformGroupEvent::Flush() {
    if (m_pPedWhoInformed) {
        Entity_CleanUpOldReference(m_pPedWhoInformed,
                                   &m_pPedWhoInformed);
        m_pPedWhoInformed = nullptr;
    }
    if (m_pEvent) {
        delete m_pEvent; // deleting dtor, vtable slot 1
        m_pEvent = nullptr;
    }
    m_informTime = -1;
    // m_pPedWhoInformedGroup survives (quirk TERAMATI).
}

// 0x441B8C. A previous ped reference / event is overwritten
// without cleanup (quirk TERAMATI, same as the inlined copy
// in CInformGroupEventQueue::Add).
void CInformGroupEvent::Set(CPed* ped, CPedGroup* group,
                            CEvent* event, const int32 delay) {
    m_pPedWhoInformed = ped;
    if (ped)
        Entity_RegisterReference(ped, &m_pPedWhoInformed);
    m_pPedWhoInformedGroup = group;
    m_pEvent = event;
    m_informTime =
        static_cast<int32>(Timer_m_snTimeInMilliseconds) + delay;
}

// 0x441BE8.
void CInformGroupEvent::Process() {
    if (m_pPedWhoInformed) {
        // Unsigned compare (b.hs): not due yet, leave the
        // entry untouched. m_informTime == -1 therefore
        // never fires until the timer wraps past it.
        if (static_cast<uint32>(m_informTime) >=
            Timer_m_snTimeInMilliseconds)
            return;
        // The stored group is ignored; the ped's current
        // group is looked up instead (quirk TERAMATI).
        void* group = PedGroups_GetPedsGroup(m_pPedWhoInformed);
        if (group) {
            const int32 groupId = PedGroups_GetGroupId(group);
            if (groupId >= 0 && PedGroups_ms_activeGroups[groupId]) {
                // Clone() (vtable slot 5) with no null check
                // on m_pEvent (quirk TERAMATI). The stack
                // CEventGroupEvent registers the ped reference
                // in its ctor and deletes the clone in its
                // dtor, exactly as the inlined code at
                // 0x441C64..0x441CCC does.
                CEventGroupEvent groupEvent(m_pPedWhoInformed,
                                            m_pEvent->Clone());
                PedGroupIntelligence_AddEvent(
                    static_cast<char*>(group) + 0x60, &groupEvent);
            }
        }
    }
    // Due (or no ped): always flushed, even when no group
    // event was delivered. With no ped the event is still
    // deleted and m_informTime reset (TERAMATI).
    Flush();
}
