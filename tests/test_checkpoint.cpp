// Host tests for CCheckpoint::Render (reversed, NOT verified
// on device). Stub policy: symbols already reversed elsewhere
// (C3dMarkers::PlaceMarker / ms_directionArrows, CSprite::
// CalcScreenCoors / RenderOneXLUSprite, CWaterLevel::
// GetWaterLevelNoWaves, gpFinishFlagTex from SpecialFX.cpp)
// get weak recording stubs, attribute in front of the
// out-of-line definition; the not-yet-reversed FindPlayerCoors
// and RwRenderStateSet (weak-inert in collision_stubs.cpp) get
// strong recording stubs. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs; no vptr is asserted (there is none).
#include "../source/game/Renderer/Checkpoint.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- recording stubs ----
struct MarkerCall {
    unsigned long long id;
    uint16 type;
    CVector pos;
    float size;
    uint8 r, g, b, a;
    uint16 pulsePeriod;
    float pulseFraction;
    int16 rotateRate;
    float nx, ny, nz;
    bool flag;
};
static MarkerCall g_markers[8];
static int g_markerCalls;
struct C3dMarker;
WEAK C3dMarker* stub_PlaceMarker(unsigned long long id, uint16 type,
                                 CVector& pos, float size, uint8 r,
                                 uint8 g, uint8 b, uint8 a,
                                 uint16 pulsePeriod,
                                 float pulseFraction, int16 rotateRate,
                                 float nx, float ny, float nz,
                                 bool flag)
    asm("_ZN10C3dMarkers11PlaceMarkerEytR7CVectorfhhhhtfsfffb");
WEAK C3dMarker* stub_PlaceMarker(unsigned long long id, uint16 type,
                                 CVector& pos, float size, uint8 r,
                                 uint8 g, uint8 b, uint8 a,
                                 uint16 pulsePeriod,
                                 float pulseFraction, int16 rotateRate,
                                 float nx, float ny, float nz,
                                 bool flag) {
    g_markers[g_markerCalls++] = {id,   type,        pos,  size,
                                  r,    g,           b,    a,
                                  pulsePeriod, pulseFraction,
                                  rotateRate,  nx,   ny,   nz, flag};
    return nullptr;
}

struct Arrow { // mirrors C3dMarkers::directionArrows (0x30)
    bool bActive;
    uint8 pad[3];
    CVector pos;
    float fSize;
    CVector normal;
    int32 r, g, b, a;
};
WEAK Arrow g_arrows[5] asm("_ZN10C3dMarkers18ms_directionArrowsE");

static bool g_waterResult;
static float g_waterLevel;
static int g_waterCalls;
WEAK bool stub_GetWaterLevelNoWaves(float, float, float, float* level,
                                    float* big, float* small)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
WEAK bool stub_GetWaterLevelNoWaves(float, float, float, float* level,
                                    float* big, float* small) {
    g_waterCalls++;
    CHECK(big == nullptr && small == nullptr);
    *level = g_waterLevel;
    return g_waterResult;
}

static bool g_calcResult;
static CVector g_calcPos, g_screen;
static float g_calcW, g_calcH;
static bool g_checkFar, g_checkNear;
WEAK bool stub_CalcScreenCoors(const CVector& pos, CVector* screen,
                               float* w, float* h, bool checkFar,
                               bool checkNear)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
WEAK bool stub_CalcScreenCoors(const CVector& pos, CVector* screen,
                               float* w, float* h, bool checkFar,
                               bool checkNear) {
    g_calcPos = pos;
    g_checkFar = checkFar;
    g_checkNear = checkNear;
    *screen = g_screen;
    *w = g_calcW;
    *h = g_calcH;
    return g_calcResult;
}

struct SpriteCall {
    float x, y, z, sizeX, sizeY, rhw, u1, u2;
    uint8 r, g, b, alpha, flipU, flipV;
    int16 intensity;
};
static SpriteCall g_sprite;
static int g_spriteCalls;
WEAK void stub_RenderOneXLUSprite(float x, float y, float z,
                                  float sizeX, float sizeY, uint8 r,
                                  uint8 g, uint8 b, int16 intensity,
                                  float rhw, uint8 alpha, uint8 flipU,
                                  uint8 flipV, float u1, float u2)
    asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
WEAK void stub_RenderOneXLUSprite(float x, float y, float z,
                                  float sizeX, float sizeY, uint8 r,
                                  uint8 g, uint8 b, int16 intensity,
                                  float rhw, uint8 alpha, uint8 flipU,
                                  uint8 flipV, float u1, float u2) {
    g_spriteCalls++;
    g_sprite = {x, y, z, sizeX, sizeY, rhw, u1, u2,
                r, g, b, alpha, flipU, flipV, intensity};
}

struct RwTexture {
    void* raster;
};
static int g_rasterSentinel;
static RwTexture g_texture{&g_rasterSentinel};
WEAK RwTexture* gpFinishFlagTex = &g_texture;

