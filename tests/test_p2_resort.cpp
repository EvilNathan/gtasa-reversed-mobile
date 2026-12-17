// Host tests for P2Resort (p2resort.cpp). No device, no
// game process, no stubs: both sorts are pure.
#undef NDEBUG
#include "../source/game/Renderer/P2Resort.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// key at +4, payload at +0, elementSize 8.
struct Elem {
    uint32 payload;
    uint32 key;
};
static bool Sorted(const Elem* e, int n) {
    for (int i = 1; i < n; i++)
        if (e[i - 1].key > e[i].key)
            return false;
    return true;
}
static bool Permutation(const Elem* e, int n) {
    bool seen[256] = {};
    for (int i = 0; i < n; i++) {
        if (e[i].payload >= 256 || seen[e[i].payload])
            return false;
        seen[e[i].payload] = true;
    }
    return true;
}

int main() {
    // ---- Guards: untouched in every failing case ----
    {
        Elem e[] = {{0, 3}, {1, 1}, {2, 2}};
        Elem orig[3];
        std::memcpy(orig, e, sizeof(e));
        _rxSelectionSort(nullptr, 3, 8, 4, 0, 10);
        _rx_rxRadixExchangeSort(nullptr, 3, 8, 4, 0, 10);
        _rxSelectionSort(e, 3, 8, 5, 0, 10); // 5+4 > 8
        _rx_rxRadixExchangeSort(e, 3, 8, 5, 0, 10);
        _rxSelectionSort(e, 3, 8, 4, 10, 10); // keyLo>=keyHi
        _rx_rxRadixExchangeSort(e, 3, 8, 4, 11, 10);
        _rxSelectionSort(e, 1, 8, 4, 0, 10);
        _rx_rxRadixExchangeSort(e, 1, 8, 4, 0, 10);
        _rxSelectionSort(e, 0, 8, 4, 0, 10);
        _rx_rxRadixExchangeSort(e, 0, 8, 4, 0, 10);
        CHECK(std::memcmp(e, orig, sizeof(e)) == 0);
        // keyOffset exactly elementSize-4 passes.
        _rxSelectionSort(e, 3, 8, 4, 0, 10);
        CHECK(Sorted(e, 3));
    }

    // ---- Selection: basic, payload follows, exact order
    // with duplicates (first minimum wins, swap unstable)
    {
        Elem e[] = {{0, 3}, {1, 1}, {2, 2}, {3, 1}};
        // i0: first min is payload1 -> [1,3,2,1] by key
        // i1: min payload3 -> keys [1,1,2,3]
        _rxSelectionSort(e, 4, 8, 4, 0, 10);
        CHECK(Sorted(e, 4));
        CHECK(e[0].payload == 1 && e[1].payload == 3);
        CHECK(e[2].payload == 2 && e[3].payload == 0);
    }
    // Selection ignores key range beyond the guard.
    {
        Elem e[] = {{0, 100}, {1, 5}, {2, 50}};
        _rxSelectionSort(e, 3, 8, 4, 10, 20);
        CHECK(Sorted(e, 3) && e[0].payload == 1);
    }
    // Selection already sorted / all equal: no swaps.
    {
        Elem e[] = {{0, 1}, {1, 1}, {2, 1}};
        _rxSelectionSort(e, 3, 8, 4, 0, 10);
        CHECK(e[0].payload == 0 && e[1].payload == 1 &&
              e[2].payload == 2);
    }

    // ---- Radix small (< 6): insertion only, sentinel
    // min-scan quirk: equal minima, highest index wins.
    {
        Elem e[] = {{0, 2}, {1, 1}, {2, 1}, {3, 3}};
        // min of all: scan 2,1,0 strict < keeps index 2,
        // swapped to front; insertion then stable.
        _rx_rxRadixExchangeSort(e, 4, 8, 4, 0, 10);
        CHECK(Sorted(e, 4));
        CHECK(e[0].payload == 2 && e[1].payload == 1);
        CHECK(e[2].payload == 0 && e[3].payload == 3);
    }
    {
        Elem e[] = {{0, 5}, {1, 4}, {2, 3}, {3, 2}, {4, 1}};
        _rx_rxRadixExchangeSort(e, 5, 8, 4, 0, 10);
        CHECK(Sorted(e, 5) && Permutation(e, 5));
        CHECK(e[0].payload == 4 && e[4].payload == 0);
    }

    // ---- Radix >= 6: partition + insertion ----
    {
        // Descending, keyHi an exact power of two.
        Elem e[16];
        for (int i = 0; i < 16; i++)
            e[i] = {static_cast<uint32>(i),
                    static_cast<uint32>(16 - i)};
        _rx_rxRadixExchangeSort(e, 16, 8, 4, 0, 16);
        CHECK(Sorted(e, 16) && Permutation(e, 16));
    }
    {
        // Deterministic pseudo-random keys < keyHi,
        // duplicates included; keyLo ignored.
        Elem e[200];
        uint32 s = 12345;
        for (int i = 0; i < 200; i++) {
            s = s * 1664525u + 1013904223u;
            e[i] = {static_cast<uint32>(i), (s >> 16) % 500};
        }
        _rx_rxRadixExchangeSort(e, 200, 8, 4, 400, 500);
        CHECK(Sorted(e, 200) && Permutation(e, 200));
    }
    {
        // Exactly 6, all equal: partition scans off both
        // ends, insertion no-ops.
        Elem e[6];
        for (int i = 0; i < 6; i++)
            e[i] = {static_cast<uint32>(i), 7};
        _rx_rxRadixExchangeSort(e, 6, 8, 4, 0, 7);
        CHECK(Sorted(e, 6) && Permutation(e, 6));
    }
    {
        // Keys share a bit above msbit(keyHi); global min
        // inside first 5, so the sentinel still holds.
        Elem e[] = {{0, 0x105}, {1, 0x101}, {2, 0x109},
                    {3, 0x103}, {4, 0x107}, {5, 0x102},
                    {6, 0x108}, {7, 0x104}};
        _rx_rxRadixExchangeSort(e, 8, 8, 4, 0, 0xF);
        CHECK(Sorted(e, 8) && Permutation(e, 8));
    }
    {
        // keyHi = 1: single partitioning bit.
        Elem e[] = {{0, 1}, {1, 0}, {2, 1}, {3, 0},
                    {4, 1}, {5, 0}, {6, 1}};
        _rx_rxRadixExchangeSort(e, 7, 8, 4, 0, 1);
        CHECK(Sorted(e, 7) && Permutation(e, 7));
    }

    // ---- elementSize 4 (key only, offset 0) ----
    {
        uint32 k[] = {9, 3, 7, 3, 1, 8, 2, 6};
        _rx_rxRadixExchangeSort(k, 8, 4, 0, 0, 9);
        for (int i = 1; i < 8; i++)
            CHECK(k[i - 1] <= k[i]);
        uint32 k2[] = {9, 3, 7, 3, 1};
        _rxSelectionSort(k2, 5, 4, 0, 0, 9);
        for (int i = 1; i < 5; i++)
            CHECK(k2[i - 1] <= k2[i]);
    }

    // ---- Trailing bytes (elementSize % 4) never move --
    {
        // 9-byte elements: key+payload swap, tail stays
        // in its slot.
        struct __attribute__((packed)) Odd {
            uint32 key;
            uint32 payload;
            uint8 tail;
        };
        Odd e[] = {{3, 0, 0xA0}, {1, 1, 0xA1}, {2, 2, 0xA2},
                   {0, 3, 0xA3}, {5, 4, 0xA4}, {4, 5, 0xA5},
                   {6, 6, 0xA6}};
        _rx_rxRadixExchangeSort(e, 7, 9, 0, 0, 6);
        for (int i = 0; i < 7; i++) {
            CHECK(e[i].key == static_cast<uint32>(i));
            CHECK(e[i].tail == 0xA0 + i); // slot-bound
        }
        Odd f[] = {{2, 0, 0xB0}, {0, 1, 0xB1}, {1, 2, 0xB2}};
        _rxSelectionSort(f, 3, 9, 0, 0, 2);
        for (int i = 0; i < 3; i++) {
            CHECK(f[i].key == static_cast<uint32>(i));
            CHECK(f[i].tail == 0xB0 + i);
        }
    }

    if (failures == 0)
        std::printf("test_p2_resort: all checks passed\n");
    return failures ? 1 : 0;
}
