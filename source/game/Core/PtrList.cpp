#include "PtrList.h"

// CPtrList — reimplemented from the arm64 disassembly of
// the locked target build (SHA-256 12527bfd...c6af11):
// CountElements 0x4F2AA0 (36 bytes), IsMemberOfList
// 0x4F2AC4 (52 bytes). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Quirks of the original are kept and
// noted. Neither function calls anything or touches state
// beyond the list itself (TERAMATI: leaf functions, no
// relocations).

int32 CPtrList::CountElements() {
    // 0x4F2AA0. Walks m_pHead -> m_pNext (+0x08) counting
    // nodes in a 32-bit register (add w0, w0, #1), so the
    // count wraps modulo 2^32 (quirk TERAMATI; kept via
    // the uint32 counter, avoiding signed-overflow UB).
    // Empty list returns 0. A cyclic list loops forever —
    // no cycle check (TERAMATI).
    uint32 count = 0;
    for (CPtrNode* node = m_pHead; node; node = node->m_pNext)
        ++count;
    return static_cast<int32>(count);
}

bool CPtrList::IsMemberOfList(void* item) {
    // 0x4F2AC4. Linear scan comparing each node's m_pVoid
    // (+0x00) against item by pointer equality only; the
    // first match returns true immediately. No null check
    // on item (quirk TERAMATI): a node holding nullptr
    // matches a nullptr query, while an empty list returns
    // false even for nullptr. A cyclic list without a
    // match loops forever (TERAMATI).
    for (CPtrNode* node = m_pHead; node; node = node->m_pNext) {
        if (node->m_pVoid == item)
            return true;
    }
    return false;
}
