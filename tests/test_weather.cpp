// Host tests for CWeather (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs get weak stubs (strong definitions there win).

#include "../source/game/Renderer/Weather.h"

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
alignas(16) static char g_camera[0x1000];
alignas(16) static char g_cameraMat[0x50];
alignas(16) static char g_ped[0x600];
alignas(16) static char g_taskMgr[0x10];
alignas(16) static char g_task[0x10];
static void* g_taskVtable[8];
static int32 taskType(void*) { return 1; }
static bool g_camNoRain, g_playerNoRain, g_lookingFP, g_carRoof;
static bool g_hasVehicle = true;
static CVector g_playerCoors{0.0f, 0.0f, 0.0f};
static int g_audioEvents, g_lastAudioEvent, g_audioService;
static int g_shakeCalls, g_shakeDuration, g_shakeFreq;
static int g_particleCalls;
static void* g_lastParticleSystem;
static float g_lastVelX;
static int g_verticalCalls;
static bool g_verticalHit = true;
static int g_renderStates[64][2];
static int g_renderStateCount;
static int g_transformVerts, g_indexedCount, g_im3dEndCalls;
static bool g_transformResult = true;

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
__attribute__((weak)) bool stub_camNoRain()
    asm("_ZN10CCullZones9CamNoRainEv");
__attribute__((weak)) bool stub_camNoRain() { return g_camNoRain; }
__attribute__((weak)) bool stub_playerNoRain()
    asm("_ZN10CCullZones12PlayerNoRainEv");
