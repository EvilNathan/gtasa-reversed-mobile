// Host tests for CClouds (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs get weak stubs (strong definitions there win).

#include "../source/game/Renderer/Clouds.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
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
struct RwV3d {
    float x, y, z;
};
static bool g_calcResult = true;
static int g_calcCalls, g_initSpriteCalls, g_flushCalls;
static int g_spriteCalls, g_bufferedCalls, g_rotateCalls;
static uint8 g_lastAlpha;
static int16 g_lastIntensity;
static int g_storeCalls, g_setCalls, g_restoreCalls;

alignas(16) static char g_camera[0x1000];
alignas(16) static char g_cameraMat[0x50];
alignas(16) static char g_rwCamera[0xC0];
alignas(16) static char g_player[0x900];
alignas(16) static char g_vehicle[0x800];
alignas(16) static char g_vehicleMat[0x50];
static int g_intelligence;
static CVector g_playerCoors{10.0f, 20.0f, 30.0f};
static bool g_canSee = true;
static bool g_camNoRain, g_playerNoRain;
static int g_fxQuality = 2;
static void* g_swimTask;
static void* g_jetPackTask;
static int g_findVehicleCalls;
static bool g_hasVehicle;

static int g_renderStates[256][2];
static int g_renderStateCount;
static void* g_renderStatePtr[256];
static int g_transformCalls, g_transformVerts, g_transformFlags;
static bool g_transformResult = true;
static int g_renderPrimCalls, g_renderIndexedCalls, g_im3dEndCalls;
static int g_lastIndexedCount;
static int g_textureReads, g_textureDestroys;
static const char* g_lastTextureName;
static int g_txdPush, g_txdPop, g_txdSet;
static int g_renderOutCalls;

template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static void setCamPos(float x, float y, float z) {
    fieldAt<float>(g_cameraMat, 0x30) = x;
    fieldAt<float>(g_cameraMat, 0x34) = y;
    fieldAt<float>(g_cameraMat, 0x38) = z;
}

