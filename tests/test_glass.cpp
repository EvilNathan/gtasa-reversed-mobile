// Host tests for CGlass (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs get weak stubs (strong definitions there win).

#include "../source/game/Renderer/Glass.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// ---- stub state -------------------------------------------------------
static int g_paneUpdateCalls, g_paneRenderCalls;
static int g_audioCalls, g_lastAudioEvent;
static int g_renderStateCalls;
static int32 g_lastStates[64];
static uintptr_t g_lastStateValues[64];
static int g_im3dCalls, g_indexedCalls, g_im3dEndCalls;
static uint32 g_lastIm3dCount;
static int32 g_lastIndexedCount;
static const char* g_lastIm3dVerts;
static bool g_im3dOk = true;
static bool g_swapTexOnState10;
static uint32 g_timeMs = 10000;
static bool g_groundFound = true;
static float g_groundZ = 4.5f;
static int g_clearScanCalls;
static int g_calcPlanesCalls;
static bool g_sphereHit = true;
static int g_isGlassSurface = 7;

alignas(16) static char g_camera[0xA00];
alignas(16) static char g_colours[0xE0];
alignas(16) static char g_audioEngine[0x100];
alignas(16) static char g_surfaceInfos[0x100];
static CBaseModelInfo* g_modelPtrs[64];
static char g_tempVerts[0x2000 * 0x24];
static char g_rasterA, g_rasterB, g_rasterC;
// Texture objects: first word is the raster pointer the render
// passes hand to RwRenderStateSet(1, ...).
static void* g_texObjA = &g_rasterA;
static void* g_texObjB = &g_rasterB;
static void* g_texObjC = &g_rasterC;
static void* g_texA = &g_texObjA;
static void* g_texB = &g_texObjB;
static void* g_texC = &g_texObjC;

// ---- weak stubs (already reversed elsewhere) --------------------------
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                            const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
__attribute__((weak)) CVector Multiply3x3(const CMatrix& m,
                                          const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
__attribute__((weak)) CVector operator*(const CMatrix& m,
                                        const CVector& v) {
    CVector r = Multiply3x3(m, v);
    return CVector(r.x + m.tx, r.y + m.ty, r.z + m.tz);
}
__attribute__((weak)) void CVector::Normalise() {
    float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f; // original zero-length quirk
    }
}
__attribute__((weak)) CMatrix::~CMatrix() {}
__attribute__((weak)) CMatrix& CMatrix::operator=(const CMatrix& o) {
    std::memcpy(this, &o, sizeof(*this));
    return *this;
}
__attribute__((weak)) CColModel& CEntity::GetColModel() {
    return *g_modelPtrs[m_nModelIndex]->m_pColModel;
}
static CMatrix g_allocMat;
__attribute__((weak)) void CPlaceable::AllocateMatrix() {
    m_pMat = &g_allocMat;
}
__attribute__((weak)) void
CSimpleTransform::UpdateMatrix(CMatrix* m) const {
    *m = CMatrix();
    m->xx = m->yy = m->zz = 1.0f;
    m->tx = m_translate.x;
    m->ty = m_translate.y;
    m->tz = m_translate.z;
}
__attribute__((weak)) CSector CWorld::ms_aSectors[14400];
__attribute__((weak)) CRepeatSector CWorld::ms_aRepeatSectors[256];
__attribute__((weak)) uint16 CWorld::ms_nCurrentScanCode;
__attribute__((weak)) void CWorld::ClearScanCodes() {
    g_clearScanCalls++;
}
__attribute__((weak)) float CWorld::FindGroundZFor3DCoord(
    float, float, float, bool* found, CEntity**) {
    *found = g_groundFound;
    return g_groundZ;
}

