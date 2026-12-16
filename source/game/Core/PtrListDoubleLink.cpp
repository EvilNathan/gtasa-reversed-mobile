#include "PtrListDoubleLink.h"

// Bodies for CPtrListDoubleLink; see PtrListDoubleLink.h for
// the symbol map. The only external dependency is
// CPtrNodeDoubleLink::operator delete (PtrNodeDoubleLink.cpp,
// already reversed), which the original inlines here over
// CPools::ms_pPtrNodeDoubleLinkPool (GOT relocation to
// 0xBC3BA8 TERAMATI).

// 0x512054: weak dtor, a single tail branch to Flush via
// the PLT (jump-slot relocation to
// _ZN18CPtrListDoubleLink5FlushEv TERAMATI). Destroying a
// list therefore frees all its nodes to the pool (quirk);
// there is no separate D1 symbol in the original (nm
// TERAMATI), the compiler-emitted D1 here is the same body.
CPtrListDoubleLink::~CPtrListDoubleLink() {
    Flush();
}

// 0x4F29FC: walk from m_pHead following m_pNext (+0x08),
// saving the successor before unlinking each node: if the
// node is the head, m_pHead advances to the successor; if
// m_pPrevious (+0x10) is set, previous->m_pNext becomes the
// successor; if the successor exists, its m_pPrevious
// becomes the node's m_pPrevious. The node is then returned
// to the pool (inlined operator delete: flag bit 7 set,
// generation untouched, free-index hint rewound to the slot
// when it was past it). The exact source form (a generic
// remove-node helper inlined into the loop) is INFERENSI;
// the operation order above is TERAMATI.
//
// Quirks TERAMATI, kept:
// - An empty list returns before the pool pointer is even
//   loaded, so Flush (and the dtor) on an empty list is
//   safe before CPools::Initialise; a non-empty list
//   dereferences the pool unchecked.
// - Only the nodes are freed; the items in m_pVoid are
//   never touched, and the freed nodes' own fields are not
//   cleared (m_pNext still points at the successor).
// - A stale non-null m_pPrevious on the head node is
//   propagated: every successor inherits it as its
//   m_pPrevious and that node's m_pNext is rewritten at
//   each step (ending as nullptr), even though it was
//   never part of the list.
// - No cycle check: a cyclic m_pNext chain loops forever,
//   re-freeing nodes. Nodes must be pool slots; the
//   inlined delete computes the slot by pointer arithmetic
//   with no null/bounds check.
void CPtrListDoubleLink::Flush() {
    for (CPtrNodeDoubleLink* node = m_pHead; node;) {
        CPtrNodeDoubleLink* next =
            static_cast<CPtrNodeDoubleLink*>(node->m_pNext);
        if (m_pHead == node)
            m_pHead = next;
        if (node->m_pPrevious)
            node->m_pPrevious->m_pNext = next;
        if (next)
            next->m_pPrevious = node->m_pPrevious;
        delete node;
        node = next;
    }
}
