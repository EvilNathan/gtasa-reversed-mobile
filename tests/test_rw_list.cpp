// Host tests for RwList (balist.cpp). No device, no game
// process. Externals used by RwList.cpp (_rwerror, RwErrorSet,
// RwEngineInstance) are not yet reversed (unmapped in the
// ledger), so their fakes here are strong; no
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwList.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake engine allocation table ---------------------------------
static bool g_failMalloc = false;
static int g_failMallocAtCall = -1; // absolute g_mallocCalls value
static bool g_failRealloc = false;
static int g_mallocCalls = 0, g_freeCalls = 0, g_reallocCalls = 0;
static uint32 g_lastHint = 0;
static uint32 g_lastSize = 0;

static void* FakeMalloc(uint32 size, uint32 hint) {
    ++g_mallocCalls;
    g_lastSize = size;
    g_lastHint = hint;
    if (g_failMalloc || g_mallocCalls == g_failMallocAtCall)
        return nullptr;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: hint field must stay so
    return p;
}
static void FakeFree(void* ptr) {
    ++g_freeCalls;
    std::free(ptr);
}
static void* FakeRealloc(void* ptr, uint32 size, uint32 hint) {
    ++g_reallocCalls;
    g_lastSize = size;
    g_lastHint = hint;
    if (g_failRealloc)
        return nullptr;
    return std::realloc(ptr, size);
}

alignas(16) static char g_engineBlock[0x300];
extern "C" {
void* RwEngineInstance = g_engineBlock;
}

// ---- fake baerr ----------------------------------------------------
struct RwError {
    int32 pluginID;
    int32 errorCode;
};
static int32 g_errorCode = 0, g_errorArg = 0;
static int g_errorSetCalls = 0;
static RwError g_lastError = {-1, -1};

int32 _rwerror(int32 code, ...) {
    std::va_list ap;
    va_start(ap, code);
    g_errorCode = code;
    g_errorArg = va_arg(ap, int32);
    va_end(ap);
    return code + 7; // distinguishable errorCode
}
void RwErrorSet(RwError* error) {
    ++g_errorSetCalls;
    g_lastError = *error;
}

