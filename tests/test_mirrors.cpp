// Host tests for CMirrors (reversed, not device-verified).
// Symbols already reversed in other TUs get weak stubs up front
// (strong definitions there win when linked into the full
// suite); unmapped/wrapper externals get strong recording stubs.
// CMatrix/CVector/CrossProduct are the real reversed bodies
// (Maths/Matrix.cpp, Maths/Maths.cpp, Core/Vector.cpp).

#include "../source/game/Core/Camera.h"
#include "../source/game/Renderer/CullZones.h"
#include "../source/game/Renderer/Mirrors.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// ---- recording state -------------------------------------------------
static std::string g_log;
static void Log(const char* s) { g_log += s; g_log += ';'; }

struct CreateRec { int32 w, h, depth, type; };
static std::vector<CreateRec> g_creates;
static std::vector<void*> g_destroys;
static int g_createFailCountdown = -1; // fail when it hits 0
static RwRaster g_rasterPool[64];
static int g_rasterPoolUsed;

static RwCamera g_camera;
static RwRaster g_frameRaster, g_zRaster;
static bool g_beginOk = true;
static RwRaster* g_beginFrame;
static RwRaster* g_beginZ;
static int g_clearCalls;
static uint8 g_clearColour[4];
static int32 g_clearMode;
static RwRaster* g_clearFrame;

static std::vector<std::pair<int32, intptr_t>> g_states;
static int g_definedCalls, g_renderSceneCalls;
static bool g_renderSceneArg;
static RwRaster* g_renderSceneFrame;
static float g_renderSceneFar, g_renderSceneFog;
static bool g_renderSceneRendering;
static int32 g_renderSceneType;
static int g_weaponRenderCalls, g_birdsCalls, g_constructCalls;
static int g_emuSphereCalls;
static uint8 g_emuSphereEnable;
static float g_emuCamPos[3];
static int g_emuCamPosCalls;

static bool g_sphereVisible[2] = {false, false};
static int g_sphereCalls;
static CVector g_sphereCentre[2];
static float g_sphereRadius[2];
static bool g_sphereMirrorActive[2];
static int g_dealCalls;
static bool g_dealMirror;
static CVector g_dealNormal;
static float g_dealV;
static bool g_dealMatrixNull;
static CVector g_dealMatrixPos;
static int g_setUpCalls, g_restoreCalls;
static std::vector<float> g_sphereMapRadii;

static CMirrorAttributeZone* g_zone;
static int g_zoneCalls;
static CVector g_zonePos;
static char g_vehicle[0x740];
static bool g_hasVehicle;
static char g_ped[64];
static bool g_hasPed = true;
static int g_findPedCalls;
static RwV3d g_bone{10.0f, 20.0f, 30.0f};
static int g_fxQuality = 1;

static float g_quad[7];
static int g_quadCalls;
static RwIm2DVertex g_im2dVerts[4];
static uint16 g_im2dIndices[6];
static int g_im2dCalls;
static RxObjSpace3DVertex g_im3dVerts[4];
static int g_im3dTransformCalls, g_im3dRenderCalls, g_im3dEndCalls;
static bool g_transformOk = true;
static uint16 g_im3dIndices[6];
static int32 g_im3dNumIndices;

// ---- weak stubs (already reversed elsewhere) -------------------------
__attribute__((weak)) alignas(16) char stub_TheCamera[0xDB0]
    asm("TheCamera");
__attribute__((weak)) bool stub_IsSphereVisible(void*, const CVector& c,
                                                float r)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
__attribute__((weak)) bool stub_IsSphereVisible(void*, const CVector& c,
                                                float r) {
    int i = g_sphereCalls < 2 ? g_sphereCalls : 1;
    g_sphereCentre[i] = c;
    g_sphereRadius[i] = r;
    g_sphereMirrorActive[i] = TheCamera.m_bMirrorActive;
    g_sphereCalls++;
    return g_sphereVisible[i];
}
__attribute__((weak)) void stub_DealWithMirror(void*, bool mirror,
                                               CVector normal, float v,
                                               CMatrix* matrix)
    asm("_ZN7CCamera39DealWithMirrorBeforeConstructRenderListEb7CVectorf"
        "P7CMatrix");
__attribute__((weak)) void stub_DealWithMirror(void*, bool mirror,
                                               CVector normal, float v,
                                               CMatrix* matrix) {
    g_dealCalls++;
    g_dealMirror = mirror;
    g_dealNormal = normal;
    g_dealV = v;
    g_dealMatrixNull = matrix == nullptr;
    if (matrix)
        g_dealMatrixPos = CVector(matrix->tx, matrix->ty, matrix->tz);
}
__attribute__((weak)) void stub_SetCameraUpForMirror(void*)
    asm("_ZN7CCamera20SetCameraUpForMirrorEv");
__attribute__((weak)) void stub_SetCameraUpForMirror(void*) {
    g_setUpCalls++;
    Log("setup");
}
__attribute__((weak)) void stub_RestoreCameraAfterMirror(void*)
    asm("_ZN7CCamera24RestoreCameraAfterMirrorEv");
__attribute__((weak)) void stub_RestoreCameraAfterMirror(void*) {
    g_restoreCalls++;
    Log("restore");
}
__attribute__((weak)) void stub_SetToSphereMap(void*, float radius)
    asm("_ZN7CCamera14SetToSphereMapEf");
