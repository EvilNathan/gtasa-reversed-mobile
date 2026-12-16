// Host tests for CSpecialFX (reversed, NOT verified on
// device). Stub policy: methods/storage of already-reversed
// classes (C3dMarkers, CCheckpoints, CMirrors, CTxdStore,
// CTimer, CFont, CSprite2d, CMatrix, TheCamera) are weak
// (attribute in front of the out-of-line definition).
// Not-yet-reversed or RenderWare symbols that have weak-inert
// stubs in collision_stubs.cpp (CBulletTraces,
// CMotionBlurStreaks, CBrightLights, CShinyTexts, CLightFxs,
// CCheckpoint::Render, CRGBA ctor/dtor, Rw* functions,
// FindPlayerPed, AsciiToGxtChar, gString/gGxtString/RsGlobal,
// MobileSettings::settings) get strong recording stubs here.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs
// (sprintf/rand are the real libc ones); no vptr asserted.
#undef NDEBUG
#include "../source/game/Renderer/SpecialFX.h"
#include "../source/game/Maths/Maths.h"
#include "../source/game/Renderer/Sprite2d.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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

// ---- external storage ----
// Strong: not yet reversed.
uint8 stub_aTraces[16][0x2C] asm("_ZN13CBulletTraces7aTracesE");
uint8 stub_aStreaks[4][0x58]
    asm("_ZN18CMotionBlurStreaks8aStreaksE");
int32 stub_NumBrightLights
    asm("_ZN13CBrightLights15NumBrightLightsE");
int32 stub_NumShinyTexts asm("_ZN11CShinyTexts13NumShinyTextsE");
uint8 stub_m_aLightFxArray[0x404]
    asm("_ZN9CLightFxs15m_aLightFxArrayE");
uint8 stub_settings[0x28] asm("_ZN14MobileSettings8settingsE");
char gString[256];
uint16 gGxtString[256];
struct RsGlobalType {
    char pad[0x8];
    int32 width;
    int32 height;
};
RsGlobalType RsGlobal;

// Weak: reversed elsewhere.
WEAK uint8 stub_ms_user3dMarkers[5][0x1C]
    asm("_ZN10C3dMarkers16ms_user3dMarkersE");
WEAK uint8 stub_ms_directionArrows[5][0x30]
    asm("_ZN10C3dMarkers18ms_directionArrowsE");
WEAK uint8 stub_m_aMarkerArray[32][0xB8]
    asm("_ZN10C3dMarkers14m_aMarkerArrayE");
WEAK float stub_m_angleDiamond
    asm("_ZN10C3dMarkers14m_angleDiamondE");
WEAK uint8 stub_m_aCheckPtArray[32][0x38]
    asm("_ZN12CCheckpoints15m_aCheckPtArrayE");
WEAK int32 stub_NumActiveCPts
    asm("_ZN12CCheckpoints13NumActiveCPtsE");
WEAK RwRaster* stub_pBuffer asm("_ZN8CMirrors7pBufferE");
WEAK RwRaster* stub_pZBuffer asm("_ZN8CMirrors8pZBufferE");
WEAK int32 stub_TypeOfMirror asm("_ZN8CMirrors12TypeOfMirrorE");
WEAK uint32 stub_MirrorFlags asm("_ZN8CMirrors11MirrorFlagsE");
WEAK uint32 stub_m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK float stub_ms_fTimeScale asm("_ZN6CTimer13ms_fTimeScaleE");
WEAK float stub_ms_fTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
WEAK uint32 stub_m_FrameCounter
    asm("_ZN6CTimer14m_FrameCounterE");
WEAK uint8 stub_TheCamera[0xDB0] asm("TheCamera");

extern RwTexture* gpFinishFlagTex;

