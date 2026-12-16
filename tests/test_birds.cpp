// Host tests for CBirds (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs get weak stubs (strong definitions there win),
// plain data globals get strong inert storage.

#include "../source/game/Renderer/Birds.h"
#include "../source/game/Renderer/Mirrors.h" // Temp buffers, CMatrix

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#undef NDEBUG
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
static bool g_losClear = true;
static int g_losCalls;
static bool g_hasWater = false;
static float g_waterZ = 0.0f;
static bool g_calcResult = true;
static int g_calcCalls;
static bool g_lineSphereHit = false;
static int g_renderOutCalls;
static int g_renderStates[16][2];
static int g_renderStateCount;
static void* g_renderStatePtr[16];

alignas(16) char g_camera[0xDB0] asm("TheCamera");
alignas(16) static char g_cameraMat[0x50];
static void* g_cloudTexStorage[2];
static void* g_rasterSentinel;

template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static void setCamPos(float x, float y, float z) {
    fieldAt<void*>(g_camera, 0x18) = g_cameraMat; // m_pMat
    fieldAt<float>(g_cameraMat, 0x30) = x;
    fieldAt<float>(g_cameraMat, 0x34) = y;
    fieldAt<float>(g_cameraMat, 0x38) = z;
}
static void setCamUp(float xy, float yy) {
    fieldAt<float>(g_camera, 0x980) = xy; // m_cameraMatrix.xy
    fieldAt<float>(g_camera, 0x984) = yy; // m_cameraMatrix.yy
}

// ---- data globals (strong, inert) --------------------------------------

extern int32 stub_currArea asm("_ZN5CGame8currAreaE");
int32 stub_currArea;
extern uint8 stub_clockHours asm("_ZN6CClock18ms_nGameClockHoursE");
uint8 stub_clockHours;
extern int16 stub_weatherRegion asm("_ZN8CWeather13WeatherRegionE");
int16 stub_weatherRegion;
extern uint32 stub_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
uint32 stub_frameCounter;
extern float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
float stub_timeStep;
extern uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stub_timeMs;

RxObjSpace3DVertex TempVertexBuffer[256];
uint16 TempBufferRenderIndexList[512];
int32 TempBufferIndicesStored;
int32 TempBufferVerticesStored;
extern void* stub_gpCloudTex[2] asm("gpCloudTex");
void* stub_gpCloudTex[2];

// ---- weak function stubs (reversed elsewhere / future strong) ---------
__attribute__((weak)) void stub_normalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void stub_normalise(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float mag2 = v.x * v.x + v.y * v.y + v.z * v.z;
    if (mag2 <= 0.0f) {
        v.x = 1.0f; // original zero quirk
        return;
    }
    const float inv = 1.0f / std::sqrt(mag2);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}
