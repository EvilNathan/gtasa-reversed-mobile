// CConversationNode reimplementation from the arm64
// disassembly of the locked target build (0x3C54F4,
// 0x3C5504; Control/conversations.cpp). Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Quirks of the original are
// kept and noted inline.
//
// Only external: CConversations::m_aNodes (0x9809B8, GOT
// slot 0x84C4A8 in both recursions), already reversed in
// Control/Conversations.cpp and declared in the canonical
// header, so no asm-labelled externals are needed here.

#include "ConversationNode.h"

// 0x3C54F4 (16 bytes): strb wzr,[x0]; stp x8(-1),xzr,[x0,#8]
// covers m_NodeYes/m_NodeNo = -1 and m_Speech = 0, and the
// xzr half zeroes m_SpeechY/m_SpeechN. Quirk: only
// m_Name[0] is written; m_Name[1..7] survive stale.
void ConversationNode_Clear(CConversationNode* self) {
    self->m_Name[0] = '\0';
    self->m_NodeYes = -1;
    self->m_NodeNo = -1;
    self->m_Speech = 0;
    self->m_SpeechY = 0;
    self->m_SpeechN = 0;
}

// 0x3C5504 (96 bytes): ldrsh + tbnz sign test on each index
// (any negative, not just -1, stops that branch), child
// address = m_aNodes + index * 0x18, Yes branch first, then
// m_NodeNo is loaded again (after the Yes recursion), then
// the Clear body inlined. Quirks kept: indices unchecked
// against the 50 slots, no visited set (cycle = unbounded
// recursion, shared child visited twice), self cleared
// last (post-order).
void ConversationNode_ClearRecursively(CConversationNode* self) {
    if (self->m_NodeYes >= 0)
        ConversationNode_ClearRecursively(
            &CConversations::m_aNodes[self->m_NodeYes]);
    if (self->m_NodeNo >= 0)
        ConversationNode_ClearRecursively(
            &CConversations::m_aNodes[self->m_NodeNo]);
    ConversationNode_Clear(self);
}
