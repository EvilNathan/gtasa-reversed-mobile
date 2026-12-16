// Host tests for CPatrolRoute. No device. The only
// already-reversed dependency (CPools::ms_pPatrolRoutePool
// in Pools.cpp) is stubbed weak below, first and
// out-of-line, so the strong real definition wins if it is
// ever linked in. Route objects live in static storage and
// are never destroyed through the complete-destructor path:
// the original has only the D2 destructor symbol, so a
// stack/static CPatrolRoute would reference a D1 that does
// not exist (TERAMATI, see PatrolRoute.h).
#undef NDEBUG
#include <cstdio>
#include <initializer_list>
#include <cstring>
#include <new>

#include "../source/game/Control/PatrolRoute.h"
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

// --- weak stub: patrol route pool pointer (Pools.cpp) -------
WEAK CPatrolRoutePool* CPools::ms_pPatrolRoutePool = nullptr;

// The D2 destructor, reached the way the original reaches it.
extern "C" void PatrolRouteD2(CPatrolRoute* self)
    asm("_ZN12CPatrolRouteD2Ev");

namespace {

alignas(CPatrolRoute) char g_routeStorage[sizeof(CPatrolRoute)];
CPatrolRoute* g_route = nullptr;

// Fresh route in static storage: size set, every anim field
// filled with 'X' then NUL-terminated empty, points zeroed.
CPatrolRoute* ResetRoute(int32 size) {
    std::memset(g_routeStorage, 0, sizeof(g_routeStorage));
    g_route = ::new (g_routeStorage) CPatrolRoute();
    g_route->m_iRouteSize = size;
    for (CAnimNameDescriptor& anim : g_route->m_anims) {
        std::memset(anim.m_animName, 'X', sizeof(anim.m_animName));
        std::memset(anim.m_animGroupName, 'X',
                    sizeof(anim.m_animGroupName));
        anim.m_animName[0] = '\0';
        anim.m_animGroupName[0] = '\0';
    }
    return g_route;
}

void SetEntry(CPatrolRoute* route, int32 i, float x,
              const char* name, const char* group) {
    route->m_routePoints[i] = CVector(x, x + 0.5f, -x);
    std::strcpy(route->m_anims[i].m_animName, name);
    std::strcpy(route->m_anims[i].m_animGroupName, group);
}

bool EntryIs(const CPatrolRoute* route, int32 i, float x,
             const char* name, const char* group) {
    const CVector& p = route->m_routePoints[i];
    return p.x == x && p.y == x + 0.5f && p.z == -x &&
           std::strcmp(route->m_anims[i].m_animName, name) == 0 &&
           std::strcmp(route->m_anims[i].m_animGroupName, group) == 0;
}

constexpr int32 kSlots = 4;
alignas(CPatrolRoute) char g_storage[kSlots * sizeof(CPatrolRoute)];
uint8 g_flags[kSlots];
CPatrolRoutePool g_pool;

void ResetPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (int32 i = 0; i < kSlots; ++i)
        g_flags[i] = 0x80; // free, generation 0
    g_pool.m_aStorage = reinterpret_cast<CPatrolRoute*>(g_storage);
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = kSlots;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pPatrolRoutePool = &g_pool;
}

int32 SlotOf(void* ptr) {
    return static_cast<int32>(
        (static_cast<char*>(ptr) - g_storage) / sizeof(CPatrolRoute));
}

} // namespace

