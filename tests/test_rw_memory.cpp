// Host tests for RwMemory (bamemory.cpp). No device, no game
// process. RwEngineInstance is defined by RwTexture.cpp
// (already reversed) in the full build, so this standalone
// test provides it weak at the front and points it at a fake
// RwGlobals block. Everything else this TU needs is libc
// (malloc/free/realloc/memset/memcpy), which is not stubbed;
// the engine memory functions are the recording fakes below,
// installed through _rwMemoryOpen itself.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <vector>

#include "../source/game/Renderer/RwMemory.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: already reversed elsewhere -----------------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

// Fake RwGlobals (0x288, RwDevice.h layout): memoryFuncs at
// +0x248, memoryAlloc +0x268, memoryFree +0x270.
alignas(16) static char g_globals[0x288];
static RwMemoryFunctions& MemFuncs() {
    return *reinterpret_cast<RwMemoryFunctions*>(g_globals + 0x248);
}
static void InstallEngineSlots() {
    RwEngineInstance = g_globals;
    std::memset(g_globals, 0, sizeof(g_globals));
    *reinterpret_cast<void**>(g_globals + 0x268) =
        reinterpret_cast<void*>(&_rwFreeListAllocReal);
    *reinterpret_cast<void**>(g_globals + 0x270) =
        reinterpret_cast<void*>(&_rwFreeListFreeReal);
}

// ---- recording allocator, installed via _rwMemoryOpen ------------
static std::map<void*, size_t> g_live;
static int g_mallocCalls = 0;
static int g_freeCalls = 0;
static int g_failMallocAfter = -1; // fail the (n+1)-th malloc
static void* FakeMalloc(unsigned long size) {
    ++g_mallocCalls;
    if (g_failMallocAfter >= 0 && g_mallocCalls > g_failMallocAfter)
        return nullptr;
    void* p = std::malloc(size ? size : 1);
    if (p)
        g_live[p] = size;
    return p;
}
static void FakeFree(void* p) {
    ++g_freeCalls;
    if (p) {
        CHECK(g_live.erase(p) == 1); // double/foreign free
        std::free(p);
    }
}
static void* FakeRealloc(void* p, unsigned long size) {
    if (p)
        CHECK(g_live.erase(p) == 1);
    void* q = std::realloc(p, size ? size : 1);
    if (q)
        g_live[q] = size;
    return q;
}
static void* FakeCalloc(unsigned long n, unsigned long size) {
    void* p = FakeMalloc(n * size);
    if (p)
        std::memset(p, 0, n * size);
    return p;
}
static const RwMemoryFunctions kFakeFuncs = {FakeMalloc, FakeFree,
                                             FakeRealloc, FakeCalloc};

static void OpenFake() {
    InstallEngineSlots();
    g_live.clear();
    g_mallocCalls = 0;
    g_freeCalls = 0;
    g_failMallocAfter = -1;
    CHECK(_rwMemoryOpen(&kFakeFuncs) == 1);
    CHECK(RwOsGetMemoryInterface() == &MemFuncs());
    CHECK(MemFuncs().rwmalloc == FakeMalloc);
    CHECK(MemFuncs().rwfree == FakeFree);
    CHECK(MemFuncs().rwrealloc == FakeRealloc);
    CHECK(MemFuncs().rwcalloc == FakeCalloc);
}
static void CloseAndCheckNoLeaks() {
    _rwMemoryClose();
    CHECK(g_live.empty());
}

static std::vector<void*> g_seen;
static void Collect(void* entry, void* data) {
    CHECK(data == reinterpret_cast<void*>(0x1234));
    g_seen.push_back(entry);
}
struct FreeCtx {
    RwFreeList* freeList;
    int count;
};
static void CollectAndFree(void* entry, void* data) {
    auto* ctx = static_cast<FreeCtx*>(data);
    ++ctx->count;
    CHECK(_rwFreeListFreeReal(ctx->freeList, entry) ==
          ctx->freeList);
}

