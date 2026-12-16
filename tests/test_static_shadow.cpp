// Host tests for CStaticShadow::Free (reversed, not
// device-verified). CShadows::pEmptyBunchList is already
// reversed (defined in Renderer/Shadows.cpp), so its
// definition here is weak and out-of-line: the strong
// definition there wins when linked together, and the weak
// one provides storage for a standalone host build. Free()
// has no other external dependency, so there are no strong
// stubs. No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/StaticShadow.h"

#include <cstdio>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak definition: already-reversed storage -------------------
__attribute__((weak)) CPolyBunch* CShadows::pEmptyBunchList;

static CPolyBunch g_bunches[8];

static void resetBunches() {
    for (int i = 0; i < 8; i++) {
        g_bunches[i] = CPolyBunch{};
        g_bunches[i].NumPoints = static_cast<int16>(100 + i);
    }
}

// Fill every field Free() must NOT touch with sentinels, then
// verify they all survive. pTex is an opaque sentinel pointer.
static char g_texSentinel;
static void fillSentinels(CStaticShadow& s) {
    s.TimeAdded = 0xDEADBEEFu;
    s.Coors = CVector(1.5f, -2.5f, 3.5f);
    s.ForwardX = 4.5f;
    s.ForwardY = 5.5f;
    s.SideX = 6.5f;
    s.SideY = 7.5f;
    s.ShadowDepth = 8.5f;
    s.TextureScale = 9.5f;
    s.pTex = reinterpret_cast<RwTexture*>(&g_texSentinel);
    s.Brightness = -1234;
    s.Type = 0x42;
    s.Red = 0x11;
    s.Green = 0x22;
    s.Blue = 0x33;
    s.UpdatedThisFrame = 0x44;
    s.bRendered = true;
    s.bFromTree = true;
    s.lightingMult = 0x55;
}
static void checkSentinels(const CStaticShadow& s) {
    CHECK(s.TimeAdded == 0xDEADBEEFu);
    CHECK(s.Coors.x == 1.5f && s.Coors.y == -2.5f &&
          s.Coors.z == 3.5f);
    CHECK(s.ForwardX == 4.5f && s.ForwardY == 5.5f);
    CHECK(s.SideX == 6.5f && s.SideY == 7.5f);
    CHECK(s.ShadowDepth == 8.5f && s.TextureScale == 9.5f);
    CHECK(s.pTex ==
          reinterpret_cast<RwTexture*>(&g_texSentinel));
    CHECK(s.Brightness == -1234);
    CHECK(s.Type == 0x42);
    CHECK(s.Red == 0x11 && s.Green == 0x22 && s.Blue == 0x33);
    CHECK(s.UpdatedThisFrame == 0x44);
    CHECK(s.bRendered && s.bFromTree);
    CHECK(s.lightingMult == 0x55);
}