// ---- strong stubs (not yet reversed) ----------------------------------
void CFallingGlassPane::Update() { g_paneUpdateCalls++; }
void CFallingGlassPane::Render() {
    g_paneRenderCalls++;
    TempBufferVerticesStoredHiLight = 3;
    TempBufferIndicesStoredHiLight = 3;
    TempBufferVerticesStoredShattered += 6;
    TempBufferIndicesStoredShattered += 6;
    TempBufferVerticesStoredReflection += 3;
    TempBufferIndicesStoredReflection += 3;
}

void stub_reportGlass(void*, int32 event, CVector&)
    asm("_ZN12CAudioEngine25ReportGlassCollisionEventEiR7CVector");
void stub_reportGlass(void*, int32 event, CVector&) {
    g_audioCalls++;
    g_lastAudioEvent = event;
}
uint8 stub_isGlass(void*, uint32 surface)
    asm("_ZN14SurfaceInfos_c7IsGlassEj");
uint8 stub_isGlass(void*, uint32 surface) {
    return surface == uint32(g_isGlassSurface) ? 1 : 0;
}
void stub_calcPlanes(CColModel*)
    asm("_ZN10CCollision23CalculateTrianglePlanesEP9CColModel");
void stub_calcPlanes(CColModel*) { g_calcPlanesCalls++; }
bool stub_testSphere(const CColSphere&, const CVector*,
                            const CColTriangle&,
                            const CColTrianglePlane&)
    asm("_ZN10CCollision18TestSphereTriangleERK10CColSpherePK7CVector"
        "RK12CColTriangleRK17CColTrianglePlane");