int main() {
    // ---- default memory functions (_rwMemoryOpen(nullptr)) -------
    InstallEngineSlots();
    CHECK(_rwMemoryOpen(nullptr) == 1);
    CHECK(MemFuncs().rwmalloc == std::malloc);
    CHECK(MemFuncs().rwfree == std::free);
    CHECK(MemFuncs().rwrealloc == std::realloc);
    CHECK(MemFuncs().rwcalloc != nullptr);
    {
        // FakeCalloc: zeroed, product unchecked.
        unsigned char* p = static_cast<unsigned char*>(
            MemFuncs().rwcalloc(4, 8));
        CHECK(p != nullptr);
        for (int i = 0; i < 32; ++i)
            CHECK(p[i] == 0);
        MemFuncs().rwfree(p);
    }
    {
        RwFreeList* fl = RwFreeListCreate(24, 4, 8);
        CHECK(fl != nullptr);
        void* e = _rwFreeListAllocReal(fl);
        CHECK(e != nullptr);
        CHECK(reinterpret_cast<uintptr_t>(e) % 8 == 0);
        CHECK(_rwFreeListFreeReal(fl, e) == fl);
        CHECK(RwFreeListDestroy(fl) == 1);
    }
    _rwMemoryClose();

    // ---- create / alloc / free / purge, storage struct -----------
    OpenFake();
    {
        static RwFreeList storage;
        RwFreeList* fl = RwFreeListCreateAndPreallocateSpace(
            13, 10, 8, 2, &storage);
        CHECK(fl == &storage);
        CHECK(fl->entrySize == 16);      // 13 rounded up to 8
        CHECK(fl->entriesPerBlock == 10);
        CHECK(fl->heapSize == 2);        // ((10+15)>>3) & ~1
        CHECK(fl->alignment == 8);
        CHECK(RwFreeListGetFlags(fl) == 3);
        RwFreeListSetFlags(fl, 0xFF);
        CHECK(RwFreeListGetFlags(fl) == 0xFF); // bit0 was already set
        CHECK(g_mallocCalls == 2);       // 2 preallocated blocks

        std::set<void*> entries;
        std::vector<void*> order;
        for (int i = 0; i < 20; ++i) {
            void* e = _rwFreeListAllocReal(fl);
            CHECK(e != nullptr);
            CHECK(reinterpret_cast<uintptr_t>(e) % 8 == 0);
            CHECK(entries.insert(e).second);
            order.push_back(e);
        }
        CHECK(g_mallocCalls == 2); // both blocks filled exactly
        void* extra = _rwFreeListAllocReal(fl); // third block
        CHECK(extra != nullptr);
        CHECK(g_mallocCalls == 3);
        order.push_back(extra);

        g_seen.clear();
        CHECK(RwFreeListForAllUsed(
                  fl, Collect, reinterpret_cast<void*>(0x1234)) == fl);
        CHECK(g_seen.size() == 21);
        CHECK(std::set<void*>(g_seen.begin(), g_seen.end()) ==
              std::set<void*>(order.begin(), order.end()));

        // Foreign entry: nullptr, nothing cleared.
        int stackVar = 0;
        CHECK(_rwFreeListFreeReal(fl, &stackVar) == nullptr);

        // Free everything: empty blocks are freed on the last
        // free of each block, except the final sole block.
        const int freesBefore = g_freeCalls;
        for (void* e : order)
            CHECK(_rwFreeListFreeReal(fl, e) == fl);
        CHECK(g_freeCalls == freesBefore + 2);
        CHECK(RwFreeListPurge(fl) == 0); // sole empty block kept

        // Reuse after free: first entry of the kept block.
        void* again = _rwFreeListAllocReal(fl);
        CHECK(again != nullptr);
        CHECK(_rwFreeListFreeReal(fl, again) == fl);
        CHECK(RwFreeListDestroy(fl) == 1);
    }
    CloseAndCheckNoLeaks();

    // ---- heap struct via master list, flags, alignment 0 ---------
    OpenFake();
    {
        RwFreeList* fl = RwFreeListCreate(10, 3, 0);
        CHECK(fl != nullptr);
        CHECK(fl->alignment == 4);   // 0 becomes 4
        CHECK(fl->entrySize == 12);  // 10 rounded up to 4
        CHECK(fl->heapSize == 2);    // ((3+15)>>3) & ~1
        CHECK(RwFreeListGetFlags(fl) == 2);
        RwFreeListSetFlags(fl, 1);   // bit0 masked out
        CHECK(RwFreeListGetFlags(fl) == 2);
        RwFreeListSetFlags(fl, 0x10);
        CHECK(RwFreeListGetFlags(fl) == 0x12);
        void* a = _rwFreeListAllocReal(fl);
        void* b = _rwFreeListAllocReal(fl);
        void* c = _rwFreeListAllocReal(fl);
        CHECK(a && b && c && a != b && b != c && a != c);
        CHECK(_rwFreeListFreeReal(fl, b) == fl);
        CHECK(_rwFreeListAllocReal(fl) == b); // hole reused
        CHECK(RwFreeListDestroy(fl) == 1);
    }
    CloseAndCheckNoLeaks();

    // ---- _rwFreeListEnable(0): no preallocation ------------------
    OpenFake();
    {
        _rwFreeListEnable(0);
        static RwFreeList storage;
        const int mallocsBefore = g_mallocCalls;
        RwFreeList* fl = RwFreeListCreateAndPreallocateSpace(
            16, 4, 4, 3, &storage);
        CHECK(fl == &storage);
        CHECK(g_mallocCalls == mallocsBefore); // blocks ignored
        void* e = _rwFreeListAllocReal(fl);    // grows on demand
        CHECK(e != nullptr);
        CHECK(g_mallocCalls == mallocsBefore + 1);
        _rwFreeListEnable(1);
        CHECK(RwFreeListDestroy(fl) == 1);
    }
    CloseAndCheckNoLeaks();

    // ---- purge keeps occupied + one block, purge-all total -------
    OpenFake();
    {
        static RwFreeList storageA, storageB;
        RwFreeList* a = RwFreeListCreateAndPreallocateSpace(
            16, 2, 4, 3, &storageA); // 3 empty blocks
        RwFreeList* b = RwFreeListCreateAndPreallocateSpace(
            32, 2, 4, 2, &storageB); // 2 empty blocks
        CHECK(a && b);
        // a: purge frees 2 of 3 empty blocks -> 16*2.
        // b: purge frees 1 of 2 -> 32*1. Total 64.
        CHECK(RwFreeListPurgeAllFreeLists() == 64);
        CHECK(RwFreeListPurge(a) == 0);
        void* e = _rwFreeListAllocReal(a);
        CHECK(e != nullptr);
        CHECK(RwFreeListPurge(a) == 0); // occupied sole block
        CHECK(RwFreeListDestroy(a) == 1);
        CHECK(RwFreeListDestroy(b) == 1);
    }
    CloseAndCheckNoLeaks();

    // ---- callback may free entries (bitmap copy) -----------------
    OpenFake();
    {
        RwFreeList* fl = RwFreeListCreate(16, 4, 4);
        CHECK(fl != nullptr);
        for (int i = 0; i < 6; ++i)
            CHECK(_rwFreeListAllocReal(fl) != nullptr);
        FreeCtx ctx = {fl, 0};
        CHECK(RwFreeListForAllUsed(fl, CollectAndFree, &ctx) == fl);
        CHECK(ctx.count == 6);
        g_seen.clear();
        CHECK(RwFreeListForAllUsed(
                  fl, Collect, reinterpret_cast<void*>(0x1234)) == fl);
        CHECK(g_seen.empty());
        CHECK(RwFreeListDestroy(fl) == 1);
    }
    CloseAndCheckNoLeaks();

    // ---- allocation failures --------------------------------------
    OpenFake();
    {
        static RwFreeList storage;
        // Second preallocated block fails: create returns
        // nullptr, first block purged, storage not registered
        // (close below must not destroy it again).
        g_failMallocAfter = g_mallocCalls + 1;
        CHECK(RwFreeListCreateAndPreallocateSpace(
                  16, 4, 4, 2, &storage) == nullptr);
        g_failMallocAfter = -1;
        CHECK(g_live.empty());

        RwFreeList* fl = RwFreeListCreate(16, 2, 4);
        CHECK(fl != nullptr);
        void* e1 = _rwFreeListAllocReal(fl);
        void* e2 = _rwFreeListAllocReal(fl);
        CHECK(e1 && e2);
        g_failMallocAfter = g_mallocCalls; // next malloc fails
        CHECK(_rwFreeListAllocReal(fl) == nullptr); // new block
        CHECK(RwFreeListForAllUsed(
                  fl, Collect, reinterpret_cast<void*>(0x1234)) ==
              nullptr); // bitmap copy
        g_failMallocAfter = -1;
        CHECK(RwFreeListDestroy(fl) == 1);
    }
    CloseAndCheckNoLeaks();

    // ---- close destroys registered lists, reopen works -----------
    OpenFake();
    {
        RwFreeList* a = RwFreeListCreate(16, 4, 4);
        RwFreeList* b = RwFreeListCreate(32, 4, 4);
        CHECK(a && b);
        CHECK(_rwFreeListAllocReal(a) != nullptr);
        CHECK(_rwFreeListAllocReal(b) != nullptr);
    }
    CloseAndCheckNoLeaks(); // both lists + master destroyed
    OpenFake();
    {
        RwFreeList* fl = RwFreeListCreate(16, 4, 4);
        CHECK(fl != nullptr);
        CHECK(_rwFreeListAllocReal(fl) != nullptr);
    }
    CloseAndCheckNoLeaks();

    if (failures == 0)
        std::printf("test_rw_memory: all checks passed\n");
    return failures ? 1 : 0;
}
