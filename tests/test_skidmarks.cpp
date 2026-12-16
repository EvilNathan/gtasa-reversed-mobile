// Host tests for CSkidmarks (reversed, not device-verified).
// Externals already reversed in other TUs get weak stubs (strong
// definitions there win); not-yet-reversed bases get strong stubs.

#include "../source/game/Renderer/Skidmarks.h"
#include "../source/game/Renderer/Sprite2d.h" // CRGBA, RwTexture

#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- stub state -------------------------------------------------------
static RwRaster g_raster;
static RwTexture g_texture;
static int g_pushTxd, g_popTxd, g_findTxd, g_setTxd, g_setSlot;
static const char* g_findName;
static const char* g_setName;
static int g_texReads, g_texDestroys;
static const char* g_texName;
static const char* g_texMask;
static RwTexture* g_destroyed;
static int g_renderStates[64][2];
static int g_renderStateCount;
static void* g_stateRaster;
static int g_littleTests, g_transforms, g_indexed, g_im3dEnds;
static uint32 g_transformVerts, g_transformFlags;
static void* g_transformMatrix;
static int32 g_indexedType, g_indexedCount;
static uint16 g_indices[96];
static bool g_transformResult = true;
static bool g_sphereVisible;
static int g_sphereCalls;
static CVector g_sphereCentre;
static float g_sphereRadius;

struct StubVertex {
    CVector pos;
    CVector normal;
    uint32 colour;
    float u, v;
};
static StubVertex* verts() {
    extern StubVertex stub_vertexBuffer[] asm("TempVertexBuffer");
    return stub_vertexBuffer;
}