__attribute__((weak)) bool stub_los(const CVector&, const CVector&,
                                    bool, bool, bool, bool, bool,
                                    bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool stub_los(const CVector&, const CVector&,
                                    bool, bool, bool, bool, bool,
                                    bool, bool) {
    g_losCalls++;
    return g_losClear;
}
__attribute__((weak)) bool stub_water(float, float, float, float* level,
                                      float*, float*)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
__attribute__((weak)) bool stub_water(float, float, float, float* level,
                                      float*, float*) {
    *level = g_waterZ;
    return g_hasWater;
}
__attribute__((weak)) void stub_matrixCtor(void* self)
    asm("_ZN7CMatrixC1Ev");
__attribute__((weak)) void stub_matrixCtor(void* self) {
    std::memset(self, 0, 0x50);
}
__attribute__((weak)) void stub_matrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void stub_matrixDtor(void*) {}
__attribute__((weak)) void stub_setTranslate(void* self, float x,
                                             float y, float z)
    asm("_ZN7CMatrix12SetTranslateEfff");
__attribute__((weak)) void stub_setTranslate(void* self, float x,
                                             float y, float z) {
    float* m = static_cast<float*>(self);
    std::memset(m, 0, 0x40);
    m[0] = m[5] = m[10] = 1.0f;
    m[12] = x;
    m[13] = y;
    m[14] = z;
}
__attribute__((weak)) CVector stub_matMul(const void* mat,
                                           const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector stub_matMul(const void* mat,
                                           const CVector& v) {
    const float* m = static_cast<const float*>(mat);
    return {m[12] + m[0] * v.x + m[4] * v.y + m[8] * v.z,
            m[13] + m[1] * v.x + m[5] * v.y + m[9] * v.z,
            m[14] + m[2] * v.x + m[6] * v.y + m[10] * v.z};
}
struct RwV3dStub {
    float x, y, z;
};
__attribute__((weak)) bool stub_calc(const RwV3dStub&, RwV3dStub*,
                                     float*, float*, bool, bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
__attribute__((weak)) bool stub_calc(const RwV3dStub&, RwV3dStub*,
                                     float*, float*, bool, bool) {
    g_calcCalls++;
    return g_calcResult;
}
__attribute__((weak)) void stub_colLineCtor(void* self,
                                            const CVector& start,
                                            const CVector& end)
    asm("_ZN8CColLineC1ERK7CVectorS2_");
__attribute__((weak)) void stub_colLineCtor(void* self,
                                            const CVector& start,
                                            const CVector& end) {
    CVector* p = static_cast<CVector*>(self);
    p[0] = start;
    *reinterpret_cast<CVector*>(static_cast<char*>(self) + 0x10) = end;
}
__attribute__((weak)) bool stub_lineSphere(const void*, const void*)
    asm("_ZN10CCollision14TestLineSphereERK8CColLineRK10CColSphere");
__attribute__((weak)) bool stub_lineSphere(const void*, const void*) {
    return g_lineSphereHit;
}
__attribute__((weak)) void stub_renderState(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
__attribute__((weak)) void stub_renderState(int32 state, void* value) {
    g_renderStates[g_renderStateCount][0] = state;
    g_renderStatePtr[g_renderStateCount] = value;
    g_renderStateCount++;
}
__attribute__((weak)) void stub_renderOut()
    asm("_ZN13CBrightLights23RenderOutGeometryBufferEv");
__attribute__((weak)) void stub_renderOut() { g_renderOutCalls++; }

// ---- tests -------------------------------------------------------------
static void resetBirds() {
    for (auto& bird : CBirds::aBirds)
        bird = CBird{};
    CBirds::Init();
    g_losClear = true;
    g_losCalls = 0;
    g_hasWater = false;
    g_calcResult = true;
    g_calcCalls = 0;
    g_lineSphereHit = false;
    g_renderOutCalls = 0;
    g_renderStateCount = 0;
    stub_currArea = 0;
    stub_clockHours = 12;
    stub_weatherRegion = 0;
    stub_frameCounter = 0;
    stub_timeStep = 1.0f;
    stub_timeMs = 1000;
    std::memset(g_camera, 0, sizeof(g_camera));
    std::memset(g_cameraMat, 0, sizeof(g_cameraMat));
    setCamPos(0.0f, 0.0f, 10.0f);
    setCamUp(0.0f, 1.0f);
    fieldAt<float>(g_camera, 0xE8) = 10.0f; // DistanceToWater
    g_rasterSentinel = reinterpret_cast<void*>(0x1234);
    g_cloudTexStorage[1] = &g_rasterSentinel;
    stub_gpCloudTex[1] = g_cloudTexStorage[1];
}

int main() {
    // Init / Shutdown (Shutdown keeps bHasBirdBeenShot).
    resetBirds();
    CBirds::aBirds[2].bActive = true;
    CBirds::NumberOfBirds = 3;
    CBirds::bHasBirdBeenShot = true;
    CBirds::Shutdown();
    CHECK(!CBirds::aBirds[2].bActive);
    CHECK(CBirds::NumberOfBirds == 0);
    CHECK(CBirds::bHasBirdBeenShot);
    CBirds::Init();
    CHECK(!CBirds::bHasBirdBeenShot);

    // CreateNumberOfBirds: seagull, deterministic rand replay.
    resetBirds();
    std::srand(42);
    const int32 expectRand31 = std::rand() % 31;
    const uint8 expectGrey =
        static_cast<uint8>((std::rand() & 0x3F) + 0x50);
    const uint8 expectWing =
        static_cast<uint8>((std::rand() & 0x3F) + 0xB4);
    const float expectScale =
        0.8f + std::rand() * 4.656612873077393e-10f * 0.4f;
    std::srand(42);
    CBirds::CreateNumberOfBirds({0, 0, 10}, {10, 0, 10}, 1,
                                CBirds::SEAGULL, true);
    CHECK(g_losCalls == 1);
    CHECK(CBirds::NumberOfBirds == 1);
    const CBird& b0 = CBirds::aBirds[0];
    CHECK(b0.bActive && b0.Activity == 1 && !b0.bCircle);
    CHECK_F(b0.Coors.x, 0.0f);
    CHECK_F(b0.Coors.z, 10.0f);
    CHECK_F(b0.Range, 45.0f);
    CHECK_F(b0.Orientation, 0.0f);
    CHECK(b0.FlapTime == static_cast<uint32>(1000 - expectRand31 * 12));
    CHECK(b0.R == expectGrey && b0.G == expectGrey &&
          b0.B == expectGrey);
    CHECK(b0.WingR == expectWing);
    CHECK_F(b0.Scale, expectScale);
    CHECK_F(b0.Speed.x, 4.0f + expectRand31 * 0.02f);
    CHECK_F(b0.DesiredSpeed.x, b0.Speed.x);

    // LOS rejection: Coors written, not activated/counted.
    resetBirds();
    g_losClear = false;
    CBirds::aBirds[0].Coors = {99, 99, 99};
    CBirds::CreateNumberOfBirds({1, 2, 3}, {4, 2, 3}, 1,
                                CBirds::PIGEON, true);
    CHECK(CBirds::NumberOfBirds == 0);
    CHECK(!CBirds::aBirds[0].bActive);
    CHECK_F(CBirds::aBirds[0].Coors.x, 1.0f);

    // Flock offsets + vulture colours + unknown type quirk.
    resetBirds();
    std::srand(7);
    CBirds::CreateNumberOfBirds({0, 0, 0}, {0, 10, 0}, 3,
                                CBirds::VULTURE, false);
    CHECK(CBirds::NumberOfBirds == 3);
    CHECK_F(CBirds::aBirds[1].Coors.x, -1.0f);
    CHECK_F(CBirds::aBirds[1].Coors.y, -1.0f);
    CHECK_F(CBirds::aBirds[1].Coors.z, 0.5f);
    CHECK_F(CBirds::aBirds[2].Coors.x, 2.0f);
    CHECK(CBirds::aBirds[0].R == 30 && CBirds::aBirds[0].G == 15 &&
          CBirds::aBirds[0].B == 10 && CBirds::aBirds[0].WingR == 80);
    CHECK_F(CBirds::aBirds[0].Range, 80.0f);
    CBirds::aBirds[3].Speed = {9, 9, 9};
    CBirds::CreateNumberOfBirds({5, 5, 5}, {6, 5, 5}, 1, 99, false);
    CHECK(CBirds::NumberOfBirds == 4);
    CHECK(CBirds::aBirds[3].bActive);
    CHECK_F(CBirds::aBirds[3].Speed.x, 9.0f); // stale (quirk)
    CHECK_F(CBirds::aBirds[3].Range, 40.0f);
    // Full slots: no overflow, count unchanged.
    CBirds::CreateNumberOfBirds({0, 0, 0}, {1, 0, 0}, 10,
                                CBirds::SEAGULL, false);
    CHECK(CBirds::NumberOfBirds == 6);

    // Update movement: Activity 1 moves, Activity 2 does not,
    // Orientation = atan2(Speed.x, Speed.y).
    resetBirds();
    CBird& mv = CBirds::aBirds[0];
    mv.bActive = true;
    mv.Activity = 1;
    mv.Coors = {0, 0, 10};
    mv.Speed = {0, 0, 0};
    mv.DesiredSpeed = {10, 0, 0};
    mv.Range = 100.0f;
    CBird& still = CBirds::aBirds[1];
    still.bActive = true;
    still.Activity = 2;
    still.Coors = {1, 1, 10};
    still.DesiredSpeed = {10, 0, 0};
    still.Range = 100.0f;
    CBirds::NumberOfBirds = 2;
    stub_timeStep = 50.0f; // step 1, blend 0.5
    stub_frameCounter = 1; // cull slot 1 (in range), no spawn
    CBirds::Update();
    CHECK_F(mv.Speed.x, 5.0f);
    CHECK_F(mv.Coors.x, 5.0f);
    CHECK_F(mv.Orientation, std::atan2(5.0f, 0.0f));
    CHECK_F(still.Coors.x, 1.0f);

    // Update cull: round-robin slot beyond Range deactivates.
    resetBirds();
    CBirds::aBirds[3].bActive = true;
    CBirds::aBirds[3].Activity = 2;
    CBirds::aBirds[3].Coors = {100, 0, 10};
    CBirds::aBirds[3].Range = 45.0f;
    CBirds::NumberOfBirds = 1;
    stub_frameCounter = 3;
    CBirds::Update();
    CHECK(!CBirds::aBirds[3].bActive);
    CHECK(CBirds::NumberOfBirds == 0);

    // Update spawn gate: seagull near water at frame 6.
    resetBirds();
    stub_frameCounter = 6;
    std::srand(123);
    CBirds::Update();
    CHECK(CBirds::NumberOfBirds >= 1);
    // Slot 0 may be culled again by the same Update (frame 6
    // culls slot 0, spawn distance == Range); slot 1 survives.
    CHECK(CBirds::aBirds[1].bActive);
    CHECK_F(CBirds::aBirds[1].Range, 45.0f);
    // Night: no spawn.
    resetBirds();
    stub_frameCounter = 6;
    stub_clockHours = 23;
    CBirds::Update();
    CHECK(CBirds::NumberOfBirds == 0);

    // Render: one bird writes 16 verts / 60 indices, states set.
    resetBirds();
    CBird& rb = CBirds::aBirds[0];
    rb.bActive = true;
    rb.Activity = 1;
    rb.Coors = {0, 0, 10};
    rb.Orientation = 0.0f;
    rb.Scale = 1.0f;
    rb.Range = 45.0f;
    rb.FlapTime = 1000;
    rb.R = 100;
    rb.G = 50;
    rb.B = 25;
    rb.WingR = 200;
    rb.WingG = 100;
    rb.WingB = 50;
    CBirds::NumberOfBirds = 1;
    stub_timeMs = 0;
    CBirds::Render();
    CHECK(g_calcCalls == 1);
    CHECK(TempBufferVerticesStored == 16);
    CHECK(TempBufferIndicesStored == 60);
    CHECK(TempBufferRenderIndexList[0] == 0);
    CHECK(TempBufferRenderIndexList[1] == 3);
    CHECK(TempBufferRenderIndexList[30] == 8);
    // Vertex 0 at Coors + (0, 0.25, 0), alpha 255 (dist 0).
    CHECK_F(TempVertexBuffer[0].pos.x, 0.0f);
    CHECK_F(TempVertexBuffer[0].pos.y, 0.25f);
    CHECK((TempVertexBuffer[0].colour >> 24) == 255);
    CHECK((TempVertexBuffer[0].colour & 0xFF) == 100);
    // Mirrored vertex 8 darkened by 0.8.
    CHECK((TempVertexBuffer[8].colour & 0xFF) == 80);
    CHECK(g_renderStateCount == 6);
    CHECK(g_renderStates[0][0] == 10 &&
          g_renderStatePtr[0] == reinterpret_cast<void*>(5));
    CHECK(g_renderStates[5][0] == 1 &&
          g_renderStatePtr[5] == g_rasterSentinel);
    CHECK(g_renderOutCalls == 1);
    // No birds: early-out, buffers untouched.
    resetBirds();
    TempBufferIndicesStored = 77;
    CBirds::Render();
    CHECK(TempBufferIndicesStored == 77);
    CHECK(g_renderOutCalls == 0);

    // HandleGunShot: hit deactivates, records BirdShotAt.
    resetBirds();
    CBirds::aBirds[0].bActive = true;
    CBirds::aBirds[0].Coors = {1, 2, 3};
    CBirds::aBirds[1].bActive = true;
    CBirds::aBirds[1].Coors = {4, 5, 6};
    CBirds::NumberOfBirds = 2;
    g_lineSphereHit = true;
    const CVector shotStart{0, 0, 0}, shotEnd{10, 0, 0};
    CBirds::HandleGunShot(&shotStart, &shotEnd);
    CHECK(CBirds::bHasBirdBeenShot);
    CHECK_F(CBirds::BirdShotAt.x, 4.0f); // last hit wins
    CHECK(CBirds::NumberOfBirds == 0);
    CHECK(!CBirds::aBirds[0].bActive && !CBirds::aBirds[1].bActive);

    if (failures == 0)
        std::printf("test_birds: all checks passed\n");
    return failures ? 1 : 0;
}
