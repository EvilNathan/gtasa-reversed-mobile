// Host tests for CShadows (reversed, not device-verified).
// External symbols are stubbed here only; CVector::Normalise /
// NormaliseAndMag are already reversed in Core/Vector.cpp, so
// their stubs are weak.

#include "../source/game/Renderer/Shadows.h"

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

// ---- stub state -----------------------------------------------------
static int g_textureReads;
static int g_textureDestroys;
static int g_renderStates[64];
static int g_renderStateCount;
static int g_markerCalls;
static float g_markerSizes[3];
static unsigned char g_markerColour[3][4];
static int g_fireCalls;
static float g_distToLine = 100.0f;

struct FakeTexture {
    void* raster;
};
static FakeTexture g_textures[16];
static int g_textureIndex;

// ---- strong stubs ---------------------------------------------------
extern "C" {
char TheCamera[0x1000];
int TempBufferIndicesStored;
int TempBufferVerticesStored;
unsigned short TempBufferRenderIndexList[0x1000];
char TempVertexBuffer[0x24 * 0x800];
char gFireManager[64];
char g_realTimeShadowMan[64];
void* gpShadowCarTex;
void* gpShadowPedTex;
void* gpShadowHeliTex;
void* gpShadowBikeTex;
void* gpShadowBaronTex;
void* gpShadowExplosionTex;
void* gpShadowHeadLightsTex;
void* gpShadowHeadLightsTex2;
void* gpBloodPoolTex;
void* gpHandManTex;
void* gpCrackedGlassTex;
void* gpPostShadowTex;
}

#define STUB_VAR(type, name, mangled) type name asm(mangled)
STUB_VAR(bool, stub_ms_running, "_ZN12CCutsceneMgr10ms_runningE");
char stub_settings[0x100] asm("_ZN14MobileSettings8settingsE");
char stub_colours[0x100] asm("_ZN10CTimeCycle16m_CurrentColoursE");
STUB_VAR(int, stub_storedValue, "_ZN10CTimeCycle20m_CurrentStoredValueE");
CVector stub_sun[4] asm("_ZN10CTimeCycle13m_VectorToSunE");
float stub_sideX[4] asm("_ZN10CTimeCycle14m_fShadowSideXE");
float stub_sideY[4] asm("_ZN10CTimeCycle14m_fShadowSideYE");
STUB_VAR(unsigned char, stub_currArea, "_ZN5CGame8currAreaE");
STUB_VAR(unsigned, stub_timeMs, "_ZN6CTimer22m_snTimeInMillisecondsE");
STUB_VAR(unsigned, stub_frameCounter, "_ZN6CTimer14m_FrameCounterE");
STUB_VAR(float, stub_timeStep, "_ZN6CTimer12ms_fTimeStepE");
char stub_sectors[120 * 120 * 16] asm("_ZN6CWorld11ms_aSectorsE");
STUB_VAR(unsigned short, stub_scanCode,
         "_ZN6CWorld19ms_nCurrentScanCodeE");