int main() {
    // Layout spot-checks (full VALIDATE_* set is in the header).
    CHECK(sizeof(CStaticShadow) == 0x50);
    CHECK(sizeof(CPolyBunch) == 0x70);

    // 1. Null chain: ID/pFirstBunch cleared, empty list and
    //    every other field untouched.
    {
        resetBunches();
        CStaticShadow s{};
        fillSentinels(s);
        s.ID = 0x1122334455667788ull;
        s.pFirstBunch = nullptr;
        CShadows::pEmptyBunchList = &g_bunches[7];
        s.Free();
        CHECK(s.ID == 0);
        CHECK(s.pFirstBunch == nullptr);
        CHECK(CShadows::pEmptyBunchList == &g_bunches[7]);
        CHECK(g_bunches[7].pNext == nullptr);
        checkSentinels(s);
    }

    // 2. Single bunch onto an empty (null) list.
    {
        resetBunches();
        CStaticShadow s{};
        fillSentinels(s);
        s.ID = 42;
        s.pFirstBunch = &g_bunches[0];
        CShadows::pEmptyBunchList = nullptr;
        s.Free();
        CHECK(s.ID == 0);
        CHECK(s.pFirstBunch == nullptr);
        CHECK(CShadows::pEmptyBunchList == &g_bunches[0]);
        CHECK(g_bunches[0].pNext == nullptr);
        CHECK(g_bunches[0].NumPoints == 100); // bunch untouched
        checkSentinels(s);

        // 3. Double Free: second call is a list no-op.
        s.Free();
        CHECK(s.ID == 0);
        CHECK(CShadows::pEmptyBunchList == &g_bunches[0]);
        CHECK(g_bunches[0].pNext == nullptr);
        checkSentinels(s);
    }

    // 4. Chain of 3 spliced in front of an existing list of 2:
    //    order preserved, old list appended after the tail.
    {
        resetBunches();
        g_bunches[0].pNext = &g_bunches[1];
        g_bunches[1].pNext = &g_bunches[2];
        g_bunches[2].pNext = nullptr;
        g_bunches[5].pNext = &g_bunches[6];
        g_bunches[6].pNext = nullptr;
        CStaticShadow s{};
        fillSentinels(s);
        s.ID = 7;
        s.pFirstBunch = &g_bunches[0];
        CShadows::pEmptyBunchList = &g_bunches[5];
        s.Free();
        CHECK(s.ID == 0 && s.pFirstBunch == nullptr);
        CHECK(CShadows::pEmptyBunchList == &g_bunches[0]);
        CHECK(g_bunches[0].pNext == &g_bunches[1]);
        CHECK(g_bunches[1].pNext == &g_bunches[2]);
        CHECK(g_bunches[2].pNext == &g_bunches[5]);
        CHECK(g_bunches[5].pNext == &g_bunches[6]);
        CHECK(g_bunches[6].pNext == nullptr);
        for (int i = 0; i < 8; i++)
            CHECK(g_bunches[i].NumPoints ==
                  static_cast<int16>(100 + i));
        checkSentinels(s);
    }

    // 5. ID == 0 is not a guard: a non-null chain still splices.
    {
        resetBunches();
        g_bunches[3].pNext = nullptr;
        CStaticShadow s{};
        s.ID = 0;
        s.pFirstBunch = &g_bunches[3];
        CShadows::pEmptyBunchList = &g_bunches[4];
        s.Free();
        CHECK(CShadows::pEmptyBunchList == &g_bunches[3]);
        CHECK(g_bunches[3].pNext == &g_bunches[4]);
        CHECK(s.ID == 0 && s.pFirstBunch == nullptr);
    }

    // 6. Reuse after Free: a newly assigned chain splices in
    //    front of whatever the empty list holds now.
    {
        resetBunches();
        CStaticShadow s{};
        s.ID = 1;
        s.pFirstBunch = &g_bunches[0];
        CShadows::pEmptyBunchList = nullptr;
        s.Free();
        s.ID = 2;
        s.pFirstBunch = &g_bunches[1];
        s.Free();
        CHECK(CShadows::pEmptyBunchList == &g_bunches[1]);
        CHECK(g_bunches[1].pNext == &g_bunches[0]);
        CHECK(g_bunches[0].pNext == nullptr);
        CHECK(s.ID == 0 && s.pFirstBunch == nullptr);
    }

    // 7. Alias quirk: old head == the freed tail itself, so
    //    tail->pNext = old head closes a self-cycle. (Checked
    //    by pointer only; never traversed.)
    {
        resetBunches();
        CStaticShadow s{};
        s.ID = 9;
        s.pFirstBunch = &g_bunches[0];
        CShadows::pEmptyBunchList = &g_bunches[0];
        s.Free();
        CHECK(CShadows::pEmptyBunchList == &g_bunches[0]);
        CHECK(g_bunches[0].pNext == &g_bunches[0]);
        g_bunches[0].pNext = nullptr; // break the cycle
        CShadows::pEmptyBunchList = nullptr;
    }

    if (failures == 0)
        std::printf("test_static_shadow: all checks passed\n");
    return failures ? 1 : 0;
}
