#pragma once

#include "../Control/Conversations.h" // canonical CConversationNode layout

// CConversationNode methods — original in Control/
// conversations.cpp, declared conversations.h:28 (DWARF
// byte_size 0x18). Both ledger rows reimplemented in
// ConversationNode.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11): Clear 0x3C54F4,
// ClearRecursively 0x3C5504. Status: reversed, NOT yet
// verified on device (verified only after Farhan's
// real-device test). Claims TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM
// TERBUKTI. Quirks of the original are kept and noted in
// ConversationNode.cpp.
//
// Layout is NOT redefined here: Control/Conversations.h is
// the canonical header (m_Name[8] 0x00, m_NodeYes 0x08,
// m_NodeNo 0x0A, m_Speech 0x0C, m_SpeechY 0x10, m_SpeechN
// 0x14; VALIDATE_SIZE/OFFSET there). That header declares no
// methods, and C++ cannot add member functions outside the
// class definition, so the two methods are declared below
// as asm-labelled free functions carrying the original
// mangled names. Integration conflict for the coordinator:
// add the two method declarations to Control/
// Conversations.h at dedupe and turn these into member
// definitions; the symbols do not change. Conversations.cpp
// and ConversationForPed.cpp already reach ClearRecursively
// through asm-labelled declarations with the same mangled
// name; tests/collision_stubs.cpp carries a weak inert stub
// for ClearRecursively which yields to this definition.

VALIDATE_SIZE(CConversationNode, 0x18);
VALIDATE_OFFSET(CConversationNode, m_Name, 0x00);
VALIDATE_OFFSET(CConversationNode, m_NodeYes, 0x08);
VALIDATE_OFFSET(CConversationNode, m_NodeNo, 0x0A);
VALIDATE_OFFSET(CConversationNode, m_Speech, 0x0C);
VALIDATE_OFFSET(CConversationNode, m_SpeechY, 0x10);
VALIDATE_OFFSET(CConversationNode, m_SpeechN, 0x14);

// 0x3C54F4. m_Name[0] = '\0', m_NodeYes = m_NodeNo = -1,
// m_Speech = m_SpeechY = m_SpeechN = 0. Quirk: m_Name[1..7]
// are left stale.
void ConversationNode_Clear(CConversationNode* self)
    asm("_ZN17CConversationNode5ClearEv");
// 0x3C5504. Recurses into CConversations::m_aNodes[m_NodeYes]
// then m_aNodes[m_NodeNo] (each only when the int16 index is
// >= 0; m_NodeNo is re-read after the Yes recursion), then
// Clear()s self (inlined in the original). Quirks: indices
// are unchecked (>= 50 reads/writes out of bounds), there is
// no visited set, so a cycle recurses until stack overflow
// and a shared child is visited twice (second visit only
// re-clears it, its children already -1).
void ConversationNode_ClearRecursively(CConversationNode* self)
    asm("_ZN17CConversationNode16ClearRecursivelyEv");
