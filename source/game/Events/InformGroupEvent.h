#pragma once

#include "InformGroupEventQueue.h" // canonical CInformGroupEvent decl

// CInformGroupEvent — original Event/Events.h:168 (DWARF
// byte_size 0x20), bodies in Event/Events.cpp at
// 0x441AD8..0x441D38. All 7 ledger CInformGroupEvent symbols
// (C1/C2, D1/D2, Flush, Set, Process) are reimplemented in
// InformGroupEvent.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before disassembly). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class definition itself lives in
// InformGroupEventQueue.h (declared there because the queue
// holds it by value) and is reused here, not redefined;
// VALIDATE_SIZE (0x20) and VALIDATE_OFFSET for all four
// members (m_pPedWhoInformed 0x00, m_pPedWhoInformedGroup
// 0x08, m_pEvent 0x10, m_informTime 0x18) are in that header.
// Integration conflict: the queue header comment still calls
// these bodies external/separate and the strong inert stubs
// in tests/test_inform_group_event_queue.cpp plus the weak
// stubs in tests/collision_stubs.cpp must give way to the
// real definitions when integrating; not edited from here.
//
// Quirks (TERAMATI, preserved in the .cpp): the ctor and
// Flush/dtor never touch m_pPedWhoInformedGroup; Process
// ignores the stored group entirely and re-derives it via
// CPedGroups::GetPedsGroup(m_pPedWhoInformed); the due-time
// test is an unsigned compare, so m_informTime == -1 counts
// as far in the future; Clone() is called on m_pEvent with
// no null check once the group is active.