// ---- recording state ----
static char g_log[8192];
static void Log(const char* s) {
    std::strcat(g_log, s);
    std::strcat(g_log, ";");
}
static int g_stateCalls;
static int32 g_stateSeq[64];
static uintptr_t g_stateVal[64];
static int g_polyCalls;
static float g_poly[16][8];
static CRGBA g_polyColour[16];
static int g_rectCalls;
static CRect g_lastRect;
static CRGBA g_lastRectColour;
static int g_registerCalls;
static uint64 g_registerId;
static uint8 g_registerColour[4];
static CVector g_registerFrom, g_registerTo;
static int g_findPedCalls;
static uint8 g_ped[0x660];
static uint8 g_clump[0x40];
static bool g_pedNull, g_clumpNull;
static float g_ltm[16];
static int g_updateRWCalls, g_frameUpdateCalls;
static void* g_frameUpdateArg;
static int g_checkpointRenderIdx[40];
static int g_checkpointRenderCalls;
static float g_fontScale, g_printX, g_printY;
static CRGBA g_fontColour;

// ---- strong stubs: not yet reversed / RenderWare ----
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}

void stub_MotionBlurUpdate()
    asm("_ZN18CMotionBlurStreaks6UpdateEv");
void stub_MotionBlurUpdate() { Log("mbUpdate"); }
void stub_MotionBlurRender()
    asm("_ZN18CMotionBlurStreaks6RenderEv");
void stub_MotionBlurRender() { Log("mbRender"); }
void stub_RegisterStreak(uint64 id, uint8 r, uint8 g, uint8 b,
                         uint8 a, CVector from, CVector to)
    asm("_ZN18CMotionBlurStreaks14RegisterStreakEyhhhh7CVectorS0_");
void stub_RegisterStreak(uint64 id, uint8 r, uint8 g, uint8 b,
                         uint8 a, CVector from, CVector to) {
    g_registerCalls++;
    g_registerId = id;
    g_registerColour[0] = r;
    g_registerColour[1] = g;
    g_registerColour[2] = b;
    g_registerColour[3] = a;
    g_registerFrom = from;
    g_registerTo = to;
}
void stub_BulletRender() asm("_ZN13CBulletTraces6RenderEv");
void stub_BulletRender() { Log("bulletRender"); }
void stub_ShinyRender() asm("_ZN11CShinyTexts6RenderEv");
void stub_ShinyRender() { Log("shinyRender"); }
void stub_CheckpointRender(void* cp)
    asm("_ZN11CCheckpoint6RenderEv");
void stub_CheckpointRender(void* cp) {
    g_checkpointRenderIdx[g_checkpointRenderCalls++] =
        static_cast<int>(static_cast<uint8*>(cp) -
                         stub_m_aCheckPtArray[0]) /
        0x38;
}

struct CPed;
CPed* FindPlayerPed(int32 player) {
    CHECK(player == -1);
    g_findPedCalls++;
    if (g_pedNull)
        return nullptr;
    *reinterpret_cast<void**>(g_ped + 0x650) =
        g_clumpNull ? nullptr : static_cast<void*>(g_clump);
    return reinterpret_cast<CPed*>(g_ped);
}
struct RwFrame;
RwMatrixTag* RwFrameGetLTM(RwFrame* frame) {
    CHECK(frame == reinterpret_cast<RwFrame*>(g_clump + 0x20));
    return reinterpret_cast<RwMatrixTag*>(g_ltm);
}
int32 RwFrameUpdateObjects(RwFrame* frame) {
    g_frameUpdateCalls++;
    g_frameUpdateArg = frame;
    return 1;
}
static RwTexture g_texture;
RwTexture* RwTextureRead(const char* name, const char* mask) {
    Log(name);
    CHECK(mask == nullptr);
    return &g_texture;
}
static int g_textureDestroyCalls, g_rasterDestroyCalls;
int32 RwTextureDestroy(RwTexture* t) {
    CHECK(t == &g_texture);
    g_textureDestroyCalls++;
    return 1;
}
int32 RwRasterDestroy(RwRaster*) {
    g_rasterDestroyCalls++;
    return 1;
}
int32 RwRenderStateSet(RwRenderState state, void* value) {
    g_stateSeq[g_stateCalls] = static_cast<int32>(state);
    g_stateVal[g_stateCalls] =
        reinterpret_cast<uintptr_t>(value);
    g_stateCalls++;
    return 1;
}
void AsciiToGxtChar(const char* ascii, uint16* gxt) {
    Log("ascii2gxt");
    while (*ascii)
        *gxt++ = static_cast<uint8>(*ascii++);
    *gxt = 0;
}