__attribute__((weak)) void stub_SetToSphereMap(void*, float radius) {
    g_sphereMapRadii.push_back(radius);
}
__attribute__((weak)) CMirrorAttributeZone* stub_FindMirror(CVector pos)
    asm("_ZN10CCullZones28FindMirrorAttributesForCoorsE7CVector");
__attribute__((weak)) CMirrorAttributeZone* stub_FindMirror(CVector pos) {
    g_zoneCalls++;
    g_zonePos = pos;
    return g_zone;
}
__attribute__((weak)) alignas(16) char stub_g_fx[0xA8] asm("g_fx");
__attribute__((weak)) int32 stub_GetFxQuality(void*)
    asm("_ZN4Fx_c12GetFxQualityEv");
__attribute__((weak)) int32 stub_GetFxQuality(void*) {
    return g_fxQuality;
}
__attribute__((weak)) void stub_GetBonePosition(void*, RwV3d& out,
                                                uint32, bool)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
__attribute__((weak)) void stub_GetBonePosition(void*, RwV3d& out,
                                                uint32 bone, bool) {
    CHECK(bone == 4);
    out = g_bone;
}
__attribute__((weak)) void stub_RenderWeaponPedsForPC()
    asm("_ZN18CVisibilityPlugins21RenderWeaponPedsForPCEv");
__attribute__((weak)) void stub_RenderWeaponPedsForPC() {
    g_weaponRenderCalls++;
    Log("weapon");
}
struct WeaponPedLink {
    void* item;
    WeaponPedLink* prev;
    WeaponPedLink* next;
};
struct WeaponPedList {
    WeaponPedLink first, last, firstFree, lastFree;
    void* store;
};
__attribute__((weak)) WeaponPedList stub_weaponPeds
    asm("_ZN18CVisibilityPlugins18ms_weaponPedsForPCE");
__attribute__((weak)) void stub_ConstructReflectionList()
    asm("_ZN9CRenderer23ConstructReflectionListEv");
__attribute__((weak)) void stub_ConstructReflectionList() {
    g_constructCalls++;
    Log("construct");
}
__attribute__((weak)) uint32 stub_timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) bool stub_cutsceneRunning
    asm("_ZN12CCutsceneMgr10ms_runningE");
__attribute__((weak)) uint16 stub_currentColours[64]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");

// ---- strong stubs (unmapped / wrapper externals) ---------------------
struct SceneStub {
    void* pad;
    RwCamera* camera;
};
SceneStub stub_Scene asm("Scene");
struct EngineStub {
    RwCamera* camera;
};
static EngineStub g_engine;
void* stub_RwEngineInstance asm("RwEngineInstance");
struct MobileSettingStub {
    const char* name;
    const char** values;
    int32 value, defaultValue, min, max;
    bool visible;
    uint8 pad[3];
    int32 type;
};
MobileSettingStub stub_mobileSettings[37]
    asm("_ZN14MobileSettings8settingsE");
RxObjSpace3DVertex TempVertexBuffer[16];
uint16 TempBufferRenderIndexList[64];
int32 TempBufferIndicesStored;
int32 TempBufferVerticesStored;

RwRaster* stub_RwRasterCreate(int32 w, int32 h, int32 depth, int32 type)
    asm("_Z14RwRasterCreateiiii");
RwRaster* stub_RwRasterCreate(int32 w, int32 h, int32 depth, int32 type) {
    g_creates.push_back({w, h, depth, type});
    if (g_createFailCountdown >= 0 && g_createFailCountdown-- == 0)
        return nullptr;
    RwRaster* r = &g_rasterPool[g_rasterPoolUsed++];
    std::memset(r, 0, sizeof(*r));
    r->width = w;
    r->height = h;
    r->depth = depth;
    return r;
}
int32 stub_RwRasterDestroy(RwRaster* r) asm("_Z15RwRasterDestroyP8RwRaster");
int32 stub_RwRasterDestroy(RwRaster* r) {
    g_destroys.push_back(r);
    return 1;
}
struct CRGBAStub {
    uint8 r, g, b, a;
};
void stub_CRGBA(CRGBAStub* self, uint8 r, uint8 g, uint8 b, uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");
void stub_CRGBA(CRGBAStub* self, uint8 r, uint8 g, uint8 b, uint8 a) {
    self->r = r;
    self->g = g;
    self->b = b;
    self->a = a;
}
int32 stub_RwCameraClear(RwCamera* cam, RwRGBA* colour, int32 mode)
    asm("_Z13RwCameraClearP8RwCameraP6RwRGBAi");
int32 stub_RwCameraClear(RwCamera* cam, RwRGBA* colour, int32 mode) {
    g_clearCalls++;
    g_clearColour[0] = colour->red;
    g_clearColour[1] = colour->green;
    g_clearColour[2] = colour->blue;
    g_clearColour[3] = colour->alpha;
    g_clearMode = mode;
    g_clearFrame = cam->frameBuffer;
    Log("clear");
    return 1;
}
int32 stub_RsCameraBeginUpdate(RwCamera* cam)
    asm("_Z19RsCameraBeginUpdateP8RwCamera");
int32 stub_RsCameraBeginUpdate(RwCamera* cam) {
    g_beginFrame = cam->frameBuffer;
    g_beginZ = cam->zBuffer;
    Log("begin");
    return g_beginOk ? 1 : 0;
}
int32 stub_RwCameraEndUpdate(RwCamera*)
    asm("_Z17RwCameraEndUpdateP8RwCamera");
int32 stub_RwCameraEndUpdate(RwCamera*) {
    Log("end");
    return 1;
}
void stub_DefinedState() asm("_Z12DefinedStatev");
void stub_DefinedState() {
    g_definedCalls++;
    Log("defined");
}
void stub_RenderScene(bool arg) asm("_Z11RenderSceneb");
void stub_RenderScene(bool arg) {
    g_renderSceneCalls++;
    g_renderSceneArg = arg;
    g_renderSceneFrame = g_camera.frameBuffer;
    g_renderSceneFar = g_camera.farPlane;
    g_renderSceneFog = g_camera.fogPlane;
    g_renderSceneRendering = CMirrors::bRenderingReflection;
    g_renderSceneType = CMirrors::TypeOfMirror;
    Log("scene");
}
void stub_BirdsRender() asm("_ZN6CBirds6RenderEv");
void stub_BirdsRender() {
    g_birdsCalls++;
    Log("birds");
}
void* stub_FindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
void* stub_FindPlayerVehicle(int32 player, bool) {
    CHECK(player == -1);
    return g_hasVehicle ? g_vehicle : nullptr;
}
void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int32 player) {
    CHECK(player == -1);
    g_findPedCalls++;
    return g_hasPed ? g_ped : nullptr;
}
void stub_emuSetRenderingSphere(float*, uint8 enable)
    asm("_Z22emu_SetRenderingSpherePfh");
