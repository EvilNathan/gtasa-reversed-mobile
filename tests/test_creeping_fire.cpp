// Host tests for CCreepingFire (Core/CreepingFire.cpp).
// Standalone main; build with CreepingFire.cpp only. Every
// external is already reversed elsewhere (CFireManager::
// StartFire, CWorld::ProcessVerticalLine, CTimer::
// m_FrameCounter, gFireManager), so all stubs are weak and
// come first, out of line, so strong definitions win when
// linked into gtarev; there is no not-yet-reversed base
// needing a strong inert stub. No libc/libm/std::/new/delete
// or vtable/typeinfo stubs; no vptr is asserted. The
// gFireManager stub is a plain buffer (no CFireManager
// construction) so the real FireManager TU is not pulled in
// over the weak StartFire stub.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Collision/ColPrimitives.h"
#include "../source/game/Core/CreepingFire.h"
#include "../source/game/Core/FireManager.h"
#include "../source/game/Core/Timer.h"

#define WEAK __attribute__((weak))
static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs for reversed externals (up front) ----
static int g_pvlCalls;
static CVector g_pvlPos;
static float g_pvlDistZ;
static bool g_pvlBools[6];
static void* g_pvlStoredPoly;
static bool g_pvlResult;
static float g_groundZ;

WEAK bool stub_ProcessVerticalLine(const CVector&, float, CColPoint&,
                                   CEntity*&, bool, bool, bool, bool,
                                   bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
WEAK bool stub_ProcessVerticalLine(const CVector& pos, float distZ,
                                   CColPoint& colPoint,
                                   CEntity*& entity, bool buildings,
                                   bool vehicles, bool peds,
                                   bool objects, bool dummies,
                                   bool seeThrough, void* storedPoly) {
    ++g_pvlCalls;
    g_pvlPos = pos;
    g_pvlDistZ = distZ;
    g_pvlBools[0] = buildings;
    g_pvlBools[1] = vehicles;
    g_pvlBools[2] = peds;
    g_pvlBools[3] = objects;
    g_pvlBools[4] = dummies;
    g_pvlBools[5] = seeThrough;
    g_pvlStoredPoly = storedPoly;
    colPoint.m_vecPosition = CVector(pos.x, pos.y, g_groundZ);
    entity = nullptr;
    return g_pvlResult;
}

static int g_startCalls;
static void* g_startThis;
static CVector g_startPos;
static float g_startStrength;
static uint8 g_startNoise;
static CEntity* g_startEntity;
static uint32 g_startTime;
static int8 g_startGenerations;
static uint8 g_startFirstGen;
static CFire* g_startResult;

WEAK CFire* CFireManager::StartFire(CVector pos, float strength,
                                    bool8 makesNoise,
                                    CEntity* entityStartedFire,
                                    uint32 timeToBurn,
                                    int8 numGenerations,
                                    bool8 firstGeneration) {
    ++g_startCalls;
    g_startThis = this;
    g_startPos = pos;
    g_startStrength = strength;
    g_startNoise = makesNoise;
    g_startEntity = entityStartedFire;
    g_startTime = timeToBurn;
    g_startGenerations = numGenerations;
    g_startFirstGen = firstGeneration;
    return g_startResult;
}

WEAK uint32 CTimer::m_FrameCounter = 0;
WEAK alignas(16) char stub_gFireManager[sizeof(CFireManager)]
    asm("gFireManager");

static CFireManager& Manager() {
    return *reinterpret_cast<CFireManager*>(stub_gFireManager);
}

// Fake fire handed back by the StartFire stub; only its flag
// byte at +0x00 is touched.
alignas(16) static char g_fakeFire[sizeof(CFire)];
static CFire* FakeFire(uint8 flags) {
    std::memset(g_fakeFire, 0, sizeof(g_fakeFire));
    g_fakeFire[0] = static_cast<char>(flags);
    return reinterpret_cast<CFire*>(g_fakeFire);
}

static void Reset(int inactiveFires) {
    std::memset(CCreepingFire::m_aFireStatus, 0,
                sizeof(CCreepingFire::m_aFireStatus));
    for (int i = 0; i < 60; ++i)
        Manager().m_Fires[i].m_nFlags =
            static_cast<uint8>(i < inactiveFires ? 0 : 1);
    g_pvlCalls = 0;
    g_startCalls = 0;
    g_pvlResult = true;
    g_groundZ = 7.5f;
    g_startResult = FakeFire(0xFF);
}

int main() {
    // SetReadyToBurn zeroes the whole grid.
    {
        std::memset(CCreepingFire::m_aFireStatus, 0xA5,
                    sizeof(CCreepingFire::m_aFireStatus));
        CCreepingFire::SetReadyToBurn();
        for (int i = 0; i < 32; ++i)
            for (int j = 0; j < 32; ++j)
                CHECK(CCreepingFire::m_aFireStatus[i][j] == 0);
    }

    // Update: index order [frame & 31][(frame >> 5) & 31], the
    // 4/5/6 mapping, everything else untouched, high frame
    // bits ignored.
    {
        const struct { uint8 in, out; } cases[] = {
            {0, 0}, {1, 1}, {2, 2}, {3, 3}, {4, 0},
            {5, 4}, {6, 5}, {7, 7}, {255, 255},
        };
        for (const auto& c : cases) {
            Reset(60);
            CCreepingFire::m_aFireStatus[3][5] = c.in;
            CCreepingFire::m_aFireStatus[5][3] = 6;
            CTimer::m_FrameCounter = 3 | (5 << 5);
            CCreepingFire::Update();
            CHECK(CCreepingFire::m_aFireStatus[3][5] == c.out);
            CHECK(CCreepingFire::m_aFireStatus[5][3] == 6);
        }
        Reset(60);
        CCreepingFire::m_aFireStatus[31][31] = 6;
        CTimer::m_FrameCounter = 0xFFFFFFFFu;
        CCreepingFire::Update();
        CHECK(CCreepingFire::m_aFireStatus[31][31] == 5);
    }

    // Occupied cell blocks before any external call, incl.
    // the trunc/mask index quirks: negative wrap, NaN -> 0,
    // saturating huge values.
    {
        const struct { float x, y; int i, j; } cases[] = {
            {1.9f, 2.1f, 1, 2},     {-1.5f, 33.9f, 31, 1},
            {NAN, -0.5f, 0, 0},     {1e30f, -1e30f, 31, 0},
            {-32.0f, 64.0f, 0, 0},
        };
        for (const auto& c : cases) {
            Reset(60);
            CCreepingFire::m_aFireStatus[c.i][c.j] = 5;
            CHECK(!CCreepingFire::TryToStartFireAtCoors(
                CVector(c.x, c.y, 10.0f), 0, true, false, 10.0f));
            CHECK(g_pvlCalls == 0 && g_startCalls == 0);
            CHECK(CCreepingFire::m_aFireStatus[c.i][c.j] == 5);
        }
    }

    // Plenty gate: 5 inactive fires block, the 6th lets it
    // through; only flag bit 0 counts as active.
    {
        Reset(5);
        CHECK(!CCreepingFire::TryToStartFireAtCoors(
            CVector(1.0f, 2.0f, 10.0f), 0, false, false, 10.0f));
        CHECK(g_pvlCalls == 0 && g_startCalls == 0);

        Reset(6);
        for (int i = 0; i < 6; ++i)
            Manager().m_Fires[i].m_nFlags = 0xFE; // inactive
        for (int i = 6; i < 60; ++i)
            Manager().m_Fires[i].m_nFlags = 0xFF; // active
        CHECK(CCreepingFire::TryToStartFireAtCoors(
            CVector(1.0f, 2.0f, 10.0f), 0, false, false, 10.0f));
        CHECK(g_pvlCalls == 1 && g_startCalls == 1);
    }

    // Ground search: arguments, and a miss leaves the cell 0
    // and never reaches StartFire.
    {
        Reset(60);
        g_pvlResult = false;
        CHECK(!CCreepingFire::TryToStartFireAtCoors(
            CVector(3.0f, 4.0f, 12.0f), 2, true, true, 10.0f));
        CHECK(g_pvlCalls == 1 && g_startCalls == 0);
        CHECK(g_pvlPos.x == 3.0f && g_pvlPos.y == 4.0f &&
              g_pvlPos.z == 12.0f);
        CHECK(g_pvlDistZ == 2.0f); // z - zRange
        CHECK(g_pvlBools[0] && !g_pvlBools[1] && !g_pvlBools[2] &&
              !g_pvlBools[3] && !g_pvlBools[4] && !g_pvlBools[5]);
        CHECK(g_pvlStoredPoly == nullptr);
        CHECK(CCreepingFire::m_aFireStatus[3][4] == 0);
    }

    // StartFire failure: false, but the cell stays 6 (quirk).
    // Also pins the StartFire arguments.
    {
        Reset(60);
        g_startResult = nullptr;
        CHECK(!CCreepingFire::TryToStartFireAtCoors(
            CVector(3.0f, 4.0f, 12.0f), -3, false, true, 10.0f));
        CHECK(CCreepingFire::m_aFireStatus[3][4] == 6);
        CHECK(g_startCalls == 1);
        CHECK(g_startThis == &Manager());
        CHECK(g_startPos.x == 3.0f && g_startPos.y == 4.0f &&
              g_startPos.z == 7.5f); // ground z, not pos.z
        CHECK(g_startEntity == nullptr);
        CHECK(g_startTime == 20000);
        CHECK(g_startGenerations == -3);
        // Explicit zeroes here; the original leaves these
        // registers unset and the callee ignores them.
        CHECK(g_startStrength == 0.0f && g_startNoise == 0 &&
              g_startFirstGen == 0);
    }

    // Success: cell 6, flags (old & 0xED) | script bit, and
    // the unused first bool changes nothing.
    {
        for (int script = 0; script <= 1; ++script) {
            for (int unused = 0; unused <= 1; ++unused) {
                Reset(60);
                g_startResult = FakeFire(0xFF);
                CHECK(CCreepingFire::TryToStartFireAtCoors(
                    CVector(3.0f, 4.0f, 12.0f), 5, unused != 0,
                    script != 0, 10.0f));
                CHECK(CCreepingFire::m_aFireStatus[3][4] == 6);
                CHECK(static_cast<uint8>(g_fakeFire[0]) ==
                      (script ? 0xEF : 0xED));
            }
        }
        Reset(60);
        g_startResult = FakeFire(0x10); // first-generation only
        CHECK(CCreepingFire::TryToStartFireAtCoors(
            CVector(3.0f, 4.0f, 12.0f), 5, false, true, 10.0f));
        CHECK(static_cast<uint8>(g_fakeFire[0]) == 0x02);
    }

    if (failures == 0)
        std::printf("test_creeping_fire: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
