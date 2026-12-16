// Host tests for FxMemoryPool_c (Fx/FxMemoryPool.cpp). No device,
// no game process. CMemoryMgr::Malloc/Free are already reversed
// elsewhere, so they are stubbed weak at the front (out-of-line);
// no libc/std::/new/delete or vtable/typeinfo stubs.
#undef NDEBUG
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Fx/FxMemoryPool.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: CMemoryMgr, already reversed elsewhere ----
static bool mallocFails = false;
static unsigned long lastMallocSize = 0;
static int freeCalls = 0;
static void* lastFreed = nullptr;

__attribute__((weak)) void* CMemoryMgr::Malloc(unsigned long size) {
    lastMallocSize = size;
    if (mallocFails)
        return nullptr;
    void* p = std::malloc(size);
    if (p)
        std::memset(p, 0xA5, size); // prove Init zeroes it
    return p;
}

__attribute__((weak)) void CMemoryMgr::Free(void* ptr) {
    ++freeCalls;
    lastFreed = ptr;
    std::free(ptr);
}

int main() {
    // Init success: fixed 0x80000, zeroed, currByte reset.
    {
        FxMemoryPool_c pool;
        pool.m_pMem = nullptr;
        pool.m_size = 7;
        pool.m_currByte = 123;
        CHECK(pool.Init() == 1);
        CHECK(lastMallocSize == 0x80000);
        CHECK(pool.m_size == 0x80000);
        CHECK(pool.m_currByte == 0);
        CHECK(pool.m_pMem != nullptr);
        bool zeroed = true;
        for (uint32 i = 0; i < pool.m_size; ++i)
            zeroed = zeroed && pool.m_pMem[i] == 0;
        CHECK(zeroed);

        // Bump allocation + alignment of the offset.
        uint8* a = pool.GetMem(3, 4);
        CHECK(a == pool.m_pMem);
        CHECK(pool.m_currByte == 3);
        uint8* b = pool.GetMem(5, 4); // 3 -> aligned to 4
        CHECK(b == pool.m_pMem + 4);
        CHECK(pool.m_currByte == 9);
        uint8* c = pool.GetMem(1, 1); // already aligned
        CHECK(c == pool.m_pMem + 9);
        CHECK(pool.m_currByte == 10);
        uint8* d = pool.GetMem(0, 16); // 10 -> 16, size 0
        CHECK(d == pool.m_pMem + 16);
        CHECK(pool.m_currByte == 16);
        // align == 0 quirk: nonzero currByte resets to 0.
        uint8* e = pool.GetMem(8, 0);
        CHECK(e == pool.m_pMem);
        CHECK(pool.m_currByte == 8);
        // align == 0 at offset 0: remainder 0, no reset needed.
        pool.Reset();
        CHECK(pool.m_currByte == 0);
        CHECK(pool.GetMem(4, 0) == pool.m_pMem);
        CHECK(pool.m_currByte == 4);
        // No bounds check: past-the-end pointer is handed out
        // (compared, never dereferenced).
        pool.m_currByte = pool.m_size;
        CHECK(pool.GetMem(16, 4) == pool.m_pMem + pool.m_size);
        CHECK(pool.m_currByte == pool.m_size + 16);
        // Negative size wraps in uint32.
        pool.Reset();
        CHECK(pool.GetMem(-4, 4) == pool.m_pMem);
        CHECK(pool.m_currByte == 0xFFFFFFFCu);

        // Optimise is a no-op; Exit frees but does not clear.
        pool.Optimise();
        CHECK(pool.m_currByte == 0xFFFFFFFCu);
        uint8* buf = pool.m_pMem;
        const int freesBefore = freeCalls;
        pool.Exit();
        CHECK(freeCalls == freesBefore + 1);
        CHECK(lastFreed == buf);
        CHECK(pool.m_pMem == buf); // quirk: not cleared
        pool.m_pMem = nullptr;     // avoid the double-free quirk
    }

    // Init failure: returns 0, size/currByte already set.
    {
        FxMemoryPool_c pool;
        pool.m_currByte = 55;
        mallocFails = true;
        CHECK(pool.Init() == 0);
        mallocFails = false;
        CHECK(pool.m_pMem == nullptr);
        CHECK(pool.m_size == 0x80000);
        CHECK(pool.m_currByte == 0);
        // Exit on null buffer does not call Free.
        const int freesBefore = freeCalls;
        pool.Exit();
        CHECK(freeCalls == freesBefore);
    }

    // GetMem on a manually set buffer (no Init): pure offset math.
    {
        static uint8 backing[64];
        FxMemoryPool_c pool;
        pool.m_pMem = backing;
        pool.m_size = sizeof(backing);
        pool.m_currByte = 6;
        CHECK(pool.GetMem(2, 4) == backing + 8);
        CHECK(pool.m_currByte == 10);
        pool.Reset();
        CHECK(pool.m_currByte == 0);
        CHECK(pool.m_pMem == backing);
    }

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