// ---- strong stubs (not reversed elsewhere) ----------------------------
void stub_rgbaCtor(uint8* self, uint8 r, uint8 g, uint8 b, uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");
void stub_rgbaCtor(uint8* self, uint8 r, uint8 g, uint8 b, uint8 a) {
    self[0] = r; self[1] = g; self[2] = b; self[3] = a;
}
void stub_rgbaCtor2(uint8* self, uint8 r, uint8 g, uint8 b, uint8 a)
    asm("_ZN5CRGBAC2Ehhhh");
void stub_rgbaCtor2(uint8* self, uint8 r, uint8 g, uint8 b, uint8 a) {
    self[0] = r; self[1] = g; self[2] = b; self[3] = a;
}
void stub_rgbaDtor(void*) asm("_ZN5CRGBAD1Ev");
void stub_rgbaDtor(void*) {}
void stub_rgbaDtor2(void*) asm("_ZN5CRGBAD2Ev");
void stub_rgbaDtor2(void*) {}

RwTexture* stub_textureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
RwTexture* stub_textureRead(const char* name, const char* mask) {
    g_texReads++;
    g_texName = name;
    g_texMask = mask;
    g_texture.raster = &g_raster;
    return &g_texture;
}
void stub_textureDestroy(RwTexture* tex)
    asm("_Z16RwTextureDestroyP9RwTexture");
void stub_textureDestroy(RwTexture* tex) {
    g_texDestroys++;
    g_destroyed = tex;
}
void stub_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_renderStateSet(int32 state, void* value) {
    if (state == 1)
        g_stateRaster = value;
    if (g_renderStateCount < 64) {
        g_renderStates[g_renderStateCount][0] = state;
        g_renderStates[g_renderStateCount][1] =
            static_cast<int>(reinterpret_cast<uintptr_t>(value));
        g_renderStateCount++;
    }
}
void* stub_im3dTransform(void*, uint32 numVerts, void* matrix,
                         uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_im3dTransform(void*, uint32 numVerts, void* matrix,
                         uint32 flags) {
    g_transforms++;
    g_transformVerts = numVerts;
    g_transformMatrix = matrix;
    g_transformFlags = flags;
    return g_transformResult ? reinterpret_cast<void*>(1) : nullptr;
}
void stub_im3dIndexed(int32 type, uint16* indices, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void stub_im3dIndexed(int32 type, uint16* indices, int32 count) {
    g_indexed++;
    g_indexedType = type;
    g_indexedCount = count;
    std::memcpy(g_indices, indices, sizeof(g_indices));
}
void stub_im3dEnd() asm("_Z9RwIm3DEndv");
void stub_im3dEnd() { g_im3dEnds++; }
void stub_littleTest() asm("_Z10LittleTestv");
void stub_littleTest() { g_littleTests++; }

// ---- weak stubs (already reversed elsewhere) --------------------------
__attribute__((weak)) void stub_pushTxd()
    asm("_ZN9CTxdStore14PushCurrentTxdEv");
__attribute__((weak)) void stub_pushTxd() { g_pushTxd++; }
__attribute__((weak)) void stub_popTxd()
    asm("_ZN9CTxdStore13PopCurrentTxdEv");
__attribute__((weak)) void stub_popTxd() { g_popTxd++; }
__attribute__((weak)) int32 stub_findTxd(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
__attribute__((weak)) int32 stub_findTxd(const char* name) {
    g_findTxd++;
    g_findName = name;
    return 7;
}
__attribute__((weak)) void stub_setTxd(int32 slot, const char* name)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
__attribute__((weak)) void stub_setTxd(int32 slot, const char* name) {
    g_setTxd++;
    g_setSlot = slot;
    g_setName = name;
}
__attribute__((weak)) uint32 stub_time
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) float stub_dnBalance
    asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
__attribute__((weak)) alignas(16) char stub_theCamera[0x1000]
    asm("TheCamera");
__attribute__((weak)) StubVertex stub_vertexBuffer[64]
    asm("TempVertexBuffer");
__attribute__((weak)) bool stub_isSphereVisible(void*,
                                                 const CVector& centre,
                                                 float radius)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
__attribute__((weak)) bool stub_isSphereVisible(void*,
                                                 const CVector& centre,
                                                 float radius) {
    g_sphereCalls++;
    g_sphereCentre = centre;
    g_sphereRadius = radius;
    return g_sphereVisible;
}

// ---- helpers ----------------------------------------------------------
static void resetAll() {
    std::memset(static_cast<void*>(CSkidmarks::aSkidmarks), 0,
                sizeof(CSkidmarks::aSkidmarks));
    stub_time = 100000;
    stub_dnBalance = 1.0f;
    g_sphereVisible = false;
    g_transformResult = true;
    g_renderStateCount = 0;
    g_littleTests = g_transforms = g_indexed = g_im3dEnds = 0;
}

int main() {
    // Init: TXD dance, texture, clear, index list (via Render).
    resetAll();
    CSkidmarks::aSkidmarks[3].Status = 1;
    CSkidmarks::aSkidmarks[3].bUpdatedThisFrame = true;
    CSkidmarks::aSkidmarks[3].NumPoints = 5; // stale, kept (quirk)
    CSkidmarks::Init();
    CHECK(g_pushTxd == 1 && g_popTxd == 1 && g_findTxd == 1);
    CHECK(std::strcmp(g_findName, "particle") == 0);
    CHECK(g_setTxd == 1 && g_setSlot == 7 && g_setName == nullptr);
    CHECK(g_texReads == 1);
    CHECK(std::strcmp(g_texName, "particleskid") == 0);
    CHECK(g_texMask == nullptr);
    CHECK(CSkidmarks::aSkidmarks[3].Status == 0);
    CHECK(!CSkidmarks::aSkidmarks[3].bUpdatedThisFrame);
    CHECK(CSkidmarks::aSkidmarks[3].NumPoints == 5);

    // Create + append timing/sides.
    resetAll();
    bool bloody = false;
    CSkidmarks::RegisterOne(42, CVector(0, 0, 0), 1, 0,
                            SKIDMARKTYPE_MUDDY, &bloody, 0.4f);
    CActiveSkidmark& s = CSkidmarks::aSkidmarks[0];
    CHECK(s.Status == 1 && s.ID == 42 && s.NumPoints == 0);
    CHECK(s.Type == SKIDMARKTYPE_MUDDY && s.bUpdatedThisFrame);
    CHECK(s.LastPointStoredTime == stub_time - 1000);
    // Next frame point appends (time-1000 backdate).
    stub_time += 16;
    CSkidmarks::RegisterOne(42, CVector(1, 0, 0), 1, 0,
                            SKIDMARKTYPE_MUDDY, &bloody, 0.4f);
    CHECK(s.NumPoints == 1);
    // Segment (1,0): side (dy,-dx)=(0,-1); dot with dir (1,0)=0,
    // scale 1; Sides = (0,-1)*1*0.4*0.5 = (0,-0.2); copied to [0].
    CHECK_F(s.SidesX[1], 0.0f);
    CHECK_F(s.SidesY[1], -0.2f);
    CHECK_F(s.SidesX[0], 0.0f);
    CHECK_F(s.SidesY[0], -0.2f);
    // <101 ms: overwrite last point only, timestamp unmoved.
    uint32 stored = s.LastPointStoredTime;
    stub_time += 100;
    CSkidmarks::RegisterOne(42, CVector(1.5f, 0, 0), 1, 0,
                            SKIDMARKTYPE_MUDDY, &bloody, 0.4f);
    CHECK(s.NumPoints == 1 && s.LastPointStoredTime == stored);
    CHECK_F(s.aPoints[1].x, 1.5f);
    // 101 ms after stored: appends.
    stub_time = stored + 101;
    CSkidmarks::RegisterOne(42, CVector(2.5f, 0, 0), 0, 1,
                            SKIDMARKTYPE_MUDDY, &bloody, 0.4f);
    CHECK(s.NumPoints == 2);
    // side (0,-1), dir (0,1): |dot|=1, scale 2 -> SidesY=-0.4.
    CHECK_F(s.SidesY[2], -0.4f);
    CHECK_F(s.SidesY[0], -0.2f); // [0] only copied at point 1

    // Bloody mismatch deactivates, no bUpdatedThisFrame set.
    s.bUpdatedThisFrame = false;
    bloody = true;
    CSkidmarks::RegisterOne(42, CVector(3, 0, 0), 1, 0,
                            SKIDMARKTYPE_MUDDY, &bloody, 0.4f);
    CHECK(s.Status == 2);
    CHECK(s.FadeOutTime == stub_time + 10000);
    CHECK(s.RemoveTime == stub_time + 20000);
    CHECK(!s.bUpdatedThisFrame);
    CHECK(bloody); // untouched on mismatch

    // Wrapper overload: byte type, bloody forces BLOODY type even
    // in the type overload's creation.
    resetAll();
    bool muddyFlag = true;
    bloody = false;
    CSkidmarks::RegisterOne(7, CVector(0, 0, 0), 1, 0, &muddyFlag,
                            &bloody, 0.4f);
    CHECK(CSkidmarks::aSkidmarks[0].Type == SKIDMARKTYPE_MUDDY);
    bloody = true;
    CSkidmarks::RegisterOne(8, CVector(0, 0, 0), 1, 0,
                            SKIDMARKTYPE_SANDY, &bloody, 0.4f);
    CHECK(CSkidmarks::aSkidmarks[1].Type == SKIDMARKTYPE_BLOODY);

    // Point cap: NumPoints 15 + append attempt deactivates and
    // clears bloody; reaching point 9 also clears bloody.
    resetAll();
    bloody = true;
    CSkidmarks::RegisterOne(9, CVector(0, 0, 0), 1, 0,
                            SKIDMARKTYPE_BLOODY, &bloody, 0.4f);
    CActiveSkidmark& cap = CSkidmarks::aSkidmarks[0];
    for (int i = 1; i <= 15; i++) {
        stub_time += 200;
        CSkidmarks::RegisterOne(9, CVector((float)i, 0, 0), 1, 0,
                                SKIDMARKTYPE_BLOODY, &bloody, 0.4f);
        if (i == 9)
            CHECK(!bloody);
        bloody = true; // caller re-arms; type stays BLOODY
    }
    CHECK(cap.NumPoints == 15 && cap.Status == 1);
    stub_time += 200;
    CSkidmarks::RegisterOne(9, CVector(16, 0, 0), 1, 0,
                            SKIDMARKTYPE_BLOODY, &bloody, 0.4f);
    CHECK(cap.Status == 2 && cap.NumPoints == 15);
    CHECK(!bloody);
    CHECK(cap.FadeOutTime == stub_time + 10000);

    // Steal: all slots busy, oldest not-updated invisible wins;
    // visible or updated candidates are skipped; none -> bloody
    // cleared.
    resetAll();
    for (int i = 0; i < 32; i++) {
        CActiveSkidmark& a = CSkidmarks::aSkidmarks[i];
        a.Status = 1;
        a.ID = 1000 + i;
        a.NumPoints = 1;
        a.aPoints[0] = CVector(0, 0, 0);
        a.aPoints[1] = CVector(2, 0, 0);
        a.LastPointStoredTime = 5000 + i;
    }
    CSkidmarks::aSkidmarks[0].bUpdatedThisFrame = true; // oldest, busy
    bloody = false;
    CSkidmarks::RegisterOne(555, CVector(9, 9, 9), 1, 0,
                            SKIDMARKTYPE_DEFAULT, &bloody, 0.4f);
    CHECK(CSkidmarks::aSkidmarks[1].ID == 555);
    CHECK_F(g_sphereCentre.x, 1.0f);
    CHECK_F(g_sphereRadius, 1.0f);
    // All visible -> no slot.
    resetAll();
    for (int i = 0; i < 32; i++) {
        CSkidmarks::aSkidmarks[i].Status = 2;
        CSkidmarks::aSkidmarks[i].ID = 2000 + i;
        CSkidmarks::aSkidmarks[i].LastPointStoredTime = 5000 + i;
    }
    g_sphereVisible = true;
    bloody = true;
    CSkidmarks::RegisterOne(556, CVector(0, 0, 0), 1, 0,
                            SKIDMARKTYPE_BLOODY, &bloody, 0.4f);
    CHECK(!bloody);
    CHECK(CSkidmarks::aSkidmarks[0].ID == 2000);

    // Update: deadlines by point count, expiry, updated clear.
    resetAll();
    struct {
        int points;
        uint32 fade, remove;
    } cases[3] = {{3, 2500, 5000}, {4, 5000, 10000}, {9, 10000, 20000}};
    for (int i = 0; i < 3; i++) {
        CActiveSkidmark& a = CSkidmarks::aSkidmarks[i];
        a.Status = 1;
        a.NumPoints = (int16)cases[i].points;
        a.bUpdatedThisFrame = false;
    }
    CSkidmarks::aSkidmarks[3].Status = 1;
    CSkidmarks::aSkidmarks[3].bUpdatedThisFrame = true; // stays
    CSkidmarks::aSkidmarks[4].Status = 2;
    CSkidmarks::aSkidmarks[4].RemoveTime = stub_time - 1; // expires
    CSkidmarks::aSkidmarks[5].Status = 2;
    CSkidmarks::aSkidmarks[5].RemoveTime = stub_time; // not yet (>)
    CSkidmarks::Update();
    for (int i = 0; i < 3; i++) {
        CHECK(CSkidmarks::aSkidmarks[i].Status == 2);
        CHECK(CSkidmarks::aSkidmarks[i].FadeOutTime ==
              stub_time + cases[i].fade);
        CHECK(CSkidmarks::aSkidmarks[i].RemoveTime ==
              stub_time + cases[i].remove);
    }
    CHECK(CSkidmarks::aSkidmarks[3].Status == 1);
    CHECK(!CSkidmarks::aSkidmarks[3].bUpdatedThisFrame);
    CHECK(CSkidmarks::aSkidmarks[4].Status == 0);
    CHECK(CSkidmarks::aSkidmarks[5].Status == 2);

    // Render: states, vertices, colour scale, alpha ends, indices.
    resetAll();
    stub_dnBalance = 0.0f; // scale = 0.4+0.6 = 1.0
    CActiveSkidmark& r = CSkidmarks::aSkidmarks[0];
    r.Status = 1;
    r.NumPoints = 2;
    r.Type = SKIDMARKTYPE_SANDY; // (0x45,0x45,0x3D)
    r.aPoints[0] = CVector(0, 0, 1);
    r.aPoints[1] = CVector(1, 0, 1);
    r.aPoints[2] = CVector(2, 0, 1);
    r.SidesX[0] = r.SidesX[1] = r.SidesX[2] = 0.0f;
    r.SidesY[0] = r.SidesY[1] = r.SidesY[2] = -0.2f;
    verts()[0].normal = CVector(7, 8, 9); // must stay untouched
    CSkidmarks::Render();
    const int expectStates[9][2] = {{8, 0}, {12, 1}, {10, 5}, {11, 6},
                                    {14, 1}, {1, -1}, {12, 0}, {8, 1},
                                    {6, 1}};
    CHECK(g_renderStateCount == 9);
    for (int i = 0; i < 9; i++) {
        CHECK(g_renderStates[i][0] == expectStates[i][0]);
        if (expectStates[i][1] >= 0)
            CHECK(g_renderStates[i][1] == expectStates[i][1]);
    }
    CHECK(g_stateRaster == &g_raster);
    CHECK(g_littleTests == 1 && g_transforms == 1 && g_indexed == 1);
    CHECK(g_im3dEnds == 1);
    CHECK(g_transformVerts == 6 && g_transformMatrix == nullptr);
    CHECK(g_transformFlags == 1);
    CHECK(g_indexedType == 3 && g_indexedCount == 12);
    const uint16 expectIdx[12] = {0, 1, 2, 1, 2, 3, 2, 3, 4, 3, 4, 5};
    CHECK(std::memcmp(g_indices, expectIdx, sizeof(expectIdx)) == 0);
    // Point 0 alpha 0, middle 0x80*255>>8 = 127, last ACTIVE 127.
    CHECK((verts()[0].colour >> 24) == 0);
    CHECK((verts()[2].colour >> 24) == 127);
    CHECK((verts()[4].colour >> 24) == 127);
    CHECK((verts()[2].colour & 0xFFFFFF) == 0x3D4545u);
    CHECK_F(verts()[0].pos.y, -0.2f);
    CHECK_F(verts()[1].pos.y, 0.2f);
    CHECK_F(verts()[0].pos.z, 1.1f);
    CHECK_F(verts()[0].u, 0.0f);
    CHECK_F(verts()[1].u, 1.0f);
    CHECK_F(verts()[2].v, 5.01f);
    CHECK_F(verts()[4].v, 10.02f);
    CHECK_F(verts()[0].normal.x, 7.0f);

    // INACTIVE fade: halfway -> alpha (5000*255)/10000 = 127,
    // middle vert 0x80*127>>8 = 63, last point alpha 0.
    r.Status = 2;
    r.FadeOutTime = stub_time - 5000;
    r.RemoveTime = stub_time + 5000;
    g_renderStateCount = 0;
    CSkidmarks::Render();
    CHECK((verts()[2].colour >> 24) == 63);
    CHECK((verts()[4].colour >> 24) == 0);
    // Before FadeOutTime alpha is full again.
    r.FadeOutTime = stub_time + 5000;
    r.RemoveTime = stub_time + 15000;
    CSkidmarks::Render();
    CHECK((verts()[2].colour >> 24) == 127);
    // Type >= 4: black; DN balance 1 -> scale 0.4 truncates.
    r.Status = 1;
    r.Type = static_cast<eSkidmarkType>(4);
    stub_dnBalance = 1.0f;
    CSkidmarks::Render();
    CHECK((verts()[2].colour & 0xFFFFFF) == 0);
    r.Type = SKIDMARKTYPE_MUDDY; // (0x2D,0x1F,0x04)*0.4 = (18,12,1)
    CSkidmarks::Render();
    CHECK((verts()[2].colour & 0xFFFFFF) ==
          (18u | (12u << 8) | (1u << 16)));
    // Transform failure: no indexed draw / end.
    g_transformResult = false;
    g_indexed = g_im3dEnds = 0;
    CSkidmarks::Render();
    CHECK(g_indexed == 0 && g_im3dEnds == 0);
    // Empty / too few points: no draw, states still set.
    resetAll();
    CSkidmarks::aSkidmarks[0].Status = 1;
    CSkidmarks::aSkidmarks[0].NumPoints = 0;
    CSkidmarks::Render();
    CHECK(g_transforms == 0 && g_littleTests == 0);
    CHECK(g_renderStateCount == 9);

    // Shutdown destroys and nulls (second call destroys null).
    int destroysBefore = g_texDestroys;
    CSkidmarks::Shutdown();
    CHECK(g_texDestroys == destroysBefore + 1);
    CHECK(g_destroyed == &g_texture);
    CSkidmarks::Shutdown();
    CHECK(g_destroyed == nullptr);

    if (failures == 0)
        std::printf("test_skidmarks: all checks passed\n");
    return failures ? 1 : 0;
}
