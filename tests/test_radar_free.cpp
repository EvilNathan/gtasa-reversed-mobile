// Host tests for RadarFree (source/game/HUD/RadarFree.cpp):
// the 2 global array destructors of FrontEnd/Radar.cpp.
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG -Isource
//       tests/test_radar_free.cpp source/game/HUD/RadarFree.cpp
//       -o /tmp/test_radar_free
// 2 undefined non-libc symbols in the TU object, both stubbed
// weak below (already-reversed global/class): the
// RadarBlipSprites storage (defined in Radar.cpp) and
// CSprite2d::~CSprite2d D1 (defined in Renderer/Sprite2d.cpp).
// No libc/libm/std/new/delete/vtable stubs.

#undef NDEBUG
#include "../source/game/HUD/RadarFree.h"

#include <cassert>
#include <cstdio>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stubs for already-reversed symbols ----
__attribute__((weak)) CSprite2d CRadar::RadarBlipSprites[64];

static std::vector<int> dtorOrder;
__attribute__((weak)) void stubSpriteDtor(void* self)
    asm("_ZN9CSprite2dD1Ev");
__attribute__((weak)) void stubSpriteDtor(void* self) {
    dtorOrder.push_back(static_cast<int>(
        static_cast<CSprite2d*>(self) - CRadar::RadarBlipSprites));
}

int main() {
    // Sentinels: the array dtor itself must only pass element
    // pointers to ~CSprite2d, never touch the elements.
    for (int i = 0; i < 64; i++)
        CRadar::RadarBlipSprites[i].m_pTexture =
            reinterpret_cast<void*>(static_cast<uintptr_t>(i + 1));

    // 0x235F34: bare ret — no destructor calls, no writes.
    RadarFreeGlobalArrayDtor();
    CHECK(dtorOrder.empty());

    // 0x235F38: exactly 64 calls, element 63 down to 0.
    RadarFreeGlobalArrayDtor10();
    CHECK(dtorOrder.size() == 64);
    for (int i = 0; i < 64 && i < (int)dtorOrder.size(); i++)
        CHECK(dtorOrder[i] == 63 - i);

    // Quirk kept: no once-guard — a second call re-destroys
    // all 64 in the same reverse order.
    RadarFreeGlobalArrayDtor10();
    CHECK(dtorOrder.size() == 128);
    for (int i = 0; i < 64 && 64 + i < (int)dtorOrder.size(); i++)
        CHECK(dtorOrder[64 + i] == 63 - i);

    for (int i = 0; i < 64; i++)
        CHECK(CRadar::RadarBlipSprites[i].m_pTexture ==
              reinterpret_cast<void*>(static_cast<uintptr_t>(i + 1)));

    if (failures == 0)
        std::printf("test_radar_free: all checks passed\n");
    return failures ? 1 : 0;
}
