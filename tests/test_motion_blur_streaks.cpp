// Host tests for CMotionBlurStreaks (reversed, not
// device-verified). Externals are stubbed here only: the
// not-yet-reversed per-streak Render and RwRenderStateSet
// get weak out-of-line stubs so a future strong definition
// wins.

#include "../source/game/Renderer/MotionBlurStreaks.h"

#include <cstdio>
#include <cstring>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// Storage for the one canonical static Render reads
// (defined in Core/TimeCycle.cpp in the full build).
CColourSet CTimeCycle::m_CurrentColours;

// ---- stub state -------------------------------------------------------
struct StateCall {
    int32 state;
    uintptr_t value;
};
static StateCall g_states[32];
static int g_stateCount;
static int g_renderSlots[8];
static int g_renderCount;

// ---- weak function stubs ----------------------------------------------
__attribute__((weak)) void stub_streakRender(
    CRegisteredMotionBlurStreak* self)
    asm("_ZN27CRegisteredMotionBlurStreak6RenderEv");
__attribute__((weak)) void stub_streakRender(
    CRegisteredMotionBlurStreak* self) {
    g_renderSlots[g_renderCount++] =
        static_cast<int>(self - CMotionBlurStreaks::aStreaks);
}

__attribute__((weak)) int32 stub_RwRenderStateSet(int32 state,
                                                  void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
__attribute__((weak)) int32 stub_RwRenderStateSet(int32 state,
                                                  void* value) {
    g_states[g_stateCount++] = {state,
                                reinterpret_cast<uintptr_t>(value)};
    return 0;
}

// ---- helpers ----------------------------------------------------------
using Streaks = CMotionBlurStreaks;

static uint8& byteAt(CRegisteredMotionBlurStreak& s, int off) {
    return reinterpret_cast<uint8*>(&s)[off];
}

static void resetAll() {
    std::memset(static_cast<void*>(Streaks::aStreaks), 0,
                sizeof(Streaks::aStreaks));
    std::memset(&CTimeCycle::m_CurrentColours, 0,
                sizeof(CTimeCycle::m_CurrentColours));
    g_stateCount = 0;
    g_renderCount = 0;
}

static bool vecEq(const CVector& v, float x, float y, float z) {
    return v.x == x && v.y == y && v.z == z;
}

int main() {
    // Init zeroes only the ids, other bytes stay stale.
    resetAll();
    for (auto& s : Streaks::aStreaks) {
        s.id = 0x1122334455667788ull;
        byteAt(s, 0x08) = 0xAB;
        byteAt(s, 0x57) = 0xCD;
    }
    Streaks::Init();
    for (auto& s : Streaks::aStreaks) {
        CHECK(s.id == 0);
        CHECK(byteAt(s, 0x08) == 0xAB);
        CHECK(byteAt(s, 0x57) == 0xCD);
    }

    // Fresh registration claims slots in order, writes
    // colour + current positions, sets bUpdated[0] and
    // zeroes bUpdated[1]/[2]; history stays stale.
    resetAll();
    Streaks::aStreaks[0].aPosition1[1] = CVector(9, 9, 9);
    byteAt(Streaks::aStreaks[0], 0x55) = 7;
    byteAt(Streaks::aStreaks[0], 0x56) = 8;
    Streaks::RegisterStreak(42, 1, 2, 3, 4, CVector(1, 2, 3),
                            CVector(4, 5, 6));
    Streaks::RegisterStreak(43, 5, 6, 7, 8, CVector(7, 8, 9),
                            CVector(10, 11, 12));
    auto& s0 = Streaks::aStreaks[0];
    CHECK(s0.id == 42 && Streaks::aStreaks[1].id == 43);
    CHECK(s0.colour.r == 1 && s0.colour.g == 2 &&
          s0.colour.b == 3 && s0.colour.a == 4);
    CHECK(vecEq(s0.aPosition1[0], 1, 2, 3));
    CHECK(vecEq(s0.aPosition2[0], 4, 5, 6));
    CHECK(vecEq(s0.aPosition1[1], 9, 9, 9)); // stale history
    CHECK(byteAt(s0, 0x54) == 1 && byteAt(s0, 0x55) == 0 &&
          byteAt(s0, 0x56) == 0);

    // Re-registering an existing id refreshes in place and
    // does NOT clear aged bUpdated[1]/[2] (quirk).
    byteAt(s0, 0x55) = 1;
    byteAt(s0, 0x56) = 1;
    Streaks::RegisterStreak(42, 10, 20, 30, 40,
                            CVector(13, 14, 15),
                            CVector(16, 17, 18));
    CHECK(s0.colour.r == 10 && s0.colour.a == 40);
    CHECK(vecEq(s0.aPosition1[0], 13, 14, 15));
    CHECK(byteAt(s0, 0x54) == 1 && byteAt(s0, 0x55) == 1 &&
          byteAt(s0, 0x56) == 1);
    CHECK(Streaks::aStreaks[2].id == 0); // no new slot taken

    // Full table: a new id is silently dropped.
    resetAll();
    for (uint64 i = 1; i <= 4; i++)
        Streaks::RegisterStreak(i, 0, 0, 0, 0, CVector(),
                                CVector());
    Streaks::RegisterStreak(99, 1, 1, 1, 1, CVector(1, 1, 1),
                            CVector(2, 2, 2));
    for (uint64 i = 0; i < 4; i++) {
        CHECK(Streaks::aStreaks[i].id == i + 1);
        CHECK(Streaks::aStreaks[i].colour.r == 0);
    }

    // Registering id 0 matches the first free slot, leaves
    // it free, sets bUpdated[0], leaves bUpdated[1]/[2]
    // untouched (quirk); a real id then claims that slot
    // and zeroes them.
    resetAll();
    byteAt(Streaks::aStreaks[0], 0x55) = 5;
    byteAt(Streaks::aStreaks[0], 0x56) = 6;
    Streaks::RegisterStreak(0, 1, 2, 3, 4, CVector(1, 2, 3),
                            CVector(4, 5, 6));
    CHECK(s0.id == 0 && s0.colour.r == 1);
    CHECK(byteAt(s0, 0x54) == 1 && byteAt(s0, 0x55) == 5 &&
          byteAt(s0, 0x56) == 6);
    Streaks::RegisterStreak(7, 0, 0, 0, 0, CVector(),
                            CVector());
    CHECK(s0.id == 7 && byteAt(s0, 0x55) == 0 &&
          byteAt(s0, 0x56) == 0);

    // Update shifts history, ages bUpdated, and the streak
    // expires on the third Update after registration; the
    // final Update still shifts. Free slots untouched.
    resetAll();
    Streaks::RegisterStreak(42, 0, 0, 0, 0, CVector(1, 0, 0),
                            CVector(2, 0, 0));
    byteAt(Streaks::aStreaks[1], 0x54) = 3; // free slot marker
    Streaks::Update();
    CHECK(s0.id == 42);
    CHECK(vecEq(s0.aPosition1[1], 1, 0, 0));
    CHECK(vecEq(s0.aPosition2[1], 2, 0, 0));
    CHECK(byteAt(s0, 0x54) == 0 && byteAt(s0, 0x55) == 1 &&
          byteAt(s0, 0x56) == 0);
    s0.aPosition1[0] = CVector(3, 0, 0); // stale current
    Streaks::Update();
    CHECK(s0.id == 42);
    CHECK(vecEq(s0.aPosition1[2], 1, 0, 0));
    CHECK(vecEq(s0.aPosition1[1], 3, 0, 0));
    CHECK(byteAt(s0, 0x54) == 0 && byteAt(s0, 0x55) == 0 &&
          byteAt(s0, 0x56) == 1);
    Streaks::Update();
    CHECK(s0.id == 0); // expired
    CHECK(vecEq(s0.aPosition1[2], 3, 0, 0)); // still shifted
    CHECK(byteAt(s0, 0x56) == 0);
    CHECK(byteAt(Streaks::aStreaks[1], 0x54) == 3);

    // Raw bUpdated bytes > 1 age verbatim and keep the
    // streak alive (quirk).
    resetAll();
    Streaks::RegisterStreak(42, 0, 0, 0, 0, CVector(),
                            CVector());
    byteAt(s0, 0x54) = 0;
    byteAt(s0, 0x55) = 0x80;
    Streaks::Update();
    CHECK(s0.id == 42 && byteAt(s0, 0x56) == 0x80 &&
          byteAt(s0, 0x55) == 0);
    Streaks::Update();
    CHECK(s0.id == 0);

    // Render with nothing active: no state calls, no draws.
    resetAll();
    Streaks::Render();
    CHECK(g_stateCount == 0 && g_renderCount == 0);

    // Render: states set once before the first active
    // streak (slots 1 and 3 here), fog colour packed from
    // sky-bottom, only 8->1 / 12->0 reset at the end.
    resetAll();
    CTimeCycle::m_CurrentColours.m_nSkyBottomRed = 0x11;
    CTimeCycle::m_CurrentColours.m_nSkyBottomGreen = 0x22;
    CTimeCycle::m_CurrentColours.m_nSkyBottomBlue = 0x33;
    Streaks::aStreaks[1].id = 5;
    Streaks::aStreaks[3].id = 6;
    Streaks::Render();
    CHECK(g_renderCount == 2 && g_renderSlots[0] == 1 &&
          g_renderSlots[1] == 3);
    const StateCall want[] = {{8, 0},  {12, 1}, {14, 1},
                              {15, 0xFF112233u}, {10, 5},
                              {11, 6}, {1, 0},  {8, 1},
                              {12, 0}};
    CHECK(g_stateCount == 9);
    for (int i = 0; i < 9 && i < g_stateCount; i++)
        CHECK(g_states[i].state == want[i].state &&
              g_states[i].value == want[i].value);

    // Fog colour channels are unmasked uint16: 0x1FF red
    // spills into the alpha byte (quirk).
    resetAll();
    CTimeCycle::m_CurrentColours.m_nSkyBottomRed = 0x1FF;
    Streaks::aStreaks[0].id = 5;
    Streaks::Render();
    CHECK(g_stateCount == 9);
    CHECK(g_states[3].state == 15 &&
          g_states[3].value == (0xFF000000u | (0x1FFu << 16)));

    if (failures == 0)
        std::printf("test_motion_blur_streaks: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
