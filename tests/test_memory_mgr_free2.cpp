// Host tests for MemoryMgrFree2 (mallocAlignPC/freeAlignPC).
// No stubs: the implementation calls libc malloc/free directly,
// exactly like the original. Null/invalid frees fault in the
// original (quirk) and are not exercised.
#undef NDEBUG
#include "../source/game/Core/MemoryMgrFree2.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    for (int align : {8, 16, 64, 256, 4096}) {
        void* p = mallocAlignPC(100, align);
        CHECK(p != nullptr);
        CHECK(reinterpret_cast<std::uintptr_t>(p) %
                  static_cast<std::uintptr_t>(align) ==
              0);
        std::memset(p, 0xA5, 100);
        for (int i = 0; i < 100; ++i)
            CHECK(static_cast<unsigned char*>(p)[i] == 0xA5);
        freeAlignPC(p);
    }
    // Distinct live allocations do not overlap in content.
    void* a = mallocAlignPC(64, 64);
    void* b = mallocAlignPC(64, 64);
    CHECK(a != b);
    std::memset(a, 0x11, 64);
    std::memset(b, 0x22, 64);
    CHECK(static_cast<unsigned char*>(a)[63] == 0x11);
    CHECK(static_cast<unsigned char*>(b)[63] == 0x22);
    freeAlignPC(a);
    freeAlignPC(b);
    // Zero size still returns an aligned, freeable pointer
    // (malloc(align) underneath).
    void* z = mallocAlignPC(0, 128);
    CHECK(z != nullptr);
    CHECK(reinterpret_cast<std::uintptr_t>(z) % 128 == 0);
    freeAlignPC(z);
    // Repeated alloc/free cycles stay consistent.
    for (int i = 0; i < 1000; ++i) {
        void* p = mallocAlignPC(i % 257, 32);
        CHECK(p != nullptr);
        CHECK(reinterpret_cast<std::uintptr_t>(p) % 32 == 0);
        freeAlignPC(p);
    }

    if (failures == 0)
        std::printf("test_memory_mgr_free2: all checks passed\n");
    return failures ? 1 : 0;
}
