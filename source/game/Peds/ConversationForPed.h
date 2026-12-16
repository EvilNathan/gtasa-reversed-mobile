#pragma once

#include "../Control/Conversations.h" // canonical CConversationForPed layout

// CConversationForPed methods — original in Control/
// conversations.cpp, declared conversations.h:60 (DWARF
// byte_size 0x20). All 3 ledger rows reimplemented in
// ConversationForPed.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11): Clear 0x3C5564, Update 0x3C5770,
// IsPlayerInPositionForConversation 0x3C5C50. Status:
// reversed, NOT yet verified on device (verified only after
// Farhan's real-device test). Claims TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI. Quirks of the original are kept and noted
// in ConversationForPed.cpp.
//
// Layout is NOT redefined here: Control/Conversations.h is
// the canonical header (m_FirstNode 0x00, m_CurrentNode 0x04,
// m_pPed 0x08, m_LastChange 0x10,
// m_LastTimeWeWereCloseEnough 0x14, m_Status 0x18,
// m_bEnabled 0x1C, m_bSuppressSubtitles 0x1D; VALIDATE_SIZE/
// OFFSET there). That header declares no methods, and C++
// cannot add member functions outside the class definition,
// so the three methods are declared below as asm-labelled
// free functions carrying the original mangled names.
// Integration conflict for the coordinator: add the three
// method declarations to Control/Conversations.h at dedupe
// and turn these into member definitions; the symbols do
// not change. Conversations.cpp already reaches Update /
// IsPlayerInPositionForConversation through asm-labelled
// declarations with the same mangled names.

VALIDATE_SIZE(CConversationForPed, 0x20);

// 0x3C5564. flag=false also ClearRecursively's the node tree
// rooted at m_FirstNode (unchecked index, -1 included).
void ConversationForPed_Clear(CConversationForPed* self, bool flag)
    asm("_ZN19CConversationForPed5ClearEb");
// 0x3C5770
void ConversationForPed_Update(CConversationForPed* self)
    asm("_ZN19CConversationForPed6UpdateEv");
// 0x3C5C50. m_pPed is dereferenced unchecked (a null this
// from CConversations::IsPlayerInPositionForConversation, or
// a free slot, crashes in the original too).
bool ConversationForPed_IsPlayerInPositionForConversation(
    CConversationForPed* self, bool flag)
    asm("_ZN19CConversationForPed33IsPlayerInPositionForConversationEb");
