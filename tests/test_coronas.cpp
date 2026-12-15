// Host tests for CCoronas (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs get weak stubs (strong definitions there win),
// not-yet-reversed bases get strong stubs.

#include "../source/game/Renderer/Coronas.h"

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

template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& fieldAt(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) +
                                       offset);
}

// ---- stub state -------------------------------------------------------
alignas(16) static char g_cameraMat[0x50];
alignas(16) static char g_rwCamera[0xC0];
alignas(16) static char g_raster[0x48];
alignas(16) static char g_entity[0x900];
alignas(16) static char g_entityMat[0x50];
static RwTexture g_texture;
static RwRaster g_texRaster;

static bool g_canSee = true;
static int32 g_lookDirection;

static bool g_calcResult = true;
static RwV3d g_calcScreen{400.0f, 300.0f, 10.0f};
static int g_calcCalls, g_flushCalls, g_initBufferCalls;
static int g_rotateCalls, g_bufferedCalls, g_buffered2dCalls;
static float g_lastRotate[6];
static int16 g_lastRotateIntensity;
static uint8 g_lastBufferedColour[4];
static int16 g_lastBufferedIntensity;

static int g_registeredUpdates;
static int g_registerReferenceCalls;
static int g_allocateMatrixCalls;
static bool g_lineOfSightHit;
static int g_lineOfSightCalls;
static bool g_verticalHit = true;
static float g_verticalZ = 5.0f;
static int g_verticalCalls;

static int g_renderStates[512][2];
static int g_renderStateCount;
static int g_textureReads, g_textureDestroys;
static const char* g_lastTextureName;
static const char* g_lastTextureMask;
static int g_txdPush, g_txdPop, g_txdSet;
static int32 g_txdSetSlot;
static int g_littleTestCalls, g_im3dTransformCalls, g_im3dIndexedCalls;
static int g_im3dEndCalls, g_im3dVerts, g_im3dIndices;
static bool g_im3dResult = true;

struct StubVertex {
    float x, y, z;
    uint32 pad[3];
    uint32 colour;
    float u, v;
};

// ---- strong stubs (not reversed elsewhere) ----------------------------
alignas(16) char stub_theCamera[0x1000] asm("TheCamera");
alignas(16) char stub_scene[0x20] asm("Scene");
StubVertex stub_vertexBuffer[64] asm("TempVertexBuffer");
uint16 stub_indexList[256] asm("TempBufferRenderIndexList");
int32 stub_verticesStored asm("TempBufferVerticesStored");
int32 stub_indicesStored asm("TempBufferIndicesStored");

void stub_registeredUpdate(CRegisteredCorona*)
    asm("_ZN17CRegisteredCorona6UpdateEv");
void stub_registeredUpdate(CRegisteredCorona*) { g_registeredUpdates++; }

