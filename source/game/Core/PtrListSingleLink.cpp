#include "PtrListSingleLink.h"

#include <cstdint>

#include "Pools.h" // CPools::ms_pPtrNodeSingleLinkPool

// Body for CPtrListSingleLink; see PtrListSingleLink.h for
// the symbol map. The only external dependency is the pool
// static CPools::ms_pPtrNodeSingleLinkPool (0xBC3BA0; the
// GOT slot 0x84DE48 Flush loads through carries an
// R_AARCH64_GLOB_DAT relocation to that symbol, TERAMATI),
// over which the original inlines
// CPtrNodeSingleLink::operator delete (0x4F2870, already
// reversed) — Flush itself makes no calls (TERAMATI).

// 0x4F2978: walk from m_pHead following m_pNext (+0x08),
// saving the successor before unlinking each node. The
// unlink is a generic remove-node search inlined into the
// loop (TERAMATI): if the node is the head, m_pHead
// advances to the successor; otherwise the list is
// re-walked from the head and the predecessor's m_pNext
// becomes the successor, while a null head or a node not
// found unlinks nothing. The node is then returned to the
// pool (inlined operator delete: flag bit 7 set,
// generation untouched, free-index hint rewound to the
// slot when it was past it). The exact source form (a
// generic remove helper inlined into the loop) is
// INFERENSI; the operation order above is TERAMATI.
//
// Quirks TERAMATI, kept:
// - The remove search re-walks from the head for every
//   node even though the walk itself starts at the head
//   and advances m_pHead each step, so in an unmutated
//   list the node is always the head and the non-head /
//   not-found branches are unreachable (INFERENSI from
//   the control flow; nothing in Flush can mutate the
//   list between steps, as it makes no calls).
// - An empty list returns before the pool pointer is even
//   loaded, so Flush on an empty list is safe before
//   CPools::Initialise; a non-empty list dereferences the
//   pool unchecked. The pool pointer is reloaded for
//   every node.
// - Only the nodes are freed; the items in m_pVoid are
//   never touched, and the freed nodes' own fields are
//   not cleared (m_pNext still points at the successor).
// - No cycle check: a cyclic m_pNext chain loops forever,
//   re-freeing nodes. Nodes must be pool slots; the
//   inlined delete computes the slot by pointer arithmetic
//   with no null/bounds check (flag index is the low 32
//   bits of (node - storage) >> 4 sign-extended, the
//   rewind comparison the same shift as a signed value,
//   TERAMATI; identical for any in-pool pointer).
void CPtrListSingleLink::Flush() {
    for (CPtrNode* node = m_pHead; node;) {
        CPtrNode* next = node->m_pNext;
        if (m_pHead == node) {
            m_pHead = next;
        } else if (m_pHead) {
            CPtrNode* prev = m_pHead;
            while (prev->m_pNext != node) {
                prev = prev->m_pNext;
                if (!prev)
                    break;
            }
            if (prev)
                prev->m_pNext = next;
        }
        CPtrNodeSingleLinkPool* pool =
            CPools::ms_pPtrNodeSingleLinkPool;
        const auto diff = static_cast<std::uintptr_t>(
                              reinterpret_cast<std::uintptr_t>(node) -
                              reinterpret_cast<std::uintptr_t>(
                                  pool->m_aStorage)) >>
                          4;
        const int32 index = static_cast<int32>(diff);
        pool->m_aFlags[index] |= 0x80;
        if (pool->m_nFreeIndex > index)
            pool->m_nFreeIndex = index;
        node = next;
    }
}
