// EventsFree — see EventsFree.h for scope/status. Bodies follow
// the arm64 disassembly of the locked target build function by
// function; addresses in comments are the original entry
// points. Status: reversed, NOT verified.
#include "EventsFree.h"

// CEntity::CleanUpOldReference(CEntity**) 0x4F3E0C, reached via
// PLT 0x22E120 (TERAMATI jump-slot relocation). The original
// passes the ped value in x0 and the slot address in x1, so it
// is declared with both, as in InformFriendsEvent.cpp; the asm
// label keeps this TU free of the CEntity layout.
void Entity_CleanUpOldReference(void* entity, void* slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");

namespace {

// One entry, exactly as inlined in both destructors (and in
// the element Flush() bodies): cleanup then unconditional null
// store, delete then unconditional null store, stamp -1 last.
// The stores happen even if the cleanup/delete rewrote the
// slot (TERAMATI str xzr after each call).
void DestroyEntry(CPed*& ped, CEvent*& event, int32& informTime) {
    if (ped) {
        Entity_CleanUpOldReference(ped, &ped);
        ped = nullptr;
    }
    if (event) {
        // Virtual deleting destructor (vtable slot 1, +0x8).
        delete event;
        event = nullptr;
    }
    informTime = -1;
}

} // namespace

// 0x233CD4: ms_informFriendsEvents[7..0], stride 0x18.
extern "C" void EventsFreeGlobalArrayDtor()
    asm("__cxx_global_array_dtor.EventsFree");
extern "C" void EventsFreeGlobalArrayDtor() {
    for (int32 i = CInformFriendsEventQueue::MAX_QUEUE_SIZE - 1;
         i >= 0; --i) {
        CInformFriendsEvent& entry =
            CInformFriendsEventQueue::ms_informFriendsEvents[i];
        DestroyEntry(entry.m_pPedToInform, entry.m_pEvent,
                     entry.m_informTime);
    }
}

// 0x233E94: ms_informGroupEvents[7..0], stride 0x20.
// m_pPedWhoInformedGroup (+0x08) is left untouched (quirk).
extern "C" void EventsFreeGlobalArrayDtor2()
    asm("__cxx_global_array_dtor.2.EventsFree");
extern "C" void EventsFreeGlobalArrayDtor2() {
    for (int32 i = CInformGroupEventQueue::MAX_QUEUE_SIZE - 1;
         i >= 0; --i) {
        CInformGroupEvent& entry =
            CInformGroupEventQueue::ms_informGroupEvents[i];
        DestroyEntry(entry.m_pPedWhoInformed, entry.m_pEvent,
                     entry.m_informTime);
    }
}
