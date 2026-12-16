#include "PedTaskPair.h"

#include "../Task/Task.h" // complete CTask for delete

// 0x59F838 (64 bytes). TERAMATI from the disassembly:
//   task = m_pTask (+0x08) is loaded first, then m_pPed
//   (+0x00) is cleared, then — only if task is non-null —
//   the task is destroyed through vtable slot 1 (offset
//   +0x08 in the vtable, i.e. the deleting destructor D0),
//   and finally m_pTask is cleared and m_iSlot (+0x10) is
//   set to -1. m_matchID (+0x14) and m_bUsedTask (+0x18)
//   are never read or written (quirk kept: a flushed pair
//   keeps its stale match id and used flag). The clear of
//   m_pPed before the delete is also observable from the
//   task destructor and is kept in this order; m_pTask and
//   m_iSlot still hold their old values while it runs.
void CPedTaskPair::Flush() {
    CTask* task = m_pTask;
    m_pPed = nullptr;
    delete task; // null-safe, vtable slot 1 (D0)
    m_pTask = nullptr;
    m_iSlot = -1;
}
