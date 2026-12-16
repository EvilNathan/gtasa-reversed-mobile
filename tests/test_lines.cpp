// Host tests for CLines (reversed, not device-verified).
// Externals are stubbed here only, weak and out-of-line so
// a future strong definition wins; TempVertexBuffer storage
// is owned here, v / LinesVertexBuffer come from Lines.cpp.

#include "../source/game/Renderer/Lines.h"
#include "../source/game/Renderer/Mirrors.h"

#include <cmath>
#include <cstdint>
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
enum EventKind {
    EV_LITTLE,
    EV_TRANSFORM,
    EV_RENDER_LINE,
    EV_INDEXED,
    EV_END,
    EV_STATE,
    EV_IM2D,
};
struct Event {
    int kind;
    int32 a;
    std::uintptr_t b;
};
static Event g_events[64];
static int g_eventCount;
static bool g_transformOk = true;
static void* g_transformVerts;
static uint32 g_transformCount, g_transformFlags;
static void* g_transformMatrix;
static uint16* g_indexedIndices;

static void Log(int kind, int32 a, std::uintptr_t b) {
    g_events[g_eventCount++] = {kind, a, b};
}

__attribute__((weak)) void stub_littleTest() asm("_Z10LittleTestv");
__attribute__((weak)) void stub_littleTest() { Log(EV_LITTLE, 0, 0); }