__attribute__((weak)) bool stub_playerNoRain() {
    return g_playerNoRain;
}
__attribute__((weak)) float stub_distToLine(const CVector* start,
                                            const CVector* end,
                                            const CVector* point)
    asm("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
__attribute__((weak)) float stub_distToLine(const CVector* start,
                                            const CVector* end,
                                            const CVector* point) {
    const float dx = end->x - start->x, dy = end->y - start->y,
                dz = end->z - start->z;
    const float len2 = dx * dx + dy * dy + dz * dz;
    float t = len2 > 0.0f
                  ? ((point->x - start->x) * dx +
                     (point->y - start->y) * dy +
                     (point->z - start->z) * dz) /
                        len2
                  : 0.0f;
    t = std::fmin(std::fmax(t, 0.0f), 1.0f);
    const float px = start->x + dx * t - point->x;
    const float py = start->y + dy * t - point->y;
    const float pz = start->z + dz * t - point->z;
    return std::sqrt(px * px + py * py + pz * pz);
}
__attribute__((weak)) void* stub_getTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
__attribute__((weak)) void* stub_getTask(const void*) {
    return g_task;
}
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
__attribute__((weak)) void* stub_getPad(int32)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* stub_getPad(int32) {
    static char pad[0x10];
    return pad;
}
__attribute__((weak)) void stub_startShake(void*, int16 duration,
                                           uint8 freq, uint32)
    asm("_ZN4CPad10StartShakeEshj");
__attribute__((weak)) void stub_startShake(void*, int16 duration,
                                           uint8 freq, uint32) {
    g_shakeCalls++;
    g_shakeDuration = duration;
    g_shakeFreq = freq;
}
__attribute__((weak)) bool stub_vertical(const CVector&, float,
                                         void* colPoint, void**,
                                         bool, bool, bool, bool,
                                         bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool stub_vertical(const CVector&, float,
                                         void* colPoint, void**,
                                         bool, bool, bool, bool,
                                         bool, bool, void*) {
    g_verticalCalls++;
    fieldAt<float>(colPoint, 0x8) = 5.0f;
    return g_verticalHit;
}
// CRGBA / FxPrtMult_c ctors (no strong definition in the repo
// yet, so weak here to let a future strong one win).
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
__attribute__((weak)) void stub_mult(void* self, float, float,
                                     float, float, float, float,
                                     float)
    asm("_ZN11FxPrtMult_cC1Efffffff");
__attribute__((weak)) void stub_mult(void* self, float, float,
                                     float, float, float, float,
                                     float) {
    std::memset(self, 0, 0x1C);
}

// ---- strong stubs (unmapped / RenderWare / globals) -------------------
alignas(16) char stub_theCamera[0x1000] asm("TheCamera");
alignas(16) char stub_gfx[0x80] asm("g_fx");
int32 stub_indices asm("TempBufferIndicesStored");
int32 stub_vertices asm("TempBufferVerticesStored");
uint16 stub_indexList[4096] asm("TempBufferRenderIndexList");
struct StubVertex {
    float x, y, z;
    uint32 pad[3];
    uint32 colour;
    float u, v;
};
StubVertex stub_vertexBuffer[4096] asm("TempVertexBuffer");

uint32 stub_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
bool stub_codePause asm("_ZN6CTimer11m_CodePauseE");
uint8 stub_hours asm("_ZN6CClock18ms_nGameClockHoursE");
uint8 stub_minutes asm("_ZN6CClock20ms_nGameClockMinutesE");
uint8 stub_seconds asm("_ZN6CClock20ms_nGameClockSecondsE");
int32 stub_currArea asm("_ZN5CGame8currAreaE");
bool stub_cutscene asm("_ZN12CCutsceneMgr10ms_runningE");
bool stub_snapShot asm("_ZN10CSpecialFX15bSnapShotActiveE");
int32 stub_storedValue asm("_ZN10CTimeCycle20m_CurrentStoredValueE");
CVector stub_vectorToSun[16] asm("_ZN10CTimeCycle13m_VectorToSunE");
char stub_colours[0x100] asm("_ZN10CTimeCycle16m_CurrentColoursE");
int32 stub_fogReduction asm("_ZN10CTimeCycle14m_FogReductionE");
int32 stub_hazeStart
    asm("_ZN12CPostEffects26m_HeatHazeFXHourOfDayStartE");
int32 stub_hazeEnd
    asm("_ZN12CPostEffects24m_HeatHazeFXHourOfDayEndE");
float stub_hazeFade
    asm("_ZN12CPostEffects22m_fHeatHazeFXFadeSpeedE");
float stub_hazeInsideFade
    asm("_ZN12CPostEffects36m_fHeatHazeFXInsideBuildingFadeSpeedE");
uint8 stub_flagsCamera[4]
    asm("_ZN10CCullZones19CurrentFlags_CameraE");
alignas(16) char stub_settings[0x100]
    asm("_ZN14MobileSettings8settingsE");

void* stub_findPed(int32) asm("_Z13FindPlayerPedi");
void* stub_findPed(int32) { return g_ped; }
void* stub_findVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
void* stub_findVehicle(int32, bool) {
    return g_hasVehicle ? static_cast<void*>(g_ped) : nullptr;
}
CVector stub_findCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector stub_findCoors(int32) { return g_playerCoors; }
bool stub_carHasRoof(const void*) asm("_ZNK8CVehicle10CarHasRoofEv");
bool stub_carHasRoof(const void*) { return g_carRoof; }
bool stub_lookingFP(void*)
    asm("_ZN7CCamera24GetLookingLRBFirstPersonEv");
bool stub_lookingFP(void*) { return g_lookingFP; }
void stub_audioEvent(void*, int32 event)
    asm("_ZN21CAEWeatherAudioEntity13AddAudioEventEi");
void stub_audioEvent(void*, int32 event) {
    g_audioEvents++;
    g_lastAudioEvent = event;
}
void stub_audioService(void*)
    asm("_ZN21CAEWeatherAudioEntity7ServiceEv");
void stub_audioService(void*) { g_audioService++; }
struct RwV3d {
    float x, y, z;
};
void stub_addParticle(void* system, RwV3d*, RwV3d* vel, float,
                      void*, float, float, float, uint8)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_c"
        "fffh");
void stub_addParticle(void* system, RwV3d*, RwV3d* vel, float,
                      void*, float, float, float, uint8) {
    g_particleCalls++;
    g_lastParticleSystem = system;
    g_lastVelX = vel->x;
}
void stub_renderState(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_renderState(int32 state, void* value) {
    if (g_renderStateCount < 64) {
        g_renderStates[g_renderStateCount][0] = state;
        g_renderStates[g_renderStateCount][1] =
            static_cast<int>(reinterpret_cast<uintptr_t>(value));
        g_renderStateCount++;
    }
}
void* stub_transform(void*, uint32 verts, void*, uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_transform(void*, uint32 verts, void*, uint32) {
    g_transformVerts = static_cast<int>(verts);
    return g_transformResult ? static_cast<void*>(g_ped) : nullptr;
}
void stub_indexed(int32, uint16*, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void stub_indexed(int32, uint16*, int32 count) {
    g_indexedCount = count;
}
void stub_im3dEnd() asm("_Z9RwIm3DEndv");
void stub_im3dEnd() { g_im3dEndCalls++; }

// ---- fixture ----------------------------------------------------------
static void resetFixture() {
    std::memset(g_camera, 0, sizeof(g_camera));
    std::memset(g_cameraMat, 0, sizeof(g_cameraMat));
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memcpy(stub_theCamera, g_camera, sizeof(g_camera));
    fieldAt<void*>(stub_theCamera, 0x18) = g_cameraMat;
    setCamPos(0.0f, 0.0f, 10.0f);
    fieldAt<float>(g_cameraMat, 0x10) = 1.0f; // tunnel dir x
    fieldAt<void*>(g_ped, 0x538) = g_taskMgr;
    for (int i = 0; i < 8; i++)
        g_taskVtable[i] = reinterpret_cast<void*>(&taskType);
    fieldAt<void*>(g_task, 0) = g_taskVtable;
    g_camNoRain = g_playerNoRain = g_lookingFP = g_carRoof = false;
    g_hasVehicle = true;
    stub_frameCounter = 1;
    stub_timeMs = 0;
    stub_timeStep = 1.0f;
    stub_codePause = false;
    stub_hours = 12;
    stub_minutes = 30;
    stub_seconds = 0;
    stub_currArea = 0;
    stub_cutscene = false;
    stub_snapShot = true;
    stub_storedValue = 0;
    stub_vectorToSun[0] = {0.0f, 0.0f, 1.0f};
    std::memset(stub_colours, 0, sizeof(stub_colours));
    stub_fogReduction = 0;
    stub_hazeStart = 10;
    stub_hazeEnd = 18;
    stub_hazeFade = 0.1f;
    stub_hazeInsideFade = 0.2f;
    stub_flagsCamera[1] = 0;
    fieldAt<int32>(stub_settings, 0x10) = 1;
    fieldAt<void*>(stub_gfx, 0x38) = stub_gfx + 0x38;
    fieldAt<void*>(stub_gfx, 0x60) = stub_gfx + 0x60;
    CWeather::Init();
    CWeather::UnderWaterness = 0.0f;
    CWeather::Wind = 0.0f;
    CWeather::WindDir = {0.0f, 0.0f, 0.0f};
    CWeather::LightningBurst = false;
    CWeather::LightningFlash = false;
    CWeather::HeatHazeFXControl = 0.0f;
    std::srand(12345);
}

int main() {
    resetFixture();

    // Init / force / release.
    CWeather::ForceWeather(7);
    CHECK(CWeather::ForcedWeatherType == 7);
    CWeather::ForceWeatherNow(9);
    CHECK(CWeather::OldWeatherType == 9 &&
          CWeather::NewWeatherType == 9);
    CWeather::ReleaseWeather();
    CHECK(CWeather::ForcedWeatherType == -1);
    CWeather::AddHeatHaze();
    CWeather::AddStreamAfterRain();

    // Region boxes.
    const struct {
        float x, y;
        int16 region;
    } boxes[] = {{1500, 1000, 3}, {0, 1500, 4}, {-1500, 0, 2},
                 {1000, -1000, 1}, {0, 0, 0},     {1000, 910, 0}};
    for (const auto& b : boxes) {
        CVector p{b.x, b.y, 0.0f};
        CWeather::UpdateWeatherRegion(&p);
        CHECK(CWeather::WeatherRegion == b.region);
    }
    CWeather::WeatherRegion = 1;
    CHECK(CWeather::FindWeatherTypesList()[0] == 2); // LA
    CWeather::WeatherRegion = 99;
    CHECK(CWeather::FindWeatherTypesList()[0] == 13); // Default

    // Forecast checks count+1 entries from WeatherTypeInList.
    CWeather::WeatherRegion = 1;
    CWeather::WeatherTypeInList = 0;
    CHECK(CWeather::ForecastWeather(2, 0));
    CHECK(!CWeather::ForecastWeather(0, 0));
    CHECK(!CWeather::ForecastWeather(0, 1));
    CHECK(CWeather::ForecastWeather(0, 2));
    CHECK(!CWeather::ForecastWeather(2, -1));

    // SetWeatherToAppropriateTypeNow from player coors (LA).
    g_playerCoors = {1000.0f, -1000.0f, 0.0f};
    CWeather::ForceWeather(5);
    CWeather::SetWeatherToAppropriateTypeNow();
    CHECK(CWeather::WeatherRegion == 1);
    CHECK(CWeather::ForcedWeatherType == -1);
    CHECK(CWeather::OldWeatherType == 2 &&
          CWeather::NewWeatherType == 2);

    // Update blend at interp 0.5, old sunny -> new rainy.
    resetFixture();
    CWeather::OldWeatherType = 0;
    CWeather::NewWeatherType = 8;
    CWeather::InterpolationValue = 0.0f;
    stub_timeStep = 1000.0f; // rain reaches target
    stub_currArea = 1;       // heat-haze fade-out path
    const int serviceBefore = g_audioService;
    CWeather::Update();
    CHECK_F(CWeather::InterpolationValue, 0.5f);
    CHECK_F(CWeather::WetRoads, 0.5f);
    CHECK_F(CWeather::Rain, 0.35f); // 0.5 * 0.7 factor
    CHECK_F(CWeather::CloudCoverage, 0.5f);
    CHECK_F(CWeather::Foggyness, 0.0f);
    CHECK_F(CWeather::ExtraSunnyness, 0.5f);
    CHECK_F(CWeather::SunGlare, 0.5f);
    CHECK_F(CWeather::HeatHaze, 0.5f);
    CHECK_F(CWeather::Wind, 0.5f); // Windyness 0 -> 1
    CHECK_F(CWeather::Wavyness, 0.8f);
    CHECK_F(CWeather::HeadLightsSpectrum, 0.5f);
    CHECK_F(CWeather::TrafficLightsBrightness, 0.5f);
    CHECK(g_audioService == serviceBefore + 1);

    // Hour wrap advances the list (LA, camera low).
    resetFixture();
    setCamPos(1000.0f, -1000.0f, 10.0f);
    stub_minutes = 0;
    CWeather::InterpolationValue = 0.9f;
    CWeather::NewWeatherType = 5;
    CWeather::WeatherTypeInList = 0;
    CWeather::Update();
    CHECK(CWeather::WeatherRegion == 1);
    CHECK(CWeather::OldWeatherType == 5);
    CHECK(CWeather::WeatherTypeInList == 1);
    CHECK(CWeather::NewWeatherType == 2); // LA[1]

    // Forced type wins on wrap; high camera blocks list advance.
    resetFixture();
    stub_minutes = 0;
    CWeather::InterpolationValue = 0.9f;
    CWeather::ForceWeather(16);
    CWeather::Update();
    CHECK(CWeather::NewWeatherType == 16);
    resetFixture();
    setCamPos(1000.0f, -1000.0f, 1000.0f);
    stub_minutes = 0;
    CWeather::InterpolationValue = 0.9f;
    CWeather::NewWeatherType = 5;
    CWeather::Update();
    CHECK(CWeather::NewWeatherType == 5);

    // Lightning burst lifecycle + thunder sound/shake.
    resetFixture();
    CWeather::OldWeatherType = 8;
    CWeather::NewWeatherType = 8;
    CWeather::InterpolationValue = 0.0f;
    bool started = false;
    for (int i = 0; i < 10000 && !started; i++) {
        stub_frameCounter++;
        stub_timeMs += 16;
        CWeather::Update();
        started = CWeather::LightningBurst;
    }
    CHECK(started);
    CHECK(CWeather::LightningFlash);
    bool ended = false;
    for (int i = 0; i < 10000 && !ended; i++) {
        stub_frameCounter++;
        stub_timeMs += 16;
        CWeather::Update();
        ended = !CWeather::LightningBurst;
    }
    CHECK(ended);
    CHECK(CWeather::LightningDuration <= 20);
    if (CWeather::WhenToPlayLightningSound != 0) {
        stub_timeMs = CWeather::WhenToPlayLightningSound + 1;
        const int eventsBefore = g_audioEvents;
        CWeather::Update();
        CHECK(g_audioEvents == eventsBefore + 1);
        CHECK(g_lastAudioEvent == 141);
        CHECK(g_shakeCalls > 0);
        CHECK(CWeather::WhenToPlayLightningSound == 0);
    }

    // AddRain particles + stream-after-rain timer.
    resetFixture();
    CWeather::Rain = 1.0f;
    const int particlesBefore = g_particleCalls;
    CWeather::AddRain();
    CHECK(g_particleCalls > particlesBefore);
    CHECK(g_lastParticleSystem ==
          static_cast<void*>(stub_gfx + 0x60) ||
          g_lastParticleSystem ==
              static_cast<void*>(stub_gfx + 0x38));
    CHECK(CWeather::StreamAfterRainTimer == 800);
    CWeather::Rain = 0.0f;
    CWeather::AddRain();
    CHECK(CWeather::StreamAfterRainTimer == 799);
    CWeather::StreamAfterRainTimer = 0;
    CWeather::AddRain();
    CHECK(CWeather::StreamAfterRainTimer == 800);
    CWeather::AddRain(); // pPrevRain cleared: no decrement
    CHECK(CWeather::StreamAfterRainTimer == 800);

    // Sandstorm particle velocity scale.
    resetFixture();
    CWeather::WindDir = {1.0f, 0.0f, 0.0f};
    bool sand = false;
    for (int i = 0; i < 100 && !sand; i++) {
        const int before = g_particleCalls;
        CWeather::AddSandStormParticles();
        sand = g_particleCalls > before;
    }
    CHECK(sand);
    CHECK_F(g_lastVelX, 25.0f);

    // UpdateInTunnelness toward/away from tunnel ends.
    resetFixture();
    stub_flagsCamera[1] = 0x20;
    stub_timeStep = 10.0f; // step 0.1
    setCamPos(85.0f, -1020.0f, 0.0f);
    CWeather::InTunnelness = 1.0f;
    CWeather::UpdateInTunnelness();
    CHECK_F(CWeather::InTunnelness, 0.9f);
    stub_flagsCamera[1] = 0;
    CWeather::UpdateInTunnelness();
    CHECK_F(CWeather::InTunnelness, 0.8f);
    stub_flagsCamera[1] = 0x20;
    setCamPos(0.0f, 0.0f, 0.0f);
    CWeather::UpdateInTunnelness();
    CHECK_F(CWeather::InTunnelness, 0.9f);

    // RenderRainStreaks strength step + streak counts.
    resetFixture();
    CWeather::Rain = 1.0f;
    CWeather::CurrentRainParticleStrength = 109;
    fieldAt<int32>(stub_settings, 0x10) = 0; // step 2
    g_renderStateCount = 0;
    CWeather::RenderRainStreaks();
    CHECK(CWeather::CurrentRainParticleStrength == 110);
    CHECK(g_transformVerts == 128);
    CHECK(g_indexedCount == 128);
    CHECK(stub_indices == 0 && stub_vertices == 0);
    CHECK(g_renderStateCount == 14);
    CHECK(g_renderStates[0][0] == 8 && g_renderStates[0][1] == 0);
    fieldAt<int32>(stub_settings, 0x10) = 1;
    fieldAt<void*>(stub_gfx, 0x38) = stub_gfx + 0x38;
    fieldAt<void*>(stub_gfx, 0x60) = stub_gfx + 0x60; // step 1
    CWeather::RenderRainStreaks();
    CHECK(g_transformVerts == 256);
    CHECK(g_indexedCount == 256);
    stub_codePause = true;
    g_transformVerts = -1;
    CWeather::RenderRainStreaks();
    CHECK(g_transformVerts == -1);

    if (failures == 0)
        std::printf("test_weather: all checks passed\n");
    return failures ? 1 : 0;
}