// ---- weak stubs: reversed elsewhere ----
WEAK void stub_3dMarkersInit() asm("_ZN10C3dMarkers4InitEv");
WEAK void stub_3dMarkersInit() { Log("markersInit"); }
WEAK void stub_3dMarkersShutdown()
    asm("_ZN10C3dMarkers8ShutdownEv");
WEAK void stub_3dMarkersShutdown() { Log("markersShutdown"); }
WEAK void stub_3dMarkersRender() asm("_ZN10C3dMarkers6RenderEv");
WEAK void stub_3dMarkersRender() { Log("markersRender"); }
WEAK void stub_CheckpointsUpdate()
    asm("_ZN12CCheckpoints6UpdateEv");
WEAK void stub_CheckpointsUpdate() { Log("cpUpdate"); }
WEAK void stub_PushTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
WEAK void stub_PushTxd() { Log("pushTxd"); }
WEAK void stub_PopTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
WEAK void stub_PopTxd() { Log("popTxd"); }
WEAK int32 stub_FindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
WEAK int32 stub_FindTxdSlot(const char* name) {
    Log(name);
    return 7;
}
WEAK void stub_SetTxd(int32 slot, const char* dbname)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
WEAK void stub_SetTxd(int32 slot, const char* dbname) {
    Log("setTxd");
    CHECK(slot == 7);
    CHECK(dbname == nullptr);
}

class CFont {
public:
    static void SetScale(float);
    static void SetBackground(uint8, uint8);
    static void SetProportional(uint8);
    static void SetOrientation(uint8);
    static void SetColor(CRGBA);
    static void SetFontStyle(uint8);
    static void PrintString(float, float, uint16*);
};
WEAK void CFont::SetScale(float s) {
    Log("setScale");
    g_fontScale = s;
}
WEAK void CFont::SetBackground(uint8, uint8) {
    Log("setBackground");
}
WEAK void CFont::SetProportional(uint8) {
    Log("setProportional");
}
WEAK void CFont::SetOrientation(uint8) {
    Log("setOrientation");
}
WEAK void CFont::SetColor(CRGBA c) {
    Log("setColor");
    g_fontColour = c;
}
WEAK void CFont::SetFontStyle(uint8) { Log("setFontStyle"); }
WEAK void CFont::PrintString(float x, float y, uint16* str) {
    Log("printString");
    g_printX = x;
    g_printY = y;
    CHECK(str == gGxtString);
}

WEAK void CSprite2d::Draw2DPolygon(float x1, float y1, float x2,
                                   float y2, float x3, float y3,
                                   float x4, float y4,
                                   CRGBA const& colour) {
    float* p = g_poly[g_polyCalls & 15];
    p[0] = x1; p[1] = y1; p[2] = x2; p[3] = y2;
    p[4] = x3; p[5] = y3; p[6] = x4; p[7] = y4;
    g_polyColour[g_polyCalls & 15] = colour;
    g_polyCalls++;
}
WEAK void CSprite2d::DrawRect(CRect const& rect,
                              CRGBA const& colour) {
    g_lastRect = rect;
    g_lastRectColour = colour;
    g_rectCalls++;
}

WEAK CMatrix::CMatrix(RwMatrixTag* matrix, bool owner) {
    const float* f = reinterpret_cast<const float*>(matrix);
    xx = f[0]; yx = f[1]; zx = f[2]; pad1 = f[3];
    xy = f[4]; yy = f[5]; zy = f[6]; pad2 = f[7];
    xz = f[8]; yz = f[9]; zz = f[10]; pad3 = f[11];
    tx = f[12]; ty = f[13]; tz = f[14]; pad4 = f[15];
    m_pRwMat = owner ? matrix : nullptr;
    m_owner = owner ? 1 : 0;
}
WEAK CMatrix::~CMatrix() {}
WEAK CMatrix& CMatrix::operator=(const CMatrix& o) {
    xx = o.xx; yx = o.yx; zx = o.zx; pad1 = o.pad1;
    xy = o.xy; yy = o.yy; zy = o.zy; pad2 = o.pad2;
    xz = o.xz; yz = o.yz; zz = o.zz; pad3 = o.pad3;
    tx = o.tx; ty = o.ty; tz = o.tz; pad4 = o.pad4;
    m_pRwMat = o.m_pRwMat;
    m_owner = o.m_owner;
    return *this;
}
WEAK void CMatrix::UpdateRW() const { g_updateRWCalls++; }
WEAK CVector operator*(const CMatrix& m, const CVector& v) {
    return CVector(m.tx + m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.ty + m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.tz + m.zx * v.x + m.zy * v.y + m.zz * v.z);
}