// Not yet reversed: strong stubs.
static CVector g_player;
static int g_playerCalls, g_playerArg;
CVector FindPlayerCoors(int32 player) {
    g_playerCalls++;
    g_playerArg = player;
    return g_player;
}

static int g_stateCalls;
static RwRenderState g_states[16];
static void* g_stateValues[16];
int32 RwRenderStateSet(RwRenderState state, void* value) {
    g_states[g_stateCalls] = state;
    g_stateValues[g_stateCalls] = value;
    g_stateCalls++;
    return 1;
}

static CCheckpoint Make(uint16 type) {
    CCheckpoint cp{};
    cp.m_nType = type;
    cp.m_bIsUsed = true;
    cp.m_nIdentifier = 42;
    cp.rwColour = RwRGBA{10, 20, 30, 40};
    cp.m_nPulsePeriod = 1024;
    cp.m_nRotateRate = 5;
    cp.m_pos = CVector(100.0f, 200.0f, 10.0f);
    cp.m_pointDir = CVector(0.0f, 1.0f, 0.0f);
    cp.m_fPulseFraction = 0.25f;
    cp.m_fSize = 2.0f;
    cp.m_fCameraRange = 50.0f;
    cp.m_multiSize = 0.5f;
    return cp;
}

static void Reset() {
    g_markerCalls = 0;
    g_waterCalls = 0;
    g_waterResult = false;
    g_waterLevel = 0.0f;
    g_calcResult = true;
    g_screen = CVector(320.0f, 240.0f, 4.0f);
    g_calcW = 8.0f;
    g_calcH = 6.0f;
    g_spriteCalls = 0;
    g_player = CVector(0.0f, 0.0f, 0.0f);
    g_playerCalls = 0;
    g_stateCalls = 0;
    std::memset(static_cast<void*>(g_arrows), 0, sizeof(g_arrows));
    gpFinishFlagTex = &g_texture;
}

