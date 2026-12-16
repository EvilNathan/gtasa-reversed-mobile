// Host tests for P2Heap (p2heap.cpp). No device, no game
// process. Engine memory/string funcs and _rwerror/RwErrorSet
// get strong recording fakes; no libc/libm/std:: stubs.
#undef NDEBUG
#include "../source/game/Renderer/P2Heap.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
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

// ---- engine block + fakes ----
alignas(16) static unsigned char g_engine[0x400];
void* RwEngineInstance = g_engine;

static uint64 g_mallocSizes[64];
static int g_numMallocs;
static int g_failMallocAt; // 1-based call index, 0 = never
static void* g_freed[64];
static int g_numFreed;
static bool g_failRealloc;
static bool g_moveRealloc;
static char g_sprintfBuf[256];
static int g_numSprintf;
static int32 g_errorCodeArg;
static uint64 g_errorSizeArg;
static int g_numRwError;
static RwError g_lastError;
static int g_numErrorSet;

static void* FakeMalloc(unsigned long size) {
    g_mallocSizes[g_numMallocs] = size;
    g_numMallocs++;
    if (g_failMallocAt == g_numMallocs)
        return nullptr;
    void* mem = std::malloc(size);
    std::memset(mem, 0xAB, size); // expose uninitialized pads
    return mem;
}
static void FakeFree(void* mem) {
    if (g_numFreed < 64)
        g_freed[g_numFreed++] = mem;
    std::free(mem);
}
static void* FakeRealloc(void* mem, unsigned long size) {
    if (g_failRealloc)
        return nullptr;
    if (g_moveRealloc && mem) {
        void* moved = std::malloc(size);
        std::memcpy(moved, mem, size < 0x200 ? size : 0x200);
        std::free(mem);
        return moved;
    }
    return std::realloc(mem, size);
}
static int32 FakeSprintf(char* buf, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int32 result = std::vsprintf(g_sprintfBuf, fmt, ap);
    va_end(ap);
    std::strcpy(buf, g_sprintfBuf);
    g_numSprintf++;
    return result;
}

int32 _rwerror(int32 code, ...) {
    va_list ap;
    va_start(ap, code);
    g_errorSizeArg = va_arg(ap, uint64);
    va_end(ap);
    g_errorCodeArg = code;
    g_numRwError++;
    return 0x1234;
}
void RwErrorSet(RwError* error) {
    g_lastError = *error;
    g_numErrorSet++;
}

template <typename T>
static T& At(int32 offset) {
    return *reinterpret_cast<T*>(g_engine + offset);
}
static void ResetFakes() {
    std::memset(g_engine, 0, sizeof(g_engine));
    At<void*>(0x1D0) = reinterpret_cast<void*>(&FakeSprintf);
    At<void*>(0x248) = reinterpret_cast<void*>(&FakeMalloc);
    At<void*>(0x250) = reinterpret_cast<void*>(&FakeFree);
    At<void*>(0x258) = reinterpret_cast<void*>(&FakeRealloc);
    g_numMallocs = 0;
    g_failMallocAt = 0;
    g_numFreed = 0;
    g_failRealloc = false;
    g_moveRealloc = false;
    g_numSprintf = 0;
    g_sprintfBuf[0] = 0;
    g_numRwError = 0;
    g_numErrorSet = 0;
}
static rxHeapBlockHeader* Hdr(void* block) {
    return reinterpret_cast<rxHeapBlockHeader*>(
        static_cast<char*>(block) - 0x30);
}