void* stub_modelInfos[1024] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
STUB_VAR(float, stub_dnBalance,
         "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
STUB_VAR(float, stub_foggyness, "_ZN8CWeather9FoggynessE");
STUB_VAR(int, stub_numLights, "_ZN12CPointLights9NumLightsE");
char stub_aLights[0x38 * 32] asm("_ZN12CPointLights7aLightsE");
STUB_VAR(int, stub_indicesToBeStored,
         "_ZN12RenderBuffer17IndicesToBeStoredE");
STUB_VAR(int, stub_verticesToBeStored,
         "_ZN12RenderBuffer18VerticesToBeStoredE");

#define STUB_FN(ret, name, mangled, args)                                  \
    ret name args asm(mangled);                                            \
    ret name args
STUB_FN(void, stub_renderStuff, "_ZN12RenderBuffer19RenderStuffInBufferEv",
        ()) {}
STUB_FN(void, stub_pushTxd, "_ZN9CTxdStore14PushCurrentTxdEv", ()) {}
STUB_FN(void, stub_popTxd, "_ZN9CTxdStore13PopCurrentTxdEv", ()) {}
STUB_FN(int, stub_findTxd, "_ZN9CTxdStore11FindTxdSlotEPKc",
        (const char*)) {
    return 0;
}
STUB_FN(void, stub_setTxd, "_ZN9CTxdStore13SetCurrentTxdEiPKc",
        (int, const char*)) {}
STUB_FN(void*, stub_texRead, "_Z13RwTextureReadPKcS0_",
        (const char*, const char*)) {
    g_textureReads++;
    return &g_textures[g_textureIndex++ % 16];
}
STUB_FN(void, stub_texDestroy, "_Z16RwTextureDestroyP9RwTexture",
        (void*)) {
    g_textureDestroys++;
}
STUB_FN(void, stub_stateSet, "_Z16RwRenderStateSet13RwRenderStatePv",
        (int state, void*)) {
    if (g_renderStateCount < 64)
        g_renderStates[g_renderStateCount++] = state;
}
STUB_FN(void, stub_clearScan, "_ZN6CWorld14ClearScanCodesEv", ()) {}
STUB_FN(void*, stub_colModel, "_ZN7CEntity11GetColModelEv", (void*)) {
    return nullptr;
}
STUB_FN(void, stub_bone, "_ZN4CPed15GetBonePositionER5RwV3djb",
        (void*, CVector& out, unsigned, bool)) {
    out = CVector(0.0f, 0.0f, 0.0f);
}
STUB_FN(bool, stub_visible, "_ZN7CCamera15IsSphereVisibleERK7CVectorf",
        (void*, const CVector&, float)) {
    return true;
}
STUB_FN(void*, stub_playerPed, "_Z13FindPlayerPedi", (int)) {
    return nullptr;
}
STUB_FN(void*, stub_playerVeh, "_Z17FindPlayerVehicleib", (int, bool)) {
    return nullptr;
}
STUB_FN(CVector, stub_playerCoors, "_Z15FindPlayerCoorsi", (int)) {
    return CVector(0.0f, 0.0f, 0.0f);
}
STUB_FN(int, stub_appearance, "_ZNK8CVehicle20GetVehicleAppearanceEv",
        (const void*)) {
    return 0;
}
STUB_FN(void*, stub_rtTex, "_ZN15CRealTimeShadow18GetShadowRwTextureEv",
        (void*)) {
    return nullptr;
}
STUB_FN(void*, stub_rtLight, "_ZN15CRealTimeShadow18SetLightPropertiesEffb",
        (void* self, float, float, bool)) {
    return self;
}
STUB_FN(void*, stub_rtCam, "_ZN15CRealTimeShadow15GetShadowCameraEv",
        (void*)) {
    return nullptr;
}
STUB_FN(void, stub_doShadow,
        "_ZN22CRealTimeShadowManager17DoShadowThisFrameEP9CPhysical",
        (void*, void*)) {}
STUB_FN(CVector, stub_cross, "_Z12CrossProductRK7CVectorS1_",
        (const CVector& a, const CVector& b)) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
STUB_FN(void, stub_allocMatrix, "_ZN10CPlaceable14AllocateMatrixEv",
        (void*)) {}
STUB_FN(void, stub_updateMatrix,
        "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
        (const void*, void*)) {}
STUB_FN(void, stub_calcPlanes,
        "_ZN10CCollision23CalculateTrianglePlanesEP9CColModel", (void*)) {}
STUB_FN(float, stub_distLine, "_ZN10CCollision10DistToLineEPK7CVectorS2_S2_",
        (const CVector*, const CVector*, const CVector*)) {
    return g_distToLine;
}
STUB_FN(bool, stub_sphereTri,
        "_ZN10CCollision18TestSphereTriangleERK10CColSpherePK7CVector"
        "RK12CColTriangleRK17CColTrianglePlane",
        (const void*, const CVector*, const void*, const void*)) {
    return false;
}
STUB_FN(void, stub_triPoint, "_ZNK14CCollisionData16GetTrianglePointER7CVectori",
        (const void*, CVector& out, int)) {
    out = CVector(0.0f, 0.0f, 0.0f);
}
STUB_FN(void, stub_startFire, "_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah",
        (void*, CVector, float, unsigned char, void*, unsigned, signed char,
         unsigned char)) {
    g_fireCalls++;
}
STUB_FN(void, stub_marker, "_ZN10C3dMarkers14PlaceMarkerSetEytR7CVectorfhhhhtfs",
        (unsigned long long, unsigned short, CVector&, float size,
         unsigned char r, unsigned char g, unsigned char b,
         unsigned char a, unsigned short, float, short)) {
    if (g_markerCalls < 3) {
        g_markerSizes[g_markerCalls] = size;
        g_markerColour[g_markerCalls][0] = r;
        g_markerColour[g_markerCalls][1] = g;
        g_markerColour[g_markerCalls][2] = b;
        g_markerColour[g_markerCalls][3] = a;
    }
    g_markerCalls++;
}
STUB_FN(void, stub_copyRw, "_ZNK7CMatrix14CopyToRwMatrixEP11RwMatrixTag",
        (const void*, void*)) {}
STUB_FN(void, stub_rwInvert, "_Z14RwMatrixInvertP11RwMatrixTagPKS_",
        (void*, const void*)) {}
STUB_FN(void, stub_rwScale,
        "_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType",
        (void*, const CVector*, int)) {}
STUB_FN(void, stub_rwTranslate,
        "_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType",
        (void*, const CVector*, int)) {}
STUB_FN(void, stub_transform,
        "_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
        (CVector* out, const CVector* in, int n, const void*)) {
    for (int i = 0; i < n; i++)
        out[i] = in[i];
}
STUB_FN(void, stub_sphereSet, "_ZN10CColSphere3SetEfRK7CVectorhhh",
        (void*, float, const CVector&, unsigned char, unsigned char,
         unsigned char)) {}

// Weak: already reversed in Core/Vector.cpp.
__attribute__((weak)) void stub_normalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void stub_normalise(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.0f) {
        v.x /= len;
        v.y /= len;
        v.z /= len;
    } else {
        v.x = 1.0f;
    }
}
__attribute__((weak)) float stub_normaliseMag(void* self)
    asm("_ZN7CVector15NormaliseAndMagEv");
