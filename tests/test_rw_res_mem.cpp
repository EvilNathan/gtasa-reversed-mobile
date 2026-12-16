// Host tests for RwResMem (resmem.cpp). No device, no game
// process, no external stubs (only libc memset/memcpy via the
// TU itself).
#undef NDEBUG
#include "../source/game/Renderer/RwResMem.h"

#include <cassert>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

alignas(32) static uint8 g_arena[8192];
static RwResHeap* Heap() { return reinterpret_cast<RwResHeap*>(g_arena); }
static RwResHeapBlock* BlockOf(void* p) {
    return reinterpret_cast<RwResHeapBlock*>(static_cast<uint8*>(p) - 0x30);
}
static void Stats(uint32 s[6]) {
    CHECK(_rwResHeapGetStats(g_arena, &s[0], &s[1], &s[2], &s[3], &s[4],
                             &s[5]) == 1);
}

int main() {
    uint32 s[6];

    // Init too small: signed < 0x20 payload fails, heap untouched.
    std::memset(g_arena, 0xAB, sizeof(g_arena));
    CHECK(_rwResHeapInit(g_arena, 64) == 0);
    CHECK(g_arena[0] == 0xAB);
    // Exact minimum: first block at +32, end aligned down;
    // size 128 -> payload 128-48-32 = 48.
    CHECK(_rwResHeapInit(g_arena, 128) == 1);
    CHECK(Heap()->first == Heap()->firstFree);
    CHECK(reinterpret_cast<uint8*>(Heap()->first) == g_arena + 32);
    CHECK(Heap()->first->size == 48 && Heap()->first->used == 0);
    CHECK(Heap()->first->next == nullptr && Heap()->first->prev == nullptr);
    CHECK(Heap()->first->heap == Heap());
    CHECK(_rwResHeapClose(g_arena) == 1);
    CHECK(_rwResHeapClose(nullptr) == 1);

    // Unaligned arena: first block aligned up to 32.
    CHECK(_rwResHeapInit(g_arena + 8, 1024) == 1);
    CHECK(reinterpret_cast<uint8*>(Heap()->first) ==
          reinterpret_cast<uint8*>(reinterpret_cast<RwResHeap*>(g_arena + 8)
                                       ->first));
    auto* h2 = reinterpret_cast<RwResHeap*>(g_arena + 8);
    CHECK(reinterpret_cast<uint8*>(h2->first) == g_arena + 32);

    // Fresh 8192 heap: payload 8192-48-32 = 8112.
    CHECK(_rwResHeapInit(g_arena, sizeof(g_arena)) == 1);
    Stats(s);
    CHECK(s[0] == 0 && s[1] == 8112 && s[2] == 0 && s[3] == 8112);
    CHECK(s[4] == 0xFFFFFFFFu && s[5] == 8112);

    // Alloc rounds to 32, splits, payload at block+0x30.
    void* a = _rwResHeapAlloc(g_arena, 100); // need 128
    CHECK(a == g_arena + 32 + 0x30);
    CHECK(BlockOf(a)->size == 128 && BlockOf(a)->used == 1);
    CHECK(Heap()->firstFree == BlockOf(a)->next);
    CHECK(Heap()->firstFree->size == 8112 - 128 - 0x30);
    void* b = _rwResHeapAlloc(g_arena, 32);
    void* c = _rwResHeapAlloc(g_arena, 64);
    CHECK(b && c && b != a && c != b);
    std::memset(a, 0xA1, 128);
    std::memset(b, 0xB2, 32);
    std::memset(c, 0xC3, 64);

    // Free middle, best-fit picks the exact hole over the tail.
    _rwResHeapFree(b);
    CHECK(Heap()->firstFree == BlockOf(b));
    void* d = _rwResHeapAlloc(g_arena, 1); // need 32, exact fit, no split
    CHECK(d == b);
    CHECK(BlockOf(d)->size == 32);

    // Calloc zeroes; product wraps in 32 bits (0x40000001*4 = 4).
    void* e = _rwResHeapCalloc(g_arena, 4, 16); // 64
    CHECK(e && BlockOf(e)->size == 64);
    for (int i = 0; i < 64; ++i) CHECK(static_cast<uint8*>(e)[i] == 0);
    void* w = _rwResHeapCalloc(g_arena, 0x40000001u, 4);
    CHECK(w && BlockOf(w)->size == 32);
    // Oversize alloc/calloc fail without side effects.
    CHECK(_rwResHeapAlloc(g_arena, 0x100000) == nullptr);
    // 0x10000*0x10000 wraps to 0: calloc succeeds with size 0.
    void* wrap0 = _rwResHeapCalloc(g_arena, 0x10000, 0x10000);
    CHECK(wrap0 && BlockOf(wrap0)->size == 0);
    _rwResHeapFree(wrap0);

    // Alloc(0): zero-size used block, still splits the tail.
    void* z = _rwResHeapAlloc(g_arena, 0);
    CHECK(z && BlockOf(z)->size == 0 && BlockOf(z)->used == 1);
    _rwResHeapFree(z);
    _rwResHeapFree(w);
    _rwResHeapFree(e);

    // Realloc shrink: split only when old > need + 0x40.
    void* r = _rwResHeapRealloc(a, 96); // 128 -> 96, 128 !> 160: no split
    CHECK(r == a && BlockOf(a)->size == 128);
    r = _rwResHeapRealloc(a, 32); // 128 > 96: split, remainder merges
    CHECK(r == a && BlockOf(a)->size == 32); // with free successor? no:
    // successor d is used, so remainder is its own free block.
    CHECK(BlockOf(a)->next->used == 0);
    CHECK(BlockOf(a)->next->size == 128 - 32 - 0x30);
    CHECK(Heap()->firstFree == BlockOf(a)->next);
    CHECK(static_cast<uint8*>(a)[0] == 0xA1);

    // Realloc grow into free successor, splitting its tail.
    _rwResHeapFree(d); // merges with remainder before it
    uint32 freeBefore = BlockOf(a)->next->size;
    r = _rwResHeapRealloc(a, 128); // delta 96, avail 176 > delta+0x40
    CHECK(r == a && BlockOf(a)->size == 128);
    CHECK(BlockOf(a)->next->used == 0);
    CHECK(BlockOf(a)->next->size == freeBefore + 0x30 - 96 - 0x30);
    CHECK(Heap()->firstFree == BlockOf(a)->next);

    // Realloc grow consuming successor whole (slack kept in size):
    // craft via shrink/grow around c. Free c first (merges tail).
    _rwResHeapFree(c);
    uint32 tailSize = BlockOf(a)->next->size; // one big free block
    uint32 growNeed = 128 + tailSize + 0x30 - 32; // delta = avail-32
    r = _rwResHeapRealloc(a, growNeed);
    CHECK(r == a);
    CHECK(BlockOf(a)->size == 128 + tailSize + 0x30); // slack included
    CHECK(BlockOf(a)->next == nullptr);
    CHECK(Heap()->firstFree == nullptr);
    CHECK(_rwResHeapAlloc(g_arena, 32) == nullptr); // firstFree null
    // Realloc grow with nowhere to go: null, old block untouched.
    CHECK(_rwResHeapRealloc(a, growNeed + 4096) == nullptr);
    CHECK(BlockOf(a)->used == 1);
    CHECK(static_cast<uint8*>(a)[0] == 0xA1);
    // Realloc(ptr, 0) shrinks in place, does not free.
    r = _rwResHeapRealloc(a, 0);
    CHECK(r == a && BlockOf(a)->size == 0 && BlockOf(a)->used == 1);
    _rwResHeapFree(a); // coalesces everything back
    Stats(s);
    CHECK(s[0] == 0 && s[1] == 8112 && s[3] == 8112 && s[5] == 8112);
    CHECK(Heap()->first->next == nullptr);
    CHECK(Heap()->firstFree == Heap()->first);

    // Realloc copy path: successor used, data preserved.
    void* p = _rwResHeapAlloc(g_arena, 64);
    void* q = _rwResHeapAlloc(g_arena, 64);
    std::memset(p, 0x5A, 64);
    void* p2 = _rwResHeapRealloc(p, 512);
    CHECK(p2 && p2 != p && BlockOf(p2)->size == 512);
    for (int i = 0; i < 64; ++i) CHECK(static_cast<uint8*>(p2)[i] == 0x5A);
    CHECK(BlockOf(p)->used == 0); // old freed (merged with head hole)
    _rwResHeapFree(q);
    _rwResHeapFree(p2);
    Stats(s);
    CHECK(s[0] == 0 && s[1] == 8112);

    // Stats with a mix: used 32 + 96, free holes known.
    void* m1 = _rwResHeapAlloc(g_arena, 32);
    void* m2 = _rwResHeapAlloc(g_arena, 96);
    void* m3 = _rwResHeapAlloc(g_arena, 32);
    _rwResHeapFree(m2);
    Stats(s);
    CHECK(s[0] == 64 && s[2] == 32 && s[4] == 32);
    CHECK(s[1] == 96 + (8112 - 32 - 0x30 - 96 - 0x30 - 32 - 0x30));
    CHECK(s[5] == 96);
    _rwResHeapFree(m1);
    _rwResHeapFree(m3);
    Stats(s);
    CHECK(s[0] == 0 && s[1] == 8112 && Heap()->first->next == nullptr);

    if (failures == 0)
        std::printf("test_rw_res_mem: all checks passed\n");
    return failures ? 1 : 0;
}