int main() {
    // ---- Create: minimum superblock, layout, pads ----
    ResetFakes();
    RxHeap* heap = RxHeapCreate(16);
    CHECK(heap != nullptr);
    CHECK(g_numMallocs == 2);
    CHECK(g_mallocSizes[0] == 0x30);
    CHECK(g_mallocSizes[1] == 0x400 + 0x97);
    CHECK(heap->superBlockSize == 0x400);
    CHECK(heap->dirty == 0);
    CHECK(heap->entriesAlloced == 32);
    CHECK(heap->entriesUsed == 1);
    CHECK(heap->head != nullptr && heap->head->next == nullptr);
    CHECK(heap->head->size == 0x400);
    CHECK(reinterpret_cast<uintptr_t>(heap->head->start) %
              128 ==
          0);
    CHECK(heap->headBlock ==
          reinterpret_cast<rxHeapBlockHeader*>(
              heap->head->start));
    {
        rxHeapBlockHeader* head = heap->headBlock;
        rxHeapBlockHeader* mid = head->next;
        rxHeapBlockHeader* tail = mid->next;
        CHECK(head->prev == nullptr && head->size == 0);
        CHECK(head->freeEntry == nullptr);
        CHECK(mid->prev == head && mid->size == 0x370);
        CHECK(mid->freeEntry == &heap->freeBlocks[0]);
        CHECK(heap->freeBlocks[0].size == 0x370);
        CHECK(heap->freeBlocks[0].ptr == mid);
        CHECK(tail->prev == mid && tail->next == nullptr);
        CHECK(tail->size == 0 && tail->freeEntry == nullptr);
        CHECK(reinterpret_cast<char*>(tail) ==
              static_cast<char*>(heap->head->start) + 0x400 -
                  0x30);
        // Pad quirk: tail pad = old head pad (0xAB fill),
        // head/mid pads untouched.
        CHECK(tail->pad[0] == 0xABABABABu);
        CHECK(head->pad[0] == 0xABABABABu);
        CHECK(mid->pad[0] == 0xABABABABu);
    }

    // ---- Alloc split + last-entry-first fit ----
    void* a = RxHeapAlloc(heap, 0x20);
    CHECK(heap->dirty == 1);
    CHECK(Hdr(a)->size == 0x20);
    CHECK(Hdr(a)->freeEntry == nullptr);
    CHECK(Hdr(a)->next->size == 0x320);
    CHECK(Hdr(a)->next->freeEntry == &heap->freeBlocks[0]);
    void* b = RxHeapAlloc(heap, 1); // rounds to 0x20
    CHECK(Hdr(b)->size == 0x20);
    CHECK(Hdr(b)->next->size == 0x2D0);
    RxHeapFree(heap, a); // neither neighbour free: new entry
    CHECK(heap->entriesUsed == 2);
    CHECK(Hdr(a)->freeEntry == &heap->freeBlocks[1]);
    CHECK(heap->freeBlocks[1].size == 0x20);
    void* a2 = RxHeapAlloc(heap, 0x20);
    CHECK(a2 == a); // last entry scanned first, exact fit
    CHECK(heap->entriesUsed == 1);
    CHECK(Hdr(a)->size == 0x20);

    // ---- Grow: new superblock, sprintf, chaining ----
    RxHeapFree(heap, a);
    rxHeapSuperBlockDescriptor* oldDesc = heap->head;
    void* big = RxHeapAlloc(heap, 0x300);
    CHECK(big != nullptr);
    CHECK(g_numSprintf == 1);
    CHECK(std::strcmp(g_sprintfBuf,
                      "Heap resized from 1024 to 2048 "
                      "bytes") == 0);
    CHECK(heap->head != oldDesc);
    CHECK(heap->head->next == oldDesc);
    // Remainder 0x370-0x300=0x70 <= 0xFF: whole block
    // handed out, size unchanged.
    CHECK(Hdr(big)->size == 0x370);
    CHECK(Hdr(big)->next->size == 0); // tail sentinel
    {
        // Old tail sentinel now links to the new head.
        rxHeapBlockHeader* oldTail =
            reinterpret_cast<rxHeapBlockHeader*>(
                static_cast<char*>(oldDesc->start) + 0x400 -
                0x30);
        CHECK(oldTail->next ==
              reinterpret_cast<rxHeapBlockHeader*>(
                  heap->head->start));
        CHECK(oldTail->next->prev == oldTail);
    }

    // ---- Reset: order head->next..tail, then head ----
    CHECK(_rxHeapReset(heap) == 1);
    CHECK(heap->dirty == 0);
    CHECK(heap->entriesUsed == 2);
    CHECK(heap->headBlock ==
          reinterpret_cast<rxHeapBlockHeader*>(
              oldDesc->start));
    CHECK(heap->freeBlocks[0].ptr ==
          heap->headBlock->next);
    CHECK(heap->freeBlocks[1].ptr->prev ==
          reinterpret_cast<rxHeapBlockHeader*>(
              heap->head->start));
    void* afterReset = RxHeapAlloc(heap, 0x20);
    CHECK(afterReset != nullptr);
    RxHeapDestroy(heap);
    CHECK(g_numFreed >= 4); // freeBlocks + 2 descs + heap
    RxHeapDestroy(nullptr); // no-op, no crash

    // ---- Create sizes and malloc failures (no RwError) ----
    ResetFakes();
    heap = RxHeapCreate(5000);
    CHECK(heap->superBlockSize == 5024);
    RxHeapDestroy(heap);
    ResetFakes();
    g_failMallocAt = 1;
    CHECK(RxHeapCreate(0x400) == nullptr);
    CHECK(g_numRwError == 0 && g_numFreed == 0);
    ResetFakes();
    g_failMallocAt = 2;
    CHECK(RxHeapCreate(0x400) == nullptr);
    CHECK(g_numRwError == 0 && g_numFreed == 1);
    // Reset entry failure inside Create: realloc fails with
    // no old array -> error set, desc+heap freed.
    ResetFakes();
    g_failRealloc = true;
    CHECK(RxHeapCreate(0x400) == nullptr);
    CHECK(g_numRwError == 1 && g_numErrorSet == 1);
    CHECK(g_errorCodeArg ==
          static_cast<int32>(0x80000013u));
    CHECK(g_errorSizeArg == 32 * 0x10);
    CHECK(g_lastError.pluginID == 0);
    CHECK(g_lastError.errorCode == 0x1234);
    CHECK(g_numFreed == 2);

    // ---- Free merge fwd + both ----
    ResetFakes();
    heap = RxHeapCreate(0x400);
    void* p1 = RxHeapAlloc(heap, 0x20);
    void* p2 = RxHeapAlloc(heap, 0x20);
    void* p3 = RxHeapAlloc(heap, 0x20);
    void* p4 = RxHeapAlloc(heap, 0x20);
    RxHeapFree(heap, p2);
    CHECK(heap->entriesUsed == 2);
    RxHeapFree(heap, p1); // mergeFwd into p2's entry
    CHECK(heap->entriesUsed == 2);
    CHECK(Hdr(p1)->size == 0x70);
    CHECK(Hdr(p1)->freeEntry->ptr == Hdr(p1));
    CHECK(Hdr(p1)->freeEntry->size == 0x70);
    CHECK(Hdr(p1)->next == Hdr(p3));
    RxHeapFree(heap, p4); // mergeFwd into the rest block
    uint32 usedBefore = heap->entriesUsed;
    RxHeapFree(heap, p3); // merge both sides
    CHECK(heap->entriesUsed == usedBefore - 1);
    CHECK(Hdr(p1)->size == 0x370);
    CHECK(Hdr(p1)->freeEntry->size == 0x370);
    CHECK(Hdr(p1)->next->next == nullptr); // tail sentinel
    RxHeapDestroy(heap);

    // ---- Free mergeBack only (hand-built headers) ----
    ResetFakes();
    heap = RxHeapCreate(0x400);
    {
        alignas(16) static unsigned char buf[0x200];
        rxHeapBlockHeader* prev =
            reinterpret_cast<rxHeapBlockHeader*>(buf);
        rxHeapBlockHeader* blk =
            reinterpret_cast<rxHeapBlockHeader*>(buf + 0x70);
        rxHeapBlockHeader* tail =
            reinterpret_cast<rxHeapBlockHeader*>(buf + 0xA0);
        rxHeapFreeBlock entry{0x40, 0, prev};
        heap->freeBlocks[0] = entry;
        heap->entriesUsed = 1;
        prev->prev = nullptr;
        prev->next = blk;
        prev->size = 0x40;
        prev->freeEntry = &heap->freeBlocks[0];
        blk->prev = prev;
        blk->next = tail;
        blk->size = 0x20;
        blk->freeEntry = nullptr;
        tail->prev = blk;
        tail->next = nullptr;
        tail->size = 0;
        tail->freeEntry = nullptr;
        RxHeapFree(heap, buf + 0x70 + 0x30);
        CHECK(prev->size == 0x40 + 0x20 + 0x30);
        CHECK(heap->freeBlocks[0].size == prev->size);
        CHECK(prev->next == tail && tail->prev == prev);
        CHECK(heap->entriesUsed == 1);
    }
    RxHeapDestroy(heap);

    // ---- Realloc: shrink / grow-in-place / absorb ----
    ResetFakes();
    heap = RxHeapCreate(0x400);
    void* r = RxHeapAlloc(heap, 0x200);
    std::memset(r, 0x5A, 0x200);
    void* r2 = RxHeapRealloc(heap, r, 0x1E0, 0);
    CHECK(r2 == r && Hdr(r)->size == 0x200); // shrink <=0xFF
    r2 = RxHeapRealloc(heap, r, 0x20, 0);    // big shrink
    CHECK(r2 == r && Hdr(r)->size == 0x20);
    CHECK(Hdr(r)->next->size == 0x200 - 0x20 - 0x30);
    CHECK(Hdr(r)->next->freeEntry != nullptr);
    // Grow back into the free rest, leaving > 0xFF: split.
    r2 = RxHeapRealloc(heap, r, 0x100, 0);
    CHECK(r2 == r && Hdr(r)->size == 0x100);
    CHECK(Hdr(r)->next->freeEntry != nullptr);
    // Grow leaving <= 0xFF: absorb whole rest, size grows
    // past the request.
    uint32 restSize = Hdr(r)->next->size;
    uint32 usedR = heap->entriesUsed;
    r2 = RxHeapRealloc(heap, r, 0x100 + restSize, 0);
    CHECK(r2 == r);
    CHECK(Hdr(r)->size == 0x100 + restSize + 0x30);
    CHECK(heap->entriesUsed == usedR - 1);
    RxHeapDestroy(heap);

    // ---- Realloc grow-copy (allowCopy=0 still copies) ----
    ResetFakes();
    heap = RxHeapCreate(0x400);
    void* c1 = RxHeapAlloc(heap, 0x40);
    void* c2 = RxHeapAlloc(heap, 0x40);
    std::memset(c1, 0xA5, 0x40);
    void* c3 = RxHeapRealloc(heap, c1, 0x80, 0);
    CHECK(c3 != nullptr && c3 != c1);
    CHECK(std::memcmp(c3, "\xA5\xA5\xA5\xA5", 4) == 0);
    CHECK(static_cast<unsigned char*>(c3)[0x3F] == 0xA5);
    CHECK(Hdr(c1)->freeEntry != nullptr); // old block freed
    CHECK(Hdr(c2)->freeEntry == nullptr);
    // Grow-copy alloc failure: error, null, old kept.
    heap->dirty = 0;
    g_failMallocAt = g_numMallocs + 1;
    void* c4 = RxHeapRealloc(heap, c2, 0x1000, 1);
    CHECK(c4 == nullptr);
    // Error set twice: once by RxHeapAlloc, once by
    // RxHeapRealloc (TERAMATI).
    CHECK(g_numRwError == 2);
    CHECK(g_errorSizeArg == 0x1000);
    CHECK(Hdr(c2)->freeEntry == nullptr);
    CHECK(heap->dirty == 0); // grow failure does not dirty
    RxHeapDestroy(heap);

    // ---- Alloc grow malloc failure ----
    ResetFakes();
    heap = RxHeapCreate(0x400);
    heap->dirty = 0;
    g_failMallocAt = g_numMallocs + 1;
    CHECK(RxHeapAlloc(heap, 0x1000) == nullptr);
    CHECK(g_numRwError == 1 && g_errorSizeArg == 0x1000);
    CHECK(heap->dirty == 0);
    RxHeapDestroy(heap);

    // ---- freeBlocks growth with moving realloc ----
    ResetFakes();
    heap = RxHeapCreate(0x400);
    {
        // Fill all 32 entries with dummy free headers, then
        // free an isolated block to force entry 33.
        alignas(16) static unsigned char dummies[32 * 0x30];
        alignas(16) static unsigned char iso[0xC0];
        for (int i = 0; i < 32; i++) {
            rxHeapBlockHeader* h =
                reinterpret_cast<rxHeapBlockHeader*>(
                    dummies + i * 0x30);
            h->freeEntry = &heap->freeBlocks[i];
            heap->freeBlocks[i].size = 0x20;
            heap->freeBlocks[i].ptr = h;
        }
        heap->entriesUsed = 32;
        rxHeapBlockHeader* isoHdr =
            reinterpret_cast<rxHeapBlockHeader*>(iso + 0x30);
        isoHdr->prev = nullptr;
        isoHdr->next = nullptr;
        isoHdr->size = 0x20;
        isoHdr->freeEntry = nullptr;
        rxHeapFreeBlock* oldArray = heap->freeBlocks;
        g_moveRealloc = true;
        RxHeapFree(heap, iso + 0x60);
        CHECK(heap->entriesAlloced == 64);
        CHECK(heap->entriesUsed == 33);
        CHECK(heap->freeBlocks != oldArray);
        for (int i = 0; i < 32; i++)
            CHECK(heap->freeBlocks[i].ptr->freeEntry ==
                  &heap->freeBlocks[i]);
        CHECK(isoHdr->freeEntry == &heap->freeBlocks[32]);
        CHECK(heap->freeBlocks[32].size == 0x20);
    }
    RxHeapDestroy(heap);

    // ---- Realloc-fail quirk: entry past capacity ----
    ResetFakes();
    heap = RxHeapCreate(0x400);
    {
        alignas(16) static unsigned char iso[0xC0];
        heap->entriesAlloced = 1;
        heap->entriesUsed = 1; // array really holds 32
        rxHeapBlockHeader* isoHdr =
            reinterpret_cast<rxHeapBlockHeader*>(iso + 0x30);
        isoHdr->prev = nullptr;
        isoHdr->next = nullptr;
        isoHdr->size = 0x20;
        isoHdr->freeEntry = nullptr;
        g_failRealloc = true;
        RxHeapFree(heap, iso + 0x60);
        CHECK(g_numRwError == 1);
        CHECK(g_errorSizeArg == 33 * 0x10);
        CHECK(heap->entriesAlloced == 1); // restored
        CHECK(heap->entriesUsed == 2);    // still handed out
        CHECK(isoHdr->freeEntry == &heap->freeBlocks[1]);
    }
    RxHeapDestroy(heap);

    if (failures == 0)
        std::printf("test_p2_heap: all checks passed\n");
    return failures ? 1 : 0;
}
