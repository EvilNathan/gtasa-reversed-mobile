// Host tests for List_c (Fx/FxList.cpp). No device, no game process.
// ListItem_c ctor/dtor are a separate, not-yet-reversed ledger class,
// so they are strong stubs here matching the original bodies
// (ctor zeroes both links at 0x43D7B8, dtor empty at 0x43D7C0).
#include <cstdio>

#include "../source/game/Fx/FxList.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- strong stubs: ListItem_c, not yet reversed ----
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}

static void CheckOrder(List_c& list, ListItem_c** expected, int32 count) {
    CHECK(list.GetNumItems() == count);
    ListItem_c* cur = list.m_head;
    for (int32 i = 0; i < count; ++i) {
        CHECK(cur == expected[i]);
        if (!cur)
            return;
        CHECK(cur->m_prev == (i ? expected[i - 1] : nullptr));
        cur = cur->m_next;
    }
    CHECK(cur == nullptr);
    CHECK(list.GetTail() == (count ? expected[count - 1] : nullptr));
}

int main() {
    // ctor / empty list
    {
        List_c list;
        CHECK(list.m_head == nullptr && list.m_tail == nullptr);
        CHECK(list.GetNumItems() == 0);
        CHECK(list.GetTail() == nullptr);
        CHECK(list.RemoveHead() == nullptr);
        CHECK(list.RemoveTail() == nullptr);
        CHECK(list.GetNumItems() == 0); // empty removes do not decrement
        CHECK(list.GetItemOffset(1, 0) == nullptr);
        CHECK(list.GetItemOffset(0, 3) == nullptr);
        CHECK(list.RemoveAll() == 0);
    }

    // AddItem prepends, returns old count
    {
        List_c list;
        ListItem_c a, b, c;
        CHECK(a.m_prev == nullptr && a.m_next == nullptr);
        CHECK(list.AddItem(&a) == 0);
        CHECK(list.AddItem(&b) == 1);
        CHECK(list.AddItem(&c) == 2);
        ListItem_c* expected[] = {&c, &b, &a};
        CheckOrder(list, expected, 3);
        CHECK(list.GetPrev(&b) == &c);
        CHECK(list.GetPrev(&c) == nullptr);
    }

    // AppendItem appends, returns old count
    {
        List_c list;
        ListItem_c a, b, c;
        CHECK(list.AppendItem(&a) == 0);
        CHECK(list.AppendItem(&b) == 1);
        CHECK(list.AppendItem(&c) == 2);
        ListItem_c* expected[] = {&a, &b, &c};
        CheckOrder(list, expected, 3);
    }

    // InsertAfterItem / InsertBeforeItem: middle, tail, head
    {
        List_c list;
        ListItem_c a, c, b, d, z;
        list.AppendItem(&a);
        list.AppendItem(&c);
        CHECK(list.InsertAfterItem(&b, &a) == 2);
        CHECK(list.InsertAfterItem(&d, &c) == 3); // after tail: new tail
        CHECK(list.InsertBeforeItem(&z, &a) == 4); // before head: new head
        ListItem_c* expected[] = {&z, &a, &b, &c, &d};
        CheckOrder(list, expected, 5);
    }
    {
        List_c list;
        ListItem_c a, b, x;
        list.AppendItem(&a);
        list.AppendItem(&b);
        CHECK(list.InsertBeforeItem(&x, &b) == 2);
        ListItem_c* expected[] = {&a, &x, &b};
        CheckOrder(list, expected, 3);
    }

    // Quirk: insert with target not in list inserts nothing but
    // still increments the count (both directions, nullptr target)
    {
        List_c list;
        ListItem_c a, x, y, stranger;
        list.AppendItem(&a);
        CHECK(list.InsertAfterItem(&x, &stranger) == 1);
        CHECK(list.GetNumItems() == 2);
        CHECK(list.m_head == &a && list.m_tail == &a);
        CHECK(x.m_prev == nullptr && x.m_next == nullptr);
        CHECK(list.InsertBeforeItem(&y, nullptr) == 2);
        CHECK(list.GetNumItems() == 3);
        CHECK(list.m_head == &a && list.m_tail == &a);
    }

    // RemoveItem: middle, head, tail; returns old count; removed
    // item's links are NOT cleared (quirk)
    {
        List_c list;
        ListItem_c a, b, c, d;
        list.AppendItem(&a);
        list.AppendItem(&b);
        list.AppendItem(&c);
        list.AppendItem(&d);
        CHECK(list.RemoveItem(&b) == 4);
        CHECK(b.m_prev == &a && b.m_next == &c); // untouched
        ListItem_c* expected1[] = {&a, &c, &d};
        CheckOrder(list, expected1, 3);
        CHECK(list.RemoveItem(&a) == 3);
        CHECK(list.RemoveItem(&d) == 2);
        ListItem_c* expected2[] = {&c};
        CheckOrder(list, expected2, 1);
        CHECK(list.RemoveItem(&c) == 1);
        CheckOrder(list, nullptr, 0);
    }

    // RemoveHead: multi, single, links of removed item intact
    {
        List_c list;
        ListItem_c a, b, c;
        list.AppendItem(&a);
        list.AppendItem(&b);
        list.AppendItem(&c);
        CHECK(list.RemoveHead() == &a);
        CHECK(a.m_next == &b); // not cleared
        ListItem_c* expected[] = {&b, &c};
        CheckOrder(list, expected, 2);
        CHECK(list.RemoveHead() == &b);
        CHECK(list.RemoveHead() == &c);
        CheckOrder(list, nullptr, 0);
        CHECK(list.RemoveHead() == nullptr);
        CHECK(list.GetNumItems() == 0);
    }

    // RemoveTail: multi only — removing the sole item dereferences
    // nullptr in the original (preserved quirk, not exercised here)
    {
        List_c list;
        ListItem_c a, b, c;
        list.AppendItem(&a);
        list.AppendItem(&b);
        list.AppendItem(&c);
        CHECK(list.RemoveTail() == &c);
        CHECK(c.m_prev == &b); // not cleared
        ListItem_c* expected[] = {&a, &b};
        CheckOrder(list, expected, 2);
        CHECK(list.RemoveTail() == &b);
        CHECK(list.m_tail == &a && a.m_next == nullptr);
        CHECK(list.GetNumItems() == 1);
    }

    // RemoveAll zeroes the list, items untouched, returns 0
    {
        List_c list;
        ListItem_c a, b;
        list.AppendItem(&a);
        list.AppendItem(&b);
        CHECK(list.RemoveAll() == 0);
        CheckOrder(list, nullptr, 0);
        CHECK(a.m_next == &b && b.m_prev == &a);
        // list is reusable afterwards
        CHECK(list.AddItem(&b) == 0);
        ListItem_c* expected[] = {&b};
        CheckOrder(list, expected, 1);
    }

    // GetItemOffset: from head (nonzero) and tail (zero), offset
    // 0/negative returns the end itself, past the end is nullptr
    {
        List_c list;
        ListItem_c a, b, c, d;
        list.AppendItem(&a);
        list.AppendItem(&b);
        list.AppendItem(&c);
        list.AppendItem(&d);
        CHECK(list.GetItemOffset(1, 0) == &a);
        CHECK(list.GetItemOffset(1, -2) == &a);
        CHECK(list.GetItemOffset(1, 1) == &b);
        CHECK(list.GetItemOffset(1, 3) == &d);
        CHECK(list.GetItemOffset(1, 4) == nullptr);
        CHECK(list.GetItemOffset(1, 100) == nullptr);
        CHECK(list.GetItemOffset(0, 0) == &d);
        CHECK(list.GetItemOffset(0, -1) == &d);
        CHECK(list.GetItemOffset(0, 2) == &b);
        CHECK(list.GetItemOffset(0, 3) == &a);
        CHECK(list.GetItemOffset(0, 4) == nullptr);
        CHECK(list.GetItemOffset(0xFF, 1) == &b); // any nonzero = head
    }

    // Destructor does nothing: head/tail/count survive it
    {
        List_c list;
        ListItem_c a;
        list.AppendItem(&a);
        list.~List_c();
        CHECK(list.m_head == &a && list.m_tail == &a);
        CHECK(list.m_numItems == 1);
    }

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("all List_c tests passed\n");
    return 0;
}