void stub_emuSetRenderingSphere(float*, uint8 enable) {
    g_emuSphereCalls++;
    g_emuSphereEnable = enable;
}
void stub_emuSetCameraPosition(float* pos)
    asm("_Z21emu_SetCameraPositionPf");
void stub_emuSetCameraPosition(float* pos) {
    g_emuCamPosCalls++;
    g_emuCamPos[0] = pos[0];
    g_emuCamPos[1] = pos[1];
    g_emuCamPos[2] = pos[2];
}
enum RwRenderState : int32;
enum RwPrimitiveType : int32;
int32 stub_RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stub_RwRenderStateSet(RwRenderState state, void* value) {
    g_states.push_back({static_cast<int32>(state),
                        reinterpret_cast<intptr_t>(value)});
    return 1;
}
float stub_RwIm2DGetNearScreenZ() asm("_Z20RwIm2DGetNearScreenZv");
float stub_RwIm2DGetNearScreenZ() { return 0.5f; }
void stub_Im2DRenderQuad(float a, float b, float c, float d, float e,
                         float f, float g)
    asm("_Z14Im2DRenderQuadfffffff");
void stub_Im2DRenderQuad(float a, float b, float c, float d, float e,
                         float f, float g) {
    g_quadCalls++;
    g_quad[0] = a; g_quad[1] = b; g_quad[2] = c; g_quad[3] = d;
    g_quad[4] = e; g_quad[5] = f; g_quad[6] = g;
}
int32 stub_Im2DBugfix(RwPrimitiveType, RwOpenGLVertex* verts, int32,
                      uint16* indices, int32)
    asm("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexiPti");
int32 stub_Im2DBugfix(RwPrimitiveType type, RwOpenGLVertex* verts, int32 n,
                      uint16* indices, int32 ni) {
    CHECK(static_cast<int32>(type) == 3 && n == 4 && ni == 6);
    g_im2dCalls++;
    std::memcpy(g_im2dVerts, verts, sizeof(g_im2dVerts));
    std::memcpy(g_im2dIndices, indices, sizeof(g_im2dIndices));
    return 1;
}
void* stub_RwIm3DTransform(RxObjSpace3DVertex* verts, uint32 n,
                           RwMatrixTag*, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_RwIm3DTransform(RxObjSpace3DVertex* verts, uint32 n,
                           RwMatrixTag* matrix, uint32 flags) {
    CHECK(n == 4 && matrix == nullptr && flags == 1);
    g_im3dTransformCalls++;
    std::memcpy(g_im3dVerts, verts, sizeof(g_im3dVerts));
    return g_transformOk ? verts : nullptr;
}
int32 stub_RwIm3DRender(RwPrimitiveType, uint16* indices, int32 n)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 stub_RwIm3DRender(RwPrimitiveType type, uint16* indices, int32 n) {
    CHECK(static_cast<int32>(type) == 3);
    g_im3dRenderCalls++;
    g_im3dNumIndices = n;
    std::memcpy(g_im3dIndices, indices, sizeof(g_im3dIndices));
    return 1;
}
int32 stub_RwIm3DEnd() asm("_Z9RwIm3DEndv");
int32 stub_RwIm3DEnd() {
    g_im3dEndCalls++;
    return 1;
}
// RenderWare helpers the real CMatrix TU references.
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* m) { return m; }
int32 RwMatrixDestroy(RwMatrixTag*) { return 1; }

