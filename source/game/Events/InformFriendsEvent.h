#pragma once

#include "InformFriendsEventQueue.h" // canonical CInformFriendsEvent

// CInformFriendsEvent bodies — original Event/Events.h:114
// (DWARF byte_size 0x18), bodies in Event/Events.cpp at
// 0x441608..0x4417B8. All 7 ledger CInformFriendsEvent symbols
// (C1/C2, D1/D2, Flush, Set, Process) are reimplemented in
// InformFriendsEvent.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The class itself is declared in InformFriendsEventQueue.h
// (ms_informFriendsEvents holds it by value) and is reused
// here, not redefined: layout m_pPedToInform +0x00 (h:129),
// m_pEvent +0x08 (h:130), m_informTime +0x10 (h:131), tail
// padding 0x14..0x17, with VALIDATE_SIZE 0x18 and
// VALIDATE_OFFSETs in that header. No vtable (non-polymorphic,
// TERAMATI: no vptr store in the ctor).
//
// Integration conflict: InformFriendsEventQueue.cpp reproduces
// Flush/Set/Process inline (as the target inlines them into
// the queue bodies) and tests/test_inform_friends_event_queue
// .cpp carries strong inert ctor/dtor stubs; both must give
// way to these definitions when integrating. Not edited from
// here. Likewise the weak CInformFriendsEvent stubs in
// tests/collision_stubs.cpp.
