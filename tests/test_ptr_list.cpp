// Host tests for CPtrList (source/game/Core/PtrList.cpp).
// No externals: both functions are leaf list walks, so no
// stubs at all (and no libc/libm/std:: or global
// new/delete/vtable/typeinfo stubs). Reversed != verified:
// these tests pin the behaviour read from the disassembly
// (0x4F2AA0/0x4F2AC4), not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>

#include "game/Core/PtrList.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    // Layout pinned by the header; restated at runtime.
    CHECK(sizeof(CPtrNode) == 0x10);
    CHECK(offsetof(CPtrNode, m_pVoid) == 0x0);
    CHECK(offsetof(CPtrNode, m_pNext) == 0x8);
    CHECK(sizeof(CPtrList) == 0x8);
    CHECK(offsetof(CPtrList, m_pHead) == 0x0);

    int a = 0, b = 0, c = 0;
    CPtrNode nodes[4] = {
        {&a, &nodes[1]},
        {&b, &nodes[2]},
        {&a, &nodes[3]}, // duplicate item
        {nullptr, nullptr},
    };

    // Empty list: count 0, nothing is a member — not even
    // nullptr (quirk: no special-casing).
    CPtrList list;
    CHECK(list.m_pHead == nullptr);
    CHECK(list.GetHeadPtr() == nullptr);
    CHECK(list.CountElements() == 0);
    CHECK(!list.IsMemberOfList(&a));
    CHECK(!list.IsMemberOfList(nullptr));

    // Single node.
    list.SetHeadPtr(&nodes[3]);
    CHECK(list.GetHeadPtr() == &nodes[3]);
    CHECK(list.CountElements() == 1);
    CHECK(list.IsMemberOfList(nullptr)); // null item matches
    CHECK(!list.IsMemberOfList(&a));

    // Full list: duplicates count individually and match.
    list.SetHeadPtr(&nodes[0]);
    CHECK(list.CountElements() == 4);
    CHECK(list.IsMemberOfList(&a)); // head and duplicate
    CHECK(list.IsMemberOfList(&b));
    CHECK(list.IsMemberOfList(nullptr)); // tail node
    CHECK(!list.IsMemberOfList(&c));
    CHECK(!list.IsMemberOfList(&nodes[0])); // node != item

    // Neither function mutates the list.
    CHECK(list.m_pHead == &nodes[0]);
    CHECK(nodes[0].m_pNext == &nodes[1]);
    CHECK(nodes[3].m_pNext == nullptr);

    // Longer list, count exact; membership at the tail.
    CPtrNode chain[100];
    for (int i = 0; i < 100; ++i) {
        chain[i].m_pVoid = &chain[i];
        chain[i].m_pNext = (i + 1 < 100) ? &chain[i + 1] : nullptr;
    }
    list.SetHeadPtr(&chain[0]);
    CHECK(list.CountElements() == 100);
    CHECK(list.IsMemberOfList(&chain[99]));
    CHECK(!list.IsMemberOfList(&c));

    // Sublist view: starting mid-chain counts the rest.
    list.SetHeadPtr(&chain[90]);
    CHECK(list.CountElements() == 10);

    if (failures == 0)
        std::printf("test_ptr_list: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
