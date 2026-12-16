// Host tests for RwResource (baresour.cpp). No device, no game
// process. The not-yet-reversed externals (baerr.cpp
// _rwerror/RwErrorSet) and RwEngineInstance get strong fakes
// with the original names; engine malloc/free are recording
// fakes installed in the fake RwGlobals block.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Renderer/RwResource.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- strong fakes: not yet reversed ------------------------------
void* RwEngineInstance = nullptr;
static int32 g_errPlugin = -99;
static int32 g_errCode = 0, g_errCount = 0;
int32 _rwerror(int32 code, ...) {
    // The TU passes one int64 argument; read it back through a
    // second fake entry point is overkill — the code is what the
    // tests pin, the argument is checked via g_lastAllocSize.
    return code;
}
void RwErrorSet(RwError* error) {
    g_errPlugin = error->pluginID;
    g_errCode = error->errorCode;
    ++g_errCount;
}

static std::vector<unsigned long> g_allocSizes;
static std::vector<void*> g_freed;
static bool g_mallocFail = false;
static void* FakeMalloc(unsigned long size) {
    g_allocSizes.push_back(size);
    return g_mallocFail ? nullptr : std::malloc(size);
}
static void FakeFree(void* ptr) {
    g_freed.push_back(ptr);
    std::free(ptr);
}

static std::vector<RwResEntry*> g_notified;
static void Notify(RwResEntry* entry) { g_notified.push_back(entry); }

// ---- fake engine block -------------------------------------------
alignas(16) static uint8 g_engine[0x1000];
static const int32 kOffset = 0x400;
static RwGlobals* Engine() {
    return reinterpret_cast<RwGlobals*>(g_engine);
}
static rwResources& Res() {
    return reinterpret_cast<rwResourcesGlobals*>(g_engine + kOffset)
        ->res;
}
static void* const kInstance =
    reinterpret_cast<void*>(static_cast<uintptr_t>(0x1234));

static void Reset(uint32 arenaInitSize) {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    Engine()->memoryFuncs.rwmalloc = FakeMalloc;
    Engine()->memoryFuncs.rwfree = FakeFree;
    Engine()->resArenaInitSize = arenaInitSize;
    resourcesModule = {0, 0};
    g_allocSizes.clear();
    g_freed.clear();
    g_notified.clear();
    g_mallocFail = false;
    g_errPlugin = -99;
    g_errCode = 0;
    g_errCount = 0;
}

