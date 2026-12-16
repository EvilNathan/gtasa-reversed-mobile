// Host tests for CPointLights (reversed, not device-verified).
// Symbols already reversed in other TUs get weak stubs (strong
// definitions there win); not-yet-reversed RenderWare /
// RwStuff externals get strong stubs.

#undef NDEBUG
#include "../source/game/Renderer/PointLights.h"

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

// ---- stub state -------------------------------------------------------
static int g_renderStates[64][2];
static int g_renderStateCount;
static int g_initBufferCalls, g_flushCalls;
static int g_calcCalls;
static bool g_calcResult = true;
static int g_spriteCalls;
static float g_lastSprite[5];
static int g_lastSpriteColour[4];
static float g_lastSpriteRhw, g_lastSpriteAngle;
static int g_addExtraCalls, g_removeExtraCalls;
static float g_lastExtra[6];
static void* g_lastExtraWorld;
static int g_verticalCalls;
static bool g_verticalResult = true;
static float g_groundZ = 42.0f;
static float g_lastVerticalDistZ;
static bool g_lastVerticalFlags[6];

static RwTexture g_cloudTexture;
static char g_rasterSentinel;
static char g_worldSentinel;

// ---- weak stubs (reversed elsewhere) ----------------------------------
alignas(16) __attribute__((weak)) char stub_theCamera[0x1000]
    asm("TheCamera");
alignas(16) __attribute__((weak)) char stub_scene[0x20] asm("Scene");
__attribute__((weak)) RwTexture* stub_gpCloudTex[2] asm("gpCloudTex");
__attribute__((weak)) bool stub_cutsceneRunning
    asm("_ZN12CCutsceneMgr10ms_runningE");
__attribute__((weak)) uint32 stub_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) float stub_foggyness
    asm("_ZN8CWeather9FoggynessE");

__attribute__((weak)) void stub_initSpriteBuffer()
    asm("_ZN7CSprite16InitSpriteBufferEv");
__attribute__((weak)) void stub_initSpriteBuffer() {
    g_initBufferCalls++;
}
__attribute__((weak)) void stub_flushSpriteBuffer()
    asm("_ZN7CSprite17FlushSpriteBufferEv");
