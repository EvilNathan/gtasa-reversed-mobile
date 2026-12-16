// Host tests for CPointRoute (source/game/Task/PointRoute.cpp).
// The already-reversed dependency CPools::ms_pPointRoutePool
// (Pools.cpp) is stubbed weak below, first and out-of-line,
// so the strong real definition wins if it is ever linked
// in. Reversed != verified.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>

#include "game/Task/PointRoute.h"

#define CHECK(cond) assert(cond)

#define WEAK __attribute__((weak))

// --- weak stub: point-route pool pointer (Pools.cpp owns it) --
WEAK CPointRoutePool* CPools::ms_pPointRoutePool = nullptr;

namespace {

constexpr int32 kSlots = 4;
alignas(CPointRoute) char g_storage[kSlots * sizeof(CPointRoute)];
uint8 g_flags[kSlots];
CPointRoutePool g_pool;

void ResetPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (int32 i = 0; i < kSlots; ++i)
        g_flags[i] = 0x80; // free, generation 0
    g_pool.m_aStorage =
        reinterpret_cast<CPointRoute*>(g_storage);
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = kSlots;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pPointRoutePool = &g_pool;
}

int32 SlotOf(void* ptr) {
    return static_cast<int32>(
        (static_cast<char*>(ptr) - g_storage) /
        sizeof(CPointRoute));
}

} // namespace

int main() {
    CHECK(sizeof(CPointRoute) == 0x64);

    // Inline ctor: route size starts at 0.
    CPointRoute route;
    CHECK(route.m_iRouteSize == 0);

    // operator new: scan starts at m_nFreeIndex + 1 (slot 0
    // is skipped on the first pass when the hint is 0), the
    // size argument is ignored, claiming bumps the
    // generation.
    ResetPool(0);
    void* a = CPointRoute::operator new(1);
    CHECK(SlotOf(a) == 1);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(g_flags[1] == 0x01); // occupied, generation 0 -> 1
    void* b = CPointRoute::operator new(9999);
    CHECK(SlotOf(b) == 2);
    CHECK(g_flags[2] == 0x01);

    // Occupied slots are skipped by the scan.
    ResetPool(0);
    g_flags[1] = 0x05; // occupied
    void* skipped = CPointRoute::operator new(sizeof(CPointRoute));
    CHECK(SlotOf(skipped) == 2);
    CHECK(g_flags[1] == 0x05); // untouched

    // operator delete: frees the slot, keeps the
    // generation, pulls the hint back to the freed slot.
    ResetPool(0);
    void* c = CPointRoute::operator new(sizeof(CPointRoute));
    void* d = CPointRoute::operator new(sizeof(CPointRoute));
    CPointRoute::operator delete(c);
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);
    // Deleting a slot past the hint does not move the hint.
    CPointRoute::operator delete(d);
    CHECK(g_flags[2] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    // Rescan from hint + 1: slot 2 again, generation 1 -> 2.
    void* e = CPointRoute::operator new(sizeof(CPointRoute));
    CHECK(SlotOf(e) == 2);
    CHECK(g_flags[2] == 0x02);

    // Wrap: fill the rest, then allocation wraps to slot 0.
    void* f = CPointRoute::operator new(sizeof(CPointRoute));
    CHECK(SlotOf(f) == 3);
    void* g = CPointRoute::operator new(sizeof(CPointRoute));
    CHECK(SlotOf(g) == 0);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Claim the last free slot (1), then the next new wraps
    // once and returns nullptr, leaving the hint at 0.
    void* h = CPointRoute::operator new(sizeof(CPointRoute));
    CHECK(SlotOf(h) == 1);
    CHECK(g_flags[1] == 0x02);
    CHECK(CPointRoute::operator new(sizeof(CPointRoute)) ==
          nullptr);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Generation wraps 0x7F -> 0 on claim.
    ResetPool(0);
    g_flags[1] = 0xFF; // free, generation 0x7F
    void* i = CPointRoute::operator new(sizeof(CPointRoute));
    CHECK(SlotOf(i) == 1);
    CHECK(g_flags[1] == 0x00);

    // new/delete expression: ctor zeroes the size in the
    // pool slot, delete frees the slot back to the pool.
    ResetPool(0);
    std::memset(g_storage, 0xAB, sizeof(g_storage));
    CPointRoute* pooled = new CPointRoute();
    CHECK(SlotOf(pooled) == 1);
    CHECK(pooled->m_iRouteSize == 0);
    delete pooled;
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    std::printf("test_point_route: all checks passed\n");
    return 0;
}
