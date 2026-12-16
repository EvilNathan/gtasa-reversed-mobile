// Host tests for EntryIndex::sort (reversed, not
// device-verified). No external symbols to stub: sort is
// self-contained. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/EntryIndex.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

int main() {
    EntryIndex a{7, 10}, b{3, 4}, c{9, 10}, d{0, -5};

    // Plain difference, sign and magnitude (not -1/0/+1).
    CHECK(EntryIndex::sort(&a, &b) == 6);
    CHECK(EntryIndex::sort(&b, &a) == -6);
    CHECK(EntryIndex::sort(&a, &d) == 15);
    CHECK(EntryIndex::sort(&d, &a) == -15);
    CHECK(EntryIndex::sort(&d, &b) == -9);

    // Equal hash returns 0 regardless of index (index ignored).
    CHECK(EntryIndex::sort(&a, &c) == 0);
    CHECK(EntryIndex::sort(&a, &a) == 0);

    // Wrapping subtraction quirk: extremes wrap instead of
    // ordering (INT32_MAX - (-1) == INT32_MIN, and reverse).
    EntryIndex hi{0, INT32_MAX}, lo{1, -1};
    CHECK(EntryIndex::sort(&hi, &lo) == INT32_MIN);
    CHECK(EntryIndex::sort(&lo, &hi) == INT32_MIN);
    EntryIndex mn{2, INT32_MIN}, one{3, 1};
    CHECK(EntryIndex::sort(&mn, &one) == INT32_MAX);

    // As the qsort comparator SortEntries uses it: buckets
    // ascending, each index travels with its hash.
    EntryIndex items[] = {{0, 5}, {1, 0}, {2, 5}, {3, 2},
                          {4, 0}, {5, 7}, {6, 2}};
    std::qsort(items, 7, sizeof(EntryIndex), EntryIndex::sort);
    const int32 wantHash[] = {0, 0, 2, 2, 5, 5, 7};
    bool seen[7] = {};
    for (int i = 0; i < 7; i++) {
        CHECK(items[i].hash == wantHash[i]);
        CHECK(items[i].index < 7 && !seen[items[i].index]);
        seen[items[i].index] = true;
    }

    if (failures == 0)
        std::printf("test_entry_index: all checks passed\n");
    return failures ? 1 : 0;
}
