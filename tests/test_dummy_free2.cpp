// Host tests for IsDummyPointerValid /
// IsDummyPointerValid_NotInWorld (DummyFree2). No device.
// The only external, CPools::ms_pDummyPool (already reversed
// in Pools.cpp), is stubbed weak so the strong real
// definition wins if it is ever linked in. No CDummy is
// constructed (raw storage only), so no ctor/vtable stubs
// are needed and no vptr is asserted.
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Core/DummyFree2.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- weak stub: dummy pool pointer (Pools.cpp owns it) --------
__attribute__((weak)) CDummyPool* CPools::ms_pDummyPool = nullptr;

namespace {

constexpr int32 kSlots = 4;
// One extra slot of storage so the index == m_nSize quirk
// can be probed without leaving the array.
// Leading slot of padding so before-storage probes stay
// inside the array object.
alignas(CDummy) char g_raw[(kSlots + 3) * sizeof(CDummy)];
char* const g_storage = g_raw + sizeof(CDummy);
uint8 g_flags[kSlots + 2];
CDummyPool g_pool;

void ResetPool(int32 size) {
    std::memset(g_raw, 0, sizeof(g_raw));
    for (int32 i = 0; i < kSlots + 2; ++i)
        g_flags[i] = 0x80; // every slot FREE (bit 7 set)
    g_pool.m_aStorage = reinterpret_cast<CDummy*>(g_storage);
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = size;
    g_pool.m_nFreeIndex = 0;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pDummyPool = &g_pool;
}

CDummy* At(std::ptrdiff_t byteOffset) {
    return reinterpret_cast<CDummy*>(g_storage + byteOffset);
}

// Both variants must agree on every input (TERAMATI).
void CheckBoth(CDummy* dummy, bool expected) {
    CHECK(IsDummyPointerValid(dummy) == expected);
    CHECK(IsDummyPointerValid_NotInWorld(dummy) == expected);
}

} // namespace

int main() {
    CHECK(sizeof(CDummy) == 0x60);
    CHECK(sizeof(CDummyPool) == 0x20);

    // Null is false even with no pool at all (pool pointer
    // is dereferenced only after the null check).
    CPools::ms_pDummyPool = nullptr;
    CheckBoth(nullptr, false);

    ResetPool(kSlots);
    CheckBoth(nullptr, false);

    // Every real slot start is valid even though all slots
    // are flagged free (flags are never read: quirk).
    for (int32 i = 0; i < kSlots; ++i)
        CheckBoth(At(i * 0x60), true);

    // 32-byte window inside a slot: +0..+31 valid, +32..+95
    // rejected, next slot start valid again.
    CheckBoth(At(0x60 + 31), true);
    CheckBoth(At(0x60 + 32), false);
    CheckBoth(At(0x60 + 63), false);
    CheckBoth(At(0x60 + 64), false);
    CheckBoth(At(0x60 + 95), false);
    CheckBoth(At(0xC0), true);

    // Quirk: index == m_nSize (one past the end) is valid
    // within the window; the slot after that is not.
    CheckBoth(At(kSlots * 0x60), true);
    CheckBoth(At(kSlots * 0x60 + 31), true);
    CheckBoth(At(kSlots * 0x60 + 32), false);
    CheckBoth(At((kSlots + 1) * 0x60), false);

    // Before the storage: rejected.
    CheckBoth(At(-1), false);
    CheckBoth(At(-32), false);
    CheckBoth(At(-0x60), false);

    // Smaller pool: the == boundary moves with m_nSize.
    ResetPool(2);
    CheckBoth(At(0), true);
    CheckBoth(At(2 * 0x60), true);  // index == size
    CheckBoth(At(3 * 0x60), false);

    // Quirk: m_nSize == 0 still accepts slot 0 (0 <= 0).
    ResetPool(0);
    CheckBoth(At(0), true);
    CheckBoth(At(31), true);
    CheckBoth(At(0x60), false);

    if (failures == 0)
        std::printf("test_dummy_free2: OK\n");
    return failures ? 1 : 0;
}
