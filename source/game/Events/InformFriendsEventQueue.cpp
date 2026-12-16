// CInformFriendsEventQueue bodies — see
// InformFriendsEventQueue.h. Addresses are the locked arm64
// build (SHA-256 12527bfd...c6af11); status reversed, not
// verified. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Init/Flush/Add/Process inline CInformFriendsEvent::Flush/
// Set/Process in the target, so those element bodies are
// reproduced inline here: Flush cleans up the ped reference,
// deletes the event (vtable D0 slot) and stamps
// m_informTime = -1; Set registers the ped reference only when
// ped is non-null and stamps m_informTime =
// CTimer::m_snTimeInMilliseconds + delay.
//
// CPed fields reached by DWARF offset so this TU stays free of
// that layout: +0x538 m_pPedIntelligence, whose CEventGroup
// sits at +0xC8 (cf. Peds/Ped.h, Peds/PedIntelligence.h).

#include "InformFriendsEventQueue.h"

#include <cstddef>
#include <cstdlib> // rand

// Externals, asm-labelled with the original mangled names.
// CEntity/CEventGroup/CTimer are already reversed elsewhere;
// the asm labels keep this TU free of their layouts.
void Entity_RegisterReference(void* entity, void* slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void Entity_CleanUpOldReference(void* entity, void* slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// Original signature Add(CEvent&, bool); the event pointer is
// passed unchecked (possibly null, quirk TERAMATI), so it is
// declared as a pointer here to keep that path defined.
void* EventGroup_Add(void* group, CEvent* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern uint32 Timer_m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

namespace {

// CInformFriendsEvent::Flush inlined (0x441668).
inline void FlushEntry(CInformFriendsEvent& entry) {
    if (entry.m_pPedToInform) {
        Entity_CleanUpOldReference(entry.m_pPedToInform,
                                   &entry.m_pPedToInform);
        entry.m_pPedToInform = nullptr;
    }
    if (entry.m_pEvent) {
        delete entry.m_pEvent;
        entry.m_pEvent = nullptr;
    }
    entry.m_informTime = -1;
}

} // namespace

CInformFriendsEvent
    CInformFriendsEventQueue::ms_informFriendsEvents[MAX_QUEUE_SIZE];

CInformFriendsEventQueue::CInformFriendsEventQueue() = default;
CInformFriendsEventQueue::~CInformFriendsEventQueue() = default;

// 0x4417C0. Identical to Flush() below, as in the target.
void CInformFriendsEventQueue::Init() {
    for (auto& entry : ms_informFriendsEvents)
        FlushEntry(entry);
}

// 0x441834.
void CInformFriendsEventQueue::Flush() {
    for (auto& entry : ms_informFriendsEvents)
        FlushEntry(entry);
}

// 0x4418A8.
bool CInformFriendsEventQueue::Add(CPed* ped, CEvent* event) {
    int32 freeSlot = -1;
    for (int32 i = 0; i < MAX_QUEUE_SIZE; ++i) {
        auto& entry = ms_informFriendsEvents[i];
        if (entry.m_pPedToInform == ped) {
            // No null check on entry.m_pEvent (quirk
            // TERAMATI); the new event's type is read first.
            if (event->GetEventType() ==
                entry.m_pEvent->GetEventType())
                return false;
        } else if (freeSlot == -1 && !entry.m_pEvent) {
            freeSlot = i;
        }
    }
    if (freeSlot == -1)
        return false;

    // rand() is consumed only on this success path.
    // (rand() & 0xFFFF) * (1/65536) * 500 truncated, + 300:
    // delay 300..799, MAX_INFORM_TIME never reached (quirk
    // TERAMATI; .rodata floats 0x71354C / 0x73E7AC).
    const int32 delay =
        MIN_INFORM_TIME +
        static_cast<int32>(static_cast<float>(std::rand() & 0xFFFF) *
                           (1.0f / 65536.0f) * 500.0f);

    // CInformFriendsEvent::Set inlined. A stale ped reference
    // in a free slot is overwritten without
    // CleanUpOldReference (quirk TERAMATI).
    auto& entry = ms_informFriendsEvents[freeSlot];
    entry.m_pPedToInform = ped;
    if (ped)
        Entity_RegisterReference(ped, &entry.m_pPedToInform);
    entry.m_pEvent = event;
    entry.m_informTime = static_cast<int32>(
        Timer_m_snTimeInMilliseconds + static_cast<uint32>(delay));
    return true;
}

// 0x4419DC.
void CInformFriendsEventQueue::Process() {
    for (auto& entry : ms_informFriendsEvents) {
        if (!entry.m_pPedToInform) {
            // Orphan event is deleted whatever m_informTime
            // says (quirk TERAMATI).
            FlushEntry(entry);
            continue;
        }
        // Unsigned compare: only strictly past times fire, so
        // m_informTime == now waits and -1 effectively never
        // fires (quirk TERAMATI). Timer re-read per entry.
        if (static_cast<uint32>(entry.m_informTime) >=
            Timer_m_snTimeInMilliseconds)
            continue;
        void* intelligence = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(entry.m_pPedToInform) + 0x538);
        // No null check on entry.m_pEvent (quirk TERAMATI);
        // Add's return value is ignored.
        EventGroup_Add(static_cast<char*>(intelligence) + 0xC8,
                       entry.m_pEvent, false);
        FlushEntry(entry);
    }
}