__attribute__((weak)) void* stub_im3dTransform(void* vertices,
                                                uint32 count,
                                                void* matrix,
                                                uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
__attribute__((weak)) void* stub_im3dTransform(void* vertices,
                                                uint32 count,
                                                void* matrix,
                                                uint32 flags) {
    Log(EV_TRANSFORM, static_cast<int32>(count), flags);
    g_transformVerts = vertices;
    g_transformCount = count;
    g_transformMatrix = matrix;
    g_transformFlags = flags;
    return g_transformOk ? vertices : nullptr;
}

__attribute__((weak)) int32 stub_im3dRenderLine(int32 a, int32 b)
    asm("_Z16RwIm3DRenderLineii");
__attribute__((weak)) int32 stub_im3dRenderLine(int32 a, int32 b) {
    Log(EV_RENDER_LINE, a, static_cast<std::uintptr_t>(b));
    return 0;
}

__attribute__((weak)) int32 stub_im3dIndexed(int32 type,
                                              uint16* indices,
                                              int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
__attribute__((weak)) int32 stub_im3dIndexed(int32 type, uint16* indices,
                                              int32 count) {
    Log(EV_INDEXED, type, static_cast<std::uintptr_t>(count));
    g_indexedIndices = indices;
    return 0;
}

__attribute__((weak)) int32 stub_im3dEnd() asm("_Z9RwIm3DEndv");
__attribute__((weak)) int32 stub_im3dEnd() {
    Log(EV_END, 0, 0);
    return 0;
}

__attribute__((weak)) int32 stub_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
__attribute__((weak)) int32 stub_renderStateSet(int32 state,
                                                void* value) {
    Log(EV_STATE, state, reinterpret_cast<std::uintptr_t>(value));
    return 0;
}

__attribute__((weak)) int32 stub_im2dLine(void* vertices, int32 count,
                                           int32 a, int32 b)
    asm("_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii");
__attribute__((weak)) int32 stub_im2dLine(void* vertices, int32 count,
                                           int32 a, int32 b) {
    Log(EV_IM2D, count,
        static_cast<std::uintptr_t>(a * 16 + b));
    CHECK(vertices != nullptr);
    return 0;
}

// ---- external storage ---------------------------------------------------
RxObjSpace3DVertex g_tempVerts[64] asm("TempVertexBuffer");
extern RxObjSpace3DVertex v[2];            // Lines.cpp
extern RwOpenGLVertex LinesVertexBuffer[2]; // Lines.cpp

static void Reset() {
    g_eventCount = 0;
    g_transformOk = true;
    g_transformVerts = nullptr;
    g_transformCount = g_transformFlags = 0;
    g_transformMatrix = reinterpret_cast<void*>(1);
    g_indexedIndices = nullptr;
    std::memset(static_cast<void*>(v), 0xA5, sizeof(v));
    std::memset(static_cast<void*>(g_tempVerts), 0xA5,
                sizeof(g_tempVerts));
    std::memset(static_cast<void*>(LinesVertexBuffer), 0xA5,
                sizeof(LinesVertexBuffer));
}

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

static uint32 BSwap(uint32 c) {
    return ((c & 0xFFu) << 24) | ((c & 0xFF00u) << 8) |
           ((c >> 8) & 0xFF00u) | (c >> 24);
}

int main() {
    // ---- RenderLineNoClipping -----------------------------------------
    Reset();
    CLines::RenderLineNoClipping(1, 2, 3, 4, 5, 6, 0x11223344u,
                                 0xAABBCCDDu);
    CHECK(g_eventCount == 4);
    CHECK(g_events[0].kind == EV_LITTLE);
    CHECK(g_events[1].kind == EV_TRANSFORM && g_events[1].a == 2 &&
          g_events[1].b == 0);
    CHECK(g_transformVerts == static_cast<void*>(v));
    CHECK(g_transformMatrix == nullptr && g_transformFlags == 0);
    CHECK(g_events[2].kind == EV_RENDER_LINE && g_events[2].a == 0 &&
          g_events[2].b == 1);
    CHECK(g_events[3].kind == EV_END);
    CHECK(v[0].pos.x == 1 && v[0].pos.y == 2 && v[0].pos.z == 3);
    CHECK(v[1].pos.x == 4 && v[1].pos.y == 5 && v[1].pos.z == 6);
    CHECK(v[0].colour == BSwap(0x11223344u)); // 0x44332211
    CHECK(v[1].colour == BSwap(0xAABBCCDDu));
    // Normal/uv untouched (sentinel survives).
    CHECK(v[0].normal.x == v[1].normal.x && v[0].u == v[1].u);
    uint32 sentinel;
    std::memcpy(&sentinel, &v[0].normal.x, 4);
    CHECK(sentinel == 0xA5A5A5A5u);

    // Transform failure: vertices still written, no draw/end.
    Reset();
    g_transformOk = false;
    CLines::RenderLineNoClipping(7, 8, 9, 10, 11, 12, 1, 2);
    CHECK(g_eventCount == 2);
    CHECK(g_events[0].kind == EV_LITTLE &&
          g_events[1].kind == EV_TRANSFORM);
    CHECK(v[0].pos.x == 7 && v[1].pos.z == 12);

    // ---- RenderLineWithClipping: zero length = 1 segment --------------
    Reset();
    CLines::RenderLineWithClipping(3, 3, 3, 3, 3, 3, 0x10203040u,
                                   0x50607080u);
    CHECK(g_transformVerts == static_cast<void*>(g_tempVerts));
    CHECK(g_transformCount == 2 && g_transformFlags == 0);
    CHECK(g_events[2].kind == EV_INDEXED && g_events[2].a == 1 &&
          g_events[2].b == 2);
    CHECK(g_indexedIndices != nullptr && g_indexedIndices[0] == 0 &&
          g_indexedIndices[1] == 1);
    CHECK(g_tempVerts[0].pos.x == 3 && g_tempVerts[1].pos.x == 3);
    CHECK(g_tempVerts[0].colour == BSwap(0x10203040u));
    CHECK(g_tempVerts[1].colour == BSwap(0x50607080u));

    // ---- Length 12.5 -> trunc(12.5/2.5+1) = 6 segments -----------------
    Reset();
    CLines::RenderLineWithClipping(0, 0, 0, 12.5f, 0, 0, 0x00000000u,
                                   0x000000FFu);
    CHECK(g_transformCount == 12);
    CHECK(g_events[2].kind == EV_INDEXED && g_events[2].b == 12);
    for (int i = 0; i < 12; i++)
        CHECK(g_indexedIndices[i] == i);
    // Segment endpoints are independent pairs at t=i/6,(i+1)/6.
    CHECK(Near(g_tempVerts[0].pos.x, 0));
    CHECK(Near(g_tempVerts[1].pos.x, 12.5f / 6));
    CHECK(Near(g_tempVerts[2].pos.x, 12.5f / 6));
    CHECK(Near(g_tempVerts[11].pos.x, 12.5f));
    // Byte 0 interpolates 0 -> 255, packed into the top byte,
    // truncated: t=0.5 (vertex 6 start of segment 3) -> 127.
    CHECK((g_tempVerts[6].colour >> 24) == 127u);
    CHECK((g_tempVerts[11].colour >> 24) == 255u);
    CHECK(g_tempVerts[0].colour == 0u);

    // ---- Cap at 7 segments; NaN distance also gives 7 ------------------
    Reset();
    CLines::RenderLineWithClipping(0, 0, 0, 1000, 0, 0, 0, 0);
    CHECK(g_transformCount == 14);
    CHECK(g_events[2].b == 14);
    CHECK(g_indexedIndices[13] == 13);

    Reset();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CLines::RenderLineWithClipping(nan, 0, 0, 1, 0, 0, 0, 0);
    CHECK(g_transformCount == 14); // fminnm quirk
    CHECK(std::isnan(g_tempVerts[0].pos.x));

    // Diagonal length: 3-4-5 triangle -> dist 5 -> 3 segments.
    Reset();
    CLines::RenderLineWithClipping(0, 0, 0, 3, 4, 0, 0xFF000000u,
                                   0x00FF0000u);
    CHECK(g_transformCount == 6);
    CHECK(Near(g_tempVerts[3].pos.x, 2) && Near(g_tempVerts[3].pos.y, 8.0f / 3));
    // Byte 3: 255 -> 0 packed in low byte; byte 2: 0 -> 255
    // packed at <<8. t=1/3: low = trunc(255-85)=170,
    // next = trunc(85)=85.
    CHECK((g_tempVerts[1].colour & 0xFFu) == 170u);
    CHECK(((g_tempVerts[1].colour >> 8) & 0xFFu) == 85u);

    // Transform failure in clipping path: no indexed draw/end.
    Reset();
    g_transformOk = false;
    CLines::RenderLineWithClipping(0, 0, 0, 1, 0, 0, 0, 0);
    CHECK(g_eventCount == 2);

    // ---- ImmediateLine2D ------------------------------------------------
    Reset();
    CLines::ImmediateLine2D(10, 20, 30, 40, 1, 2, 3, 4, 5, 6, 7, 8);
    const int32 wantStates[10][2] = {{8, 1},  {6, 0},  {12, 1},
                                      {10, 5}, {11, 6}, {9, 2},
                                      {1, 0},  {12, 0}, {6, 1},
                                      {8, 1}};
    CHECK(g_eventCount == 11);
    for (int i = 0; i < 7; i++) {
        CHECK(g_events[i].kind == EV_STATE);
        CHECK(g_events[i].a == wantStates[i][0]);
        CHECK(g_events[i].b ==
              static_cast<std::uintptr_t>(wantStates[i][1]));
    }
    CHECK(g_events[7].kind == EV_IM2D && g_events[7].a == 2 &&
          g_events[7].b == 1); // count 2, verts 0,1
    for (int i = 0; i < 3; i++) {
        CHECK(g_events[8 + i].kind == EV_STATE);
        CHECK(g_events[8 + i].a == wantStates[7 + i][0]);
        CHECK(g_events[8 + i].b ==
              static_cast<std::uintptr_t>(wantStates[7 + i][1]));
    }
    CHECK(LinesVertexBuffer[0].x == 10 && LinesVertexBuffer[0].y == 20);
    CHECK(LinesVertexBuffer[1].x == 30 && LinesVertexBuffer[1].y == 40);
    const uint8* c0 =
        reinterpret_cast<const uint8*>(&LinesVertexBuffer[0].colour);
    const uint8* c1 =
        reinterpret_cast<const uint8*>(&LinesVertexBuffer[1].colour);
    CHECK(c0[0] == 1 && c0[1] == 2 && c0[2] == 3 && c0[3] == 4);
    CHECK(c1[0] == 5 && c1[1] == 6 && c1[2] == 7 && c1[3] == 8);
    // z/rhw/s/t untouched.
    uint32 zsentinel;
    std::memcpy(&zsentinel, &LinesVertexBuffer[0].z, 4);
    CHECK(zsentinel == 0xA5A5A5A5u);
    std::memcpy(&zsentinel, &LinesVertexBuffer[1].t, 4);
    CHECK(zsentinel == 0xA5A5A5A5u);

    // Negative / large coordinates convert through float.
    Reset();
    CLines::ImmediateLine2D(-5, 100000, 0, -1, 255, 0, 128, 64,
                            0, 255, 64, 128);
    CHECK(LinesVertexBuffer[0].x == -5 && LinesVertexBuffer[0].y == 100000);
    CHECK(LinesVertexBuffer[1].y == -1);

    if (failures == 0)
        std::printf("test_lines: all checks passed\n");
    return failures ? 1 : 0;
}
