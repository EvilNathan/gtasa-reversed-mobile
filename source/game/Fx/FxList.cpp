#include "FxList.h"

// List_c bodies, Effects/fxList.cpp in the original. Addresses are
// the locked arm64 build; see FxList.h for quirks. No external
// calls: every body is pure pointer/count manipulation (TERAMATI).

List_c::List_c() : m_head(nullptr), m_tail(nullptr), m_numItems(0) {} // 0x43D7C4

List_c::~List_c() {} // 0x43D7D0: empty, items untouched

int32 List_c::AddItem(ListItem_c* item) { // 0x43D7D4
    ListItem_c* oldHead = m_head;
    m_head = item;
    item->m_prev = nullptr;
    item->m_next = oldHead;
    if (oldHead)
        oldHead->m_prev = item;
    else
        m_tail = item;
    return m_numItems++;
}

int32 List_c::RemoveItem(ListItem_c* item) { // 0x43D804
    // No membership check; item's own links are left as-is.
    if (item->m_next)
        item->m_next->m_prev = item->m_prev;
    else
        m_tail = item->m_prev;
    if (item->m_prev)
        item->m_prev->m_next = item->m_next;
    else
        m_head = item->m_next;
    return m_numItems--;
}

ListItem_c* List_c::RemoveHead() { // 0x43D840
    ListItem_c* head = m_head;
    if (!head)
        return nullptr;
    if (head == m_tail) {
        m_tail = nullptr;
        m_head = nullptr;
    } else {
        m_head = head->m_next;
        if (m_head)
            m_head->m_prev = nullptr;
        // else: m_tail left stale, as in the original
    }
    --m_numItems;
    return head;
}

int32 List_c::RemoveAll() { // 0x43D884
    m_numItems = 0;
    m_head = nullptr;
    m_tail = nullptr;
    return 0;
}

int32 List_c::GetNumItems() { // 0x43D894
    return m_numItems;
}

int32 List_c::AppendItem(ListItem_c* item) { // 0x43D89C
    ListItem_c* oldTail = m_tail;
    m_tail = item;
    item->m_prev = oldTail;
    item->m_next = nullptr;
    if (oldTail)
        oldTail->m_next = item;
    else
        m_head = item;
    return m_numItems++;
}

int32 List_c::InsertAfterItem(ListItem_c* item, ListItem_c* target) { // 0x43D8CC
    ListItem_c* cur = m_head;
    while (cur && cur != target)
        cur = cur->m_next;
    if (cur) {
        ListItem_c* next = cur->m_next;
        cur->m_next = item;
        item->m_prev = cur;
        item->m_next = next;
        if (next)
            next->m_prev = item;
        else
            m_tail = item;
    }
    // Not found: nothing inserted, count still incremented (quirk).
    return m_numItems++;
}

int32 List_c::InsertBeforeItem(ListItem_c* item, ListItem_c* target) { // 0x43D918
    ListItem_c* cur = m_head;
    while (cur && cur != target)
        cur = cur->m_next;
    if (cur) {
        ListItem_c* prev = cur->m_prev;
        cur->m_prev = item;
        item->m_prev = prev;
        item->m_next = cur;
        if (prev)
            prev->m_next = item;
        else
            m_head = item;
    }
    // Not found: nothing inserted, count still incremented (quirk).
    return m_numItems++;
}

ListItem_c* List_c::RemoveTail() { // 0x43D964
    ListItem_c* tail = m_tail;
    if (!tail)
        return nullptr;
    m_tail = tail->m_prev;
    // Unconditional in the original: removing the sole item
    // dereferences nullptr here. Preserved, not guarded.
    m_tail->m_next = nullptr;
    --m_numItems;
    return tail;
}

ListItem_c* List_c::GetTail() { // 0x43D98C
    return m_tail;
}

ListItem_c* List_c::GetPrev(ListItem_c* item) { // 0x43D994
    return item->m_prev;
}

ListItem_c* List_c::GetItemOffset(uint8 fromHead, int32 offset) { // 0x43D99C
    ListItem_c* item = fromHead ? m_head : m_tail;
    for (int32 i = 0; i < offset && item; ++i)
        item = fromHead ? item->m_next : item->m_prev;
    return item;
}
