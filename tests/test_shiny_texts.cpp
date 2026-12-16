// Host tests for CShinyTexts (reversed, not
// device-verified). TheCamera is reversed elsewhere, so its
// storage stub is weak (the strong definition wins when
// linked); the RenderWare functions, LittleTest and the
// temp geometry buffers have no reversed definition yet,
// so their stubs are strong.

#include "../source/game/Renderer/ShinyTexts.h"

#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- stub state -------------------------------------------------------
static std::string g_log;
static bool g_transformResult = true;
static uint32 g_transformVerts, g_transformFlags;
static void* g_transformMatrix;
static int32 g_indexedType, g_indexedCount;

struct StubVertex {
    CVector pos;
    CVector normal;
    uint32 colour;
    float u, v;
};
static StubVertex g_verts[4096];
static uint16 g_indexList[8192];
static void* g_raster1 = reinterpret_cast<void*>(0x1111);
static void* g_raster2 = reinterpret_cast<void*>(0x2222);
static void* g_tex1Storage = g_raster1;
static void* g_tex2Storage = g_raster2;

// TheCamera storage as raw bytes (m_transform +0x08,
// m_pMat +0x18 from Core/Placeable.h); weak so the real
// definition wins when linked.
alignas(8) __attribute__((weak)) uint8 stub_TheCamera[0xDB0]
    asm("TheCamera");

// ---- strong stubs (not reversed yet) -----------------------------------
void* gpHandManTex;
StubVertex stub_TempVertexBuffer[4096] asm("TempVertexBuffer");
uint16 stub_TempBufferRenderIndexList[8192]
    asm("TempBufferRenderIndexList");
int32 TempBufferIndicesStored;
int32 TempBufferVerticesStored;

void stub_LittleTest() asm("_Z10LittleTestv");
void stub_LittleTest() { g_log += "L;"; }

int32 stub_RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stub_RwRenderStateSet(int32 state, void* value) {
    char buf[32];
    if (state == 1)
        std::snprintf(buf, sizeof(buf), "S1=%s;",
                      value == g_raster1 ? "R1" : "R2");
    else
        std::snprintf(buf, sizeof(buf), "S%d=%d;", state,
                      static_cast<int>(
                          reinterpret_cast<uintptr_t>(value)));
    g_log += buf;
    return 1;
}

