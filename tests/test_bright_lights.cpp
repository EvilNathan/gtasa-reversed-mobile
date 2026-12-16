// Host tests for CBrightLights (reversed, not
// device-verified). Externals are stubbed here only; symbols
// already reversed in other TUs and not-yet-reversed
// siblings alike get weak out-of-line stubs so a future
// strong definition wins. rand/sin/cos are the real libc
// ones; rand is made deterministic with srand + a
// precomputed sequence from the same libc.

#include "../source/game/Renderer/BrightLights.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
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
static StateCall g_states[32];
static int g_stateCount;
static int g_littleCount, g_transformCount, g_renderCount, g_endCount;
static uint32 g_transformVerts, g_transformFlags;
static void* g_transformMatrix;
static bool g_transformOk = true;
static int32 g_renderType, g_renderIndices;

__attribute__((weak)) int32 stub_renderStateSet(int32 state, void* value)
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
    g_transformVerts = count;
    g_transformMatrix = matrix;
    g_transformFlags = flags;
    return g_transformOk ? vertices : nullptr;
}
__attribute__((weak)) int32 stub_im3dRenderIndexed(int32 type,
                                                   uint16* indices,
                                                   int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
__attribute__((weak)) int32 stub_im3dRenderIndexed(int32 type,
                                                   uint16*,
                                                   int32 count) {
    g_renderCount++;
    g_renderType = type;
    g_renderIndices = count;
    return 0;
}
__attribute__((weak)) int32 stub_im3dEnd() asm("_Z9RwIm3DEndv");
__attribute__((weak)) int32 stub_im3dEnd() {
    g_endCount++;
    return 0;
}
__attribute__((weak)) void stub_littleTest() asm("_Z10LittleTestv");
__attribute__((weak)) void stub_littleTest() { g_littleCount++; }

// ---- external storage (owned here for the host test) ------------------
struct TestVertex {
    CVector pos;
    CVector normal;
    uint32 colour;
    float u, v;
};
static_assert(sizeof(TestVertex) == 0x24, "vertex stride");
TestVertex g_verts[512] asm("TempVertexBuffer");
uint16 g_indices[4096] asm("TempBufferRenderIndexList");
int32 g_indicesStored asm("TempBufferIndicesStored");
int32 g_verticesStored asm("TempBufferVerticesStored");
alignas(16) uint8 g_camera[0x100] asm("TheCamera");
alignas(16) static uint8 g_matrix[0x40];

template <typename T>
static T& CamField(std::size_t offset) {
    return *reinterpret_cast<T*>(g_camera + offset);
}

static void Reset() {
    g_stateCount = 0;
    g_littleCount = g_transformCount = g_renderCount = g_endCount = 0;
    g_transformOk = true;
    g_indicesStored = g_verticesStored = 0;
    CBrightLights::NumBrightLights = 0;
    std::memset(static_cast<void*>(CBrightLights::aBrightLights), 0,
                sizeof(CBrightLights::aBrightLights));
    std::memset(static_cast<void*>(g_verts), 0xA5, sizeof(g_verts));
    std::memset(g_indices, 0xA5, sizeof(g_indices));
    std::memset(g_camera, 0, sizeof(g_camera));
    std::memset(g_matrix, 0, sizeof(g_matrix));
    CamField<float>(0xF4) = 1.0f; // LODDistMultiplier
}

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// Expected flicker intensity for the n-th rand() after srand(seed).
static int32 IntensityAt(unsigned seed, int n) {
    std::srand(seed);
    int r = 0;
    for (int i = 0; i <= n; i++)
        r = std::rand();
    return static_cast<int32>(static_cast<float>(r & 0xFF) * 0.2f);
}

static CBrightLight& Light(int i) {
    return CBrightLights::aBrightLights[i];
}

int main() {
    // ---- Init / RegisterOne -------------------------------------------
    Reset();
    CBrightLights::NumBrightLights = 7;
    CBrightLights::Init();
    CHECK(CBrightLights::NumBrightLights == 0);

    // Type 0 rejected, slot untouched.
    Light(0).DistToCam = -1.0f;
    CBrightLights::RegisterOne(CVector(3, 4, 0), CVector(0, 0, 1),
                               CVector(1, 0, 0), CVector(0, 1, 0),
                               0, 9, 8, 7);
    CHECK(CBrightLights::NumBrightLights == 0);
    CHECK(Light(0).DistToCam == -1.0f);

    // Accepted: distance from simple-transform camera at origin.
    CBrightLights::RegisterOne(CVector(3, 4, 0), CVector(0, 0, 1),
                               CVector(1, 0, 0), CVector(0, 1, 0),
                               1, 9, 8, 7);
    CHECK(CBrightLights::NumBrightLights == 1);
    CHECK(Near(Light(0).DistToCam, 5.0f));
    CHECK(Light(0).Coors.x == 3 && Light(0).Up.z == 1 &&
          Light(0).Side.x == 1 && Light(0).Front.y == 1);
    CHECK(Light(0).Type == 1 && Light(0).Red == 9 &&
          Light(0).Green == 8 && Light(0).Blue == 7);

    // Too far: rejected, but DistToCam of the next slot is
    // overwritten first (quirk).
    Light(1).Type = 77;
    CBrightLights::RegisterOne(CVector(61, 0, 0), CVector(),
                               CVector(), CVector(), 2, 0, 0, 0);
    CHECK(CBrightLights::NumBrightLights == 1);
    CHECK(Near(Light(1).DistToCam, 61.0f));
    CHECK(Light(1).Type == 77);

    // Exactly 60 is accepted; LODDistMultiplier divides.
    CamField<float>(0xF4) = 2.0f;
    CBrightLights::RegisterOne(CVector(120, 0, 0), CVector(),
                               CVector(), CVector(), 2, 0, 0, 0);
    CHECK(CBrightLights::NumBrightLights == 2);
    CHECK(Near(Light(1).DistToCam, 60.0f));
    CamField<float>(0xF4) = 1.0f;

    // Matrix translation wins over the simple transform.
    CamField<CVector>(0x08) = CVector(100, 0, 0);
    *reinterpret_cast<CVector*>(g_matrix + 0x30) = CVector(10, 0, 0);
    CamField<void*>(0x18) = g_matrix;
    CBrightLights::RegisterOne(CVector(13, 4, 0), CVector(),
                               CVector(), CVector(), 3, 0, 0, 0);
    CHECK(Near(Light(2).DistToCam, 5.0f));
    CamField<void*>(0x18) = nullptr;
    CamField<CVector>(0x08) = CVector();

    // NaN distance is accepted (b.gt not taken).
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CBrightLights::RegisterOne(CVector(nan, 0, 0), CVector(),
                               CVector(), CVector(), 3, 0, 0, 0);
    CHECK(CBrightLights::NumBrightLights == 4);
    CHECK(std::isnan(Light(3).DistToCam));

    // Full array: rejected without touching the last slot.
    CBrightLights::NumBrightLights = 32;
    Light(31).DistToCam = -2.0f;
    CBrightLights::RegisterOne(CVector(1, 0, 0), CVector(),
                               CVector(), CVector(), 1, 0, 0, 0);
    CHECK(CBrightLights::NumBrightLights == 32);
    CHECK(Light(31).DistToCam == -2.0f);

    // ---- RenderOutGeometryBuffer --------------------------------------
    Reset();
    CBrightLights::NumBrightLights = 5;
    g_verticesStored = 9; // indices 0: complete no-op
    CBrightLights::RenderOutGeometryBuffer();
    CHECK(g_littleCount == 0 && g_transformCount == 0);
    CHECK(g_verticesStored == 9);
    CHECK(CBrightLights::NumBrightLights == 5);

    g_indicesStored = 12;
    g_transformOk = false; // counters still zeroed, no render/end
    CBrightLights::RenderOutGeometryBuffer();
    CHECK(g_littleCount == 1 && g_transformCount == 1);
    CHECK(g_transformVerts == 9 && g_transformFlags == 1 &&
          g_transformMatrix == nullptr);
    CHECK(g_renderCount == 0 && g_endCount == 0);
    CHECK(g_verticesStored == 0 && g_indicesStored == 0);
    CHECK(CBrightLights::NumBrightLights == 5); // untouched

    g_verticesStored = 6;
    g_indicesStored = 12;
    g_transformOk = true;
    CBrightLights::RenderOutGeometryBuffer();
    CHECK(g_renderCount == 1 && g_renderType == 3 &&
          g_renderIndices == 12 && g_endCount == 1);
    CHECK(g_verticesStored == 0 && g_indicesStored == 0);

    // ---- Render: empty and negative ------------------------------------
    Reset();
    CBrightLights::Render();
    CHECK(g_stateCount == 0);

    CBrightLights::NumBrightLights = -3;
    g_verticesStored = 4;
    g_indicesStored = 6;
    CBrightLights::Render();
    CHECK(g_stateCount == 7);
    CHECK(g_states[0].state == 12 && g_states[0].value == 1);
    CHECK(g_states[6].state == 12 && g_states[6].value == 0);
    CHECK(g_verticesStored == 0 && g_indicesStored == 0);
    CHECK(CBrightLights::NumBrightLights == 0);
    CHECK(g_transformCount == 0);

    // ---- Render: traffic-light fan (Type 1) ----------------------------
    Reset();
    Light(0).Coors = CVector(10, 20, 30);
    Light(0).Up = CVector(0, 0, 1);
    Light(0).Side = CVector(1, 0, 0);
    Light(0).DistToCam = 30.0f; // alpha 255, halved to 127
    Light(0).Type = 1;          // green: G=255, R=B=intensity
    CBrightLights::NumBrightLights = 1;
    const int32 inten0 = IntensityAt(42, 0);
    std::srand(42);
    CBrightLights::Render();
    CHECK(g_stateCount == 7);
    CHECK(g_states[1].state == 8 && g_states[2].state == 10 &&
          g_states[2].value == 5 && g_states[3].state == 11 &&
          g_states[3].value == 6 && g_states[4].state == 1 &&
          g_states[4].value == 0 && g_states[5].state == 20 &&
          g_states[5].value == 1);
    CHECK(g_transformCount == 1 && g_transformVerts == 6);
    CHECK(g_renderCount == 1 && g_renderIndices == 12);
    CHECK(CBrightLights::NumBrightLights == 0);
    CHECK(g_verticesStored == 0 && g_indicesStored == 0);
    // Vertex j = Coors + SideCoeff[j]*Up + UpCoeff[j]*Side.
    CHECK(Near(g_verts[0].pos.x, 10 + 0.162f) &&
          Near(g_verts[0].pos.y, 20) &&
          Near(g_verts[0].pos.z, 30 - 0.09f));
    CHECK(Near(g_verts[2].pos.x, 10) &&
          Near(g_verts[2].pos.z, 30 + 0.162f));
    const uint32 wantColour =
        static_cast<uint32>(inten0) | (255u << 8) |
        (static_cast<uint32>(inten0) << 16) | (127u << 24);
    CHECK(g_verts[0].colour == wantColour);
    CHECK(g_verts[5].colour == wantColour);
    const uint16 wantIdx[12] = {0, 1, 5, 1, 2, 3, 1, 3, 4, 1, 4, 5};
    CHECK(std::memcmp(g_indices, wantIdx, sizeof(wantIdx)) == 0);

    // ---- Render: small circle fan (Type 15) + colour persistence -------
    Reset();
    Light(0).Coors = CVector(0, 0, 0);
    Light(0).Up = CVector(0, 0, 1);
    Light(0).Side = CVector(1, 0, 0);
    Light(0).DistToCam = 45.0f; // alpha 255 exactly
    Light(0).Type = 15;         // red small: R=255, G=B=intensity
    Light(1) = Light(0);
    Light(1).Type = 4; // geometry, but does not set the colour
    Light(1).DistToCam = 60.0f; // alpha 0, halved 0
    CBrightLights::NumBrightLights = 2;
    const int32 inten1 = IntensityAt(7, 0);
    std::srand(7);
    CBrightLights::Render();
    CHECK(g_transformVerts == 14 && g_renderIndices == 30);
    // k=0: Coors + 0.1*Up; k=2: Coors + 0.1*Side.
    CHECK(Near(g_verts[0].pos.x, 0) && Near(g_verts[0].pos.z, 0.1f));
    CHECK(Near(g_verts[2].pos.x, 0.1f) &&
          Near(g_verts[2].pos.z, 0));
    const uint32 redColour = 255u |
                             (static_cast<uint32>(inten1) << 8) |
                             (static_cast<uint32>(inten1) << 16) |
                             (255u << 24);
    CHECK(g_verts[0].colour == redColour);
    // Second light keeps the first light's RGB (quirk),
    // alpha from its own distance.
    CHECK(g_verts[8].colour == (redColour & 0x00FFFFFFu));
    // Fan indices of the circle, then traffic indices offset by 8.
    CHECK(g_indices[0] == 0 && g_indices[1] == 1 &&
          g_indices[2] == 2 && g_indices[15] == 0 &&
          g_indices[16] == 6 && g_indices[17] == 7);
    CHECK(g_indices[18] == 8 && g_indices[20] == 13);

    // ---- Render: no-geometry Types still consume rand() ----------------
    Reset();
    Light(0).Type = 16; // > 15: nothing, rand consumed
    Light(0).DistToCam = 10.0f;
    Light(1).Coors = CVector(0, 0, 0);
    Light(1).Up = CVector(0, 0, 1);
    Light(1).Side = CVector(1, 0, 0);
    Light(1).DistToCam = 10.0f;
    Light(1).Type = 2; // orange: R=255, G=128, B=intensity(rand #2)
    CBrightLights::NumBrightLights = 2;
    const int32 inten2 = IntensityAt(99, 1);
    std::srand(99);
    CBrightLights::Render();
    CHECK(g_transformVerts == 6 && g_renderIndices == 12);
    CHECK(g_verts[0].colour ==
          (255u | (128u << 8) |
           (static_cast<uint32>(inten2) << 16) | (127u << 24)));

    // Type 5 alone: no geometry, no flush, Num still cleared.
    Reset();
    Light(0).Type = 5;
    Light(0).DistToCam = 10.0f;
    CBrightLights::NumBrightLights = 1;
    std::srand(1);
    CBrightLights::Render();
    CHECK(g_transformCount == 0 && g_littleCount == 0);
    CHECK(CBrightLights::NumBrightLights == 0);
    CHECK(g_stateCount == 7);

    // ---- Alpha wrap beyond 60 (manual DistToCam) ------------------------
    Reset();
    Light(0).Coors = CVector(0, 0, 0);
    Light(0).Up = CVector(0, 0, 1);
    Light(0).Side = CVector(1, 0, 0);
    Light(0).DistToCam = 75.0f; // alpha -255 -> byte 1
    Light(0).Type = 13;
    Light(1) = Light(0);
    Light(1).Type = 1; // halved as unsigned: (2^32-255)/2 truncates to 2^31-128, byte 128
    CBrightLights::NumBrightLights = 2;
    std::srand(3);
    CBrightLights::Render();
    CHECK((g_verts[0].colour >> 24) == 1u);
    CHECK((g_verts[8].colour >> 24) == 128u);

    // NaN DistToCam renders at alpha 255.
    Reset();
    Light(0).Coors = CVector(0, 0, 0);
    Light(0).Up = CVector(0, 0, 1);
    Light(0).Side = CVector(1, 0, 0);
    Light(0).DistToCam = nan;
    Light(0).Type = 13;
    CBrightLights::NumBrightLights = 1;
    std::srand(3);
    CBrightLights::Render();
    CHECK((g_verts[0].colour >> 24) == 255u);

    if (failures == 0)
        std::printf("test_bright_lights: all checks passed\n");
    return failures ? 1 : 0;
}