__attribute__((weak)) void stub_flushSpriteBuffer() { g_flushCalls++; }
__attribute__((weak)) bool stub_calcScreenCoors(const RwV3d&, RwV3d*,
                                                float*, float*, bool,
                                                bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
__attribute__((weak)) bool stub_calcScreenCoors(const RwV3d&,
                                                RwV3d* screen,
                                                float* w, float* h,
                                                bool, bool) {
    g_calcCalls++;
    *screen = RwV3d{100.0f, 200.0f, 10.0f};
    *w = 2.0f;
    *h = 3.0f;
    return g_calcResult;
}
__attribute__((weak)) void stub_renderBuffered(float, float, float,
                                               float, float, uint8,
                                               uint8, uint8, int16,
                                               float, float, uint8)
    asm("_ZN7CSprite40RenderBufferedOneXLUSprite_Rotate_AspectEfffffhhhsffh");
__attribute__((weak)) void stub_renderBuffered(
    float x, float y, float z, float sizeX, float sizeY, uint8 r,
    uint8 g, uint8 b, int16 intensity, float rhw, float angle,
    uint8 alpha) {
    g_spriteCalls++;
    g_lastSprite[0] = x;
    g_lastSprite[1] = y;
    g_lastSprite[2] = z;
    g_lastSprite[3] = sizeX;
    g_lastSprite[4] = sizeY;
    g_lastSpriteColour[0] = r;
    g_lastSpriteColour[1] = g;
    g_lastSpriteColour[2] = b;
    g_lastSpriteColour[3] = intensity;
    g_lastSpriteRhw = rhw;
    g_lastSpriteAngle = angle;
    CHECK(alpha == 0xFF);
}
__attribute__((weak)) bool stub_processVerticalLine(
    const CVector&, float, void*, CEntity*&, bool, bool, bool, bool,
    bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7"
        "CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool stub_processVerticalLine(
    const CVector&, float distZ, void* colPoint, CEntity*&, bool b0,
    bool b1, bool b2, bool b3, bool b4, bool b5, void*) {
    g_verticalCalls++;
    g_lastVerticalDistZ = distZ;
    g_lastVerticalFlags[0] = b0;
    g_lastVerticalFlags[1] = b1;
    g_lastVerticalFlags[2] = b2;
    g_lastVerticalFlags[3] = b3;
    g_lastVerticalFlags[4] = b4;
    g_lastVerticalFlags[5] = b5;
    fieldAt<float>(colPoint, 0x8) = g_groundZ;
    return g_verticalResult;
}

// ---- strong stubs (not reversed elsewhere) ----------------------------
void stub_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_renderStateSet(int32 state, void* value) {
    if (g_renderStateCount < 64) {
        g_renderStates[g_renderStateCount][0] = state;
        g_renderStates[g_renderStateCount][1] =
            static_cast<int>(reinterpret_cast<uintptr_t>(value));
        g_renderStateCount++;
    }
}
void stub_addExtra(void* world, float x, float y, float z, float r,
                   float g, float b)
    asm("_Z26AddAnExtraDirectionalLightP7RpWorldffffff");
void stub_addExtra(void* world, float x, float y, float z, float r,
                   float g, float b) {
    g_addExtraCalls++;
    g_lastExtraWorld = world;
    g_lastExtra[0] = x;
    g_lastExtra[1] = y;
    g_lastExtra[2] = z;
    g_lastExtra[3] = r;
    g_lastExtra[4] = g;
    g_lastExtra[5] = b;
}
void stub_removeExtra(void* world)
    asm("_Z28RemoveExtraDirectionalLightsP7RpWorld");
void stub_removeExtra(void* world) {
    g_removeExtraCalls++;
    g_lastExtraWorld = world;
}

// ---- helpers ------------------------------------------------------------
static void ResetAll() {
    std::memset(stub_theCamera, 0, sizeof(stub_theCamera));
    std::memset(stub_scene, 0, sizeof(stub_scene));
    fieldAt<void*>(stub_scene, 0) = &g_worldSentinel;
    g_cloudTexture.raster =
        reinterpret_cast<RwRaster*>(&g_rasterSentinel);
    stub_gpCloudTex[0] = &g_cloudTexture;
    stub_gpCloudTex[1] = nullptr;
    stub_cutsceneRunning = false;
    stub_timeMs = 0;
    stub_foggyness = 1.0f;
    CPointLights::NumLights = 0;
    std::memset(static_cast<void*>(CPointLights::aLights), 0,
                sizeof(CPointLights::aLights));
    CPointLights::Init();
    g_renderStateCount = 0;
    g_initBufferCalls = g_flushCalls = g_calcCalls = 0;
    g_spriteCalls = 0;
    g_addExtraCalls = g_removeExtraCalls = 0;
    g_verticalCalls = 0;
    g_verticalResult = true;
    g_calcResult = true;
    g_groundZ = 42.0f;
}

static void SetCamPos(float x, float y, float z) {
    fieldAt<CVector>(stub_theCamera, 0x08) = CVector(x, y, z);
    fieldAt<void*>(stub_theCamera, 0x18) = nullptr;
}

static CRegisteredPointLight& AddRaw(uint8 type, CVector pos,
                                     CVector dir, float range,
                                     float r, float g, float b) {
    CRegisteredPointLight& light =
        CPointLights::aLights[CPointLights::NumLights++];
    light.Coors = pos;
    light.Dir = dir;
    light.Range = range;
    light.Red = r;
    light.Green = g;
    light.Blue = b;
    light.pCastingEntity = nullptr;
    light.Type = type;
    light.FogEffect = 0;
    light.bCastsShadowFromPlayerCarAndPed = false;
    return light;
}

int main() {
    // Init clears cache only, NumLights untouched (quirk).
    ResetAll();
    CPointLights::NumLights = 7;
    CPointLights::aCachedMapReads[3] = CVector(1, 2, 3);
    CPointLights::aCachedMapReadResults[3] = 9.0f;
    CPointLights::NextCachedValue = 5;
    CPointLights::Init();
    CHECK(CPointLights::NumLights == 7);
    CHECK(CPointLights::NextCachedValue == 0);
    CHECK_F(CPointLights::aCachedMapReads[3].x, 0.0f);
    CHECK_F(CPointLights::aCachedMapReadResults[3], 0.0f);

    // AddLight: stored fields, unscaled colours near camera.
    ResetAll();
    SetCamPos(0, 0, 0);
    CEntity* fakeEntity = reinterpret_cast<CEntity*>(&g_worldSentinel);
    CPointLights::AddLight(1, CVector(3, 4, 0), CVector(0, 0, -1),
                           10.0f, 0.3f, 0.6f, 0.9f, 2, true,
                           fakeEntity);
    CHECK(CPointLights::NumLights == 1);
    {
        const CRegisteredPointLight& l = CPointLights::aLights[0];
        CHECK(l.Type == 1 && l.FogEffect == 2);
        CHECK(l.bCastsShadowFromPlayerCarAndPed);
        CHECK(l.pCastingEntity == fakeEntity);
        CHECK_F(l.Coors.x, 3.0f);
        CHECK_F(l.Dir.z, -1.0f);
        CHECK_F(l.Range, 10.0f);
        CHECK_F(l.Red, 0.3f);
        CHECK_F(l.Green, 0.6f);
        CHECK_F(l.Blue, 0.9f);
    }
    // AddLight: outer-quarter fade. rangePlus=25, dist=22.5,
    // factor = 1 + (0.9 - 0.75) * -4 = 0.4.
    CPointLights::AddLight(0, CVector(22.5f, 0, 0), CVector(0, 0, 0),
                           10.0f, 1.0f, 0.5f, 0.25f, 0, false,
                           nullptr);
    CHECK(CPointLights::NumLights == 2);
    CHECK_F(CPointLights::aLights[1].Red, 0.4f);
    CHECK_F(CPointLights::aLights[1].Green, 0.2f);
    CHECK_F(CPointLights::aLights[1].Blue, 0.1f);
    // Culls: x beyond rangePlus, then distance beyond.
    CPointLights::AddLight(0, CVector(25.0f, 0, 0), CVector(0, 0, 0),
                           10.0f, 1, 1, 1, 0, false, nullptr);
    CPointLights::AddLight(0, CVector(20, 20, 0), CVector(0, 0, 0),
                           10.0f, 1, 1, 1, 0, false, nullptr);
    CHECK(CPointLights::NumLights == 2);
    // Cap at 32.
    CPointLights::NumLights = 32;
    CPointLights::AddLight(0, CVector(0, 0, 0), CVector(0, 0, 0),
                           10.0f, 1, 1, 1, 0, false, nullptr);
    CHECK(CPointLights::NumLights == 32);
    // Camera matrix position wins over simple transform.
    ResetAll();
    SetCamPos(1000, 0, 0);
    alignas(16) static char matrix[0x50];
    std::memset(matrix, 0, sizeof(matrix));
    fieldAt<CVector>(matrix, 0x30) = CVector(0, 0, 0);
    fieldAt<void*>(stub_theCamera, 0x18) = matrix;
    CPointLights::AddLight(0, CVector(1, 0, 0), CVector(0, 0, 0),
                           10.0f, 1, 1, 1, 0, false, nullptr);
    CHECK(CPointLights::NumLights == 1);

    // Generate: point light at dist 5 of range 10.
    ResetAll();
    AddRaw(0, CVector(5, 0, 0), CVector(0, 0, 0), 10.0f, 0.3f,
           0.6f, 0.9f);
    {
        CVector pos(0, 0, 0);
        float brightness = 0.0f;
        float mult = CPointLights::GenerateLightsAffectingObject(
            &pos, &brightness, nullptr);
        CHECK_F(mult, 1.0f);
        // falloff 0.5 * (0.3+0.6+0.9)/3 = 0.3
        CHECK_F(brightness, 0.3f);
        CHECK(g_addExtraCalls == 1);
        CHECK(g_lastExtraWorld == &g_worldSentinel);
        CHECK_F(g_lastExtra[0], 1.0f); // dir +x
        CHECK_F(g_lastExtra[3], 0.25f * 0.3f); // falloff^2 * red
        CHECK_F(CPointLights::GetLightMultiplier(&pos), 1.3f);
    }
    // Antilight multiplies, only-fog types skipped, smog not.
    ResetAll();
    AddRaw(2, CVector(5, 0, 0), CVector(0, 0, 0), 10.0f, 1, 1, 1);
    AddRaw(3, CVector(0, 0, 0), CVector(0, 0, 0), 10.0f, 1, 1, 1);
    AddRaw(4, CVector(0, 0, 0), CVector(0, 0, 0), 10.0f, 1, 1, 1);
    {
        CVector pos(0, 0, 0);
        float brightness = 0.0f;
        CHECK_F(CPointLights::GenerateLightsAffectingObject(
                    &pos, &brightness, nullptr),
                0.5f);
        CHECK_F(brightness, 0.0f);
        CHECK(g_addExtraCalls == 0);
        CHECK_F(CPointLights::GetLightMultiplier(&pos), 0.5f);
    }
    // Directional factor max(-1 - 2*dot, 0): Dir -x, dirNorm +x
    // gives dot -1, factor 1; Dir +x gives factor 0 (no call),
    // but brightness still accumulates.
    ResetAll();
    AddRaw(1, CVector(5, 0, 0), CVector(-1, 0, 0), 10.0f, 1, 0, 0);
    {
        CVector pos(0, 0, 0);
        float brightness = 0.0f;
        // entity != pCastingEntity (nullptr) so factor applies.
        CPointLights::GenerateLightsAffectingObject(&pos, &brightness,
                                                    fakeEntity);
        CHECK(g_addExtraCalls == 1);
        CHECK_F(g_lastExtra[3], 0.25f);
    }
    ResetAll();
    AddRaw(1, CVector(5, 0, 0), CVector(1, 0, 0), 10.0f, 1, 0, 0);
    {
        CVector pos(0, 0, 0);
        float brightness = 0.0f;
        CPointLights::GenerateLightsAffectingObject(&pos, &brightness,
                                                    fakeEntity);
        CHECK(g_addExtraCalls == 0);
        CHECK_F(brightness, 0.5f / 3.0f);
    }
    // Same casting entity skips the directional factor.
    ResetAll();
    AddRaw(1, CVector(5, 0, 0), CVector(1, 0, 0), 10.0f, 1, 0, 0)
        .pCastingEntity = fakeEntity;
    {
        CVector pos(0, 0, 0);
        CPointLights::GenerateLightsAffectingObject(&pos, nullptr,
                                                    fakeEntity);
        CHECK(g_addExtraCalls == 1);
    }
    // dist == 0: brightness added, no extra light, no div by 0.
    ResetAll();
    AddRaw(0, CVector(0, 0, 0), CVector(0, 0, 0), 10.0f, 0.3f, 0,
           0);
    {
        CVector pos(0, 0, 0);
        float brightness = 0.0f;
        CPointLights::GenerateLightsAffectingObject(&pos, &brightness,
                                                    nullptr);
        CHECK_F(brightness, 0.1f);
        CHECK(g_addExtraCalls == 0);
    }
    // No lights.
    ResetAll();
    {
        CVector pos(0, 0, 0);
        CHECK_F(CPointLights::GenerateLightsAffectingObject(
                    &pos, nullptr, nullptr),
                1.0f);
        CHECK_F(CPointLights::GetLightMultiplier(&pos), 1.0f);
    }
    CPointLights::RemoveLightsAffectingObject();
    CHECK(g_removeExtraCalls == 1);
    CHECK(g_lastExtraWorld == &g_worldSentinel);

    // ProcessVerticalLineUsingCache: miss, hit, wrap, failure.
    ResetAll();
    {
        float result = -1.0f;
        CHECK(CPointLights::ProcessVerticalLineUsingCache(
            CVector(1, 2, 30), &result));
        CHECK_F(result, 42.0f);
        CHECK(g_verticalCalls == 1);
        CHECK_F(g_lastVerticalDistZ, 10.0f);
        CHECK(g_lastVerticalFlags[0] && !g_lastVerticalFlags[1] &&
              !g_lastVerticalFlags[2] && !g_lastVerticalFlags[3] &&
              g_lastVerticalFlags[4] && !g_lastVerticalFlags[5]);
        CHECK(CPointLights::NextCachedValue == 1);
        result = -1.0f;
        CHECK(CPointLights::ProcessVerticalLineUsingCache(
            CVector(1, 2, 30), &result));
        CHECK_F(result, 42.0f);
        CHECK(g_verticalCalls == 1); // cache hit
        CPointLights::NextCachedValue = 31;
        g_groundZ = 7.0f;
        CHECK(CPointLights::ProcessVerticalLineUsingCache(
            CVector(9, 9, 9), &result));
        CHECK_F(result, 7.0f);
        CHECK(CPointLights::NextCachedValue == 0); // wraps
        g_verticalResult = false;
        result = -5.0f;
        CHECK(!CPointLights::ProcessVerticalLineUsingCache(
            CVector(100, 100, 100), &result));
        CHECK_F(result, -5.0f); // untouched on failure
    }

    // RenderFogEffect: cutscene early-out, nothing touched.
    ResetAll();
    stub_cutsceneRunning = true;
    CPointLights::RenderFogEffect();
    CHECK(g_renderStateCount == 0);
    CHECK(g_initBufferCalls == 0 && g_flushCalls == 0);
    // No lights: states + init + flush still happen.
    ResetAll();
    CPointLights::RenderFogEffect();
    CHECK(g_renderStateCount == 7);
    CHECK(g_renderStates[0][0] == 14 && g_renderStates[0][1] == 0);
    CHECK(g_renderStates[2][0] == 6 && g_renderStates[2][1] == 1);
    CHECK(g_renderStates[6][0] == 1);
    CHECK(g_renderStates[6][1] ==
          static_cast<int>(reinterpret_cast<uintptr_t>(
              &g_rasterSentinel)));
    CHECK(g_initBufferCalls == 1 && g_flushCalls == 1);
    CHECK(g_spriteCalls == 0);
    // Point fog (FOGEFF_ALWAYS, radius 3) near camera.
    ResetAll();
    SetCamPos(0, 0, 0);
    g_groundZ = 0.0f;
    AddRaw(0, CVector(0, 0, 0), CVector(0, 0, 0), 10.0f, 1, 1, 1)
        .FogEffect = 2;
    CPointLights::RenderFogEffect();
    CHECK(g_spriteCalls > 0);
    CHECK_F(g_lastSprite[0], 100.0f);
    CHECK_F(g_lastSpriteRhw, 0.1f);
    CHECK(g_flushCalls == 1);
    // Fog off / antilight render nothing.
    ResetAll();
    SetCamPos(0, 0, 0);
    AddRaw(0, CVector(0, 0, 0), CVector(0, 0, 0), 10.0f, 1, 1, 1);
    AddRaw(2, CVector(0, 0, 0), CVector(0, 0, 0), 10.0f, 1, 1, 1)
        .FogEffect = 2;
    CPointLights::RenderFogEffect();
    CHECK(g_spriteCalls == 0);
    // FOGEFF_ON with zero Foggyness renders nothing.
    ResetAll();
    SetCamPos(0, 0, 0);
    stub_foggyness = 0.0f;
    AddRaw(0, CVector(0, 0, 0), CVector(0, 0, 0), 10.0f, 1, 1, 1)
        .FogEffect = 1;
    CPointLights::RenderFogEffect();
    CHECK(g_spriteCalls == 0);
    // Directional fog shaft along +x.
    ResetAll();
    SetCamPos(0, 0, 0);
    g_groundZ = -1.3f; // spriteZ = 0, dz = 0
    AddRaw(1, CVector(0, 0, 0), CVector(1, 0, 0), 10.0f, 1, 1, 1)
        .FogEffect = 2;
    CPointLights::RenderFogEffect();
    CHECK(g_spriteCalls > 0);
    CHECK(g_verticalCalls > 0);
    // CalcScreenCoors failure suppresses sprites.
    ResetAll();
    SetCamPos(0, 0, 0);
    g_groundZ = 0.0f;
    g_calcResult = false;
    AddRaw(0, CVector(0, 0, 0), CVector(0, 0, 0), 10.0f, 1, 1, 1)
        .FogEffect = 2;
    CPointLights::RenderFogEffect();
    CHECK(g_spriteCalls == 0);
    CHECK(g_calcCalls > 0);

    if (failures == 0)
        std::printf("test_point_lights: all checks passed\n");
    return failures ? 1 : 0;
}