int main() {
    auto setFn = [](int32 offset, void* fn) {
        *reinterpret_cast<void**>(g_engineBlock + offset) = fn;
    };
    setFn(0x248, reinterpret_cast<void*>(&FakeMalloc));
    setFn(0x250, reinterpret_cast<void*>(&FakeFree));
    setFn(0x258, reinterpret_cast<void*>(&FakeRealloc));

    // Create: capacity 20, hint forwarded but never stored.
    RwSList* list = _rwSListCreate(8, 0x30000);
    CHECK(list != nullptr);
    CHECK(list->numEntries == 0);
    CHECK(list->numAllocated == 20);
    CHECK(list->entrySize == 8);
    CHECK(list->array != nullptr);
    CHECK(g_lastSize == 160 && g_lastHint == 0x30000);
    CHECK(list->hint == 0xABABABABu); // quirk: uninitialized
    CHECK(_rwSListGetNumEntries(list) == 0);
    CHECK(_rwSListGetArray(list) == nullptr); // empty -> null
    CHECK(_rwSListGetBegin(list) ==
          reinterpret_cast<void**>(list->array));
    CHECK(_rwSListGetEnd(list) == _rwSListGetBegin(list));

    // Fill to capacity without realloc, then grow 20 -> 25.
    for (int i = 0; i < 20; ++i) {
        void** e = _rwSListGetNewEntry(list, 0x1111);
        CHECK(e == _rwSListGetEntry(list, i));
        *reinterpret_cast<int64*>(e) = i * 10;
    }
    CHECK(g_reallocCalls == 0);
    CHECK(_rwSListGetNumEntries(list) == 20);
    CHECK(_rwSListGetArray(list) == _rwSListGetBegin(list));
    void** e20 = _rwSListGetNewEntry(list, 0x2222);
    CHECK(g_reallocCalls == 1);
    CHECK(list->numAllocated == 25);
    CHECK(g_lastSize == 200 && g_lastHint == 0x2222);
    *reinterpret_cast<int64*>(e20) = 200;
    CHECK(*reinterpret_cast<int64*>(_rwSListGetEntry(list, 0)) == 0);
    CHECK(*reinterpret_cast<int64*>(_rwSListGetEntry(list, 19)) == 190);
    CHECK(reinterpret_cast<uint8*>(_rwSListGetEnd(list)) ==
          list->array + 8 * 21);

    // DestroyEntry shifts the tail down.
    CHECK(_rwSListDestroyEntry(list, 0) == 1);
    CHECK(list->numEntries == 20);
    CHECK(*reinterpret_cast<int64*>(_rwSListGetEntry(list, 0)) == 10);
    CHECK(*reinterpret_cast<int64*>(_rwSListGetEntry(list, 19)) == 200);
    // Last index: no shift, just decrement.
    CHECK(_rwSListDestroyEntry(list, 19) == 1);
    CHECK(list->numEntries == 19);
    CHECK(*reinterpret_cast<int64*>(_rwSListGetEntry(list, 18)) == 190);

    // DestroyEndEntries returns the truncated list pointer.
    RwBool r = _rwSListDestroyEndEntries(list, 9);
    CHECK(list->numEntries == 10);
    CHECK(r == static_cast<RwBool>(
                   reinterpret_cast<uintptr_t>(list) & 0xFFFFFFFFu));

    // GetNewEntries exact fit still grows (>= quirk):
    // 10 + 15 >= 25 -> capacity 25 + 15 + 7 = 47.
    void** bulk = _rwSListGetNewEntries(list, 15, 0x3333);
    CHECK(bulk == _rwSListGetEntry(list, 10));
    CHECK(list->numEntries == 25);
    CHECK(list->numAllocated == 47);
    CHECK(g_lastHint == 0x3333);
    // No growth when strictly inside capacity.
    const int reallocsBefore = g_reallocCalls;
    CHECK(_rwSListGetNewEntries(list, 5, 0) ==
          _rwSListGetEntry(list, 25));
    CHECK(g_reallocCalls == reallocsBefore);
    CHECK(list->numEntries == 30);

    // Empty + ReleaseArray no-op.
    _rwSListEmpty(list);
    CHECK(list->numEntries == 0 && list->numAllocated == 47);
    CHECK(_rwSListReleaseArray(list) == 1);
    CHECK(list->array != nullptr);

    // Realloc failure: error reported, list untouched.
    list->numEntries = list->numAllocated;
    g_failRealloc = true;
    const int errBefore = g_errorSetCalls;
    CHECK(_rwSListGetNewEntry(list, 0) == nullptr);
    CHECK(g_errorSetCalls == errBefore + 1);
    CHECK(g_errorCode == static_cast<int32>(0x80000013u));
    CHECK(g_errorArg == (47 + 12) * 8); // grown capacity * entrySize
    CHECK(g_lastError.pluginID == 0);
    CHECK(g_lastError.errorCode == g_errorCode + 7);
    CHECK(list->numAllocated == 47);
    g_failRealloc = false;

    // Destroy frees array + struct.
    const int freesBefore = g_freeCalls;
    CHECK(_rwSListDestroy(list) == 1);
    CHECK(g_freeCalls == freesBefore + 2);

    // Create malloc failure (struct).
    g_failMalloc = true;
    CHECK(_rwSListCreate(8, 0) == nullptr);
    CHECK(g_errorArg == 0x18);
    g_failMalloc = false;

    // Create array failure frees the struct, reports 20*entrySize.
    {
        const int freesBefore2 = g_freeCalls;
        g_failMallocAtCall = g_mallocCalls + 2; // second malloc
        CHECK(_rwSListCreate(8, 0) == nullptr);
        CHECK(g_errorArg == 20 * 8);
        CHECK(g_freeCalls == freesBefore2 + 1); // struct freed
        g_failMallocAtCall = -1;
    }

    // ToArray on non-empty hands over the array.
    RwSList* list2 = _rwSListCreate(4, 0);
    void** first = _rwSListGetNewEntry(list2, 0);
    *reinterpret_cast<int32*>(first) = 42;
    uint8* array = _rwSListToArray(list2);
    CHECK(array != nullptr);
    CHECK(*reinterpret_cast<int32*>(array) == 42);
    CHECK(_rwSListDestroyArray(array) == 1);

    // ToArray on empty frees array, returns null.
    RwSList* list3 = _rwSListCreate(4, 0);
    const int frees3 = g_freeCalls;
    CHECK(_rwSListToArray(list3) == nullptr);
    CHECK(g_freeCalls == frees3 + 2);

    // Destroy with numAllocated == 0 leaks array (quirk):
    // only the struct is freed.
    RwSList* list4 = _rwSListCreate(4, 0);
    uint8* leaked = list4->array;
    list4->numAllocated = 0;
    const int frees4 = g_freeCalls;
    CHECK(_rwSListDestroy(list4) == 1);
    CHECK(g_freeCalls == frees4 + 1);
    std::free(leaked);

    // DestroyEntry beyond the end just decrements (quirk).
    RwSList* list5 = _rwSListCreate(4, 0);
    _rwSListGetNewEntry(list5, 0);
    CHECK(_rwSListDestroyEntry(list5, 5) == 1);
    CHECK(list5->numEntries == 0);
    CHECK(_rwSListDestroyEntry(list5, 0) == 1);
    CHECK(list5->numEntries == -1);
    _rwSListDestroy(list5);

    if (failures == 0)
        std::printf("test_rw_list: all checks passed\n");
    return failures ? 1 : 0;
}