bool stub_testSphere(const CColSphere&, const CVector*,
                            const CColTriangle&,
                            const CColTrianglePlane&) {
    return g_sphereHit;
}
extern void* stub_texA asm("gpShadowExplosionTex");
static void* g_texBPtr;
void stub_renderState(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_renderState(int32 state, void* value) {
    if (g_swapTexOnState10 && state == 10) {
        g_swapTexOnState10 = false;
        stub_texA = g_texBPtr;
    }
    if (g_renderStateCalls < 64) {
        g_lastStates[g_renderStateCalls] = state;
        g_lastStateValues[g_renderStateCalls] =
            reinterpret_cast<uintptr_t>(value);
    }
    g_renderStateCalls++;
}
void* stub_im3d(char* verts, uint32 count, void*, uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_im3d(char* verts, uint32 count, void*, uint32) {
    g_im3dCalls++;
    g_lastIm3dVerts = verts;
    g_lastIm3dCount = count;
    return g_im3dOk ? verts : nullptr;
}
void stub_indexed(int32, uint16*, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void stub_indexed(int32, uint16*, int32 count) {
    g_indexedCalls++;
    g_lastIndexedCount = count;
}
void stub_im3dEnd() asm("_Z9RwIm3DEndv");
void stub_im3dEnd() { g_im3dEndCalls++; }

extern char stub_theCamera[] asm("TheCamera");
char stub_theCamera[sizeof(g_camera)];
extern char stub_colours[] asm("_ZN10CTimeCycle16m_CurrentColoursE");
char stub_colours[sizeof(g_colours)];
extern char stub_audio[] asm("AudioEngine");
char stub_audio[sizeof(g_audioEngine)];
extern char stub_surf[] asm("g_surfaceInfos");
char stub_surf[sizeof(g_surfaceInfos)];
extern CBaseModelInfo* stub_modelPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
CBaseModelInfo* stub_modelPtrs[64];
extern uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stub_timeMs;
extern void* stub_pool asm("_ZN6CPools14ms_pObjectPoolE");
void* stub_pool;
void* stub_texA;
extern void* stub_texB asm("gpCrackedGlassTex");
void* stub_texB;
extern void* stub_texC asm("gpShadowHeadLightsTex");
void* stub_texC;
extern char stub_tempVerts[] asm("TempVertexBuffer");
char stub_tempVerts[sizeof(g_tempVerts)];
extern uint16 stub_tempIndices[] asm("TempBufferRenderIndexList");
uint16 stub_tempIndices[0x2000];

// ---- fixtures ---------------------------------------------------------
alignas(16) static char g_entity[0x220];
alignas(16) static char g_model[0x48];
alignas(16) static char g_colModel[0x38];
alignas(16) static char g_colData[0x58];
static CMatrix g_entityMat;
static void* g_vtable[16];
static CVector g_verts[8];
static CColTriangle g_tris[4];
static CColTrianglePlane g_planes[4];

static void* atomicPtr(void* self) { return self; }

static void setupModel(int32 triangles, uint16 flags) {
    std::memset(g_model, 0, sizeof(g_model));
    std::memset(g_colModel, 0, sizeof(g_colModel));
    std::memset(g_colData, 0, sizeof(g_colData));
    for (auto& slot : g_vtable)
        slot = reinterpret_cast<void*>(&atomicPtr);
    fieldAt<void*>(g_model, 0) = g_vtable;
    fieldAt<uint16>(g_model, 0x2C) = flags;
    fieldAt<void*>(g_model, 0x30) = g_colModel;
    fieldAt<void*>(g_colModel, 0x30) = g_colData;
    auto* data = reinterpret_cast<CCollisionData*>(g_colData);
    data->m_nNoOfTriangles = int16(triangles);
    data->m_pTriCompressedVectorArray = g_verts;
    data->m_pTriangleArray = g_tris;
    data->m_pTrianglePlaneArray = g_planes;
    stub_modelPtrs[5] = reinterpret_cast<CBaseModelInfo*>(g_model);
    g_modelPtrs[5] = stub_modelPtrs[5];
}

static void setupEntity(char* e, int32 type, CVector pos,
                        bool withMat) {
    std::memset(e, 0, 0x220);
    fieldAt<uint8>(e, 0x5A) = uint8(type);
    fieldAt<int16>(e, 0x32) = 5;
    fieldAt<uint64>(e, 0x28) = 1 | 0x82; // usesCollision + bits 1,7
    fieldAt<CVector>(e, 0x8) = pos;
    if (withMat) {
        g_entityMat = CMatrix();
        g_entityMat.xx = g_entityMat.yy = g_entityMat.zz = 1.0f;
        g_entityMat.tx = pos.x;
        g_entityMat.ty = pos.y;
        g_entityMat.tz = pos.z;
        fieldAt<CMatrix*>(e, 0x18) = &g_entityMat;
    }
}

static int32 activePanes() {
    int32 n = 0;
    for (auto& pane : CGlass::aGlassPanes)
        if (pane.Active)
            n++;
    return n;
}
static void clearPanes() {
    for (auto& pane : CGlass::aGlassPanes)
        pane.Active = false;
}

int main() {
    stub_texA = g_texA;
    g_texBPtr = g_texB;
    stub_texB = g_texB;
    stub_texC = g_texC;
    stub_timeMs = g_timeMs;
    std::memcpy(stub_theCamera, g_camera, sizeof(g_camera));

    // Init / FindFreePane / Update dispatch.
    for (auto& pane : CGlass::aGlassPanes)
        pane.Active = true;
    CGlass::Init();
    CHECK(activePanes() == 0);
    CHECK_F(CentersWithTriangle[0], 0.13333334f);
    CHECK_F(CentersWithTriangle[9], 0.33333334f);
    CHECK(CGlass::FindFreePane() == &CGlass::aGlassPanes[0]);
    CGlass::aGlassPanes[0].Active = true;
    CGlass::aGlassPanes[1].Active = true;
    CGlass::Update();
    CHECK(g_paneUpdateCalls == 2);
    clearPanes();

    // CalcAlphaWithNormal.
    fieldAt<CVector>(stub_theCamera, 0x980) = CVector(0, 0, 1);
    CVector normal(0, 0, 1);
    CHECK(CGlass::CalcAlphaWithNormal(&normal) == 28);
    normal = CVector(1, 0, 0);
    CHECK(CGlass::CalcAlphaWithNormal(&normal) == 28);

    // GeneratePanesForWindow grid + pane fields.
    std::srand(42);
    CGlass::GeneratePanesForWindow(0, CVector(0, 0, 10),
                                   CVector(0, 0, 2), CVector(3, 0, 0),
                                   CVector(1, 2, 3), CVector(0, 0, 10),
                                   0.0f, true, false, 1, false);
    CHECK(activePanes() == 30); // 2 up x 3 right x 5 triangles
    const CFallingGlassPane& p0 = CGlass::aGlassPanes[0];
    CHECK(p0.TriangleType == 0);
    CHECK_F(p0.Matrix.xx, 1.0f);
    CHECK_F(p0.Matrix.zz, 1.0f);
    CHECK_F(p0.Matrix.yy, -1.0f); // cross(right, up)
    CHECK_F(p0.Matrix.tx, 0.13333334f);
    CHECK_F(p0.Matrix.tz, 10.5f);
    CHECK_F(p0.MoveSpeed.z, 3.0f);
    CHECK(p0.bShattered && !p0.bWindScreen);
    CHECK_F(p0.GroundZ, 4.5f);
    CHECK_F(p0.ScaleShatteredTexture, 1.0f);
    CHECK(p0.TimeOfActivation == stub_timeMs);
    clearPanes();
    // Single pane + type 1 delay + ground fallback.
    g_groundFound = false;
    CGlass::GeneratePanesForWindow(1, CVector(0, 0, 10),
                                   CVector(0, 0, 2), CVector(3, 0, 0),
                                   CVector(0, 0, 0), CVector(10, 0, 10),
                                   0.0f, false, true, 1, true);
    CHECK(activePanes() == 5);
    CHECK(CGlass::aGlassPanes[0].TimeOfActivation > stub_timeMs);
    CHECK_F(CGlass::aGlassPanes[0].GroundZ, 8.0f);
    CHECK(CGlass::aGlassPanes[0].bWindScreen);
    g_groundFound = true;
    clearPanes();
    // Full pool: no rand consumed.
    for (auto& pane : CGlass::aGlassPanes)
        pane.Active = true;
    std::srand(1234);
    int expected = std::rand();
    std::srand(1234);
    CGlass::GeneratePanesForWindow(0, CVector(0, 0, 0),
                                   CVector(0, 0, 1), CVector(1, 0, 0),
                                   CVector(0, 0, 0), CVector(0, 0, 0),
                                   0.0f, false, false, 1, false);
    CHECK(std::rand() == expected);
    clearPanes();

    // AskForObjectToBeRenderedInGlass cap quirk.
    CGlass::NumGlassEntities = 30;
    CGlass::AskForObjectToBeRenderedInGlass(
        reinterpret_cast<CEntity*>(g_entity));
    CHECK(CGlass::NumGlassEntities == 31);
    CGlass::AskForObjectToBeRenderedInGlass(
        reinterpret_cast<CEntity*>(g_entity));
    CHECK(CGlass::NumGlassEntities == 31);
    CGlass::NumGlassEntities = 0;

    // Render passes.
    TempBufferVerticesStoredHiLight = 0;
    CGlass::RenderHiLightPolys();
    CHECK(g_im3dCalls == 0);
    TempBufferVerticesStoredHiLight = 9;
    TempBufferIndicesStoredHiLight = 9;
    CGlass::RenderHiLightPolys();
    CHECK(g_im3dCalls == 1 && g_lastIm3dCount == 9);
    CHECK(TempBufferVerticesStoredHiLight == 0);
    TempBufferVerticesStoredShattered = 0x400 + 6;
    TempBufferIndicesStoredShattered = 0x800 + 6;
    CGlass::RenderShatteredPolys();
    CHECK(g_lastIm3dVerts == stub_tempVerts + 0x400 * 0x24);
    CHECK(TempBufferVerticesStoredShattered == 0x400);
    TempBufferVerticesStoredReflection = 0x600;
    int before = g_im3dCalls;
    CGlass::RenderReflectionPolys();
    CHECK(g_im3dCalls == before); // empty at base
    // RenderHiLightPolys loads gpShadowExplosionTex only after
    // the two leading render states (orig 0x6D0D14): swapping
    // the global inside RwRenderStateSet(10, 2) must change the
    // raster passed to RwRenderStateSet(1, ...).
    stub_texA = g_texA;
    TempBufferVerticesStoredHiLight = 3;
    TempBufferIndicesStoredHiLight = 3;
    g_renderStateCalls = 0;
    g_swapTexOnState10 = true;
    CGlass::RenderHiLightPolys();
    CHECK(g_renderStateCalls == 3);
    CHECK(g_lastStates[2] == 1 &&
          g_lastStateValues[2] ==
              reinterpret_cast<uintptr_t>(&g_rasterB));
    stub_texA = g_texA;
    // Full Render: counters reset, pane fills, passes flush.
    fieldAt<uint16>(stub_colours, 0x2A) = 0x11;
    fieldAt<uint16>(stub_colours, 0x2C) = 0x22;
    fieldAt<uint16>(stub_colours, 0x2E) = 0x33;
    CGlass::aGlassPanes[3].Active = true;
    g_renderStateCalls = 0;
    CGlass::Render();
    CHECK(g_paneRenderCalls == 1);
    CHECK(TempBufferVerticesStoredHiLight == 0);
    CHECK(TempBufferVerticesStoredShattered == 0x400);
    CHECK(TempBufferVerticesStoredReflection == 0x600);
    bool sawSky = false;
    for (int i = 0; i < g_renderStateCalls && i < 64; i++)
        if (g_lastStates[i] == 15 &&
            g_lastStateValues[i] == 0xFF112233u)
            sawSky = true;
    CHECK(sawSky);
    clearPanes();

    // WindowRespondsToCollision.
    setupModel(2, 4 << 11);
    g_verts[0] = CVector(0, 0, 0);
    g_verts[1] = CVector(2, 0, 0);
    g_verts[2] = CVector(2, 2, 1);
    g_verts[3] = CVector(0, 2, 1);
    setupEntity(g_entity, 4, CVector(10, 0, 0), true);
    g_audioCalls = 0;
    CGlass::WindowRespondsToCollision(
        reinterpret_cast<CEntity*>(g_entity), 400.0f,
        CVector(0, 0, 0), CVector(10, 0, 0), false);
    CHECK(fieldAt<uint32>(g_entity, 0x1A4) == 0x30);
    // Orig mask ~0x81 (batch53): bits 0 (bUsesCollision)
    // and 7 (bIsVisible) cleared, bit 1 survives the
    // 0x83 seed.
    CHECK(fieldAt<uint64>(g_entity, 0x28) == 0x02);
    CHECK(g_audioCalls == 1 && g_lastAudioEvent == 126);
    CHECK(activePanes() == 15); // 1 up x 3 right x 5
    clearPanes();
    // Already broken: no-op.
    g_audioCalls = 0;
    CGlass::WindowRespondsToCollision(
        reinterpret_cast<CEntity*>(g_entity), 400.0f,
        CVector(0, 0, 0), CVector(0, 0, 0), false);
    CHECK(g_audioCalls == 0 && activePanes() == 0);
    // Bail path: wrong triangle count still breaks altogether.
    setupModel(3, 4 << 11);
    setupEntity(g_entity, 4, CVector(0, 0, 0), true);
    CGlass::WindowRespondsToCollision(
        reinterpret_cast<CEntity*>(g_entity), 400.0f,
        CVector(0, 0, 0), CVector(0, 0, 0), false);
    CHECK(fieldAt<uint32>(g_entity, 0x1A4) == 0x30);
    CHECK(activePanes() == 0);
    setupModel(2, 4 << 11);

    // Soft collision + bullet + explosion.
    setupEntity(g_entity, 4, CVector(0, 0, 0), false);
    g_audioCalls = 0;
    CGlass::WindowRespondsToSoftCollision(
        reinterpret_cast<CEntity*>(g_entity), 50.0f);
    CHECK(g_audioCalls == 0);
    CGlass::WindowRespondsToSoftCollision(
        reinterpret_cast<CEntity*>(g_entity), 51.0f);
    CHECK(g_audioCalls == 1 && g_lastAudioEvent == 123);
    CHECK(fieldAt<uint32>(g_entity, 0x1A4) == 0x10);
    setupEntity(g_entity, 4, CVector(0, 0, 0), true);
    CGlass::WasGlassHitByBullet(reinterpret_cast<CEntity*>(g_entity),
                                CVector(0, 0, 0));
    CHECK(fieldAt<uint32>(g_entity, 0x1A4) == 0x10); // crack only
    bool shattered = false;
    for (int seed = 0; seed < 100 && !shattered; seed++) {
        setupEntity(g_entity, 4, CVector(0, 0, 0), true);
        fieldAt<uint32>(g_entity, 0x1A4) = 0x10;
        std::srand(seed);
        CGlass::WasGlassHitByBullet(
            reinterpret_cast<CEntity*>(g_entity), CVector(0, 0, 0));
        shattered = fieldAt<uint32>(g_entity, 0x1A4) == 0x30;
    }
    CHECK(shattered);
    clearPanes();
    setupEntity(g_entity, 4, CVector(0, 0, 0), true);
    CGlass::WindowRespondsToExplosion(
        reinterpret_cast<CEntity*>(g_entity), CVector(20, 0, 0));
    CHECK(fieldAt<uint32>(g_entity, 0x1A4) == 0x10);
    setupEntity(g_entity, 4, CVector(0, 0, 0), true);
    CGlass::WindowRespondsToExplosion(
        reinterpret_cast<CEntity*>(g_entity), CVector(5, 0, 0));
    CHECK(fieldAt<uint32>(g_entity, 0x1A4) == 0x30);
    clearPanes();
    // Non-glass model type: bullet does nothing.
    setupModel(2, 6 << 11);
    setupEntity(g_entity, 4, CVector(0, 0, 0), true);
    CGlass::WasGlassHitByBullet(reinterpret_cast<CEntity*>(g_entity),
                                CVector(0, 0, 0));
    CHECK(fieldAt<uint32>(g_entity, 0x1A4) == 0);
    setupModel(2, 4 << 11);

    // CarWindscreenShatters.
    setupModel(3, 4 << 11);
    g_tris[0] = CColTriangle{0, 1, 2, 7, 0};
    g_tris[1] = CColTriangle{0, 1, 2, 1, 0};
    g_tris[2] = CColTriangle{3, 4, 5, 7, 0};
    g_verts[0] = CVector(0, 0, 0);
    g_verts[1] = CVector(2, 0, 0);
    g_verts[2] = CVector(2, 0, 1);
    g_verts[3] = CVector(0, 0, 1);
    g_verts[4] = CVector(1, 0, 0);
    g_verts[5] = CVector(1, 0, 2);
    g_planes[0].m_compressedNormal = CVector(0, 1, 0);
    setupEntity(g_entity, 2, CVector(0, 0, 0), true);
    fieldAt<CVector>(g_entity, 0x68) = CVector(5, 6, 7);
    g_audioCalls = 0;
    CGlass::CarWindscreenShatters(
        reinterpret_cast<CVehicle*>(g_entity), true);
    CHECK(g_audioCalls == 1 && g_lastAudioEvent == 126);
    CHECK(activePanes() == 45); // 3 x 3 x 5, multiplier 2
    CHECK(CGlass::aGlassPanes[0].bWindScreen);
    clearPanes();
    g_tris[2].m_nSurfaceType = 1; // only one glass triangle
    CGlass::CarWindscreenShatters(
        reinterpret_cast<CVehicle*>(g_entity), false);
    CHECK(activePanes() == 0);

    // HasGlassBeenShatteredAtCoors + FindWindowSectorList.
    setupModel(2, 5 << 11); // artistGlass also passes
    setupEntity(g_entity, 4, CVector(0, 0, 0), false);
    fieldAt<uint32>(g_entity, 0x1A4) = 0x20;
    static CPtrNode node;
    node.m_pVoid = g_entity;
    node.m_pNext = nullptr;
    CWorld::ms_aRepeatSectors[(12 << 4) | 12].m_ptrListArray[2]
        .m_pHead = &node;
    CWorld::ms_nCurrentScanCode = 7;
    CHECK(CGlass::HasGlassBeenShatteredAtCoors(0, 0, 0));
    CHECK(CWorld::ms_nCurrentScanCode == 8);
    CHECK(fieldAt<uint16>(g_entity, 0x48) == 8);
    fieldAt<uint32>(g_entity, 0x1A4) = 0;
    CHECK(!CGlass::HasGlassBeenShatteredAtCoors(0, 0, 0));
    CHECK(!CGlass::HasGlassBeenShatteredAtCoors(1000, 1000, 0));
    CPtrList list;
    list.m_pHead = &node;
    float bestDist = 100.0f;
    CEntity* best = nullptr;
    fieldAt<uint16>(g_entity, 0x48) = 0;
    CWorld::ms_nCurrentScanCode = 9;
    CGlass::FindWindowSectorList(list, &bestDist, &best, 3, 4, 0);
    CHECK(best == reinterpret_cast<CEntity*>(g_entity));
    CHECK_F(bestDist, 5.0f);

    // BreakGlassPhysically: pool walk + throttle + crack/shatter.
    setupModel(2, 4 << 11);
    g_verts[0] = CVector(0, 0, 0);
    g_verts[1] = CVector(2, 0, 0);
    g_verts[2] = CVector(2, 2, 1);
    g_verts[3] = CVector(0, 2, 1);
    alignas(16) static char poolObjects[2 * 0x220];
    static int8 poolFlags[2];
    alignas(16) static char pool[0x20];
    std::memset(poolObjects, 0, sizeof(poolObjects));
    setupEntity(poolObjects, 4, CVector(0, 0, 0), true);
    poolFlags[0] = 0;
    poolFlags[1] = -1; // free slot, skipped
    fieldAt<char*>(pool, 0) = poolObjects;
    fieldAt<int8*>(pool, 8) = poolFlags;
    fieldAt<int32>(pool, 0x10) = 2;
    stub_pool = pool;
    stub_timeMs = 100000;
    g_audioCalls = 0;
    CGlass::BreakGlassPhysically(CVector(0, 0, 0), 1.0f);
    CHECK(g_audioCalls == 1 && g_lastAudioEvent == 123); // crack
    CHECK(fieldAt<uint32>(poolObjects, 0x1A4) == 0x10);
    stub_timeMs += 500; // throttled
    CGlass::BreakGlassPhysically(CVector(0, 0, 0), 1.0f);
    CHECK(g_audioCalls == 1);
    stub_timeMs += 500; // 1000 ms later: shatters
    CGlass::BreakGlassPhysically(CVector(0, 0, 0), 1.0f);
    CHECK(g_lastAudioEvent == 126);
    CHECK(fieldAt<uint32>(poolObjects, 0x1A4) == 0x30);
    CHECK(activePanes() > 0);
    clearPanes();

    if (failures == 0)
        std::printf("test_glass: all checks passed\n");
    return failures ? 1 : 0;
}
