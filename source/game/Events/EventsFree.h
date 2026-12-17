#pragma once

#include "Event.h" // canonical CEvent
#include "InformFriendsEventQueue.h" // CInformFriendsEvent[8] layout
#include "InformGroupEventQueue.h"   // CInformGroupEvent[8] layout

// EventsFree — the 2 game-scope free functions of the original
// Event/Events.cpp not yet reversed (ledger filter exact:
// source_file_dwarf='AndNSight/C:/Projects/GTASANew/Code/Event/'
// 'Events.cpp', scope='game', status != reversed), reimplemented
// in EventsFree.cpp from the arm64 disassembly of the locked
// target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). The third ledger row for that file,
// _GLOBAL__sub_I_Events.cpp (0x234054), is scope='library' and
// is NOT part of this batch. Status: reversed, NOT verified on
// device. Claims are TERAMATI (disassembly/relocations/symbols
// of the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Both bodies are compiler-generated array destructors for the
// two file-scope queue arrays defined in Events.cpp. Which array
// each belongs to is TERAMATI from the GOT relocations in
// _GLOBAL__sub_I_Events.cpp (which registers exactly these two
// destructors via __cxa_atexit, in this order) and from the
// element stride/field offsets in the bodies. The arrays
// themselves are NOT redefined here: they are declared by the
// canonical queue headers above and defined in
// InformFriendsEventQueue.cpp / InformGroupEventQueue.cpp.
// Element layouts and VALIDATE_SIZE/VALIDATE_OFFSET live in
// those headers (DWARF Events.h:114/168); the array sizes below
// are the TERAMATI symbol sizes.
//
// Shared per-element logic (the element Flush()/destructor logic
// inlined, TERAMATI — no call to either): entries are destroyed
// in reverse order 7..0; per entry, if the ped pointer is set,
// CEntity::CleanUpOldReference(ped, &pedSlot) is called and the
// slot is then stored null unconditionally; if the event
// pointer is set it is deleted through vtable slot 1 (the
// deleting destructor, +0x8) and the slot is then stored null
// unconditionally; m_informTime is stamped -1 last.

static_assert(sizeof(CInformFriendsEventQueue::ms_informFriendsEvents) ==
                  0xC0,
              "ms_informFriendsEvents symbol size");
static_assert(sizeof(CInformGroupEventQueue::ms_informGroupEvents) ==
                  0x100,
              "ms_informGroupEvents symbol size");

// 0x233CD4, size 448 (__cxx_global_array_dtor, local symbol).
// Destroys CInformFriendsEventQueue::ms_informFriendsEvents
// (0xA064A0, 8 x 0x18) in reverse order: ped at +0x00 cleaned
// up, event at +0x08 deleted, m_informTime at +0x10 = -1.
// Declared under an invented C++ name bound to the original
// symbol so the body exists with the exact name.
extern "C" void EventsFreeGlobalArrayDtor()
    asm("__cxx_global_array_dtor.EventsFree");

// 0x233E94, size 448 (__cxx_global_array_dtor.2, local symbol).
// Destroys CInformGroupEventQueue::ms_informGroupEvents
// (0xA06560, 8 x 0x20) in reverse order: ped at +0x00 cleaned
// up, event at +0x10 deleted, m_informTime at +0x18 = -1.
// Quirk TERAMATI: m_pPedWhoInformedGroup at +0x08 is neither
// cleaned up nor cleared (same quirk as CInformGroupEvent::
// Flush). Declared under an invented C++ name bound to the
// original symbol.
extern "C" void EventsFreeGlobalArrayDtor2()
    asm("__cxx_global_array_dtor.2.EventsFree");
