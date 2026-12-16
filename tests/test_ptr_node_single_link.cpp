// Host tests for CPtrNodeSingleLink
// (source/game/Core/PtrNodeSingleLink.cpp). The only external
// is CPools::ms_pPtrNodeSingleLinkPool, already reversed in
// Core/Pools.cpp, so its definition here is weak and the real
// one wins when linked into gtarev. No libc/libm/std:: or
// global new/delete/vtable/typeinfo stubs. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly (0x4F27F0/0x4F2870), not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "game/Core/PtrNodeSingleLink.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// Weak definition of the already-reversed pool static
// (Core/Pools.cpp); tests point it at a fake pool and restore
// the original value afterwards.
__attribute__((weak)) CPtrNodeSingleLinkPool*
    CPools::ms_pPtrNodeSingleLinkPool = nullptr;

namespace {

constexpr int32 kSize = 4;
CPtrNodeSingleLink g_storage[kSize];
uint8 g_flags[kSize];
CPtrNodeSingleLinkPool g_pool;
CPtrNodeSingleLinkPool* g_savedPool = nullptr;

void SetupPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (int32 i = 0; i < kSize; ++i)
        g_flags[i] = 0x80; // free, generation 0
    g_pool.m_aStorage = g_storage;
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = kSize;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pPtrNodeSingleLinkPool = &g_pool;
}

void* Alloc(std::size_t size = sizeof(CPtrNodeSingleLink)) {
    return CPtrNodeSingleLink::operator new(size);
}

// Through a void* parameter so -Wfree-nonheap-object does not
// fire on the fake pool storage.
__attribute__((noinline)) void Delete(void* ptr) {
    CPtrNodeSingleLink::operator delete(ptr);
}

} // namespace

int main() {
    g_savedPool = CPools::ms_pPtrNodeSingleLinkPool;

    // Layout pinned by the header; restated at runtime.
    CHECK(sizeof(CPtrNodeSingleLink) == 0x10);
    CHECK(offsetof(CPtrNode, m_pVoid) == 0x0);
    CHECK(offsetof(CPtrNode, m_pNext) == 0x8);

    // Scan starts at m_nFreeIndex + 1: slot 0 is skipped on
    // the first allocation, generation bumps 0 -> 1 and the
    // free bit clears.
    SetupPool(0);
    CHECK(Alloc() == &g_storage[1]);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(g_flags[1] == 0x01);
    CHECK(g_flags[0] == 0x80);

    // Occupied slots are skipped; the size argument is
    // ignored.
    g_flags[2] = 0x05; // occupied, generation 5
    CHECK(Alloc(999) == &g_storage[3]);
    CHECK(g_pool.m_nFreeIndex == 3);
    CHECK(g_flags[2] == 0x05);
    CHECK(g_flags[3] == 0x01);

    // Wrapping past the end lands on slot 0.
    CHECK(Alloc() == &g_storage[0]);
    CHECK(g_pool.m_nFreeIndex == 0);
    CHECK(g_flags[0] == 0x01);

    // Generation wraps 127 -> 0, free bit stays clear.
    SetupPool(0);
    g_flags[1] = 0xFF; // free, generation 127
    CHECK(Alloc() == &g_storage[1]);
    CHECK(g_flags[1] == 0x00);

    // Full pool: wraps once, returns nullptr and leaves
    // m_nFreeIndex at 0 (quirk), flags untouched. The pool's
    // m_bDealWithNoMemory byte has no effect either way.
    for (bool deal : {false, true}) {
        SetupPool(1);
        g_pool.m_bDealWithNoMemory = deal;
        for (int32 i = 0; i < kSize; ++i)
            g_flags[i] = static_cast<uint8>(0x10 + i); // occupied
        CHECK(Alloc() == nullptr);
        CHECK(g_pool.m_nFreeIndex == 0);
        for (int32 i = 0; i < kSize; ++i)
            CHECK(g_flags[i] == static_cast<uint8>(0x10 + i));
    }

    // Delete sets the free bit, keeps the generation and the
    // node contents, and rewinds m_nFreeIndex only when it
    // was further along.
    SetupPool(3);
    g_flags[1] = 0x07; // occupied, generation 7
    g_storage[1].m_pVoid = &g_storage[2];
    g_storage[1].m_pNext = &g_storage[2];
    Delete(&g_storage[1]);
    CHECK(g_flags[1] == 0x87);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(g_storage[1].m_pVoid == &g_storage[2]);
    CHECK(g_storage[1].m_pNext == &g_storage[2]);

    // No rewind when m_nFreeIndex is already at or before
    // the freed slot; double delete is a no-op on the flag.
    g_pool.m_nFreeIndex = 0;
    Delete(&g_storage[1]);
    CHECK(g_flags[1] == 0x87);
    CHECK(g_pool.m_nFreeIndex == 0);

    // A just-freed slot is not handed out next: the scan
    // resumes after the rewound index.
    SetupPool(3);
    g_flags[2] = 0x03; // occupied
    Delete(&g_storage[2]);
    CHECK(g_pool.m_nFreeIndex == 2);
    CHECK(Alloc() == &g_storage[3]); // not slot 2
    CHECK(g_flags[2] == 0x83);

    CPools::ms_pPtrNodeSingleLinkPool = g_savedPool;
    if (failures == 0)
        std::printf("test_ptr_node_single_link: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
