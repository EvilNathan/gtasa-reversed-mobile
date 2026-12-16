// Host tests for CNodeRoute pool allocation. No device.
// The only already-reversed dependency
// (CPools::ms_pNodeRoutePool in Pools.cpp) is stubbed weak
// below, first and out-of-line, so the strong real
// definition wins if it is ever linked in.
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Task/NodeRoute.h"
#include "../source/game/Core/Pools.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// --- weak stub: node route pool pointer (Pools.cpp) --------
WEAK CNodeRoutePool* CPools::ms_pNodeRoutePool = nullptr;

namespace {

constexpr int32 kSlots = 4;
alignas(CNodeRoute) char g_storage[kSlots * sizeof(CNodeRoute)];
uint8 g_flags[kSlots];
CNodeRoutePool g_pool;

void ResetPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (int32 i = 0; i < kSlots; ++i)
        g_flags[i] = 0x80; // free, generation 0
    g_pool.m_aStorage = reinterpret_cast<CNodeRoute*>(g_storage);
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = kSlots;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pNodeRoutePool = &g_pool;
}

int32 SlotOf(void* ptr) {
    return static_cast<int32>(
        (static_cast<char*>(ptr) - g_storage) / sizeof(CNodeRoute));
}

} // namespace

int main() {
    CHECK(sizeof(CNodeRoute) == 0x24);

    // Inline route helpers from canonical PathFind.h
    // (bodies INFERENSI there; sanity only): Add caps at 8.
    {
        CNodeRoute route{};
        route.Clear();
        for (int32 i = 0; i < 8; ++i)
            CHECK(route.Add(CNodeAddress(1, static_cast<uint16>(i))));
        CHECK(route.GetSize() == 8);
        CHECK(!route.Add(CNodeAddress(1, 99)));
        CHECK(route.Get(7).Index == 7);
        route.Clear();
        CHECK(route.GetSize() == 0);
    }

    // operator new: scan starts at m_nFreeIndex + 1 (slot 0
    // skipped on the first pass when the hint is 0), size
    // argument ignored, claiming bumps the generation.
    ResetPool(0);
    void* a = CNodeRouteOperatorNew(1);
    CHECK(SlotOf(a) == 1);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(g_flags[1] == 0x01); // occupied, generation 0 -> 1
    void* b = CNodeRouteOperatorNew(9999);
    CHECK(SlotOf(b) == 2);
    CHECK(g_flags[2] == 0x01);

    // operator delete: frees the slot, keeps the
    // generation, pulls the hint back to the freed slot.
    CNodeRouteOperatorDelete(a);
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);
    // Deleting a slot past the hint does not move the hint.
    CNodeRouteOperatorDelete(b);
    CHECK(g_flags[2] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    // Rescan from hint + 1: slot 2 again, generation 1 -> 2.
    void* c = CNodeRouteOperatorNew(sizeof(CNodeRoute));
    CHECK(SlotOf(c) == 2);
    CHECK(g_flags[2] == 0x02);

    // Wrap: fill the rest, then allocation wraps to slot 0.
    void* d = CNodeRouteOperatorNew(sizeof(CNodeRoute));
    CHECK(SlotOf(d) == 3);
    void* e = CNodeRouteOperatorNew(sizeof(CNodeRoute));
    CHECK(SlotOf(e) == 0);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Claim the last free slot (1), then the pool is full:
    // the next new wraps once and returns nullptr, leaving
    // the hint at 0.
    void* f = CNodeRouteOperatorNew(sizeof(CNodeRoute));
    CHECK(SlotOf(f) == 1);
    CHECK(g_flags[1] == 0x02);
    CHECK(CNodeRouteOperatorNew(sizeof(CNodeRoute)) == nullptr);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Generation wraps 0x7F -> 0 on claim.
    ResetPool(0);
    g_flags[1] = 0xFF; // free, generation 0x7F
    void* g = CNodeRouteOperatorNew(sizeof(CNodeRoute));
    CHECK(SlotOf(g) == 1);
    CHECK(g_flags[1] == 0x00);

    // Hint at last slot: first allocation wraps to slot 0.
    ResetPool(kSlots - 1);
    void* h = CNodeRouteOperatorNew(sizeof(CNodeRoute));
    CHECK(SlotOf(h) == 0);
    CHECK(g_pool.m_nFreeIndex == 0);

    if (failures == 0)
        std::printf("test_node_route: all checks passed\n");
    return failures ? 1 : 0;
}