__attribute__((weak)) float stub_normaliseMag(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.0f) {
        v.x /= len;
        v.y /= len;
        v.z /= len;
    } else {
        v.x = 1.0f;
    }
    return len;
}

int main() {
    // Init: 12 textures, bunch chain, permanent types cleared.
    CShadows::aPermanentShadows[0].Type = 9;
    CShadows::Init();
    CHECK(g_textureReads == 12);
    CHECK(CShadows::pEmptyBunchList == &CShadows::aPolyBunches[0]);
    CHECK(CShadows::aPolyBunches[358].pNext ==
          &CShadows::aPolyBunches[359]);
    CHECK(CShadows::aPolyBunches[359].pNext == nullptr);
    CHECK(CShadows::aPermanentShadows[0].Type == 0);
    CShadows::Shutdown();
    CHECK(g_textureDestroys == 12);

    // AddPermanentShadow fills first free slot.
    stub_timeMs = 1000;
    CVector pos(1.0f, 2.0f, 3.0f);
    CShadows::AddPermanentShadow(4, nullptr, &pos, 1.0f, 0.0f, 0.0f,
                                 1.0f, 128, 10, 20, 30, 5.0f, 2000,
                                 2.0f);
    CHECK(CShadows::aPermanentShadows[0].Type == 4);
    CHECK(CShadows::aPermanentShadows[0].StartTime == 1000);
    CHECK(CShadows::aPermanentShadows[0].Duration == 2000);

    // RemoveOilInArea: strict bounds, types 4/8 only.
    CShadows::RemoveOilInArea(0.0f, 0.5f, 0.0f, 5.0f);
    CHECK(CShadows::aPermanentShadows[0].Type == 4); // x=1 outside
    CShadows::RemoveOilInArea(0.0f, 2.0f, 0.0f, 5.0f);
    CHECK(CShadows::aPermanentShadows[0].Type == 0);

    // GunShotSetsOilOnFire: nearest within 1.0 ignites.
    CShadows::aPermanentShadows[3].Type = 8;
    CShadows::aPermanentShadows[3].Coors = CVector(0.0f, 0.0f, 0.0f);
    g_distToLine = 0.5f;
    CVector from(0.0f, 0.0f, 0.0f), to(1.0f, 0.0f, 0.0f);
    CShadows::GunShotSetsOilOnFire(&from, &to);
    CHECK(CShadows::aPermanentShadows[3].Type == 5);
    CHECK(g_fireCalls == 1);
    CShadows::TidyUpShadows();
    CHECK(CShadows::aPermanentShadows[3].Type == 0);

    // StoreShadowToBeRendered type mapping (3 -> type 2).
    CShadows::ShadowsStoredToBeRendered = 0;
    CShadows::StoreShadowToBeRendered(3, &pos, 1.0f, 0.0f, 0.0f, 1.0f,
                                      100, 1, 2, 3);
    CHECK(CShadows::ShadowsStoredToBeRendered == 1);
    CHECK(CShadows::asShadowsStored[0].Type == 2);
    CHECK_F(CShadows::asShadowsStored[0].TextureScale, 15.0f);
    CShadows::StoreShadowToBeRendered(9, &pos, 1.0f, 0.0f, 0.0f, 1.0f,
                                      100, 1, 2, 3);
    CHECK(CShadows::ShadowsStoredToBeRendered == 1); // invalid type

    // CalcPedShadowValues.
    float fx, fy, sx, sy, x, y;
    CShadows::CalcPedShadowValues(CVector(3.0f, 4.0f, 0.0f), &fx, &fy,
                                  &sx, &sy, &x, &y);
    CHECK_F(fx, -3.0f * 1.2f * 0.5f);
    CHECK_F(fy, -4.0f * 1.2f * 0.5f);
    CHECK_F(sx, -4.0f / 5.0f * 0.5f);
    CHECK_F(sy, 3.0f / 5.0f * 0.5f);
    CHECK_F(x, -1.5f);
    CHECK_F(y, -2.0f);

    // AffectColourWithLighting: type 2 is unscaled.
    unsigned char r, g, b;
    stub_dnBalance = 0.0f;
    CShadows::AffectColourWithLighting(2, 0x00, 200, 100, 50, &r, &g,
                                       &b);
    CHECK(r == 200 && g == 100 && b == 50);
    CShadows::AffectColourWithLighting(1, 0x00, 200, 100, 50, &r, &g,
                                       &b);
    CHECK(r == 60); // factor 0.3

    // SetRenderModeForShadowType state pairs.
    g_renderStateCount = 0;
    CShadows::SetRenderModeForShadowType(1);
    CHECK(g_renderStateCount == 2);
    CShadows::SetRenderModeForShadowType(0);
    CHECK(g_renderStateCount == 2);
    CShadows::SetRenderModeForShadowType(9);
    CHECK(g_renderStateCount == 2);

    // StoreStaticShadow beyond draw distance returns true, no slot.
    CVector far(1000.0f, 0.0f, 0.0f);
    CHECK(CShadows::StoreStaticShadow(42, 1, nullptr, &far, 1.0f, 0.0f,
                                      0.0f, 1.0f, 100, 0, 0, 0, 1.0f,
                                      1.0f, 40.0f, false, 0.0f));
    CHECK(CShadows::aStaticShadows[0].ID == 0);

    // RenderIndicatorShadow: three markers, sizes 0.8/0.9/1.0.
    g_markerCalls = 0;
    CShadows::RenderIndicatorShadow(7, 1, nullptr, &pos, 2.0f, 0.0f,
                                    0.0f, -1.0f, 100);
    CHECK(g_markerCalls == 3);
    CHECK_F(g_markerSizes[0], 1.6f);
    CHECK_F(g_markerSizes[2], 2.0f);
    // COLMISSIONMARKER awal TU asli (255,0,0,255).
    for (int i = 0; i < 3; ++i)
        CHECK(g_markerColour[i][0] == 255 &&
              g_markerColour[i][1] == 0 &&
              g_markerColour[i][2] == 0 &&
              g_markerColour[i][3] == 255);

    // Empty functions must not crash.
    CShadows::StoreShadowForTree(nullptr);
    CShadows::PrintDebugPoly(nullptr, nullptr, nullptr);
    CShadows::UpdateStaticShadows();
    CShadows::UpdatePermanentShadows();

    if (failures == 0)
        std::printf("test_shadows: all checks passed\n");
    return failures ? 1 : 0;
}