void* stub_RwIm3DTransform(void* vertices, uint32 numVertices,
                           void* matrix, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_RwIm3DTransform(void* vertices, uint32 numVertices,
                           void* matrix, uint32 flags) {
    g_log += "T;";
    g_transformVerts = numVertices;
    g_transformMatrix = matrix;
    g_transformFlags = flags;
    std::memcpy(g_verts, vertices,
                numVertices * sizeof(StubVertex));
    return g_transformResult ? reinterpret_cast<void*>(1)
                             : nullptr;
}

int32 stub_RwIm3DRenderIndexedPrimitive(int32 type,
                                        uint16* indices,
                                        int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 stub_RwIm3DRenderIndexedPrimitive(int32 type,
                                        uint16* indices,
                                        int32 numIndices) {
    g_log += "I;";
    g_indexedType = type;
    g_indexedCount = numIndices;
    std::memcpy(g_indexList, indices,
                numIndices * sizeof(uint16));
    return 1;
}

int32 stub_RwIm3DEnd() asm("_Z9RwIm3DEndv");
int32 stub_RwIm3DEnd() {
    g_log += "E;";
    return 1;
}

// ---- helpers ------------------------------------------------------------
static float& camFloat(int offset) {
    return *reinterpret_cast<float*>(stub_TheCamera + offset);
}
static void setCamTransform(float x, float y, float z) {
    *reinterpret_cast<void**>(stub_TheCamera + 0x18) = nullptr;
    camFloat(0x08) = x;
    camFloat(0x0C) = y;
    camFloat(0x10) = z;
}

static void resetAll() {
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    std::memset(static_cast<void*>(CShinyTexts::aShinyTexts), 0,
                sizeof(CShinyTexts::aShinyTexts));
    std::memset(static_cast<void*>(stub_TempVertexBuffer), 0,
                sizeof(stub_TempVertexBuffer));
    CShinyTexts::NumShinyTexts = 0;
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
    gpHandManTex = &g_tex1Storage;
    g_transformResult = true;
    g_log.clear();
}

static void registerQuad(float x, uint8 type, uint8 r, uint8 g,
                         uint8 b, float maxDist) {
    CShinyTexts::RegisterOne(
        CVector(x, 0, 0), CVector(x, 1, 0), CVector(x, 0, 1),
        CVector(x, 1, 1), 0.0f, 0.25f, 0.5f, 0.75f, 1.0f,
        0.125f, 0.375f, 0.625f, type, r, g, b, maxDist);
}

int main() {
    // Init zeroes only the count.
    resetAll();
    CShinyTexts::aShinyTexts[0].Red = 77;
    CShinyTexts::NumShinyTexts = 5;
    CShinyTexts::Init();
    CHECK(CShinyTexts::NumShinyTexts == 0);
    CHECK(CShinyTexts::aShinyTexts[0].Red == 77);

    // RegisterOne inside half range: no fade, fields stored.
    resetAll();
    setCamTransform(0, 0, 0);
    registerQuad(10, CShinyText::HANDMAN, 255, 128, 3, 60.0f);
    CHECK(CShinyTexts::NumShinyTexts == 1);
    const CShinyText& t0 = CShinyTexts::aShinyTexts[0];
    CHECK_F(t0.DistToCam, 10.0f);
    CHECK(t0.Type == 1 && t0.Red == 255 && t0.Green == 128 &&
          t0.Blue == 3);
    CHECK_F(t0.Coors4.y, 1.0f);
    CHECK_F(t0.Tex1V, 0.25f);
    CHECK_F(t0.Tex4U, 0.375f);
    CHECK_F(t0.Tex4V, 0.625f);

    // Exactly half range: still no fade (dist <= half).
    registerQuad(30, CShinyText::HANDMAN, 100, 101, 102, 60.0f);
    CHECK(CShinyTexts::aShinyTexts[1].Red == 100);

    // Outer half: linear fade, truncated. dist 45/60 ->
    // factor 0.5; 255->127, 101->50, 3->1. Type not faded.
    registerQuad(45, CShinyText::WINDOW, 255, 101, 3, 60.0f);
    const CShinyText& t2 = CShinyTexts::aShinyTexts[2];
    CHECK(t2.Type == 2);
    CHECK(t2.Red == 127 && t2.Green == 50 && t2.Blue == 1);

    // Exactly maxDist: accepted, colours fade to 0.
    registerQuad(60, CShinyText::HANDMAN, 255, 255, 255, 60.0f);
    CHECK(CShinyTexts::NumShinyTexts == 4);
    CHECK(CShinyTexts::aShinyTexts[3].Red == 0);

    // Beyond maxDist: rejected, but DistToCam of the next
    // slot is clobbered and nothing else is written.
    CShinyTexts::aShinyTexts[4].Red = 99;
    registerQuad(61, CShinyText::HANDMAN, 1, 2, 3, 60.0f);
    CHECK(CShinyTexts::NumShinyTexts == 4);
    CHECK_F(CShinyTexts::aShinyTexts[4].DistToCam, 61.0f);
    CHECK(CShinyTexts::aShinyTexts[4].Red == 99);

    // NaN distance passes the range check, fades to 0.
    registerQuad(std::nanf(""), CShinyText::HANDMAN, 200, 100,
                 50, 60.0f);
    CHECK(CShinyTexts::NumShinyTexts == 5);
    CHECK(CShinyTexts::aShinyTexts[4].Red == 0);
    CHECK(CShinyTexts::aShinyTexts[4].Type == 1);

    // Camera position via m_pMat->t when a matrix exists.
    resetAll();
    alignas(8) static uint8 fakeMat[0x50];
    std::memset(fakeMat, 0, sizeof(fakeMat));
    *reinterpret_cast<float*>(fakeMat + 0x30) = 3.0f;
    *reinterpret_cast<float*>(fakeMat + 0x34) = 4.0f;
    *reinterpret_cast<void**>(stub_TheCamera + 0x18) = fakeMat;
    camFloat(0x08) = 1000.0f; // ignored while m_pMat set
    registerQuad(3, CShinyText::HANDMAN, 10, 20, 30, 60.0f);
    CHECK_F(CShinyTexts::aShinyTexts[0].DistToCam, 4.0f);

    // Full table: 33rd registration is a no-op and does not
    // even clobber DistToCam.
    resetAll();
    setCamTransform(0, 0, 0);
    for (int i = 0; i < 32; ++i)
        registerQuad(1, CShinyText::HANDMAN, 1, 2, 3, 60.0f);
    CHECK(CShinyTexts::NumShinyTexts == 32);
    CShinyTexts::aShinyTexts[0].DistToCam = -1.0f;
    registerQuad(2, CShinyText::HANDMAN, 9, 9, 9, 60.0f);
    CHECK(CShinyTexts::NumShinyTexts == 32);
    CHECK_F(CShinyTexts::aShinyTexts[0].DistToCam, -1.0f);

    // Render with zero count touches nothing.
    resetAll();
    TempBufferIndicesStored = 7;
    TempBufferVerticesStored = 9;
    CShinyTexts::Render();
    CHECK(g_log.empty());
    CHECK(TempBufferIndicesStored == 7);
    CHECK(TempBufferVerticesStored == 9);

    // Negative count: states set/reset, counters zeroed,
    // count zeroed, nothing drawn.
    resetAll();
    CShinyTexts::NumShinyTexts = -3;
    TempBufferIndicesStored = 7;
    TempBufferVerticesStored = 9;
    CShinyTexts::Render();
    CHECK(g_log == "S20=1;S8=0;S10=2;S11=2;"
                   "S12=0;S8=1;S10=5;S11=6;");
    CHECK(CShinyTexts::NumShinyTexts == 0);
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);

    // Render: HANDMAN quads drawn, WINDOW skipped, texture
    // state set once, normals left stale, alpha forced.
    resetAll();
    setCamTransform(0, 0, 0);
    registerQuad(10, CShinyText::HANDMAN, 255, 128, 3, 60.0f);
    registerQuad(20, CShinyText::WINDOW, 9, 9, 9, 60.0f);
    registerQuad(15, CShinyText::HANDMAN, 1, 2, 3, 60.0f);
    for (int i = 0; i < 8; ++i)
        stub_TempVertexBuffer[i].normal = CVector(7, 8, 9);
    CShinyTexts::Render();
    CHECK(g_log == "S20=1;S8=0;S10=2;S11=2;S1=R1;L;T;I;E;"
                   "S12=0;S8=1;S10=5;S11=6;");
    CHECK(CShinyTexts::NumShinyTexts == 0);
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);
    CHECK(g_transformVerts == 8);
    CHECK(g_transformMatrix == nullptr);
    CHECK(g_transformFlags == 1);
    CHECK(g_indexedType == 3);
    CHECK(g_indexedCount == 12);
    const uint16 wantIdx[12] = {0, 1, 2, 2, 1, 3,
                                4, 5, 6, 6, 5, 7};
    CHECK(std::memcmp(g_indexList, wantIdx, sizeof(wantIdx)) ==
          0);
    CHECK_F(g_verts[0].pos.x, 10.0f);
    CHECK_F(g_verts[3].pos.y, 1.0f);
    CHECK_F(g_verts[3].pos.z, 1.0f);
    CHECK_F(g_verts[4].pos.x, 15.0f);
    CHECK(g_verts[0].colour == 0xFF0380FFu);
    CHECK(g_verts[7].colour == 0xFF030201u);
    CHECK_F(g_verts[0].u, 0.0f);
    CHECK_F(g_verts[0].v, 0.25f);
    CHECK_F(g_verts[1].u, 0.5f);
    CHECK_F(g_verts[1].v, 0.75f);
    CHECK_F(g_verts[2].u, 1.0f);
    CHECK_F(g_verts[2].v, 0.125f);
    CHECK_F(g_verts[3].u, 0.375f);
    CHECK_F(g_verts[3].v, 0.625f);
    CHECK_F(g_verts[0].normal.x, 7.0f);
    CHECK_F(g_verts[7].normal.z, 9.0f);

    // Render with failing transform: no indexed draw/end,
    // counters still zeroed, states still reset.
    resetAll();
    setCamTransform(0, 0, 0);
    registerQuad(10, CShinyText::HANDMAN, 1, 2, 3, 60.0f);
    g_transformResult = false;
    CShinyTexts::Render();
    CHECK(g_log == "S20=1;S8=0;S10=2;S11=2;S1=R1;L;T;"
                   "S12=0;S8=1;S10=5;S11=6;");
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);

    // RenderOutGeometryBuffer: no indices -> total no-op.
    resetAll();
    TempBufferVerticesStored = 9;
    CShinyTexts::RenderOutGeometryBuffer();
    CHECK(g_log.empty());
    CHECK(TempBufferVerticesStored == 9);

    // RenderOutGeometryBuffer: flush order and zeroing.
    TempBufferIndicesStored = 6;
    TempBufferVerticesStored = 4;
    CShinyTexts::RenderOutGeometryBuffer();
    CHECK(g_log == "L;T;I;E;");
    CHECK(g_transformVerts == 4);
    CHECK(g_indexedCount == 6);
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);

    // RenderOutGeometryBuffer with failing transform.
    g_log.clear();
    g_transformResult = false;
    TempBufferIndicesStored = 6;
    TempBufferVerticesStored = 4;
    CShinyTexts::RenderOutGeometryBuffer();
    CHECK(g_log == "L;T;");
    CHECK(TempBufferIndicesStored == 0);
    CHECK(TempBufferVerticesStored == 0);

    if (failures == 0)
        std::printf("test_shiny_texts: all checks passed\n");
    return failures ? 1 : 0;
}