// ---- weak stubs (already reversed elsewhere) --------------------------
// CSprite (Renderer/Sprite.cpp).
__attribute__((weak)) bool stub_calc(const RwV3d& pos, RwV3d* screen,
                                     float* w, float* h, bool, bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
__attribute__((weak)) bool stub_calc(const RwV3d& pos, RwV3d* screen,
                                     float* w, float* h, bool, bool) {
    g_calcCalls++;
    *screen = pos;
    *w = 10.0f;
    *h = 20.0f;
    return g_calcResult;
}
__attribute__((weak)) void stub_initSprite()
    asm("_ZN7CSprite16InitSpriteBufferEv");
__attribute__((weak)) void stub_initSprite() { g_initSpriteCalls++; }
__attribute__((weak)) void stub_flushSprite()
    asm("_ZN7CSprite17FlushSpriteBufferEv");
__attribute__((weak)) void stub_flushSprite() { g_flushCalls++; }
__attribute__((weak)) void stub_sprite(float, float, float, float,
                                       float, uint8, uint8, uint8,
                                       int16 intensity, float,
                                       uint8 alpha, uint8, uint8, float,
                                       float)
    asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
__attribute__((weak)) void stub_sprite(float, float, float, float,
                                       float, uint8, uint8, uint8,
                                       int16 intensity, float,
                                       uint8 alpha, uint8, uint8, float,
                                       float) {
    g_spriteCalls++;
    g_lastIntensity = intensity;
    g_lastAlpha = alpha;
}
__attribute__((weak)) void stub_buffered(float, float, float, float,
                                         float, uint8, uint8, uint8,
                                         int16 intensity, float,
                                         uint8 alpha)
    asm("_ZN7CSprite26RenderBufferedOneXLUSpriteEfffffhhhsfh");
__attribute__((weak)) void stub_buffered(float, float, float, float,
                                         float, uint8, uint8, uint8,
                                         int16 intensity, float,
                                         uint8 alpha) {
    g_bufferedCalls++;
    g_lastIntensity = intensity;
    g_lastAlpha = alpha;
}
__attribute__((weak)) void stub_rotate(float, float, float, float,
                                       float, uint8, uint8, uint8,
                                       int16, float, float, uint8)
    asm("_ZN7CSprite43RenderBufferedOneXLUSprite_Rotate_DimensionE"
        "fffffhhhsffh");
__attribute__((weak)) void stub_rotate(float, float, float, float,
                                       float, uint8, uint8, uint8,
                                       int16, float, float, uint8) {
    g_rotateCalls++;
}
// CPostEffects (Renderer/PostEffects.cpp).
__attribute__((weak)) void stub_store()
    asm("_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv");
__attribute__((weak)) void stub_store() { g_storeCalls++; }
__attribute__((weak)) void stub_set()
    asm("_ZN12CPostEffects28ImmediateModeRenderStatesSetEv");
__attribute__((weak)) void stub_set() { g_setCalls++; }
__attribute__((weak)) void stub_restore()
    asm("_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv");
__attribute__((weak)) void stub_restore() { g_restoreCalls++; }
// CVector::Normalise (Core/Vector.cpp), incl. the zero quirk.
__attribute__((weak)) void stub_normalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void stub_normalise(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float mag2 = v.x * v.x + v.y * v.y + v.z * v.z;
    if (mag2 <= 0.0f) {
        v.x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(mag2);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}
// CRGBA ctor (0x6C5998; no strong definition in the repo yet, so
// weak here to let a future strong one win).
__attribute__((weak)) void stub_rgba(void* self, uint8 r, uint8 g,
                                     uint8 b, uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");
__attribute__((weak)) void stub_rgba(void* self, uint8 r, uint8 g,
                                     uint8 b, uint8 a) {
    uint8* p = static_cast<uint8*>(self);
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
}

// ---- strong stubs (unmapped / RenderWare / globals) -------------------
RwTexture* stub_gpCloudTex[2] asm("gpCloudTex");
RwTexture* stub_gpMoonMask asm("gpMoonMask");
RwTexture* stub_gpCorona[4] asm("gpCoronaTexture");
alignas(16) char stub_theCamera[0x1000] asm("TheCamera");
alignas(16) char stub_scene[0x20] asm("Scene");
alignas(16) char stub_gfx[0x10] asm("g_fx");
float stub_wind asm("_ZN8CWeather4WindE");
float stub_windDir[2] asm("_ZN8CWeather7WindDirE");
float stub_foggyness asm("_ZN8CWeather9FoggynessE");
float stub_foggynessSF asm("_ZN8CWeather12Foggyness_SFE");
float stub_cloudCoverage asm("_ZN8CWeather13CloudCoverageE");
float stub_extraSunnyness asm("_ZN8CWeather14ExtraSunnynessE");
float stub_rainbow asm("_ZN8CWeather7RainbowE");
float stub_underWaterness asm("_ZN8CWeather14UnderWaternessE");
uint16 stub_oldWeather asm("_ZN8CWeather14OldWeatherTypeE");
uint16 stub_newWeather asm("_ZN8CWeather14NewWeatherTypeE");
alignas(16) char stub_colours[0x100]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
uint8 stub_grey[3] asm("_ZN10CTimeCycle18m_BelowHorizonGreyE");
uint8 stub_days asm("_ZN6CClock17ms_nGameClockDaysE");
uint8 stub_hours asm("_ZN6CClock18ms_nGameClockHoursE");
uint8 stub_minutes asm("_ZN6CClock20ms_nGameClockMinutesE");
uint16 stub_seconds asm("_ZN6CClock20ms_nGameClockSecondsE");
float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
int32 stub_currArea asm("_ZN5CGame8currAreaE");
uint8 stub_moonSize asm("_ZN8CCoronas8MoonSizeE");
uint8 stub_sunBlocked asm("_ZN8CCoronas18SunBlockedByCloudsE");
float stub_farClip asm("_ZN5CDraw12ms_fFarClipZE");
float stub_waterFX asm("_ZN12CPostEffects29m_fWaterFXStartUnderWaternessE");
alignas(16) char stub_settings[0x100]
    asm("_ZN14MobileSettings8settingsE");
int32 stub_indicesStored asm("TempBufferIndicesStored");
int32 stub_verticesStored asm("TempBufferVerticesStored");
uint16 stub_indexList[8192] asm("TempBufferRenderIndexList");
struct StubVertex {
    float x, y, z;
    uint32 pad[3];
    uint32 colour;
    float u, v;
};
StubVertex stub_vertexBuffer[4096] asm("TempVertexBuffer");

void stub_pushTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void stub_pushTxd() { g_txdPush++; }
void stub_popTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
void stub_popTxd() { g_txdPop++; }
int32 stub_findTxd(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 stub_findTxd(const char*) { return 7; }
void stub_setTxd(int32 slot, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
void stub_setTxd(int32 slot, const char*) { g_txdSet = slot; }
static int g_fakeTextures[16];
RwTexture* stub_textureRead(const char* name, const char*)
    asm("_Z13RwTextureReadPKcS0_");
RwTexture* stub_textureRead(const char* name, const char*) {
    g_lastTextureName = name;
    return reinterpret_cast<RwTexture*>(
        &g_fakeTextures[g_textureReads++]);
}
void stub_textureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void stub_textureDestroy(RwTexture*) { g_textureDestroys++; }
void stub_renderState(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_renderState(int32 state, void* value) {
    if (g_renderStateCount < 256) {
        g_renderStates[g_renderStateCount][0] = state;
        g_renderStates[g_renderStateCount][1] =
            static_cast<int>(reinterpret_cast<uintptr_t>(value));
        g_renderStatePtr[g_renderStateCount] = value;
    }
    g_renderStateCount++;
}
void* stub_transform(void*, uint32 count, void*, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_transform(void*, uint32 count, void*, uint32 flags) {
    g_transformCalls++;
    g_transformVerts = static_cast<int>(count);
    g_transformFlags = static_cast<int>(flags);
    return g_transformResult ? reinterpret_cast<void*>(1) : nullptr;
}
void stub_renderIndexed(int32, uint16*, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void stub_renderIndexed(int32, uint16*, int32 count) {
    g_renderIndexedCalls++;
    g_lastIndexedCount = count;
}
void stub_renderPrim(int32) asm("_Z21RwIm3DRenderPrimitive15RwPrimitiveType");
void stub_renderPrim(int32) { g_renderPrimCalls++; }
void stub_im3dEnd() asm("_Z9RwIm3DEndv");
void stub_im3dEnd() { g_im3dEndCalls++; }
bool stub_canSee() asm("_ZN5CGame25CanSeeOutSideFromCurrAreaEv");
bool stub_canSee() { return g_canSee; }
void* stub_findPed(int32) asm("_Z13FindPlayerPedi");
void* stub_findPed(int32) { return g_player; }
void* stub_findVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
void* stub_findVehicle(int32, bool) {
    g_findVehicleCalls++;
    return g_hasVehicle ? g_vehicle : nullptr;
}
CVector stub_findCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector stub_findCoors(int32) { return g_playerCoors; }
void stub_renderOut() asm("_ZN13CBrightLights23RenderOutGeometryBufferEv");
void stub_renderOut() { g_renderOutCalls++; }
void* stub_swim(const void*) asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* stub_swim(const void*) { return g_swimTask; }
void* stub_jetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* stub_jetPack(const void*) { return g_jetPackTask; }
int32 stub_fxQuality(void*) asm("_ZN4Fx_c12GetFxQualityEv");
int32 stub_fxQuality(void*) { return g_fxQuality; }
bool stub_camNoRainFn() asm("_ZN10CCullZones9CamNoRainEv");
bool stub_camNoRainFn() { return g_camNoRain; }
bool stub_playerNoRainFn() asm("_ZN10CCullZones12PlayerNoRainEv");
bool stub_playerNoRainFn() { return g_playerNoRain; }

// TheCamera/Scene stubs alias the test buffers.
static void resetWorld() {
    std::memcpy(stub_theCamera, g_camera, sizeof(g_camera));
    fieldAt<void*>(stub_theCamera, 0x18) = g_cameraMat;
    fieldAt<void*>(stub_scene, 0x8) = g_rwCamera;
    fieldAt<float>(g_rwCamera, 0xAC) = 1000.0f;
    fieldAt<void*>(g_player, 0x538) = &g_intelligence;
    g_player[0x4B] = 0;
    g_player[0x8DC] = 0;
    fieldAt<int32>(g_player, 0x730) = 0;
    fieldAt<void*>(g_vehicle, 0x18) = g_vehicleMat;
    fieldAt<int32>(g_vehicle, 0x738) = 0;
    stub_currArea = 0;
    stub_foggyness = stub_foggynessSF = stub_cloudCoverage = 0.0f;
    stub_extraSunnyness = stub_rainbow = stub_underWaterness = 0.0f;
    stub_wind = 0.0f;
    stub_windDir[0] = stub_windDir[1] = 0.0f;
    stub_timeStep = 1.0f;
    stub_farClip = 800.0f;
    stub_waterFX = 0.5f;
    g_canSee = true;
    g_calcResult = true;
    g_hasVehicle = false;
    g_swimTask = g_jetPackTask = nullptr;
    g_fxQuality = 2;
    g_camNoRain = g_playerNoRain = false;
    g_renderStateCount = 0;
    g_spriteCalls = g_bufferedCalls = g_rotateCalls = 0;
    g_flushCalls = g_initSpriteCalls = g_calcCalls = 0;
    g_transformCalls = g_renderPrimCalls = g_renderIndexedCalls = 0;
    g_im3dEndCalls = 0;
    g_storeCalls = g_setCalls = g_restoreCalls = 0;
    for (int32 off = 0x24; off <= 0x66; off += 2)
        fieldAt<uint16>(stub_colours, off) = 100;
    fieldAt<float>(stub_colours, 0x98) = 90.0f;
    stub_grey[0] = stub_grey[1] = stub_grey[2] = 50;
    setCamPos(0.0f, 0.0f, 0.0f);
    // Camera matrix: right +x, forward +y, up +z.
    std::memset(g_cameraMat, 0, sizeof(g_cameraMat));
    fieldAt<float>(g_cameraMat, 0x00) = 1.0f;
    fieldAt<float>(g_cameraMat, 0x14) = 1.0f;
    fieldAt<float>(g_cameraMat, 0x28) = 1.0f;
    std::memcpy(stub_theCamera, g_camera, sizeof(g_camera));
    fieldAt<void*>(stub_theCamera, 0x18) = g_cameraMat;
    fieldAt<void*>(stub_theCamera, 0x930) = g_rwCamera;
    setCamPos(0.0f, 0.0f, 0.0f);
}

int main() {
    std::srand(12345);
    resetWorld();

    // Init / Shutdown.
    CClouds::ms_vc.bUsed[3] = true;
    CClouds::Init();
    CHECK(g_txdPush == 1 && g_txdPop == 1 && g_txdSet == 7);
    CHECK(g_textureReads == 4);
    CHECK(stub_gpCloudTex[0] && stub_gpCloudTex[1] && stub_gpMoonMask);
    CHECK(CClouds::ms_vc.pTexture[0]);
    CHECK(CClouds::CloudRotation == 0.0f);
    CHECK(!CClouds::ms_vc.bUsed[3]);
    CHECK_F(CClouds::ms_vc.quadNormal[0].y, 1.0f);
    CHECK_F(CClouds::ms_vc.quadNormal[1].z, 1.0f);
    CHECK_F(CClouds::ms_vc.quadNormal[2].x, 1.0f);
    CHECK_F(CClouds::ms_vc.modelX[0], 0.5f);
    CHECK_F(CClouds::ms_vc.modelX[12], 0.0f);
    CHECK_F(CClouds::ms_vc.modelV[17], 1.0f);
    CHECK(CClouds::ms_mf.quadVT[3] == 0 && CClouds::ms_mf.quadVT[5] == 3);
    CHECK_F(CClouds::ms_mf.windVector.x, 0.06f);
    CHECK_F(CClouds::ms_mf.windVector.z, 0.0f);
    g_textureDestroys = 0;
    CClouds::Shutdown();
    CHECK(g_textureDestroys == 3); // moon mask leaked (quirk)
    CHECK(!stub_gpCloudTex[0] && !stub_gpCloudTex[1]);
    CHECK(!CClouds::ms_vc.pTexture[0] && stub_gpMoonMask);

    // Update.
    resetWorld();
    fieldAt<float>(stub_theCamera, 0x154) = 0.85f;
    stub_wind = 2.0f;
    stub_timeStep = 1.0f;
    CClouds::CloudRotation = 1.0f;
    CClouds::IndividualRotation = 10;
    CClouds::Update();
    CHECK_F(CClouds::CloudRotation, 1.0f); // sin(0) term
    CHECK(CClouds::IndividualRotation == 10u + 78u); // (2*0.5+0.3)*60

    // SetUpOneSkyPoly.
    stub_verticesStored = 4;
    stub_indicesStored = 6;
    CClouds::SetUpOneSkyPoly({1, 2, 3}, {4, 5, 6}, {7, 8, 9},
                             {10, 11, 12}, 10, 20, 30, 40, 50, 60);
    CHECK(stub_verticesStored == 8 && stub_indicesStored == 12);
    CHECK(stub_indexList[6] == 4 && stub_indexList[7] == 6 &&
          stub_indexList[8] == 5 && stub_indexList[11] == 7);
    CHECK(stub_vertexBuffer[4].colour == 0xFF1E140Au);
    CHECK(stub_vertexBuffer[6].colour == 0xFF3C3228u);
    CHECK_F(stub_vertexBuffer[7].z, 12.0f);
    CHECK_F(stub_vertexBuffer[7].u, 0.0f);

    // Moving fog slots / create / delete clamp.
    CClouds::MovingFogInit();
    CHECK(CClouds::MovingFog_GetFirstFreeSlot() == 0);
    CVector fogPos{100.0f, 100.0f, 10.0f};
    CClouds::MovingFog_Create(&fogPos);
    CHECK(CClouds::ms_mf.bUsed[0]);
    CHECK(CClouds::ms_mf.pos[0].x >= 42.0f &&
          CClouds::ms_mf.pos[0].x <= 158.0f);
    CHECK_F(CClouds::ms_mf.fAlpha[0], 1.0f);
    CHECK(CClouds::ms_mf.fAlphaMax[0] >= 8.0f &&
          CClouds::ms_mf.fAlphaMax[0] <= 20.0f);
    CClouds::MovingFog_Delete(-5); // clamps to slot 0
    CHECK(!CClouds::ms_mf.bUsed[0]);
    CClouds::ms_mf.bUsed[49] = true;
    CClouds::MovingFog_Delete(999); // clamps to slot 49
    CHECK(!CClouds::ms_mf.bUsed[49]);
    stub_foggynessSF = 0.25f;
    CHECK_F(CClouds::MovingFog_GetFXIntensity(), 0.25f);
    CHECK_F(CClouds::MovingFog_GetWind().y, 0.06f);

    // MovingFog_Update: fills unused slots, fades far fog out.
    resetWorld();
    CClouds::MovingFogInit();
    stub_foggynessSF = 0.5f;
    fieldAt<int32>(stub_settings, 0x10) = 2; // count 50
    CClouds::MovingFog_Update();
    CHECK(CClouds::MovingFog_GetFirstFreeSlot() == -1);
    CClouds::ms_mf.pos[0] = {1000.0f, 0.0f, 0.0f};
    CClouds::ms_mf.fAlpha[0] = 0.5f;
    stub_timeStep = 1.0f;
    CClouds::MovingFog_Update();
    CHECK(!CClouds::ms_mf.bUsed[0]); // recreated next call, not now
    stub_foggynessSF = 0.0f;
    CClouds::MovingFog_Update();
    CHECK(!CClouds::ms_mf.bUsed[0]); // early-out

    // MovingFogRender renders and tail-updates.
    resetWorld();
    CClouds::MovingFogInit();
    stub_gpCloudTex[1] = reinterpret_cast<RwTexture*>(&g_fakeTextures[0]);
    stub_foggynessSF = 1.0f;
    fieldAt<int32>(stub_settings, 0x10) = 0; // update count 25
    CClouds::ms_mf.bUsed[0] = true;
    CClouds::ms_mf.pos[0] = {0.0f, 10.0f, 0.0f};
    CClouds::ms_mf.fSize[0] = 10.0f;
    CClouds::ms_mf.fAlpha[0] = 100.0f;
    CClouds::MovingFogRender();
    CHECK(g_storeCalls == 1 && g_restoreCalls == 1);
    CHECK(g_transformCalls == 1 && g_transformVerts == 6);
    CHECK(g_renderPrimCalls == 1 && g_im3dEndCalls == 1);
    CHECK(CClouds::ms_mf.bUsed[1]); // tail MovingFog_Update ran

    // Volumetric slots / create / delete.
    resetWorld();
    CClouds::VolumetricCloudsInit();
    CClouds::m_VolumetricCloudsUsedNum = 10;
    CHECK(CClouds::VolumetricClouds_GetFirstFreeSlot() == 0);
    CVector cloudPos{0.0f, 0.0f, 100.0f};
    CHECK(CClouds::VolumetricClouds_Create(&cloudPos) == -1);
    int32 used = 0;
    for (int32 i = 0; i < 180; i++)
        used += CClouds::ms_vc.bUsed[i] ? 1 : 0;
    CHECK(used == 5);
    CHECK(CClouds::ms_vc.alpha[0] >= 36 &&
          CClouds::ms_vc.alpha[0] <= 128);
    CClouds::VolumetricClouds_Delete(-1);
    CHECK(!CClouds::ms_vc.bUsed[0]);
    CClouds::m_VolumetricCloudsUsedNum = 0;
    CHECK(CClouds::VolumetricClouds_GetFirstFreeSlot() == -1);
    CClouds::m_fVolumetricCloudMaxDistance = 600.0f;
    CHECK(CClouds::VolumetricClouds_Create(nullptr) == -1);
    used = 0;
    for (int32 i = 0; i < 180; i++)
        used += CClouds::ms_vc.bUsed[i] ? 1 : 0;
    CHECK(used == 180);
    CHECK_F(CClouds::VolumetricCloudsGetMaxDistance(), 600.0f);
    fieldAt<float>(g_rwCamera, 0xAC) = 300.0f;
    CHECK_F(CClouds::VolumetricCloudsGetMaxDistance(), 300.0f);

    // VolumetricCloudsRender.
    resetWorld();
    CClouds::VolumetricCloudsInit();
    CClouds::ms_vc.pTexture[0] =
        reinterpret_cast<RwTexture*>(&g_fakeTextures[1]);
    CClouds::m_bVolumetricCloudHeightSwitch = false;
    g_fxQuality = 0;
    setCamPos(0.0f, 0.0f, 100.0f);
    CClouds::VolumetricCloudsRender();
    CHECK_F(CClouds::m_fVolumetricCloudDensity, 0.5f);
    CHECK(CClouds::m_VolumetricCloudsUsedNum == 90);
    CHECK_F(CClouds::m_fVolumetricCloudMaxDistance, 600.0f);
    CHECK(g_storeCalls == 1 && g_restoreCalls == 1);
    // Spawned 5 around the camera front on the move.
    used = 0;
    for (int32 i = 0; i < 180; i++)
        used += CClouds::ms_vc.bUsed[i] ? 1 : 0;
    CHECK(used == 5);
    CHECK(g_transformVerts == 90); // 5 clouds * 18 verts
    // Height switch: below 220 the fader climbs and returns at 255.
    CClouds::m_bVolumetricCloudHeightSwitch = true;
    stub_timeStep = 100.0f;
    g_storeCalls = 0;
    CClouds::VolumetricCloudsRender();
    CClouds::VolumetricCloudsRender();
    CHECK(g_storeCalls == 0); // second call hit the fader cap
    CClouds::m_bVolumetricCloudHeightSwitch = false;

    // Render: moon + stars + low clouds at midnight.
    resetWorld();
    stub_gpCloudTex[0] = reinterpret_cast<RwTexture*>(&g_fakeTextures[2]);
    stub_gpMoonMask = reinterpret_cast<RwTexture*>(&g_fakeTextures[3]);
    stub_gpCorona[0] = reinterpret_cast<RwTexture*>(&g_fakeTextures[4]);
    stub_gpCorona[2] = reinterpret_cast<RwTexture*>(&g_fakeTextures[5]);
    stub_hours = 0;
    stub_minutes = 30; // moon window |t-220| <= 219
    stub_seconds = 0;
    stub_days = 15;
    stub_moonSize = 3;
    stub_sunBlocked = 1;
    CClouds::Render();
    CHECK(stub_sunBlocked == 0);
    CHECK(g_spriteCalls == 4); // 3 moon + 1 extra star
    CHECK(g_bufferedCalls == 11);
    CHECK(g_rotateCalls == 12);
    CHECK(g_flushCalls == 2);
    g_canSee = false;
    g_spriteCalls = 0;
    CClouds::Render();
    CHECK(g_spriteCalls == 0);
    g_canSee = true;
    // Rainbow + shooting star window.
    resetWorld();
    stub_gpCloudTex[0] = reinterpret_cast<RwTexture*>(&g_fakeTextures[2]);
    stub_gpCorona[0] = reinterpret_cast<RwTexture*>(&g_fakeTextures[4]);
    stub_hours = 12; // no moon/stars
    stub_rainbow = 1.0f;
    stub_oldWeather = 0;
    stub_newWeather = 0;
    stub_timeMs = 0;
    CClouds::Render();
    CHECK(g_bufferedCalls == 6);
    CHECK(g_transformCalls == 0); // hour 12: no shooting star
    stub_hours = 2;
    stub_rainbow = 0.0f;
    CClouds::Render();
    CHECK(g_transformCalls == 1 && g_transformVerts == 2);
    CHECK(g_renderIndexedCalls == 1 && g_lastIndexedCount == 2);

    // RenderSkyPolys: 4 polys, +1 bottom with a jetpack.
    resetWorld();
    g_renderOutCalls = 0;
    CClouds::RenderSkyPolys();
    CHECK(stub_verticesStored == 16 && stub_indicesStored == 24);
    CHECK(g_renderOutCalls == 1);
    g_jetPackTask = &g_intelligence;
    CClouds::RenderSkyPolys();
    CHECK(stub_verticesStored == 20 && stub_indicesStored == 30);

    // RenderBottomFromHeight.
    resetWorld();
    stub_gpCloudTex[1] = reinterpret_cast<RwTexture*>(&g_fakeTextures[6]);
    setCamPos(0.0f, 0.0f, -100.0f);
    CClouds::RenderBottomFromHeight();
    CHECK(g_renderStateCount == 0); // below -90: nothing
    setCamPos(0.0f, 0.0f, 300.0f);
    CClouds::RenderBottomFromHeight();
    CHECK(g_renderStateCount > 0);
    CHECK(g_transformCalls >= 1);
    CHECK(g_bufferedCalls > 0); // fluffy sprites
    CHECK(stub_indicesStored == 0 && stub_verticesStored == 0);

    if (failures == 0)
        std::printf("test_clouds: all checks passed\n");
    return failures ? 1 : 0;
}