// ---- helpers ----------------------------------------------------------
static void Reset() {
    g_log.clear();
    g_creates.clear();
    g_destroys.clear();
    g_states.clear();
    g_sphereMapRadii.clear();
    g_createFailCountdown = -1;
    g_rasterPoolUsed = 0;
    g_beginOk = true;
    g_clearCalls = g_definedCalls = g_renderSceneCalls = 0;
    g_weaponRenderCalls = g_birdsCalls = g_constructCalls = 0;
    g_emuSphereCalls = g_emuCamPosCalls = 0;
    g_sphereCalls = g_dealCalls = g_setUpCalls = g_restoreCalls = 0;
    g_zoneCalls = g_findPedCalls = 0;
    g_quadCalls = g_im2dCalls = 0;
    g_im3dTransformCalls = g_im3dRenderCalls = g_im3dEndCalls = 0;
    g_transformOk = true;
    g_zone = nullptr;
    g_hasVehicle = false;
    g_hasPed = true;
    g_fxQuality = 1;
    stub_cutsceneRunning = false;
    bFudgeNow = false;
    CMirrors::pBuffer = nullptr;
    CMirrors::pZBuffer = nullptr;
    CMirrors::reflBuffer[0] = nullptr;
    CMirrors::reflBuffer[1] = nullptr;
    CMirrors::MirrorV = 0.0f;
    CMirrors::MirrorNormal = CVector(0, 0, 0);
    CMirrors::TypeOfMirror = 0;
    CMirrors::MirrorFlags = 0;
    CMirrors::bRenderingReflection = false;
    CMirrors::d3dRestored = false;
    stub_mobileSettings[7].value = 0;
    std::memset(&g_camera, 0, sizeof(g_camera));
    std::memset(&g_frameRaster, 0, sizeof(g_frameRaster));
    std::memset(&g_zRaster, 0, sizeof(g_zRaster));
    g_frameRaster.width = 800;
    g_frameRaster.height = 600;
    g_frameRaster.depth = 32;
    g_camera.frameBuffer = &g_frameRaster;
    g_camera.zBuffer = &g_zRaster;
    g_camera.viewWindowY = 0.25f;
    g_camera.nearPlane = 0.5f;
    g_camera.farPlane = 1000.0f;
    g_camera.fogPlane = 500.0f;
    stub_Scene.camera = &g_camera;
    g_engine.camera = &g_camera;
    stub_RwEngineInstance = &g_engine;
    TheCamera.m_pMat = nullptr;
    TheCamera.m_transform.m_translate = CVector(1, 2, 3);
    TheCamera.m_bMirrorActive = true;
    TempBufferIndicesStored = -1;
    TempBufferVerticesStored = -1;
    for (int i = 0; i < 4; i++)
        TempVertexBuffer[i].normal = CVector(9, 9, 9);
}

static bool StateSeq(std::vector<std::pair<int32, intptr_t>> want) {
    return g_states == want;
}

