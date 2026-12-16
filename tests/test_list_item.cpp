// Host tests for ListItem_c (Fx/ListItem.cpp, declaration reused
// from Fx/FxList.h). No device, no game process. The class touches
// no external symbols, so there is nothing to stub: no weak/strong
// stubs, and no libc/std::/new/delete or vtable/typeinfo stubs.
// Reversed, NOT verified.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Fx/ListItem.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// noinline so the optimiser cannot fold post-dtor reads back to
// the pre-dtor stores.
__attribute__((noinline)) static ListItem_c* PtrAt(const uint8* buf,
                                                  int offset) {
    ListItem_c* p;
    std::memcpy(&p, buf + offset, sizeof(p));
    return p;
}

int main() {
    // Ctor zeroes both links over poison and writes nothing past
    // the 0x10 object (guard bytes keep their poison).
    {
        alignas(16) uint8 buf[0x20];
        std::memset(buf, 0xAB, sizeof(buf));
        // No () here: value-initialisation would zero the object
        // before the ctor and hide what the ctor itself writes.
        ListItem_c* item = new (buf) ListItem_c;
        CHECK(item->m_prev == nullptr);
        CHECK(item->m_next == nullptr);
        for (int i = 0x10; i < 0x20; ++i)
            CHECK(buf[i] == 0xAB);
        item->~ListItem_c();
    }

    // Plain construction, including an array (each element's base
    // ctor runs, as in the original pools).
    {
        ListItem_c a;
        CHECK(a.m_prev == nullptr && a.m_next == nullptr);
        ListItem_c items[3];
        for (int i = 0; i < 3; ++i)
            CHECK(items[i].m_prev == nullptr &&
                  items[i].m_next == nullptr);
    }

    // Quirk: re-constructing a linked item zeroes its links
    // unconditionally; neighbours are not fixed up.
    {
        ListItem_c a, b, c;
        a.m_next = &b;
        b.m_prev = &a;
        b.m_next = &c;
        c.m_prev = &b;
        new (&b) ListItem_c;
        CHECK(b.m_prev == nullptr && b.m_next == nullptr);
        CHECK(a.m_next == &b); // stale, untouched
        CHECK(c.m_prev == &b); // stale, untouched
    }

    // Quirk: the dtor is empty — links survive it verbatim, the
    // item is not unlinked and neighbours are not touched.
    {
        alignas(16) uint8 buf[0x20];
        std::memset(buf, 0xAB, sizeof(buf));
        ListItem_c a, c;
        ListItem_c* item = new (buf) ListItem_c;
        item->m_prev = &a;
        item->m_next = &c;
        a.m_next = item;
        c.m_prev = item;
        item->~ListItem_c();
        CHECK(PtrAt(buf, 0x0) == &a);
        CHECK(PtrAt(buf, 0x8) == &c);
        for (int i = 0x10; i < 0x20; ++i)
            CHECK(buf[i] == 0xAB);
        CHECK(a.m_next == item); // stale, untouched
        CHECK(c.m_prev == item); // stale, untouched
    }

    // Derived use (the common case in the original): the base
    // ctor zeroes only the links; derived fields keep their
    // poison, and the base dtor leaves the links alone.
    {
        struct Derived : ListItem_c {
            int32 m_value; // 0x10
        };
        alignas(16) uint8 buf[0x18];
        std::memset(buf, 0xAB, sizeof(buf));
        Derived* d = new (buf) Derived;
        CHECK(d->m_prev == nullptr && d->m_next == nullptr);
        CHECK(d->m_value == static_cast<int32>(0xABABABAB));
        ListItem_c sentinel;
        d->m_next = &sentinel;
        d->~Derived();
        CHECK(PtrAt(buf, 0x8) == &sentinel);
    }

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("all ListItem_c tests passed\n");
    return 0;
}
