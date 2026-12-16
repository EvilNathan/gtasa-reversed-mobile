// CInformGroupEventQueue bodies — see InformGroupEventQueue.h.
// Addresses are the locked arm64 build (SHA-256
// 12527bfd...c6af11); status reversed, not verified. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Init/Flush/Add inline CInformGroupEvent::Flush/Set in the
// target, so those element bodies are reproduced inline here
// (group pointer not cleared by Flush; Set registers the ped
// reference only when ped is non-null and stamps
// m_informTime = CTimer::m_snTimeInMilliseconds + delay).
// Only Process() calls the element out-of-line.
//
// CPed/CEvent fields reached by DWARF offset so this TU stays
// free of those layouts: CPed +0x540 m_pPlayerData
// (m_PlayerGroup int32 at +0x4C), +0x548 CharCreatedBy,
// +0x585 m_nPedFlags byte 1 (bit 0 = overall bit 8,
// bInVehicle INFERENSI). The event's +0x18 word is read as a
// source-entity pointer for types 36/37 (m_pFiringEntity /
// vehicle-like member, exact name BELUM TERBUKTI) and
// dereferenced at +0x585 with no null check (quirk TERAMATI).
// CPedGroups::ms_groups entries are 0x4A0 bytes with the
// membership at +0x10 (Peds/PedGroups.h).

#include "InformGroupEventQueue.h"

#include <cstddef>

// Externals, asm-labelled with the original mangled names.
void Entity_RegisterReference(void* entity, void* slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void Entity_CleanUpOldReference(void* entity, void* slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool PedGroupMembership_IsMember(const void* membership,
                                 const CPed* ped)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
CPed* FindPlayerPed_Ext(int32 player) asm("_Z13FindPlayerPedi");
extern char PedGroups_ms_groups[]
    asm("_ZN10CPedGroups9ms_groupsE");
extern uint32 Timer_m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// CEventEditableResponse::ComputeResponseTaskType(CPedGroup*),
// reversed in Events/EventEditableResponse.cpp; asm-labelled
// to keep this TU free of that layout (m_iTaskType at +0x0E).
void EditableResponse_ComputeResponseTaskType(void* event,
                                              CPedGroup* group)
    asm("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup");

namespace {

template <typename T>
T& At(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

} // namespace

CInformGroupEvent
    CInformGroupEventQueue::ms_informGroupEvents[MAX_QUEUE_SIZE];

CInformGroupEventQueue::CInformGroupEventQueue() = default;
CInformGroupEventQueue::~CInformGroupEventQueue() = default;

// 0x441D40. Identical to Flush() below, as in the target.
void CInformGroupEventQueue::Init() {
    for (auto& entry : ms_informGroupEvents) {
        if (entry.m_pPedWhoInformed) {
            Entity_CleanUpOldReference(entry.m_pPedWhoInformed,
                                       &entry.m_pPedWhoInformed);
            entry.m_pPedWhoInformed = nullptr;
        }
        if (entry.m_pEvent) {
            delete entry.m_pEvent;
            entry.m_pEvent = nullptr;
        }
        entry.m_informTime = -1;
    }
}

// 0x441DB4.
void CInformGroupEventQueue::Flush() {
    for (auto& entry : ms_informGroupEvents) {
        if (entry.m_pPedWhoInformed) {
            Entity_CleanUpOldReference(entry.m_pPedWhoInformed,
                                       &entry.m_pPedWhoInformed);
            entry.m_pPedWhoInformed = nullptr;
        }
        if (entry.m_pEvent) {
            delete entry.m_pEvent;
            entry.m_pEvent = nullptr;
        }
        entry.m_informTime = -1;
    }
}

// 0x441E28.
bool CInformGroupEventQueue::Add(CPed* ped, CPedGroup* group,
                                 CEvent* event) {
    int32 freeSlot = -1;
    for (int32 i = 0; i < MAX_QUEUE_SIZE; ++i) {
        auto& entry = ms_informGroupEvents[i];
        if (entry.m_pPedWhoInformed == ped) {
            // No null check on entry.m_pEvent (quirk TERAMATI).
            if (event->GetEventType() ==
                entry.m_pEvent->GetEventType())
                return false;
        } else if (freeSlot == -1 && !entry.m_pEvent) {
            freeSlot = i;
        }
    }
    if (freeSlot == -1)
        return false;

    int32 delay = 0;
    // GetEventType is called again for the 37 check when the
    // type is not 36 (quirk TERAMATI).
    if (event->GetEventType() == 36 ||
        event->GetEventType() == 37) {
        // Gun-shot-whizzed-by / knocked-over class events
        // (exact type names BELUM TERBUKTI for 37).
        EditableResponse_ComputeResponseTaskType(event, group);
        CPed* player = FindPlayerPed_Ext(-1);
        const int32 playerGroup =
            At<int32>(At<void*>(player, 0x540), 0x4C);
        const void* membership =
            PedGroups_ms_groups + playerGroup * 0x4A0 + 0x10;
        if (!PedGroupMembership_IsMember(membership, ped) &&
            At<uint8>(ped, 0x548) != 2) { // CharCreatedBy
            void* source = At<void*>(event, 0x18);
            if ((At<uint8>(source, 0x585) & 1) &&
                At<int16>(event, 0xE) != 200)
                delay = 5000;
        }
    }

    // CInformGroupEvent::Set inlined. A stale ped reference in
    // a free slot is overwritten without CleanUpOldReference
    // (quirk TERAMATI).
    auto& entry = ms_informGroupEvents[freeSlot];
    entry.m_pPedWhoInformed = ped;
    if (ped)
        Entity_RegisterReference(ped, &entry.m_pPedWhoInformed);
    entry.m_pPedWhoInformedGroup = group;
    entry.m_pEvent = event;
    entry.m_informTime =
        static_cast<int32>(Timer_m_snTimeInMilliseconds) + delay;
    return true;
}

// 0x4421AC.
void CInformGroupEventQueue::Process() {
    for (auto& entry : ms_informGroupEvents)
        entry.Process();
}