int main() {
    // Screens8Track .data values.
    CHECK(Near(Screens8Track[0].x1, -1331.953f));
    CHECK(Near(Screens8Track[0].z4, 1067.141f));
    CHECK(Near(Screens8Track[1].x1, -1479.345f));
    CHECK(Near(Screens8Track[1].y2, -221.969f));

    // Init / ShutDown quirks.
    Reset();
    CMirrors::TypeOfMirror = 3;
    CMirrors::MirrorFlags = 7;
    CMirrors::pBuffer = &g_frameRaster;
    CMirrors::bRenderingReflection = true;
    CMirrors::Init();
    CHECK(CMirrors::TypeOfMirror == 0 && CMirrors::MirrorFlags == 0);
    CHECK(CMirrors::pBuffer == &g_frameRaster);
    CHECK(CMirrors::bRenderingReflection);
    CMirrors::reflBuffer[0] = &g_frameRaster;
    CMirrors::ShutDown();
    CHECK(g_destroys.size() == 1 && CMirrors::pBuffer == nullptr);
    CHECK(CMirrors::reflBuffer[0] == &g_frameRaster); // not destroyed

    // BuildCamMatrix basis.
    {
        CMatrix m;
        CMirrors::BuildCamMatrix(&m, CVector(1, 2, 3),
                                 CVector(11, 2, 3));
        CHECK(m.tx == 1 && m.ty == 2 && m.tz == 3);
        CHECK(Near(m.xy, 1) && Near(m.yy, 0) && Near(m.zy, 0));
        CHECK(Near(m.xx, 0) && Near(m.yx, 1) && Near(m.zx, 0));
        CHECK(Near(m.xz, 0) && Near(m.yz, 0) && Near(m.zz, 1));
        CMirrors::BuildCamMatrix(&m, CVector(0, 0, 0),
                                 CVector(0, 3, 4));
        float upLen = std::sqrt(m.xy * m.xy + m.yy * m.yy +
                                m.zy * m.zy);
        float dot = m.xx * m.xy + m.yx * m.yy + m.zx * m.zy;
        CHECK(Near(upLen, 1) && Near(dot, 0));
        CHECK(Near(m.yy, 0.6f) && Near(m.zy, 0.8f));
    }

    // BuildCameraMatrixForScreens cycle.
    Reset();
    {
        CMatrix m;
        stub_timeInMilliseconds = 0; // second 0
        CMirrors::BuildCameraMatrixForScreens(&m);
        CHECK(Near(m.tx, -1249.3f) && Near(m.ty, -224.5f));
        CHECK(Near(m.tz, 1064.2f));
        float len = std::sqrt(m.xy * m.xy + m.yy * m.yy + m.zy * m.zy);
        CHECK(Near(len, 1));
        stub_timeInMilliseconds = 10500; // second 10, fixed
        CMirrors::BuildCameraMatrixForScreens(&m);
        CHECK(Near(m.tx, -1406.4f) && Near(m.ty, -135.3f));
        CHECK(Near(m.tz, 1045.65f));
        stub_timeInMilliseconds = 22000; // second 22
        CMirrors::BuildCameraMatrixForScreens(&m);
        CHECK(Near(m.tx, -1479.0f) && Near(m.tz, 1099.54f));
        CHECK(m.zy < 0); // (1057.3-1099.54) normalised
        stub_timeInMilliseconds = 34000; // wraps to second 2
        CMirrors::BuildCameraMatrixForScreens(&m);
        CHECK(Near(m.tx, -1249.3f + 12.0f));
        stub_timeInMilliseconds = 4000; // second 4: default spin
        CMirrors::BuildCameraMatrixForScreens(&m);
        CHECK(Near(m.tx, -1397.0f) && Near(m.ty, -219.0f));
        CHECK(Near(m.tz, 1054.0f));
        CHECK(Near(m.xx * m.xx + m.yx * m.yx, 1.0f));
    }

    // BeforeConstructRenderList: no zone, stale normal/V passed.
    Reset();
    CMirrors::MirrorNormal = CVector(1, 0, 0);
    CMirrors::MirrorV = 42.0f;
    CMirrors::TypeOfMirror = 2;
    CMirrors::MirrorFlags = 9;
    CMirrors::BeforeConstructRenderList();
    CHECK(g_zoneCalls == 1);
    CHECK(g_zonePos.x == 1 && g_zonePos.y == 2 && g_zonePos.z == 3);
    CHECK(CMirrors::TypeOfMirror == 0 && CMirrors::MirrorFlags == 0);
    CHECK(g_dealCalls == 1 && !g_dealMirror && g_dealMatrixNull);
    CHECK(g_dealNormal.x == 1 && g_dealV == 42.0f);
    // bFudgeNow suppresses the no-mirror call.
    Reset();
    bFudgeNow = true;
    CMirrors::BeforeConstructRenderList();
    CHECK(g_dealCalls == 0);
    // Vehicle type 3 suppresses the zone query.
    Reset();
    g_hasVehicle = true;
    *reinterpret_cast<int32*>(g_vehicle + 0x738) = 3;
    CMirrors::BeforeConstructRenderList();
    CHECK(g_zoneCalls == 0 && g_dealCalls == 1 && !g_dealMirror);
    *reinterpret_cast<int32*>(g_vehicle + 0x738) = 2;
    Reset();
    g_hasVehicle = true;
    *reinterpret_cast<int32*>(g_vehicle + 0x738) = 2;
    CMirrors::BeforeConstructRenderList();
    CHECK(g_zoneCalls == 1);

    // Wall zone (flags 1) and floor zone (flags 0, nz = 1).
    Reset();
    CMirrorAttributeZone zone{};
    zone.MirrorV = 12.5f;
    zone.MirrorNormalX = 100;
    zone.MirrorNormalY = 0;
    zone.MirrorNormalZ = 0;
    zone.Flags = 1;
    g_zone = &zone;
    CMirrors::BeforeConstructRenderList();
    CHECK(CMirrors::TypeOfMirror == 1 && CMirrors::MirrorFlags == 1);
    CHECK(Near(CMirrors::MirrorNormal.x, 1.0f));
    CHECK(CMirrors::MirrorV == 12.5f);
    CHECK(CMirrors::pBuffer != nullptr); // CreateBuffer ran
    CHECK(g_dealCalls == 1 && g_dealMirror && g_dealMatrixNull);
    Reset();
    zone.MirrorNormalX = 0;
    zone.MirrorNormalZ = 100;
    zone.Flags = 0;
    g_zone = &zone;
    CMirrors::BeforeConstructRenderList();
    CHECK(CMirrors::TypeOfMirror == 2);

    // Screens zone: both visibility tests run, matrix passed,
    // bFudgeNow ignored.
    Reset();
    zone.Flags = 2;
    zone.MirrorNormalZ = 0;
    zone.MirrorNormalX = 100;
    g_zone = &zone;
    g_sphereVisible[0] = false;
    g_sphereVisible[1] = true;
    bFudgeNow = true;
    CMirrors::BeforeConstructRenderList();
    CHECK(g_sphereCalls == 2);
    CHECK(!g_sphereMirrorActive[0] && !g_sphereMirrorActive[1]);
    CHECK(Near(g_sphereRadius[0], 8.0f));
    CHECK(Near(g_sphereCentre[0].x, -1331.953f));
    CHECK(Near(g_sphereCentre[0].y, -205.898f));
    CHECK(Near(g_sphereCentre[1].x, -1479.345f));
    CHECK(g_dealCalls == 1 && g_dealMirror && !g_dealMatrixNull);
    // Neither visible: no mirror.
    Reset();
    g_zone = &zone;
    g_sphereVisible[0] = g_sphereVisible[1] = false;
    CMirrors::BeforeConstructRenderList();
    CHECK(g_sphereCalls == 2 && CMirrors::TypeOfMirror == 0);
    CHECK(g_dealCalls == 1 && !g_dealMirror);
    // d3dRestored: cleared + Init before the rest.
    Reset();
    CMirrors::d3dRestored = true;
    CMirrors::TypeOfMirror = 3;
    CMirrors::BeforeConstructRenderList();
    CHECK(!CMirrors::d3dRestored && CMirrors::TypeOfMirror == 0);

    // CreateBuffer sizes and fallbacks.
    Reset();
    stub_mobileSettings[7].value = 2;
    CMirrors::CreateBuffer();
    CHECK(g_creates.size() == 4);
    CHECK(g_creates[0].w == 1024 && g_creates[0].h == 512);
    CHECK(g_creates[0].depth == 32 && g_creates[0].type == 5);
    CHECK(g_creates[1].type == 1);
    CHECK(g_creates[2].w == 256 && g_creates[2].h == 256);
    CHECK(CMirrors::reflBuffer[0]->height == 256);
    // Same height: no-op for refl; pBuffer exists: no creates.
    g_creates.clear();
    CMirrors::CreateBuffer();
    CHECK(g_creates.empty() && g_destroys.empty());
    // Resize to 512 destroys both old refl rasters.
    RwRaster* oldRefl0 = CMirrors::reflBuffer[0];
    RwRaster* oldRefl1 = CMirrors::reflBuffer[1];
    stub_mobileSettings[7].value = 3;
    CMirrors::CreateBuffer();
    CHECK(g_destroys.size() == 2 && g_destroys[0] == oldRefl0);
    CHECK(g_destroys[1] == oldRefl1);
    CHECK(CMirrors::reflBuffer[0]->height == 512);
    // Setting below 2 destroys and nulls both.
    stub_mobileSettings[7].value = 1;
    CMirrors::CreateBuffer();
    CHECK(CMirrors::reflBuffer[0] == nullptr);
    CHECK(CMirrors::reflBuffer[1] == nullptr);
    // Setting 0 with refl[0] null leaves stale refl[1] alone.
    CMirrors::reflBuffer[1] = &g_zRaster;
    g_destroys.clear();
    stub_mobileSettings[7].value = 0;
    CMirrors::CreateBuffer();
    CHECK(g_destroys.empty() && CMirrors::reflBuffer[1] == &g_zRaster);
    // Low FX quality: small buffer.
    Reset();
    g_fxQuality = 0;
    CMirrors::CreateBuffer();
    CHECK(g_creates.size() == 2 && g_creates[0].w == 512);
    CHECK(g_creates[0].h == 256);
    // Large colour buffer fails: falls back to small.
    Reset();
    g_createFailCountdown = 0;
    CMirrors::CreateBuffer();
    CHECK(g_creates.size() == 3 && g_creates[1].w == 512);
    CHECK(CMirrors::pBuffer != nullptr);
    // Large Z buffer fails: colour destroyed, then small pair.
    Reset();
    g_createFailCountdown = 1;
    CMirrors::CreateBuffer();
    CHECK(g_creates.size() == 4 && g_destroys.size() == 1);
    CHECK(CMirrors::pBuffer->width == 512);

    // BeforeMainRender success + weapon list clear.
    Reset();
    CMirrors::TypeOfMirror = 1;
    CMirrors::pBuffer = &g_rasterPool[10];
    CMirrors::pZBuffer = &g_rasterPool[11];
    WeaponPedLink link1{}, link2{};
    stub_weaponPeds.first.next = &link1;
    stub_weaponPeds.last.prev = &link2;
    stub_weaponPeds.firstFree.next = &stub_weaponPeds.lastFree;
    stub_weaponPeds.lastFree.prev = &stub_weaponPeds.firstFree;
    link1.prev = &stub_weaponPeds.first;
    link1.next = &link2;
    link2.prev = &link1;
    link2.next = &stub_weaponPeds.last;
    CMirrors::BeforeMainRender();
    CHECK(g_setUpCalls == 1 && g_restoreCalls == 1);
    CHECK(g_clearColour[3] == 255 && g_clearMode == 3);
    CHECK(g_clearFrame == CMirrors::pBuffer);
    CHECK(g_beginFrame == CMirrors::pBuffer);
    CHECK(g_renderSceneArg && g_renderSceneRendering);
    CHECK(g_renderSceneFrame == CMirrors::pBuffer);
    CHECK(g_camera.frameBuffer == &g_frameRaster);
    CHECK(g_camera.zBuffer == &g_zRaster);
    CHECK(Near(g_camera.viewWindowY, -0.25f)); // not restored here
    CHECK(!CMirrors::bRenderingReflection);
    CHECK(stub_weaponPeds.first.next == &stub_weaponPeds.last);
    CHECK(stub_weaponPeds.firstFree.next == &link2);
    CHECK(link2.next == &link1);
    CHECK(g_log == "setup;clear;begin;defined;scene;weapon;end;restore;");
    // Type NONE: nothing.
    Reset();
    CMirrors::BeforeMainRender();
    CHECK(g_setUpCalls == 0 && g_renderSceneCalls == 0);
    // BeginUpdate failure: buffers stay swapped, no restore.
    Reset();
    CMirrors::TypeOfMirror = 2;
    CMirrors::pBuffer = &g_rasterPool[10];
    CMirrors::pZBuffer = &g_rasterPool[11];
    g_beginOk = false;
    CMirrors::BeforeMainRender();
    CHECK(g_camera.frameBuffer == CMirrors::pBuffer);
    CHECK(g_restoreCalls == 0 && g_renderSceneCalls == 0);
    CHECK(!CMirrors::bRenderingReflection);

    // RenderReflections: first reach at setting 3 fixes radius 60.
    Reset();
    stub_mobileSettings[7].value = 3;
    stub_currentColours[18] = 10;
    stub_currentColours[19] = 200;
    stub_currentColours[20] = 64;
    CMirrors::TypeOfMirror = 1;
    CMirrors::RenderReflections();
    CHECK(g_sphereMapRadii.size() == 2);
    CHECK(Near(g_sphereMapRadii[0], 60.0f));
    CHECK(Near(g_sphereMapRadii[1], 0.0f));
    CHECK(g_clearColour[0] == 64 && g_clearColour[1] == 200);
    CHECK(g_clearColour[2] == 64 && g_clearColour[3] == 255);
    CHECK(g_renderSceneType == 3 && !g_renderSceneArg);
    CHECK(Near(g_renderSceneFar, 60.0f));
    CHECK(Near(g_renderSceneFog, 45.0f));
    CHECK(g_renderSceneFrame == CMirrors::reflBuffer[0]);
    CHECK(g_emuCamPos[0] == 10 && g_emuCamPos[1] == 20);
    CHECK(g_emuCamPos[2] == 28); // bone z - 2
    CHECK(CMirrors::TypeOfMirror == 1); // restored
    CHECK(g_camera.frameBuffer == &g_frameRaster);
    CHECK(Near(g_camera.farPlane, 1000.0f));
    CHECK(Near(g_camera.fogPlane, 500.0f));
    CHECK(g_emuSphereEnable == 0);
    CHECK(g_log == "clear;begin;defined;construct;scene;birds;end;");
    // Setting 2 later: radius stays 60 (static quirk).
    Reset();
    stub_mobileSettings[7].value = 2;
    CMirrors::RenderReflections();
    CHECK(!g_sphereMapRadii.empty());
    CHECK(Near(g_sphereMapRadii[0], 60.0f));
    CHECK(CMirrors::reflBuffer[0]->height == 256);
    // Setting below 2 / no ped: nothing rendered.
    Reset();
    stub_mobileSettings[7].value = 1;
    CMirrors::RenderReflections();
    CHECK(g_renderSceneCalls == 0 && g_creates.empty());
    Reset();
    stub_mobileSettings[7].value = 3;
    g_hasPed = false;
    CMirrors::RenderReflections();
    CHECK(g_renderSceneCalls == 0);
    // Cutscene: camera position, no bone offset.
    Reset();
    stub_mobileSettings[7].value = 3;
    stub_cutsceneRunning = true;
    CMirrors::RenderReflections();
    CHECK(g_emuCamPos[0] == 1 && g_emuCamPos[2] == 3);
    // BeginUpdate failure: Type stays 3, buffers stay swapped.
    Reset();
    stub_mobileSettings[7].value = 3;
    CMirrors::TypeOfMirror = 1;
    g_beginOk = false;
    CMirrors::RenderReflections();
    CHECK(CMirrors::TypeOfMirror == 3);
    CHECK(g_camera.frameBuffer == CMirrors::reflBuffer[0]);
    CHECK(g_emuSphereEnable == 0);
    CHECK(Near(g_sphereMapRadii.back(), 0.0f));

    // RenderReflBuffer.
    Reset();
    stub_mobileSettings[7].value = 2;
    CMirrors::RenderReflBuffer(false);
    CHECK(g_quadCalls == 0); // no refl buffer yet
    CMirrors::reflBuffer[0] = &g_frameRaster;
    CMirrors::RenderReflBuffer(false);
    CHECK(g_quadCalls == 1);
    CHECK(Near(g_quad[0], 800 * 0.68f) && Near(g_quad[1], 600 * 0.02f));
    CHECK(Near(g_quad[2], 800 * 0.98f) && Near(g_quad[3], 600 * 0.32f));
    CHECK(Near(g_quad[4], 0.5f) && Near(g_quad[5], 2.0f));
    CHECK(Near(g_quad[6], 0.0f));
    CHECK(StateSeq({{11, 1},
                    {10, 2},
                    {9, 2},
                    {1, reinterpret_cast<intptr_t>(&g_frameRaster)},
                    {11, 6},
                    {10, 5}}));
    g_states.clear();
    CMirrors::RenderReflBuffer(true); // degenerate quad
    CHECK(Near(g_quad[0], g_quad[2]) && Near(g_quad[1], g_quad[3]));
    stub_mobileSettings[7].value = 1;
    g_quadCalls = 0;
    CMirrors::RenderReflBuffer(false);
    CHECK(g_quadCalls == 0);

    // RenderMirrorBuffer: plain fullscreen quad.
    Reset();
    CMirrors::TypeOfMirror = 1;
    CMirrors::MirrorFlags = 1;
    CMirrors::pBuffer = &g_frameRaster;
    CMirrors::RenderMirrorBuffer(false);
    CHECK(g_definedCalls == 1 && g_im2dCalls == 1);
    CHECK(g_im2dVerts[0].x == 0 && g_im2dVerts[0].y == 0);
    CHECK(g_im2dVerts[0].s == 1 && g_im2dVerts[0].t == 0);
    CHECK(g_im2dVerts[1].y == 600 && g_im2dVerts[1].t == 1);
    CHECK(g_im2dVerts[2].x == 800 && g_im2dVerts[2].s == 0);
    CHECK(g_im2dVerts[3].x == 800 && g_im2dVerts[3].y == 0);
    CHECK(g_im2dVerts[0].colour == 0xFFFFDCDCu);
    CHECK(Near(g_im2dVerts[0].z, 0.5f));
    CHECK(Near(g_im2dVerts[0].rhw, 2.0f));
    CHECK(g_im2dIndices[0] == 0 && g_im2dIndices[5] == 3);
    CHECK(g_im3dTransformCalls == 0); // camera far from extra quad
    CHECK(g_states.size() == 15); // 8 setup + 7 restore
    CHECK(g_states.back().first == 11 && g_states.back().second == 6);
    // Plain + arg true: early return, states left set.
    Reset();
    CMirrors::TypeOfMirror = 1;
    CMirrors::RenderMirrorBuffer(true);
    CHECK(g_im2dCalls == 0 && g_states.size() == 8);
    // Type NONE: nothing at all.
    Reset();
    CMirrors::RenderMirrorBuffer(false);
    CHECK(g_definedCalls == 0 && g_states.empty());

    // Screens quads.
    Reset();
    CMirrors::TypeOfMirror = 1;
    CMirrors::MirrorFlags = 2;
    CMirrors::RenderMirrorBuffer(true);
    CHECK(g_im3dTransformCalls == 2);
    CHECK(g_im3dRenderCalls == 2 && g_im3dEndCalls == 2);
    CHECK(TempBufferIndicesStored == 6);
    CHECK(TempBufferVerticesStored == 4);
    CHECK(g_im3dNumIndices == 6);
    CHECK(g_im3dIndices[0] == 0 && g_im3dIndices[5] == 3);
    // Last quad is Screens8Track[1]; normals untouched.
    CHECK(Near(g_im3dVerts[0].pos.x, Screens8Track[1].x1));
    CHECK(Near(g_im3dVerts[3].pos.z, Screens8Track[1].z4));
    CHECK(g_im3dVerts[0].colour == 0xFFFFFFFFu);
    CHECK(g_im3dVerts[0].u == 0 && g_im3dVerts[0].v == 0);
    CHECK(g_im3dVerts[1].u == 1 && g_im3dVerts[1].v == 0);
    CHECK(g_im3dVerts[2].u == 1 && g_im3dVerts[2].v == 1);
    CHECK(g_im3dVerts[3].u == 0 && g_im3dVerts[3].v == 1);
    CHECK(g_im3dVerts[0].normal.x == 9);
    // Screens + arg false: early return.
    Reset();
    CMirrors::TypeOfMirror = 1;
    CMirrors::MirrorFlags = 2;
    CMirrors::RenderMirrorBuffer(false);
    CHECK(g_im3dTransformCalls == 0 && g_states.size() == 8);
    // bFudgeNow forces the screens path even without flag bit 1.
    Reset();
    CMirrors::TypeOfMirror = 1;
    CMirrors::MirrorFlags = 0;
    bFudgeNow = true;
    CMirrors::RenderMirrorBuffer(true);
    CHECK(g_im3dTransformCalls == 2);
    // Transform failure: no render/end, counters still set.
    Reset();
    CMirrors::TypeOfMirror = 1;
    CMirrors::MirrorFlags = 2;
    g_transformOk = false;
    CMirrors::RenderMirrorBuffer(true);
    CHECK(g_im3dTransformCalls == 2 && g_im3dRenderCalls == 0);
    CHECK(TempBufferIndicesStored == 6);

    // Extra hardcoded quad near (216,-42,1003).
    Reset();
    CMirrors::TypeOfMirror = 1;
    CMirrors::MirrorFlags = 1;
    TheCamera.m_transform.m_translate = CVector(216, -42, 1003);
    CMirrors::RenderMirrorBuffer(false);
    CHECK(g_im2dCalls == 1 && g_im3dTransformCalls == 1);
    CHECK(g_im3dVerts[0].pos.x == 216 && g_im3dVerts[0].pos.y == -45);
    CHECK(g_im3dVerts[0].pos.z == 1000);
    CHECK(g_im3dVerts[1].pos.z == 1006);
    CHECK(g_im3dVerts[2].pos.y == -39 && g_im3dVerts[2].pos.z == 1006);
    CHECK(g_im3dVerts[3].pos.y == -39 && g_im3dVerts[3].pos.z == 1000);

    if (failures == 0)
        std::printf("test_mirrors: all checks passed\n");
    return failures ? 1 : 0;
}
