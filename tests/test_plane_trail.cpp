// Host tests for CPlaneTrail (reversed, not
// device-verified). Externals are stubbed here only;
// symbols already reversed in other TUs and
// not-yet-reversed siblings alike get weak out-of-line
// stubs so a future strong definition wins.

#include "../source/game/Renderer/PlaneTrail.h"

#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- stub state -------------------------------------------------------
struct StateCall {
    int32 state;
    uintptr_t value;
};
static StateCall g_states[16];
static int g_stateCount, g_transformCount, g_renderCount, g_endCount;
static void* g_transformVerts;
static uint32 g_transformCountVerts, g_transformFlags;
static void* g_transformMatrix;
static bool g_transformOk = true;
static int32 g_renderType, g_renderIndices;
static uint16* g_renderIndexPtr;

__attribute__((weak)) int32 stub_renderStateSet(int32 state,
                                                void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
__attribute__((weak)) int32 stub_renderStateSet(int32 state,
                                                void* value) {
    g_states[g_stateCount++] = {
        state, reinterpret_cast<uintptr_t>(value)};
    return 0;
}
__attribute__((weak)) void* stub_im3dTransform(void* vertices,
                                               uint32 count,
                                               void* matrix,
                                               uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
__attribute__((weak)) void* stub_im3dTransform(void* vertices,
                                               uint32 count,
                                               void* matrix,
                                               uint32 flags) {
    g_transformCount++;
    g_transformVerts = vertices;
    g_transformCountVerts = count;
    g_transformMatrix = matrix;
    g_transformFlags = flags;
    return g_transformOk ? vertices : nullptr;
}
__attribute__((weak)) int32 stub_im3dRenderIndexed(int32 type,
                                                   uint16* indices,
                                                   int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
__attribute__((weak)) int32 stub_im3dRenderIndexed(int32 type,
                                                   uint16* indices,
                                                   int32 count) {
    g_renderCount++;
    g_renderType = type;
    g_renderIndexPtr = indices;
    g_renderIndices = count;
    return 0;
}
__attribute__((weak)) int32 stub_im3dEnd() asm("_Z9RwIm3DEndv");
__attribute__((weak)) int32 stub_im3dEnd() {
    g_endCount++;
    return 0;
}

// ---- external storage (owned here for the host test) ------------------
uint32 CTimer::m_snTimeInMilliseconds;
struct TestVertex {
    CVector pos;
    CVector normal;
    uint32 colour;
    float u, v;
};
static_assert(sizeof(TestVertex) == 0x24, "vertex stride");
TestVertex g_verts[16] asm("TempVertexBuffer");
uint16 g_trailIndices[32] asm("TrailIndices") = {
    0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8,
    8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16};

static CPlaneTrail g_trail;

static void resetState() {
    g_stateCount = g_transformCount = g_renderCount = g_endCount = 0;
    g_transformOk = true;
    CTimer::m_snTimeInMilliseconds = 0;
    std::memset(static_cast<void*>(&g_trail), 0, sizeof(g_trail));
    std::memset(static_cast<void*>(g_verts), 0xA5, sizeof(g_verts));
}
static bool pointIs(const CVector& p, float x) {
    return p.x == x && p.y == x + 0.5f && p.z == x + 0.25f;
}
static CVector point(float x) {
    return CVector(x, x + 0.5f, x + 0.25f);
}

int main() {
    // ---- Init: zeroes times only, points stale -----------------------
    resetState();
    for (auto& p : g_trail.aPoints)
        p = point(1.0f);
    for (auto& t : g_trail.aTimeWhenAdded)
        t = 12345;
    g_trail.Init();
    for (auto& t : g_trail.aTimeWhenAdded)
        CHECK(t == 0);
    for (auto& p : g_trail.aPoints)
        CHECK(pointIs(p, 1.0f));

    // ---- RegisterPoint: first point stamps slot 0 --------------------
    resetState();
    CTimer::m_snTimeInMilliseconds = 5000;
    g_trail.RegisterPoint(point(10.0f));
    CHECK(pointIs(g_trail.aPoints[0], 10.0f));
    CHECK(g_trail.aTimeWhenAdded[0] == 5000);
    CHECK(g_trail.aTimeWhenAdded[1] == 0);

    // Young slot 0 (< 2001 ms): replaced in place, time NOT
    // refreshed, nothing shifts.
    CTimer::m_snTimeInMilliseconds = 6000;
    g_trail.RegisterPoint(point(20.0f));
    CHECK(pointIs(g_trail.aPoints[0], 20.0f));
    CHECK(g_trail.aTimeWhenAdded[0] == 5000);
    CHECK(g_trail.aTimeWhenAdded[1] == 0);
    CTimer::m_snTimeInMilliseconds = 7000; // age 2000, still young
    g_trail.RegisterPoint(point(30.0f));
    CHECK(pointIs(g_trail.aPoints[0], 30.0f));
    CHECK(g_trail.aTimeWhenAdded[0] == 5000);

    // Age exactly 2001: whole trail shifts, fresh stamp.
    CTimer::m_snTimeInMilliseconds = 7001;
    g_trail.RegisterPoint(point(40.0f));
    CHECK(pointIs(g_trail.aPoints[0], 40.0f));
    CHECK(g_trail.aTimeWhenAdded[0] == 7001);
    CHECK(pointIs(g_trail.aPoints[1], 30.0f));
    CHECK(g_trail.aTimeWhenAdded[1] == 5000);

    // Next shift pushes history one more slot.
    CTimer::m_snTimeInMilliseconds = 9002;
    g_trail.RegisterPoint(point(50.0f));
    CHECK(pointIs(g_trail.aPoints[0], 50.0f));
    CHECK(pointIs(g_trail.aPoints[1], 40.0f));
    CHECK(g_trail.aTimeWhenAdded[1] == 7001);
    CHECK(pointIs(g_trail.aPoints[2], 30.0f));
    CHECK(g_trail.aTimeWhenAdded[2] == 5000);

    // Full trail: slot 15 is dropped on shift.
    resetState();
    for (int i = 0; i < 16; i++) {
        g_trail.aPoints[i] = point(static_cast<float>(i));
        g_trail.aTimeWhenAdded[i] = 1000 + i;
    }
    CTimer::m_snTimeInMilliseconds = 3001; // age of slot 0 = 2001
    g_trail.RegisterPoint(point(99.0f));
    CHECK(pointIs(g_trail.aPoints[1], 0.0f));
    CHECK(pointIs(g_trail.aPoints[15], 14.0f));
    CHECK(g_trail.aTimeWhenAdded[15] == 1014);

    // Future timestamp wraps to a huge age and shifts.
    resetState();
    g_trail.aPoints[0] = point(1.0f);
    g_trail.aTimeWhenAdded[0] = 10000;
    CTimer::m_snTimeInMilliseconds = 9000;
    g_trail.RegisterPoint(point(2.0f));
    CHECK(pointIs(g_trail.aPoints[0], 2.0f));
    CHECK(g_trail.aTimeWhenAdded[0] == 9000);
    CHECK(pointIs(g_trail.aPoints[1], 1.0f));
    CHECK(g_trail.aTimeWhenAdded[1] == 10000);

    // ---- Render: scaled alpha truncates to 0 -> total no-op ----------
    resetState();
    CTimer::m_snTimeInMilliseconds = 100000;
    g_trail.aPoints[0] = point(1.0f);
    g_trail.aTimeWhenAdded[0] = 1; // long expired, must survive
    g_trail.Render(0.0f);
    g_trail.Render(0.001f); // 0.11 -> trunc 0
    g_trail.Render(std::numeric_limits<float>::quiet_NaN());
    CHECK(g_trail.aTimeWhenAdded[0] == 1);
    CHECK(g_stateCount == 0 && g_transformCount == 0);
    CHECK(g_verts[0].colour == 0xA5A5A5A5u);

    // ---- Render: fade, expiry, draw ----------------------------------
    resetState();
    CTimer::m_snTimeInMilliseconds = 100000;
    auto setPoint = [](int i, float x, uint32 added) {
        g_trail.aPoints[i] = point(x);
        g_trail.aTimeWhenAdded[i] = added;
    };
    setPoint(0, 0.0f, 100000); // age 0: fade capped at 1
    setPoint(1, 1.0f, 80000);  // age 20000: fade exactly 1
    setPoint(2, 2.0f, 75000);  // age 25000: fade 0.5
    setPoint(3, 3.0f, 70000);  // age 30000: vertex, alpha 0
    setPoint(4, 4.0f, 69999);  // age 30001: expired, no vertex
    setPoint(5, 5.0f, 0);      // never added: skipped
    setPoint(6, 6.0f, 100001); // future: wraps, expired
    g_trail.Render(1.0f);      // scaled = 110, not 255
    CHECK(g_trail.aTimeWhenAdded[4] == 0);
    CHECK(g_trail.aTimeWhenAdded[6] == 0);
    CHECK(g_trail.aTimeWhenAdded[3] == 70000); // not expired
    CHECK(pointIs(g_verts[0].pos, 0.0f));
    CHECK(g_verts[0].colour == 0x6EFFFFFFu); // 110 << 24 | white
    CHECK(g_verts[1].colour == 0x6EFFFFFFu);
    CHECK(pointIs(g_verts[2].pos, 2.0f));
    CHECK(g_verts[2].colour == 0x37FFFFFFu); // 55 << 24
    CHECK(pointIs(g_verts[3].pos, 3.0f));
    CHECK(g_verts[3].colour == 0x00FFFFFFu);
    // normal/u/v never written (sentinel survives).
    uint32 sentinelBits;
    std::memcpy(&sentinelBits, &g_verts[0].normal.x, 4);
    CHECK(sentinelBits == 0xA5A5A5A5u);
    std::memcpy(&sentinelBits, &g_verts[0].u, 4);
    CHECK(sentinelBits == 0xA5A5A5A5u);
    CHECK(g_verts[4].colour == 0xA5A5A5A5u); // only 4 vertices
    CHECK(g_stateCount == 4);
    CHECK(g_states[0].state == 12 && g_states[0].value == 1);
    CHECK(g_states[1].state == 10 && g_states[1].value == 5);
    CHECK(g_states[2].state == 11 && g_states[2].value == 6);
    CHECK(g_states[3].state == 1 && g_states[3].value == 0);
    CHECK(g_transformCount == 1);
    CHECK(g_transformVerts == static_cast<void*>(g_verts));
    CHECK(g_transformCountVerts == 4);
    CHECK(g_transformMatrix == nullptr);
    CHECK(g_transformFlags == 0x18);
    CHECK(g_renderCount == 1 && g_renderType == 1);
    CHECK(g_renderIndexPtr == g_trailIndices);
    CHECK(g_renderIndices == 6); // 2*4-2
    CHECK(g_endCount == 1);

    // Alpha scaling truncates: 0.5 * 110 = 55.
    resetState();
    CTimer::m_snTimeInMilliseconds = 50000;
    setPoint(0, 0.0f, 50000);
    setPoint(1, 1.0f, 50000);
    g_trail.Render(0.5f);
    CHECK(g_verts[0].colour == 0x37FFFFFFu);

    // Negative alpha wraps into the colour byte: -110 & 0xFF.
    resetState();
    CTimer::m_snTimeInMilliseconds = 50000;
    setPoint(0, 0.0f, 50000);
    setPoint(1, 1.0f, 50000);
    g_trail.Render(-1.0f);
    CHECK(g_verts[0].colour == 0x92FFFFFFu); // 146 << 24
    CHECK(g_renderCount == 1);

    // ---- Render: < 2 vertices still expires, draws nothing -----------
    resetState();
    CTimer::m_snTimeInMilliseconds = 100000;
    setPoint(0, 0.0f, 100000);
    setPoint(1, 1.0f, 60000); // expired
    g_trail.Render(1.0f);
    CHECK(g_trail.aTimeWhenAdded[1] == 0);
    CHECK(g_verts[0].colour == 0x6EFFFFFFu); // vertex written
    CHECK(g_stateCount == 0 && g_transformCount == 0);
    CHECK(g_renderCount == 0 && g_endCount == 0);

    // ---- Render: transform failure skips draw AND End ----------------
    resetState();
    CTimer::m_snTimeInMilliseconds = 50000;
    setPoint(0, 0.0f, 50000);
    setPoint(1, 1.0f, 50000);
    g_transformOk = false;
    g_trail.Render(1.0f);
    CHECK(g_stateCount == 4); // states already set, unrestored
    CHECK(g_transformCount == 1);
    CHECK(g_renderCount == 0 && g_endCount == 0);

    if (failures == 0)
        std::printf("test_plane_trail: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