static void ResetLog() {
    g_log[0] = 0;
    g_stateCalls = 0;
    g_polyCalls = 0;
    g_rectCalls = 0;
}

int main() {
    // ---- Init ----
    std::memset(stub_aTraces, 0xAA, sizeof(stub_aTraces));
    std::memset(stub_aStreaks, 0xBB, sizeof(stub_aStreaks));
    std::memset(stub_ms_user3dMarkers, 0xCC,
                sizeof(stub_ms_user3dMarkers));
    std::memset(stub_ms_directionArrows, 0xDD,
                sizeof(stub_ms_directionArrows));
    std::memset(stub_m_aLightFxArray, 0xEE,
                sizeof(stub_m_aLightFxArray));
    std::memset(stub_m_aCheckPtArray, 0xFF,
                sizeof(stub_m_aCheckPtArray));
    stub_NumBrightLights = 9;
    stub_NumShinyTexts = 9;
    stub_NumActiveCPts = 9;
    stub_TypeOfMirror = 9;
    stub_MirrorFlags = 9;
    CSpecialFX::bVideoCam = true;
    CSpecialFX::bLiftCam = true;
    CSpecialFX::SnapShotFrames = 9;
    CSpecialFX::bSnapShotActive = true;
    gpFinishFlagTex = nullptr;
    ResetLog();
    CSpecialFX::Init();
    for (auto& t : stub_aTraces) {
        CHECK(t[0x18] == 0);
        CHECK(t[0x17] == 0xAA); // neighbours untouched
    }
    for (auto& m : stub_ms_user3dMarkers)
        CHECK(m[0] == 0 && m[1] == 0xCC);
    for (auto& a : stub_ms_directionArrows)
        CHECK(a[0] == 0 && a[1] == 0xDD);
    for (auto& s : stub_aStreaks) {
        CHECK(*reinterpret_cast<uint64*>(s) == 0);
        CHECK(s[8] == 0xBB); // only first 8 bytes
    }
    CHECK(stub_NumBrightLights == 0);
    CHECK(stub_NumShinyTexts == 0);
    CHECK(*reinterpret_cast<uint64*>(stub_m_aLightFxArray +
                                     0x3FC) == 0);
    CHECK(stub_m_aLightFxArray[0x3FB] == 0xEE);
    for (auto& cp : stub_m_aCheckPtArray) {
        CHECK(*reinterpret_cast<uint16*>(cp) == 0x0101);
        CHECK(cp[2] == 0 && cp[3] == 1);
        CHECK(*reinterpret_cast<uint32*>(cp + 4) == 0);
        CHECK(*reinterpret_cast<uint32*>(cp + 8) == 0xFFFFFFFFu);
        CHECK(*reinterpret_cast<uint16*>(cp + 0xC) == 1024);
        CHECK(*reinterpret_cast<int16*>(cp + 0xE) == 5);
        CHECK_NEAR(*reinterpret_cast<float*>(cp + 0x28), 0.25f);
        CHECK_NEAR(*reinterpret_cast<float*>(cp + 0x2C), 1.0f);
        CHECK_NEAR(*reinterpret_cast<float*>(cp + 0x30), 0.0f);
        CHECK_NEAR(*reinterpret_cast<float*>(cp + 0x34), 0.0f);
    }
    CHECK(stub_NumActiveCPts == 0);
    CHECK(!CSpecialFX::bVideoCam && !CSpecialFX::bLiftCam);
    CHECK(CSpecialFX::SnapShotFrames == 0);
    CHECK(!CSpecialFX::bSnapShotActive);
    CHECK(gpFinishFlagTex == &g_texture);
    CHECK(stub_TypeOfMirror == 0 && stub_MirrorFlags == 0);
    CHECK(std::strcmp(g_log,
                      "markersInit;pushTxd;particle;setTxd;"
                      "finishFlag;popTxd;") == 0);
    ResetLog();
    CSpecialFX::Init(); // texture already loaded: no re-read
    CHECK(std::strstr(g_log, "finishFlag") == nullptr);

    // ---- Shutdown ----
    static RwRaster raster1, raster2;
    stub_pBuffer = &raster1;
    stub_pZBuffer = &raster2;
    ResetLog();
    CSpecialFX::Shutdown();
    CHECK(g_textureDestroyCalls == 1);
    CHECK(g_rasterDestroyCalls == 2);
    CHECK(gpFinishFlagTex == nullptr);
    CHECK(stub_pBuffer == nullptr && stub_pZBuffer == nullptr);
    CHECK(std::strcmp(g_log, "markersShutdown;") == 0);
    CSpecialFX::Shutdown(); // all null: no more destroys
    CHECK(g_textureDestroyCalls == 1);
    CHECK(g_rasterDestroyCalls == 2);

    // ---- AddWeaponStreak ----
    std::memset(g_ltm, 0, sizeof(g_ltm));
    g_ltm[0] = g_ltm[5] = g_ltm[10] = 1.0f;
    g_ltm[12] = 10.0f;
    g_ltm[13] = 20.0f;
    g_ltm[14] = 30.0f;
    *reinterpret_cast<void**>(g_clump + 0x08) = g_clump + 0x20;
    g_pedNull = true;
    g_findPedCalls = 0;
    CSpecialFX::AddWeaponStreak(2);
    CHECK(g_findPedCalls == 1 && g_registerCalls == 0);
    g_pedNull = false;
    g_clumpNull = true;
    g_findPedCalls = 0;
    CSpecialFX::AddWeaponStreak(2);
    CHECK(g_findPedCalls == 2 && g_registerCalls == 0);
    g_clumpNull = false;
    g_findPedCalls = 0;
    CSpecialFX::AddWeaponStreak(3); // unhandled type
    CHECK(g_findPedCalls == 3 && g_registerCalls == 0);
    const struct {
        int32 type;
        float x, y, z;
    } kCases[3] = {{2, -0.054f, 0.0325f, 0.796f},
                   {5, 0.246f, 0.0325f, 0.796f},
                   {8, 0.096f, -0.0175f, 1.096f}};
    for (auto& c : kCases) {
        g_findPedCalls = 0;
        CSpecialFX::AddWeaponStreak(c.type);
        CHECK(g_findPedCalls == 3);
        CHECK(g_registerId ==
              reinterpret_cast<uint64>(g_clump));
        CHECK(g_registerColour[0] == 100 &&
              g_registerColour[1] == 100 &&
              g_registerColour[2] == 100 &&
              g_registerColour[3] == 255);
        CHECK_NEAR(g_registerFrom.x, 10.02f);
        CHECK_NEAR(g_registerFrom.y, 20.05f);
        CHECK_NEAR(g_registerFrom.z, 30.07f);
        CHECK_NEAR(g_registerTo.x, 10.0f + c.x);
        CHECK_NEAR(g_registerTo.y, 20.0f + c.y);
        CHECK_NEAR(g_registerTo.z, 30.0f + c.z);
    }
    CHECK(g_registerCalls == 3);

    // ---- Update ----
    std::memset(stub_aTraces, 0, sizeof(stub_aTraces));
    stub_m_snTimeInMilliseconds = 1000;
    stub_aTraces[0][0x18] = 1; // expired exactly at life
    *reinterpret_cast<uint32*>(stub_aTraces[0] + 0x1C) = 900;
    *reinterpret_cast<uint32*>(stub_aTraces[0] + 0x20) = 100;
    stub_aTraces[1][0x18] = 1; // still alive
    *reinterpret_cast<uint32*>(stub_aTraces[1] + 0x1C) = 901;
    *reinterpret_cast<uint32*>(stub_aTraces[1] + 0x20) = 100;
    stub_m_angleDiamond = 1.0f;
    stub_ms_fTimeStep = 0.5f;
    std::memset(stub_m_aMarkerArray, 0,
                sizeof(stub_m_aMarkerArray));
    stub_m_aMarkerArray[3][0x62] = 1;
    static uint8 rwObject[0x10];
    *reinterpret_cast<void**>(stub_m_aMarkerArray[3] + 0x50) =
        rwObject;
    *reinterpret_cast<void**>(rwObject + 0x08) = g_clump;
    ResetLog();
    CSpecialFX::Update();
    CHECK(stub_aTraces[0][0x18] == 0);
    CHECK(stub_aTraces[1][0x18] == 1);
    CHECK_NEAR(stub_m_angleDiamond, 3.5f);
    CHECK(g_updateRWCalls == 1 && g_frameUpdateCalls == 1);
    CHECK(g_frameUpdateArg == g_clump);
    CHECK(stub_m_aMarkerArray[3][0x63] == 1);
    CHECK(stub_m_aMarkerArray[4][0x63] == 0);
    CHECK(std::strcmp(g_log, "mbUpdate;cpUpdate;") == 0);

    // ---- Render ----
    std::memset(stub_m_aCheckPtArray, 0,
                sizeof(stub_m_aCheckPtArray));
    stub_m_aCheckPtArray[2][2] = 1;
    stub_m_aCheckPtArray[5][2] = 1;
    *reinterpret_cast<int32*>(stub_settings + 0x10) = 2;
    ResetLog();
    g_checkpointRenderCalls = 0;
    CSpecialFX::Render();
    CHECK(std::strcmp(g_log,
                      "mbRender;shinyRender;markersRender;") ==
          0); // no bullet traces unless setting == 3
    CHECK(g_checkpointRenderCalls == 2);
    CHECK(g_checkpointRenderIdx[0] == 2);
    CHECK(g_checkpointRenderIdx[1] == 5);
    const int32 kStates[9] = {8, 10, 11, 20, 12, 1, 20, 0, 0};
    const uintptr_t kVals[7] = {0, 5, 6, 1, 1, 0, 2};
    CHECK(g_stateCalls == 7);
    for (int i = 0; i < 7; i++) {
        CHECK(g_stateSeq[i] == kStates[i]);
        CHECK(g_stateVal[i] == kVals[i]);
    }
    *reinterpret_cast<int32*>(stub_settings + 0x10) = 3;
    ResetLog();
    CSpecialFX::Render();
    CHECK(std::strcmp(g_log,
                      "mbRender;bulletRender;shinyRender;"
                      "markersRender;") == 0);

    // ---- Render2DFXs: idle ----
    CSpecialFX::bVideoCam = false;
    CSpecialFX::bLiftCam = false;
    CSpecialFX::bSnapShotActive = false;
    ResetLog();
    CSpecialFX::Render2DFXs();
    CHECK(g_log[0] == 0 && g_polyCalls == 0 && g_rectCalls == 0);

    // ---- Render2DFXs: video cam ----
    RsGlobal.width = 100;
    RsGlobal.height = 8;
    stub_m_FrameCounter = 0x40 + 13;
    stub_m_snTimeInMilliseconds = 0;
    CSpecialFX::bVideoCam = true;
    ResetLog();
    CSpecialFX::Render2DFXs();
    CHECK(std::strcmp(g_log,
                      "setScale;setBackground;setProportional;"
                      "setOrientation;setColor;setFontStyle;"
                      "ascii2gxt;printString;") == 0);
    CHECK_NEAR(g_fontScale, 8.0f / 448.0f * 1.5f);
    CHECK(g_fontColour.r == 0 && g_fontColour.g == 255 &&
          g_fontColour.b == 0 && g_fontColour.a == 200);
    CHECK(std::strcmp(gString, "13") == 0); // counter & 0x3F
    CHECK_NEAR(g_printX, 80.0f);            // (100<<3)/10
    CHECK_NEAR(g_printY, 6.0f);             // (8<<3)/10
    CHECK(g_polyCalls == 5); // 2 stripe pairs + moving bar
    CHECK_NEAR(g_poly[0][1], 0.0f);
    CHECK_NEAR(g_poly[0][2], 100.0f);
    CHECK_NEAR(g_poly[0][5], 1.0f);
    CHECK(g_polyColour[0].g == 100 && g_polyColour[0].a == 100);
    CHECK(g_polyColour[1].a == 150);
    CHECK_NEAR(g_poly[1][1], 2.0f);
    CHECK_NEAR(g_poly[4][1], -70.0f); // bar at time 0
    CHECK_NEAR(g_poly[4][5], 0.0f);
    CHECK(g_polyColour[4].a == 60);
    CSpecialFX::bVideoCam = false;

    // ---- Render2DFXs: lift cam ----
    std::srand(12345);
    CSpecialFX::bLiftCam = true;
    ResetLog();
    CSpecialFX::Render2DFXs();
    CHECK(std::strcmp(g_log,
                      "setScale;setBackground;setOrientation;"
                      "setProportional;setColor;setFontStyle;") ==
          0); // swapped order, no print
    CHECK(g_fontColour.r == 100 && g_fontColour.a == 200);
    CHECK(g_polyCalls == 5);
    CHECK(g_polyColour[0].r == 100);
    CHECK(g_rectCalls == 200); // noise rects
    CHECK(g_lastRectColour.r == 255 &&
          g_lastRectColour.a == 64);
    CHECK_NEAR(g_lastRect.right - g_lastRect.left, 20.0f);
    CHECK_NEAR(g_lastRect.top - g_lastRect.bottom, 2.0f);
    CSpecialFX::bLiftCam = false;

    // ---- Render2DFXs: snapshot fade ----
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    stub_TheCamera[0x5F] = 1; // ActiveCam
    uint8* cam = stub_TheCamera + 0x178 + 0x228;
    *reinterpret_cast<float*>(cam + 0x88) = 5.0f;
    *reinterpret_cast<float*>(cam + 0x98) = 6.0f;
    CSpecialFX::bSnapShotActive = true;
    CSpecialFX::SnapShotFrames = 0;
    stub_ms_fTimeScale = 2.0f;
    ResetLog();
    CSpecialFX::Render2DFXs();
    CHECK(CSpecialFX::SnapShotFrames == 1);
    CHECK_NEAR(stub_ms_fTimeScale, 0.0f);
    CHECK_NEAR(*reinterpret_cast<float*>(cam + 0x88), 0.0f);
    CHECK_NEAR(*reinterpret_cast<float*>(cam + 0x98), 0.0f);
    CHECK(g_polyCalls == 1);
    // alpha = (255 - 25) * 0.65 = 149 (integer truncation)
    CHECK(g_polyColour[0].a == 149);
    CHECK_NEAR(g_poly[0][2], 100.0f);
    CHECK_NEAR(g_poly[0][5], 8.0f);
    CSpecialFX::SnapShotFrames = 9; // -> 10: no quad drawn
    ResetLog();
    CSpecialFX::Render2DFXs();
    CHECK(CSpecialFX::SnapShotFrames == 10);
    CHECK(g_polyCalls == 0);
    CHECK_NEAR(stub_ms_fTimeScale, 0.0f);
    CHECK(CSpecialFX::bSnapShotActive);
    CSpecialFX::SnapShotFrames = 20; // -> 21: fade ends
    stub_ms_fTimeScale = 0.0f;
    ResetLog();
    CSpecialFX::Render2DFXs();
    CHECK(CSpecialFX::SnapShotFrames == 21);
    CHECK(!CSpecialFX::bSnapShotActive);
    CHECK_NEAR(stub_ms_fTimeScale, 1.0f);
    CHECK(g_polyCalls == 0);

    if (failures == 0)
        std::printf("test_special_fx: all checks passed\n");
    return failures ? 1 : 0;
}