int main() {
    const float nan = std::numeric_limits<float>::quiet_NaN();

    // Unknown / sentinel types: no-op.
    for (uint16 type : {uint16(9), uint16(257)}) {
        Reset();
        Make(type).Render();
        CHECK(g_markerCalls == 0 && g_waterCalls == 0 &&
              g_playerCalls == 0);
    }

    // Types 4/5/7/8: one type-4 marker at m_pos, normal =
    // m_pointDir, checkpoint pulse/rotate/colour, flag false.
    for (uint16 type : {uint16(4), uint16(5), uint16(7), uint16(8)}) {
        Reset();
        Make(type).Render();
        CHECK(g_markerCalls == 1);
        const MarkerCall& m = g_markers[0];
        CHECK(m.id == 42 && m.type == 4 && !m.flag);
        CHECK(m.pos.x == 100.0f && m.pos.y == 200.0f &&
              m.pos.z == 10.0f);
        CHECK(m.size == 2.0f && m.r == 10 && m.a == 40);
        CHECK(m.pulsePeriod == 1024 && m.pulseFraction == 0.25f);
        CHECK(m.rotateRate == 5);
        CHECK(m.nx == 0.0f && m.ny == 1.0f && m.nz == 0.0f);
    }

    // Type 6: four markers along m_pointDir * m_multiSize,
    // alpha +0xF0/+0xE0/+0xD0 wrapping modulo 256, then m_pos.
    Reset();
    {
        CCheckpoint cp = Make(6);
        cp.rwColour.a = 200;
        cp.Render();
    }
    CHECK(g_markerCalls == 4);
    CHECK(g_markers[0].pos.y == 200.5f && g_markers[0].a == 184);
    CHECK(g_markers[1].pos.y == 201.0f && g_markers[1].a == 168);
    CHECK(g_markers[2].pos.y == 201.5f && g_markers[2].a == 152);
    CHECK(g_markers[3].pos.y == 200.0f && g_markers[3].a == 200);
    for (int i = 0; i < 4; i++)
        CHECK(g_markers[i].type == 4 && !g_markers[i].flag &&
              g_markers[i].ny == 1.0f);

    // Type 3: suppressed within 2*m_fSize of the player,
    // placed at exactly 2*m_fSize and on NaN distance.
    Reset();
    g_player = CVector(100.0f, 200.0f, 13.9f);
    Make(3).Render();
    CHECK(g_markerCalls == 0 && g_playerCalls == 1 &&
          g_playerArg == -1);
    Reset();
    g_player = CVector(100.0f, 200.0f, 14.0f);
    Make(3).Render();
    CHECK(g_markerCalls == 1 && g_markers[0].type == 4);
    Reset();
    g_player = CVector(nan, 0.0f, 0.0f);
    Make(3).Render();
    CHECK(g_markerCalls == 1);

    // Type 2, no water: type-2 marker, size*1.5, rotate 1,
    // zero normal, flag true, m_pos.z untouched, no arrow.
    Reset();
    {
        CCheckpoint cp = Make(2);
        cp.Render();
        CHECK(cp.m_pos.z == 10.0f);
    }
    CHECK(g_waterCalls == 1 && g_markerCalls == 1);
    CHECK(g_markers[0].type == 2 && g_markers[0].flag);
    CHECK(g_markers[0].size == 3.0f && g_markers[0].rotateRate == 1);
    CHECK(g_markers[0].nx == 0.0f && g_markers[0].ny == 0.0f);
    CHECK(!g_arrows[0].bActive);

    // Type 2, water above: m_pos.z clamped up, flag false.
    // Water below / NaN: flag true, no clamp.
    Reset();
    g_waterResult = true;
    g_waterLevel = 12.0f;
    {
        CCheckpoint cp = Make(2);
        cp.Render();
        CHECK(cp.m_pos.z == 12.0f);
    }
    CHECK(g_markers[0].pos.z == 12.0f && !g_markers[0].flag);
    Reset();
    g_waterResult = true;
    g_waterLevel = 5.0f;
    Make(2).Render();
    CHECK(g_markers[0].pos.z == 10.0f && g_markers[0].flag);
    Reset();
    g_waterResult = true;
    g_waterLevel = nan;
    Make(2).Render();
    CHECK(g_markers[0].pos.z == 10.0f && g_markers[0].flag);

    // Type 0: marker plus direction arrow in first free slot.
    Reset();
    g_arrows[0].bActive = true;
    Make(0).Render();
    CHECK(g_markerCalls == 1 && g_markers[0].type == 2);
    CHECK(g_arrows[1].bActive);
    CHECK(g_arrows[1].pos.x == 100.0f && g_arrows[1].pos.z == 13.0f);
    CHECK_NEAR(g_arrows[1].fSize, 2.0f / 1.6f);
    CHECK(g_arrows[1].normal.x == 0.0f &&
          g_arrows[1].normal.y == -1.0f);
    CHECK(g_arrows[1].r == 255 && g_arrows[1].g == 64 &&
          g_arrows[1].b == 64 && g_arrows[1].a == 255);
    // All slots active: arrow silently dropped.
    Reset();
    for (Arrow& a : g_arrows)
        a.bActive = true;
    Make(0).Render();
    CHECK(g_markerCalls == 1);

    // Type 1: finish-flag sprite at m_pos.z+3, render-state
    // set/restore sequence (address state not restored),
    // then the type-2 marker; no arrow.
    Reset();
    Make(1).Render();
    CHECK(g_calcPos.x == 100.0f && g_calcPos.z == 13.0f);
    CHECK(!g_checkFar && g_checkNear);
    CHECK(g_spriteCalls == 1);
    CHECK(g_sprite.x == 320.0f && g_sprite.y == 240.0f &&
          g_sprite.z == 4.0f);
    CHECK(g_sprite.sizeX == 8.0f && g_sprite.sizeY == 6.0f);
    CHECK(g_sprite.r == 10 && g_sprite.alpha == 40 &&
          g_sprite.intensity == 255);
    CHECK(g_sprite.rhw == 0.25f && g_sprite.u1 == 0.0f &&
          g_sprite.u2 == 0.0f && g_sprite.flipU == 0);
    CHECK(g_stateCalls == 9);
    CHECK(g_states[0] == rwRENDERSTATETEXTURERASTER &&
          g_stateValues[0] == &g_rasterSentinel);
    CHECK(g_states[1] == rwRENDERSTATEZWRITEENABLE &&
          g_stateValues[1] == nullptr);
    CHECK(g_states[2] == rwRENDERSTATEZTESTENABLE);
    CHECK(g_states[3] == rwRENDERSTATEVERTEXALPHAENABLE);
    CHECK(g_states[4] == rwRENDERSTATETEXTUREADDRESS);
    CHECK(g_states[5] == rwRENDERSTATETEXTURERASTER &&
          g_stateValues[5] == nullptr);
    CHECK(g_states[6] == rwRENDERSTATEZWRITEENABLE &&
          g_stateValues[6] != nullptr);
    CHECK(g_states[7] == rwRENDERSTATEZTESTENABLE);
    CHECK(g_states[8] == rwRENDERSTATEVERTEXALPHAENABLE &&
          g_stateValues[8] == nullptr);
    CHECK(g_markerCalls == 1 && g_markers[0].type == 2);
    CHECK(!g_arrows[0].bActive);

    // Type 1, CalcScreenCoors fails: no sprite, states still
    // restored, marker still placed.
    Reset();
    g_calcResult = false;
    Make(1).Render();
    CHECK(g_spriteCalls == 0 && g_stateCalls == 9);
    CHECK(g_markerCalls == 1);

    if (failures == 0)
        std::printf("test_checkpoint: all checks passed\n");
    return failures ? 1 : 0;
}