int main() {
    CHECK(sizeof(CPatrolRoute) == 0x1A4);
    CHECK(sizeof(CAnimNameDescriptor) == 0x28);

    // D2 destructor is a bare no-op: contents untouched.
    {
        CPatrolRoute* route = ResetRoute(3);
        SetEntry(route, 0, 1.0f, "walk", "ped");
        PatrolRouteD2(route);
        CHECK(route->m_iRouteSize == 3);
        CHECK(EntryIs(route, 0, 1.0f, "walk", "ped"));
    }

    // Reverse, even size: points and anims both swap pairwise,
    // size unchanged.
    {
        CPatrolRoute* route = ResetRoute(4);
        SetEntry(route, 0, 0.0f, "a0", "g0");
        SetEntry(route, 1, 1.0f, "a1", "g1");
        SetEntry(route, 2, 2.0f, "a2", "g2");
        SetEntry(route, 3, 3.0f, "a3", "g3");
        route->Reverse();
        CHECK(route->m_iRouteSize == 4);
        CHECK(EntryIs(route, 0, 3.0f, "a3", "g3"));
        CHECK(EntryIs(route, 1, 2.0f, "a2", "g2"));
        CHECK(EntryIs(route, 2, 1.0f, "a1", "g1"));
        CHECK(EntryIs(route, 3, 0.0f, "a0", "g0"));
        // Reversing again restores the original order.
        route->Reverse();
        CHECK(EntryIs(route, 0, 0.0f, "a0", "g0"));
        CHECK(EntryIs(route, 3, 3.0f, "a3", "g3"));
    }

    // Reverse, odd size: middle element untouched.
    {
        CPatrolRoute* route = ResetRoute(5);
        for (int32 i = 0; i < 5; ++i) {
            char name[4] = {'a', static_cast<char>('0' + i), '\0', 0};
            char group[4] = {'g', static_cast<char>('0' + i), '\0', 0};
            SetEntry(route, i, static_cast<float>(i), name, group);
        }
        route->Reverse();
        CHECK(EntryIs(route, 0, 4.0f, "a4", "g4"));
        CHECK(EntryIs(route, 1, 3.0f, "a3", "g3"));
        CHECK(EntryIs(route, 2, 2.0f, "a2", "g2"));
        CHECK(EntryIs(route, 3, 1.0f, "a1", "g1"));
        CHECK(EntryIs(route, 4, 0.0f, "a0", "g0"));
    }

    // Reverse, full 8 entries.
    {
        CPatrolRoute* route = ResetRoute(8);
        for (int32 i = 0; i < 8; ++i) {
            char name[4] = {'a', static_cast<char>('0' + i), '\0', 0};
            char group[4] = {'g', static_cast<char>('0' + i), '\0', 0};
            SetEntry(route, i, static_cast<float>(i), name, group);
        }
        route->Reverse();
        CHECK(EntryIs(route, 0, 7.0f, "a7", "g7"));
        CHECK(EntryIs(route, 3, 4.0f, "a4", "g4"));
        CHECK(EntryIs(route, 4, 3.0f, "a3", "g3"));
        CHECK(EntryIs(route, 7, 0.0f, "a0", "g0"));
    }

    // Reverse no-ops below size 2, negative included.
    for (int32 size : {0, 1, -3}) {
        CPatrolRoute* route = ResetRoute(size);
        SetEntry(route, 0, 9.0f, "keep", "grp");
        route->Reverse();
        CHECK(route->m_iRouteSize == size);
        CHECK(EntryIs(route, 0, 9.0f, "keep", "grp"));
    }

    // strcpy quirk: bytes past the NUL in a destination anim
    // field survive the swap instead of being copied over.
    {
        CPatrolRoute* route = ResetRoute(2);
        SetEntry(route, 0, 0.0f, "ab", "g");
        SetEntry(route, 1, 1.0f, "longername", "group");
        route->Reverse();
        CHECK(EntryIs(route, 0, 1.0f, "longername", "group"));
        CHECK(EntryIs(route, 1, 0.0f, "ab", "g"));
        // "ab\0" was strcpy'd over "longername": the tail of
        // the old string is still there past the NUL.
        CHECK(std::memcmp(route->m_anims[1].m_animName, "ab\0gername",
                          10) == 0);
        CHECK(std::memcmp(route->m_anims[1].m_animGroupName, "g\0oup",
                          5) == 0);
    }

    // operator new: scan starts at m_nFreeIndex + 1 (slot 0 is
    // skipped on the first pass when the hint is 0), the size
    // argument is ignored, claiming bumps the generation.
    ResetPool(0);
    void* a = CPatrolRoute::operator new(1);
    CHECK(SlotOf(a) == 1);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(g_flags[1] == 0x01); // occupied, generation 0 -> 1
    void* b = CPatrolRoute::operator new(9999);
    CHECK(SlotOf(b) == 2);
    CHECK(g_flags[2] == 0x01);

    // operator delete: frees the slot, keeps the generation,
    // pulls the hint back to the freed slot.
    CPatrolRoute::operator delete(a);
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);
    // Deleting a slot past the hint does not move the hint.
    CPatrolRoute::operator delete(b);
    CHECK(g_flags[2] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    // Rescan from hint + 1: slot 2 again, generation 1 -> 2.
    void* c = CPatrolRoute::operator new(sizeof(CPatrolRoute));
    CHECK(SlotOf(c) == 2);
    CHECK(g_flags[2] == 0x02);

    // Wrap: fill the rest, then allocation wraps to slot 0.
    void* d = CPatrolRoute::operator new(sizeof(CPatrolRoute));
    CHECK(SlotOf(d) == 3);
    void* e = CPatrolRoute::operator new(sizeof(CPatrolRoute));
    CHECK(SlotOf(e) == 0);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Claim the last free slot (1), then the pool is full:
    // the next new wraps once and returns nullptr, leaving
    // the hint at 0.
    void* f = CPatrolRoute::operator new(sizeof(CPatrolRoute));
    CHECK(SlotOf(f) == 1);
    CHECK(g_flags[1] == 0x02);
    CHECK(CPatrolRoute::operator new(sizeof(CPatrolRoute)) ==
          nullptr);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Generation wraps 0x7F -> 0 on claim.
    ResetPool(0);
    g_flags[1] = 0xFF; // free, generation 0x7F
    void* g = CPatrolRoute::operator new(sizeof(CPatrolRoute));
    CHECK(SlotOf(g) == 1);
    CHECK(g_flags[1] == 0x00);

    if (failures == 0)
        std::printf("test_patrol_route: all checks passed\n");
    return failures ? 1 : 0;
}