int main() {
    // SetArenaSize before open only seeds resArenaInitSize.
    Reset(1000);
    CHECK(RwResourcesSetArenaSize(500) == 1);
    CHECK(Engine()->resArenaInitSize == 500);

    // Open: instance returned verbatim, block located through
    // RwEngineInstance, memHeap untouched (poison survives).
    std::memset(g_engine + kOffset, 0xAB, sizeof(rwResources));
    CHECK(_rwResourcesOpen(kInstance, kOffset, 0x48) == kInstance);
    CHECK(resourcesModule.globalsOffset == kOffset);
    CHECK(resourcesModule.numInstances == 1);
    CHECK(RwResourcesGetArenaSize() == 500);
    CHECK(RwResourcesGetArenaUsage() == 0);
    CHECK(Res().currentSize == 0 && Res().reusageSize == 0);
    CHECK(Res().usedEntries == &Res().entriesA);
    CHECK(Res().freeEntries == &Res().entriesB);
    CHECK(Res().entriesA.link.next == &Res().entriesA.link);
    CHECK(Res().memHeap ==
          reinterpret_cast<void*>(static_cast<uintptr_t>(
              0xABABABABABABABABull)));

    // Allocate three entries; newest at the head of usedEntries.
    RwResEntry *a = nullptr, *b = nullptr, *c = nullptr;
    int ownerTag = 0;
    CHECK(RwResourcesAllocateResEntry(&ownerTag, &a, 100, Notify) == a);
    CHECK(RwResourcesAllocateResEntry(nullptr, &b, 200, Notify) == b);
    CHECK(RwResourcesAllocateResEntry(nullptr, &c, 50, nullptr) == c);
    CHECK(a && a->size == 100 && a->owner == &ownerTag);
    CHECK(a && a->ownerRef == &a && a->destroyNotify == Notify);
    CHECK(g_allocSizes.size() == 3 && g_allocSizes[0] == 100 + 0x30);
    CHECK(Res().currentSize == 350);
    CHECK(RwResourcesGetArenaUsage() == 350);
    CHECK(Res().usedEntries->link.next == &c->link);
    CHECK(Res().usedEntries->link.prev == &a->link);

    // Purge: everything becomes freeEntries, usedEntries empty,
    // usage drops to reusageSize (0), nothing freed.
    _rwResourcesPurge();
    CHECK(Res().freeEntries == &Res().entriesA);
    CHECK(Res().usedEntries == &Res().entriesB);
    CHECK(RwResourcesGetArenaUsage() == 0);
    CHECK(Res().currentSize == 350);
    CHECK(g_freed.empty() && g_notified.empty());

    // Allocate past maxSize: evict freeEntries tail first (a,
    // then b, oldest first) until 300 fits; ownerRefs cleared.
    RwResEntry* d = nullptr;
    RwResEntry* aPtr = a;
    RwResEntry* bPtr = b;
    CHECK(RwResourcesAllocateResEntry(nullptr, &d, 300, Notify) == d);
    CHECK(g_notified.size() == 2 && g_notified[0] == aPtr &&
          g_notified[1] == bPtr);
    CHECK(a == nullptr && b == nullptr);
    CHECK(Res().currentSize == 350); // 50 (c) + 300 (d)
    CHECK(Res().reusageSize == 0);         // free eviction: no reusage
    CHECK(RwResourcesGetArenaUsage() == 300); // only d is "used"

    // FreeResEntry: notify + ownerRef clear + currentSize charge.
    CHECK(RwResourcesFreeResEntry(d) == 1);
    CHECK(d == nullptr);
    CHECK(g_notified.size() == 3);
    CHECK(Res().currentSize == 50);

    // EmptyArena destroys the rest (c), resets lists and
    // reusageSize, but keeps the swapped free/used pointers.
    CHECK(RwResourcesEmptyArena() == 1);
    CHECK(c == nullptr);
    CHECK(Res().currentSize == 0 && Res().reusageSize == 0);
    CHECK(Res().entriesA.link.next == &Res().entriesA.link);
    CHECK(Res().entriesB.link.next == &Res().entriesB.link);
    CHECK(Res().freeEntries == &Res().entriesA); // not reset
    CHECK(Res().usedEntries == &Res().entriesB);

    // Eviction from usedEntries adds to reusageSize.
    RwResEntry *e = nullptr, *f = nullptr, *g = nullptr;
    RwResourcesAllocateResEntry(nullptr, &e, 200, Notify);
    RwResourcesAllocateResEntry(nullptr, &f, 200, Notify);
    RwResourcesAllocateResEntry(nullptr, &g, 200, Notify); // evicts e
    CHECK(e == nullptr);
    CHECK(Res().reusageSize == 200);
    CHECK(RwResourcesGetArenaUsage() == 200 + 400);
    CHECK(Res().currentSize == 400);

    // SetArenaSize shrink evicts (used tail f) without touching
    // reusageSize.
    CHECK(RwResourcesSetArenaSize(250) == 1);
    CHECK(f == nullptr);
    CHECK(Res().maxSize == 250 && Res().currentSize == 200);
    CHECK(Res().reusageSize == 200);

    // Impossible allocation: evicts everything, then reports
    // _rwerror(0xC, size), clears *resEntryPtr, returns null.
    RwResEntry* h = g;
    CHECK(RwResourcesAllocateResEntry(nullptr, &h, 1000, Notify) ==
          nullptr);
    CHECK(h == nullptr);
    CHECK(g == nullptr); // evicted along the way
    CHECK(g_errCount == 1 && g_errPlugin == 0 && g_errCode == 0xC);
    CHECK(Res().currentSize == 0);

    // Engine malloc failure: _rwerror(0x80000013, size+0x30) and
    // *resEntryPtr is NOT cleared (quirk).
    g_mallocFail = true;
    RwResEntry* sentinel =
        reinterpret_cast<RwResEntry*>(static_cast<uintptr_t>(0x777));
    RwResEntry* i = sentinel;
    CHECK(RwResourcesAllocateResEntry(nullptr, &i, 10, Notify) ==
          nullptr);
    CHECK(i == sentinel);
    CHECK(g_errCount == 2 && g_errPlugin == 0 &&
          g_errCode == static_cast<int32>(0x80000013u));
    CHECK(g_allocSizes.back() == 10 + 0x30);
    g_mallocFail = false;

    // Signed compare quirk: size 0xFFFFFFFF is maxSize -1, so
    // even an empty arena is "over" and SetArenaSize fails.
    CHECK(RwResourcesSetArenaSize(0xFFFFFFFFu) == 0);
    CHECK(Res().maxSize == -1);
    CHECK(RwResourcesSetArenaSize(500) == 1);

    // link.next == null quirk: freed without the currentSize
    // decrement (and without unlinking).
    RwResEntry* j = nullptr;
    RwResourcesAllocateResEntry(nullptr, &j, 40, nullptr);
    CHECK(Res().currentSize == 40);
    j->link.next = nullptr;
    CHECK(RwResourcesFreeResEntry(j) == 1);
    CHECK(j == nullptr);
    CHECK(Res().currentSize == 40); // not charged back
    Res().currentSize = 0;
    Res().usedEntries->link.next = &Res().usedEntries->link;
    Res().usedEntries->link.prev = &Res().usedEntries->link;

    // Close empties the arena, drops numInstances, returns the
    // instance argument.
    RwResEntry* k = nullptr;
    RwResourcesAllocateResEntry(nullptr, &k, 10, Notify);
    CHECK(_rwResourcesClose(kInstance, kOffset, 0x48) == kInstance);
    CHECK(k == nullptr);
    CHECK(resourcesModule.numInstances == 0);
    CHECK(Res().currentSize == 0);

    if (failures == 0)
        std::printf("test_rw_resource: all checks passed\n");
    return failures ? 1 : 0;
}