void stub_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_renderStateSet(int32 state, void* value) {
    if (g_renderStateCount < 512) {
        g_renderStates[g_renderStateCount][0] = state;
        g_renderStates[g_renderStateCount][1] =
            static_cast<int>(reinterpret_cast<uintptr_t>(value));
        g_renderStateCount++;
    }
}
RwTexture* stub_textureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
RwTexture* stub_textureRead(const char* name, const char* mask) {
    g_textureReads++;
    g_lastTextureName = name;
    g_lastTextureMask = mask;
    return &g_texture;
}
void stub_textureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void stub_textureDestroy(RwTexture*) { g_textureDestroys++; }
void* stub_im3dTransform(void*, uint32 verts, void*, uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_im3dTransform(void*, uint32 verts, void*, uint32) {
    g_im3dTransformCalls++;
    g_im3dVerts = static_cast<int>(verts);
    return g_im3dResult ? reinterpret_cast<void*>(1) : nullptr;
}
void stub_im3dIndexed(int32, uint16*, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void stub_im3dIndexed(int32, uint16*, int32 count) {
    g_im3dIndexedCalls++;
    g_im3dIndices = count;
}
void stub_im3dEnd() asm("_Z9RwIm3DEndv");
void stub_im3dEnd() { g_im3dEndCalls++; }
float stub_nearScreenZ() asm("_Z20RwIm2DGetNearScreenZv");
float stub_nearScreenZ() { return 0.5f; }
void stub_littleTest() asm("_Z10LittleTestv");
void stub_littleTest() { g_littleTestCalls++; }

// ---- weak stubs (already reversed elsewhere) --------------------------
__attribute__((weak)) bool stub_calc(const RwV3d&, RwV3d* screen,
                                     float* w, float* h, bool, bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
__attribute__((weak)) bool stub_calc(const RwV3d&, RwV3d* screen,
                                     float* w, float* h, bool, bool) {
    g_calcCalls++;
    *screen = g_calcScreen;
    *w = 10.0f;
    *h = 20.0f;
    return g_calcResult;
}
__attribute__((weak)) void stub_flush()
    asm("_ZN7CSprite17FlushSpriteBufferEv");
__attribute__((weak)) void stub_flush() { g_flushCalls++; }
__attribute__((weak)) void stub_initBuffer()
    asm("_ZN7CSprite16InitSpriteBufferEv");
__attribute__((weak)) void stub_initBuffer() { g_initBufferCalls++; }
__attribute__((weak)) void stub_rotate(float x, float y, float z,
                                       float sx, float sy, uint8, uint8,
                                       uint8, int16 intensity, float,
                                       float, uint8)
    asm("_ZN7CSprite32RenderOneXLUSprite_Rotate_AspectEfffffhhhsffh");
__attribute__((weak)) void stub_rotate(float x, float y, float z,
                                       float sx, float sy, uint8, uint8,
                                       uint8, int16 intensity, float,
                                       float, uint8) {
    g_rotateCalls++;
    g_lastRotate[0] = x;
    g_lastRotate[1] = y;
    g_lastRotate[2] = z;
    g_lastRotate[3] = sx;
    g_lastRotate[4] = sy;
    g_lastRotateIntensity = intensity;
}
__attribute__((weak)) void stub_buffered(float, float, float, float,
                                         float, uint8 r, uint8 g, uint8 b,
                                         int16 intensity, float, uint8)
    asm("_ZN7CSprite26RenderBufferedOneXLUSpriteEfffffhhhsfh");
__attribute__((weak)) void stub_buffered(float, float, float, float,
                                         float, uint8 r, uint8 g, uint8 b,
                                         int16 intensity, float, uint8) {
    g_bufferedCalls++;
    g_lastBufferedColour[0] = r;
    g_lastBufferedColour[1] = g;
    g_lastBufferedColour[2] = b;
    g_lastBufferedIntensity = intensity;
}
__attribute__((weak)) void stub_buffered2d(float, float, float, float,
                                           const RwRGBA&, int16, uint8)
    asm("_ZN7CSprite28RenderBufferedOneXLUSprite2DEffffRK6RwRGBAsh");
__attribute__((weak)) void stub_buffered2d(float, float, float, float,
                                           const RwRGBA&, int16, uint8) {
    g_buffered2dCalls++;
}
__attribute__((weak)) void stub_normalise(CVector* v)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void stub_normalise(CVector* v) {
    const float len =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0.0f) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    } else {
        v->x = 1.0f;
    }
}
__attribute__((weak)) void stub_pushTxd()
    asm("_ZN9CTxdStore14PushCurrentTxdEv");
__attribute__((weak)) void stub_pushTxd() { g_txdPush++; }
__attribute__((weak)) void stub_popTxd()
    asm("_ZN9CTxdStore13PopCurrentTxdEv");
__attribute__((weak)) void stub_popTxd() { g_txdPop++; }
__attribute__((weak)) int32 stub_findTxd(const char*)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
__attribute__((weak)) int32 stub_findTxd(const char*) { return 7; }
__attribute__((weak)) void stub_setTxd(int32 slot, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
__attribute__((weak)) void stub_setTxd(int32 slot, const char*) {
    g_txdSet++;
    g_txdSetSlot = slot;
}
__attribute__((weak)) bool stub_los(const CVector&, const CVector&,
                                    void*, CEntity*&, bool, bool, bool,
                                    bool, bool, bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7"
        "CEntitybbbbbbbb");
__attribute__((weak)) bool stub_los(const CVector&, const CVector&,
                                    void*, CEntity*&, bool, bool, bool,
                                    bool, bool, bool, bool, bool) {
    g_lineOfSightCalls++;
    return g_lineOfSightHit;
}
__attribute__((weak)) bool stub_vertical(const CVector&, float,
                                         void* colPoint, CEntity*&,
                                         bool, bool, bool, bool, bool,
                                         bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7"
        "CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool stub_vertical(const CVector&, float,
                                         void* colPoint, CEntity*&,
                                         bool, bool, bool, bool, bool,
                                         bool, void*) {
    g_verticalCalls++;
    fieldAt<float>(colPoint, 0x08) = g_verticalZ;
    return g_verticalHit;
}
__attribute__((weak)) int32 stub_lookDir(const void*)
    asm("_ZN7CCamera16GetLookDirectionEv");
__attribute__((weak)) int32 stub_lookDir(const void*) {
    return g_lookDirection;
}
__attribute__((weak)) void stub_allocMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void stub_allocMatrix(void* entity) {
    g_allocateMatrixCalls++;
    fieldAt<void*>(entity, 0x18) = g_entityMat;
}
__attribute__((weak)) void stub_updateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void stub_updateMatrix(const void*, void*) {}
__attribute__((weak)) CVector stub_matMul(const void* matrix,
                                           const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector stub_matMul(const void* matrix,
                                           const CVector& v) {
    // Translation-only stand-in (matrix +0x30).
    return CVector(v.x + fieldAt<float>(matrix, 0x30),
                   v.y + fieldAt<float>(matrix, 0x34),
                   v.z + fieldAt<float>(matrix, 0x38));
}
__attribute__((weak)) void stub_regRef(void*, CEntity**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void stub_regRef(void*, CEntity**) {
    g_registerReferenceCalls++;
}
__attribute__((weak)) bool stub_canSee()
    asm("_ZN5CGame25CanSeeOutSideFromCurrAreaEv");
__attribute__((weak)) bool stub_canSee() { return g_canSee; }

// Weak data stubs for statics defined in reversed TUs. The test
// drives them through these aliases; if the strong definition is
// linked instead, the alias still names the same object.
__attribute__((weak)) float stub_timeStep
    asm("_ZN6CTimer12ms_fTimeStepE");
__attribute__((weak)) uint32 stub_frameCounter
    asm("_ZN6CTimer14m_FrameCounterE");
__attribute__((weak)) uint32 stub_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) float stub_wetRoads asm("_ZN8CWeather8WetRoadsE");
__attribute__((weak)) float stub_cloudCoverage
    asm("_ZN8CWeather13CloudCoverageE");
__attribute__((weak)) float stub_foggyness
    asm("_ZN8CWeather9FoggynessE");
__attribute__((weak)) float stub_wind asm("_ZN8CWeather4WindE");
__attribute__((weak)) float stub_headLightsSpectrum
    asm("_ZN8CWeather18HeadLightsSpectrumE");
__attribute__((weak)) char stub_colours[0x80]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
__attribute__((weak)) int32 stub_storedValue
    asm("_ZN10CTimeCycle20m_CurrentStoredValueE");
__attribute__((weak)) CVector stub_vectorToSun[16]
    asm("_ZN10CTimeCycle13m_VectorToSunE");
__attribute__((weak)) int32 stub_currArea asm("_ZN5CGame8currAreaE");
__attribute__((weak)) float stub_farClipZ
    asm("_ZN5CDraw12ms_fFarClipZE");

static void resetState() {
    std::memset(stub_theCamera, 0, sizeof(stub_theCamera));
    std::memset(stub_scene, 0, sizeof(stub_scene));
    std::memset(g_rwCamera, 0, sizeof(g_rwCamera));
    std::memset(g_raster, 0, sizeof(g_raster));
    std::memset(g_entity, 0, sizeof(g_entity));
    std::memset(g_entityMat, 0, sizeof(g_entityMat));
    std::memset(g_cameraMat, 0, sizeof(g_cameraMat));
    fieldAt<void*>(stub_theCamera, 0x18) = g_cameraMat; // cam at origin
    fieldAt<void*>(stub_scene, 0x08) = g_rwCamera;
    fieldAt<void*>(g_rwCamera, 0x80) = g_raster;
    fieldAt<int32>(g_raster, 0x18) = 800;
    fieldAt<int32>(g_raster, 0x1C) = 600;
    fieldAt<float>(g_rwCamera, 0xA8) = 0.5f;
    fieldAt<float>(g_rwCamera, 0xAC) = 2.0f;
    g_texture.raster = &g_texRaster;
    for (int i = 0; i < 64; i++)
        CCoronas::aCoronas[i] = CRegisteredCorona{};
    for (int i = 0; i < 10; i++)
        gpCoronaTexture[i] = nullptr;
    CCoronas::NumCoronas = 0;
    CCoronas::ScreenMult = 1.0f;
    CCoronas::bChangeBrightnessImmediately = 0;
    stub_timeStep = 1.0f;
    stub_frameCounter = 0;
    stub_timeMs = 1000;
    stub_wetRoads = 0.0f;
    stub_cloudCoverage = 0.0f;
    stub_foggyness = 0.0f;
    stub_wind = 0.0f;
    stub_headLightsSpectrum = 0.0f;
    std::memset(stub_colours, 0, sizeof(stub_colours));
    stub_storedValue = 0;
    for (auto& v : stub_vectorToSun)
        v = CVector{};
    stub_currArea = 0;
    stub_farClipZ = 1000.0f;
    g_canSee = true;
    g_lookDirection = 0;
    g_calcResult = true;
    g_calcScreen = RwV3d{400.0f, 300.0f, 10.0f};
    g_lineOfSightHit = false;
    g_verticalHit = true;
    g_verticalZ = 5.0f;
    g_im3dResult = true;
    stub_verticesStored = 0;
    stub_indicesStored = 0;
    g_renderStateCount = 0;
}

static void registerSimple(unsigned long long id, uint8 intensity) {
    CCoronas::RegisterCorona(id, nullptr, 10, 20, 30, intensity,
                             CVector(1.0f, 2.0f, 3.0f), 2.0f, 100.0f,
                             &g_texture, 0, 0, 0, 0, 0.5f, false, 1.0f,
                             false, 5.0f, false, false);
}

int main() {
    // ---- Init / Shutdown ----
    resetState();
    CCoronas::aCoronas[3].Identifier = 99;
    CCoronas::NumCoronas = 5;
    CCoronas::Init();
    CHECK(g_txdPush == 1 && g_txdPop == 1 && g_txdSetSlot == 7);
    CHECK(g_textureReads == 6); // empty sprite names skipped
    CHECK(std::strcmp(g_lastTextureName, "coronaringb") == 0);
    CHECK(CCoronas::aCoronas[3].Identifier == 0);
    CHECK(CCoronas::NumCoronas == 0);
    CHECK(gpCoronaTexture[0] == &g_texture);
    CCoronas::Init(); // already loaded: no more reads
    CHECK(g_textureReads == 6);
    CCoronas::Shutdown();
    CHECK(g_textureDestroys == 6);
    CHECK(gpCoronaTexture[0] == nullptr);
    CCoronas::Shutdown();
    CHECK(g_textureDestroys == 6);

    // ---- RegisterCorona basics ----
    resetState();
    registerSimple(42, 200);
    CHECK(CCoronas::NumCoronas == 1);
    const CRegisteredCorona& c0 = CCoronas::aCoronas[0];
    CHECK(c0.Identifier == 42 && c0.Red == 10 && c0.Green == 20 &&
          c0.Blue == 30 && c0.Intensity == 200);
    CHECK(c0.FadedIntensity == 0 && c0.JustCreated == 1 &&
          c0.RegisteredThisFrame == 1 && c0.OffScreen == 1);
    CHECK_F(c0.Size, 2.0f);
    CHECK_F(c0.NormalAngle, 0.5f);
    CHECK_F(c0.Range, 100.0f);
    CHECK_F(c0.PullTowardsCam, 1.0f);
    CHECK_F(c0.FadeSpeed, 5.0f);
    CHECK(c0.pTex == &g_texture && c0.pEntityAttachedTo == nullptr);
    // Update existing slot.
    registerSimple(42, 100);
    CHECK(CCoronas::NumCoronas == 1);
    CHECK(CCoronas::aCoronas[0].Intensity == 100);
    // Zero intensity with zero faded removes it.
    registerSimple(42, 0);
    CHECK(CCoronas::NumCoronas == 0);
    CHECK(CCoronas::aCoronas[0].Identifier == 0);
    // New slot with zero intensity is dropped.
    registerSimple(43, 0);
    CHECK(CCoronas::NumCoronas == 0);
    // Out of 2D range is dropped.
    CCoronas::RegisterCorona(44, nullptr, 1, 2, 3, 200,
                             CVector(1000.0f, 0.0f, 0.0f), 1.0f, 10.0f,
                             &g_texture, 0, 0, 0, 0, 0.0f, false, 0.0f,
                             false, 1.0f, false, false);
    CHECK(CCoronas::NumCoronas == 0);
    // fadedIntensityInit sets 0xFF on a new slot.
    CCoronas::RegisterCorona(45, nullptr, 1, 2, 3, 200,
                             CVector(1.0f, 0.0f, 0.0f), 1.0f, 100.0f,
                             &g_texture, 1, 2, 1, 99, 0.0f, true, 0.0f,
                             true, 1.0f, true, true);
    // neonFade at distance 1 (< 35) drops it entirely.
    CHECK(CCoronas::NumCoronas == 0);
    CCoronas::RegisterCorona(45, nullptr, 1, 2, 3, 200,
                             CVector(60.0f, 0.0f, 0.0f), 1.0f, 100.0f,
                             &g_texture, 1, 2, 1, 99, 0.0f, true, 0.0f,
                             true, 1.0f, true, true);
    CHECK(CCoronas::NumCoronas == 1);
    const CRegisteredCorona& c45 = CCoronas::aCoronas[0];
    CHECK(c45.FadedIntensity == 0xFF);
    CHECK(c45.FlareType == 1 && c45.ReflectionType == 2 &&
          c45.LOSCheck == 1 && c45.NeonFade == 1 &&
          c45.OnlyFromBelow == 1 && c45.WhiteCore == 1);
    // Neon fade scales intensity between 35 and 50.
    resetState();
    CCoronas::RegisterCorona(46, nullptr, 1, 2, 3, 200,
                             CVector(42.5f, 0.0f, 0.0f), 1.0f, 100.0f,
                             &g_texture, 0, 0, 0, 0, 0.0f, true, 0.0f,
                             false, 1.0f, false, false);
    CHECK(CCoronas::aCoronas[0].Intensity == 100);
    // Type overload picks gpCoronaTexture[type].
    resetState();
    gpCoronaTexture[2] = &g_texture;
    CCoronas::RegisterCorona(47, nullptr, 1, 2, 3, 200,
                             CVector(1.0f, 0.0f, 0.0f), 1.0f, 100.0f, 2,
                             0, 0, 0, 0, 0.0f, false, 0.0f, false, 1.0f,
                             false, false);
    CHECK(CCoronas::aCoronas[0].pTex == &g_texture);
    // Entity attach: local pos stored, reference registered.
    resetState();
    fieldAt<float>(g_entityMat, 0x30) = 10.0f;
    fieldAt<void*>(g_entity, 0x18) = g_entityMat;
    CCoronas::RegisterCorona(
        48, reinterpret_cast<CEntity*>(g_entity), 1, 2, 3, 200,
        CVector(1.0f, 0.0f, 0.0f), 1.0f, 100.0f, &g_texture, 0, 0, 0,
        0, 0.0f, false, 0.0f, false, 1.0f, false, false);
    CHECK(CCoronas::aCoronas[0].bIsAttachedToEntity == 1);
    CHECK(CCoronas::aCoronas[0].pEntityAttachedTo ==
          reinterpret_cast<CEntity*>(g_entity));
    CHECK_F(CCoronas::aCoronas[0].Coordinates.x, 1.0f);
    CHECK(g_registerReferenceCalls == 1);

    // ---- UpdateCoronaCoors ----
    resetState();
    registerSimple(50, 200);
    CCoronas::UpdateCoronaCoors(50, CVector(5.0f, 6.0f, 7.0f), 100.0f,
                                0.25f);
    CHECK_F(CCoronas::aCoronas[0].Coordinates.x, 5.0f);
    CHECK_F(CCoronas::aCoronas[0].NormalAngle, 0.25f);
    CCoronas::UpdateCoronaCoors(50, CVector(500.0f, 0.0f, 0.0f), 10.0f,
                                9.0f);
    CHECK_F(CCoronas::aCoronas[0].Coordinates.x, 5.0f);

    // ---- Update ----
    resetState();
    CCoronas::ScreenMult = 0.5f;
    registerSimple(60, 200);
    const int updatesBefore = g_registeredUpdates;
    CCoronas::Update();
    CHECK_F(CCoronas::ScreenMult, 0.53f);
    CHECK(g_registeredUpdates == updatesBefore + 1);
    CHECK(CCoronas::bChangeBrightnessImmediately == 0);
    // Look-direction change sets the counter to 3, then decays.
    g_lookDirection = 1;
    CCoronas::Update();
    CHECK(CCoronas::bChangeBrightnessImmediately == 3);
    CCoronas::Update();
    CHECK(CCoronas::bChangeBrightnessImmediately == 2);

    // ---- Render ----
    resetState();
    gpCoronaTexture[0] = &g_texture;
    registerSimple(70, 200);
    CCoronas::aCoronas[0].FadedIntensity = 200;
    const int rotateBefore = g_rotateCalls;
    const int flushBefore = g_flushCalls;
    CCoronas::Render();
    CHECK(g_rotateCalls == rotateBefore + 1);
    CHECK(g_flushCalls == flushBefore + 1);
    CHECK(CCoronas::aCoronas[0].OffScreen == 0);
    CHECK(g_lastRotateIntensity == 200);
    // Off-screen calc failure marks OffScreen and skips sprite.
    g_calcResult = false;
    CCoronas::Render();
    CHECK(CCoronas::aCoronas[0].OffScreen == 1);
    CHECK(g_rotateCalls == rotateBefore + 1);
    g_calcResult = true;
    // Sun flare (FlareType 1): 26 buffered sprites, LOS each.
    resetState();
    gpCoronaTexture[0] = &g_texture;
    CCoronas::RegisterCorona(71, nullptr, 100, 100, 100, 200,
                             CVector(1.0f, 0.0f, 0.0f), 1.0f, 100.0f,
                             &g_texture, 1, 0, 0, 0, 0.0f, false, 0.0f,
                             false, 1.0f, false, false);
    CCoronas::aCoronas[0].FadedIntensity = 200;
    const int buffered2dBefore = g_buffered2dCalls;
    const int losBefore = g_lineOfSightCalls;
    CCoronas::Render();
    CHECK(g_buffered2dCalls == buffered2dBefore + 26);
    CHECK(g_lineOfSightCalls == losBefore + 26);
    // Headlight flare + spectrum pass adds 2 per entry.
    resetState();
    gpCoronaTexture[0] = &g_texture;
    stub_headLightsSpectrum = 1.0f;
    CCoronas::RegisterCorona(72, nullptr, 100, 100, 100, 200,
                             CVector(1.0f, 0.0f, 0.0f), 1.0f, 100.0f,
                             &g_texture, 2, 0, 0, 0, 0.0f, false, 0.0f,
                             false, 1.0f, false, false);
    CCoronas::aCoronas[0].FadedIntensity = 200;
    const int buffered2dBefore2 = g_buffered2dCalls;
    CCoronas::Render();
    CHECK(g_buffered2dCalls == buffered2dBefore2 + 26 + 52);

    // ---- RenderReflections ----
    resetState();
    gpCoronaTexture[3] = &g_texture;
    CCoronas::RegisterCorona(80, nullptr, 100, 50, 25, 200,
                             CVector(1.0f, 0.0f, 10.0f), 2.0f, 100.0f,
                             &g_texture, 0, 1, 0, 0, 0.0f, false, 0.0f,
                             false, 1.0f, false, false);
    CCoronas::aCoronas[0].FadedIntensity = 200;
    // Dry roads: only clears height-valid bits.
    CCoronas::aCoronas[0].bHasValidHeightAboveGround = 1;
    const int bufferedBefore = g_bufferedCalls;
    CCoronas::RenderReflections();
    CHECK(CCoronas::aCoronas[0].bHasValidHeightAboveGround == 0);
    CHECK(g_bufferedCalls == bufferedBefore);
    // Wet roads: vertical line gives height 10-5=5, sprite drawn.
    stub_wetRoads = 1.0f;
    fieldAt<float>(g_cameraMat, 0x38) = 20.0f; // camera above ground
    CCoronas::RenderReflections();
    CHECK(CCoronas::aCoronas[0].bHasValidHeightAboveGround == 1);
    CHECK_F(CCoronas::aCoronas[0].HeightAboveGround, 5.0f);
    CHECK(g_bufferedCalls == bufferedBefore + 1);
    CHECK(g_lastBufferedIntensity == 128);

    // ---- RenderOutGeometryBufferForReflections ----
    resetState();
    CCoronas::RenderOutGeometryBufferForReflections();
    CHECK(g_littleTestCalls == 0);
    stub_indicesStored = 6;
    stub_verticesStored = 4;
    CCoronas::RenderOutGeometryBufferForReflections();
    CHECK(g_littleTestCalls == 1);
    CHECK(g_im3dVerts == 4 && g_im3dIndices == 6);
    CHECK(stub_indicesStored == 0 && stub_verticesStored == 0);

    // ---- RenderSunReflection ----
    resetState();
    gpCoronaTexture[4] = &g_texture;
    stub_vectorToSun[0] = CVector(0.0f, 1.0f, 0.25f);
    fieldAt<uint16>(stub_colours, 0x30) = 100;
    fieldAt<uint16>(stub_colours, 0x36) = 100;
    const int transformBefore = g_im3dTransformCalls;
    CCoronas::RenderSunReflection();
    CHECK(g_im3dTransformCalls == transformBefore + 1);
    CHECK(g_im3dVerts == 44 && g_im3dIndices == 126);
    CHECK(stub_verticesStored == 0 && stub_indicesStored == 0);
    CHECK(stub_indexList[0] == 2 && stub_indexList[1] == 1 &&
          stub_indexList[2] == 2);
    // Sun below horizon: nothing drawn.
    stub_vectorToSun[0] = CVector(0.0f, 1.0f, -0.5f);
    CCoronas::RenderSunReflection();
    CHECK(g_im3dTransformCalls == transformBefore + 1);

    // ---- DoSunAndMoon ----
    resetState();
    gpCoronaTexture[0] = &g_texture;
    stub_vectorToSun[0] = CVector(0.0f, 1.0f, 0.5f);
    fieldAt<uint8>(stub_colours, 0x30) = 11;
    fieldAt<float>(stub_colours, 0x3C) = 10.0f;
    CCoronas::DoSunAndMoon();
    CHECK(CCoronas::NumCoronas == 2);
    CHECK(CCoronas::aCoronas[0].Identifier == 1);
    CHECK(CCoronas::aCoronas[1].Identifier == 2);
    CHECK(CCoronas::aCoronas[1].FlareType == 1);
    CHECK(CCoronas::aCoronas[1].LOSCheck == 1);
    CHECK_F(CCoronas::SunScreenX, 400.0f);
    CHECK_F(CCoronas::SunScreenY, 300.0f);
    // Cannot see outside: no registration, screen unchanged.
    resetState();
    gpCoronaTexture[0] = &g_texture;
    stub_vectorToSun[0] = CVector(0.0f, 1.0f, 0.5f);
    g_canSee = false;
    CCoronas::SunScreenX = 12.0f;
    CCoronas::DoSunAndMoon();
    CHECK(CCoronas::NumCoronas == 0);
    CHECK_F(CCoronas::SunScreenX, 12.0f);
    // Calc failure: 1000000 sentinel.
    g_canSee = true;
    g_calcResult = false;
    CCoronas::DoSunAndMoon();
    CHECK_F(CCoronas::SunScreenX, 1000000.0f);
    CHECK_F(CCoronas::SunScreenY, 1000000.0f);

    if (failures == 0)
        std::printf("test_coronas: all checks passed\n");
    return failures ? 1 : 0;
}
