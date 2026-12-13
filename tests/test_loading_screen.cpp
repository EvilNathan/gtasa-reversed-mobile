// Host tests for CLoadingScreen (source/game/HUD/LoadingScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_loading_screen.cpp source/game/HUD/LoadingScreen.cpp
//       -o /tmp/test_loading_screen
// Stubs for already-reversed symbols (CSprite2d, CRGBA, CTxdStore,
// TextureDatabaseRuntime, CFileMgr, CWidget, CAudioEngine) are
// weak; the rest are strong test doubles. No
// libc/std/new/delete/vtable stubs.
#include "../source/game/HUD/LoadingScreen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

using LS = CLoadingScreen;

// ---- stub state ------------------------------------------------------------
static uint32 g_timerMs;
static bool g_cameraOk;
static int cntBegin, cntEnd, cntShow, cntDefined, cntDropAlt;
static int cntGamma, lastGamma;
static int cntRenderState, lastState;
static void* lastStateValue;
static std::string lastSetDir;
static int cntSetDir;
static int cntAddSlot, cntLoadTxd, cntAddRef, cntPush, cntPop;
static int cntSetCurrent, cntFindSlot, cntRemoveTxd, cntRemoveSlot;
static int32 g_txdSlot;
static std::string lastAddSlotName, lastAddSlotDb, lastLoadTxdName;
static std::string lastFindSlotName;
static int cntGetDb, cntRegister, cntUnregister;
static std::string lastDbName;
static int cntGetRGBA, cntTitleSafe, cntTune;
static float lastTuneVolume;
static int cntInitPerFrame, cntDrawRect, cntDraw, cntDelete;
static CRect lastDrawRectRect, lastDrawRect2;
static CRGBA lastDrawColour{0, 0, 0, 0};
static const CSprite2d* lastDrawThis;
static int cntSetTexture;
static std::string lastTextureName;
static bool lastTextureNull;
static int cntBarChart;
static float barX, barY, barPct;
static int barW, barH, barProgress, barDrawPct, barBorder;
static CRGBA barColour1{0, 0, 0, 0}, barColour2{0, 0, 0, 0};

static RwTexture g_fakeTextures[4];
static int g_fakeTexIdx;

// ---- globals ---------------------------------------------------------------
struct RsGlobalStub {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStub stubRsGlobal asm("RsGlobal");
alignas(16) char stubScene[64] asm("Scene");
alignas(16) char stubHudColour[64] asm("HudColour");
alignas(16) char stubAudioEngine[64] asm("AudioEngine");

// ---- strong stubs (not reversed) -------------------------------------------
uint32 stubRsTimer() asm("_Z7RsTimerv");
uint32 stubRsTimer() { return g_timerMs; }
void stubDefinedState2d() asm("_Z14DefinedState2dv");
void stubDefinedState2d() { cntDefined++; }
int32 stubRwRenderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stubRwRenderStateSet(int32 state, void* value) {
    cntRenderState++;
    lastState = state;
    lastStateValue = value;
    return 0;
}
void* stubRwCameraBeginUpdate(void*)
    asm("_Z19RwCameraBeginUpdateP8RwCamera");
void* stubRwCameraBeginUpdate(void* cam) {
    cntBegin++;
    return g_cameraOk ? cam : nullptr;
}
void stubRwCameraEndUpdate(void*) asm("_Z17RwCameraEndUpdateP8RwCamera");
void stubRwCameraEndUpdate(void*) { cntEnd++; }
void stubRsCameraShowRaster(void*) asm("_Z18RsCameraShowRasterP8RwCamera");
void stubRsCameraShowRaster(void*) { cntShow++; }
void stubEmuDropAlt() asm("_Z23emu_DropAltRenderTargetv");
void stubEmuDropAlt() { cntDropAlt++; }
void stubEmuGammaSet(uint8) asm("_Z12emu_GammaSeth");
void stubEmuGammaSet(uint8 v) {
    cntGamma++;
    lastGamma = v;
}
CRGBA stubGetRGBA(void*, uint8) asm("_ZN11CHudColours7GetRGBAEh");
CRGBA stubGetRGBA(void*, uint8 idx) {
    cntGetRGBA++;
    CHECK(idx == 5);
    return CRGBA(10, 20, 30, 40);
}
void stubAsciiToGxtChar(const char*, uint16*)
    asm("_Z14AsciiToGxtCharPKcPt");
void stubAsciiToGxtChar(const char* src, uint16* dst) {
    while (*src)
        *dst++ = (uint8)*src++;
    *dst = 0;
}

// ---- weak stubs (already reversed) -----------------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

WEAK CSprite2d::CSprite2d() : mpTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
WEAK void CSprite2d::Delete() {
    cntDelete++;
    mpTexture = nullptr;
}
WEAK void CSprite2d::SetTexture(char* name) {
    cntSetTexture++;
    lastTextureNull = name == nullptr;
    if (name) {
        lastTextureName = name;
        RwTexture* tex = &g_fakeTextures[g_fakeTexIdx++ & 3];
        std::strncpy(tex->name, name, sizeof(tex->name) - 1);
        mpTexture = tex;
    } else {
        mpTexture = nullptr;
    }
}
WEAK void CSprite2d::InitPerFrame() { cntInitPerFrame++; }
WEAK void CSprite2d::DrawRect(CRect const& rect, CRGBA const& colour) {
    cntDrawRect++;
    lastDrawRectRect = rect;
    lastDrawColour = colour;
}
WEAK void CSprite2d::Draw(CRect const& rect, CRGBA const&) {
    cntDraw++;
    lastDrawRect2 = rect;
    lastDrawThis = this;
}
WEAK void CSprite2d::DrawBarChart(float x, float y, uint16 width,
                                  uint8 height, float percentage,
                                  int8 progressAdd, uint8 drawPercentage,
                                  uint8 drawBorder, CRGBA colour1,
                                  CRGBA colour2) {
    cntBarChart++;
    barX = x;
    barY = y;
    barW = width;
    barH = height;
    barPct = percentage;
    barProgress = progressAdd;
    barDrawPct = drawPercentage;
    barBorder = drawBorder;
    barColour1 = colour1;
    barColour2 = colour2;
}

void stubFileMgrSetDir(const char*) asm("_ZN8CFileMgr6SetDirEPKc");
WEAK void stubFileMgrSetDir(const char* dir) {
    cntSetDir++;
    lastSetDir = dir;
}
int32 stubTxdAddSlot(const char*, const char*, bool)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
WEAK int32 stubTxdAddSlot(const char* name, const char* db, bool) {
    cntAddSlot++;
    lastAddSlotName = name;
    lastAddSlotDb = db;
    return 7;
}
bool stubTxdLoad(int32, const char*) asm("_ZN9CTxdStore7LoadTxdEiPKc");
WEAK bool stubTxdLoad(int32 slot, const char* name) {
    cntLoadTxd++;
    CHECK(slot == 7);
    lastLoadTxdName = name;
    return true;
}
void stubTxdAddRef(int32) asm("_ZN9CTxdStore6AddRefEi");
WEAK void stubTxdAddRef(int32) { cntAddRef++; }
void stubTxdPush() asm("_ZN9CTxdStore14PushCurrentTxdEv");
WEAK void stubTxdPush() { cntPush++; }
void stubTxdPop() asm("_ZN9CTxdStore13PopCurrentTxdEv");
WEAK void stubTxdPop() { cntPop++; }
void stubTxdSetCurrent(int32, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
WEAK void stubTxdSetCurrent(int32 slot, const char* db) {
    cntSetCurrent++;
    CHECK(slot == 7);
    CHECK(db == nullptr);
}
int32 stubTxdFindSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
WEAK int32 stubTxdFindSlot(const char* name) {
    cntFindSlot++;
    lastFindSlotName = name;
    return g_txdSlot;
}
void stubTxdRemove(int32) asm("_ZN9CTxdStore9RemoveTxdEi");
WEAK void stubTxdRemove(int32) { cntRemoveTxd++; }
void stubTxdRemoveSlot(int32) asm("_ZN9CTxdStore13RemoveTxdSlotEi");
WEAK void stubTxdRemoveSlot(int32) { cntRemoveSlot++; }
void* stubTexDbGet(const char*)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
WEAK void* stubTexDbGet(const char* name) {
    cntGetDb++;
    lastDbName = name;
    return (void*)0x1234;
}
void stubTexDbRegister(void*) asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
WEAK void stubTexDbRegister(void* db) {
    cntRegister++;
    CHECK(db == (void*)0x1234);
}
void stubTexDbUnregister(void*)
    asm("_ZN22TextureDatabaseRuntime10UnregisterEPS_");
WEAK void stubTexDbUnregister(void*) { cntUnregister++; }
void stubDrawTitleSafeArea() asm("_ZN7CWidget17DrawTitleSafeAreaEv");
WEAK void stubDrawTitleSafeArea() { cntTitleSafe++; }
void stubServiceLoadingTune(void*, float)
    asm("_ZN12CAudioEngine18ServiceLoadingTuneEf");
WEAK void stubServiceLoadingTune(void*, float volume) {
    cntTune++;
    lastTuneVolume = volume;
}

// ---- helpers ---------------------------------------------------------------
static void Reset() {
    LS::m_bActive = false;
    LS::m_bWantToPause = false;
    LS::m_bPaused = false;
    LS::m_bForceShutdown = false;
    LS::m_aSplashes[0].mpTexture = nullptr;
    LS::m_aSplashes[1].mpTexture = nullptr;
    LS::m_currDisplayedSplash = -1;
    LS::m_bFading = false;
    LS::m_bLegalScreen = false;
    LS::m_bFadeInNextSplashFromBlack = false;
    LS::m_bFadeOutCurrSplashToBlack = false;
    LS::m_FadeAlpha = 0;
    LS::m_StartFadeTime = 0;
    LS::m_ClockTimeOnPause = 0;
    LS::m_PauseTime = 0;
    LS::m_PercentLoaded = 0;
    LS::m_TimeStartedLoading = 0;
    LS::m_TimeBarAppeared = 0;
    LS::m_LoadingGxtMsg1[0] = 0;
    LS::m_LoadingGxtMsg2[0] = 0;
    LS::m_PopUpMessage[0] = 0;
    LS::m_bSignalDelete = false;
    LS::m_bReadyToDelete = false;
    LS::m_numChunksLoaded = -1;
    LS::m_nChunksToLoad = 140;
    LS::m_chunkBarAppeared = -1;
    LS::m_timeSinceLastScreen = 0;

    g_timerMs = 0;
    g_cameraOk = true;
    g_txdSlot = 3;
    cntBegin = cntEnd = cntShow = cntDefined = cntDropAlt = 0;
    cntGamma = cntRenderState = cntSetDir = 0;
    cntAddSlot = cntLoadTxd = cntAddRef = cntPush = cntPop = 0;
    cntSetCurrent = cntFindSlot = cntRemoveTxd = cntRemoveSlot = 0;
    cntGetDb = cntRegister = cntUnregister = 0;
    cntGetRGBA = cntTitleSafe = cntTune = 0;
    cntInitPerFrame = cntDrawRect = cntDraw = cntDelete = 0;
    cntSetTexture = cntBarChart = 0;
    stubRsGlobal.maximumWidth = 1920;
    stubRsGlobal.maximumHeight = 1080;
    *reinterpret_cast<void**>(stubScene + 8) = (void*)0x5678;
    std::srand(42);
}

static void GiveSplashTexture(int idx, const char* name) {
    RwTexture* tex = &g_fakeTextures[g_fakeTexIdx++ & 3];
    std::strncpy(tex->name, name, sizeof(tex->name) - 1);
    LS::m_aSplashes[idx].mpTexture = tex;
}

int main() {
    // Init / GetClockTime / Continue / SetChunksToLoad / Pause
    Reset();
    g_timerMs = 8000;
    LS::Init(true, true); // dont_reload: no LoadSplashes
    CHECK(LS::m_bActive);
    CHECK(LS::m_currDisplayedSplash == -1);
    CHECK_F(LS::m_timeSinceLastScreen, 8.0f);
    CHECK(cntAddSlot == 0);
    CHECK(!LS::m_bLegalScreen); // quirk: argument not stored
    LS::Init(false, false);     // already active: no-op
    CHECK(cntAddSlot == 0);
    LS::m_PauseTime = 4.0f;
    CHECK_F(LS::GetClockTime(false), 4.0f);
    CHECK_F(LS::GetClockTime(true), 8.0f);
    LS::m_bWantToPause = true;
    LS::m_bPaused = true;
    LS::m_ClockTimeOnPause = 5.0f;
    LS::m_PauseTime = 1.0f;
    LS::Continue();
    CHECK(!LS::m_bWantToPause && !LS::m_bPaused);
    CHECK_F(LS::m_PauseTime, 4.0f); // 1 + 8 - 5
    LS::SetChunksToLoad(10, false);
    CHECK(LS::m_nChunksToLoad == 150);
    LS::SetChunksToLoad(10, true);
    CHECK(LS::m_nChunksToLoad == 10);
    LS::Pause(); // empty, must not crash or change state
    CHECK(LS::m_bActive);
    LS::m_bActive = false;
    LS::m_bPaused = true;
    LS::Continue(); // inactive: no-op
    CHECK(LS::m_bPaused);

    // LoadSplashes: random pick path
    Reset();
    LS::LoadSplashes(0, 0);
    CHECK(cntSetDir == 2 && lastSetDir.empty());
    CHECK(cntAddSlot == 1 && lastAddSlotName == "loadscs" &&
          lastAddSlotDb == "txd");
    CHECK(cntLoadTxd == 1 && lastLoadTxdName == "loadscs.txd");
    CHECK(cntAddRef == 1 && cntPush == 1 && cntSetCurrent == 1);
    CHECK(cntGetDb == 1 && lastDbName == "menu");
    CHECK(cntRegister == 1 && cntPop == 1 && cntUnregister == 1);
    CHECK(cntSetTexture == 2);
    CHECK(!lastTextureNull);
    CHECK(lastTextureName.rfind("mobilesc", 0) == 0);
    CHECK(LS::m_aSplashes[0].mpTexture == nullptr);
    CHECK(LS::m_aSplashes[1].mpTexture != nullptr);
    CHECK(std::string(LS::m_aSplashes[1].mpTexture->name) ==
          lastTextureName);

    // LoadSplashes: use_splash_id quirk loads nothing
    Reset();
    GiveSplashTexture(1, "mobilesc2");
    RwTexture* before = LS::m_aSplashes[1].mpTexture;
    LS::LoadSplashes(1, 1);
    CHECK(cntSetTexture == 0);
    CHECK(LS::m_aSplashes[1].mpTexture == before);
    LS::LoadSplashes(1, 2);
    CHECK(cntSetTexture == 0);

    // Shutdown
    Reset();
    LS::m_bActive = true;
    GiveSplashTexture(0, "a");
    GiveSplashTexture(1, "b");
    LS::Shutdown(false);
    CHECK(!LS::m_bActive);
    CHECK(cntDelete == 2);
    CHECK(cntFindSlot == 1 && lastFindSlotName == "loadscs");
    CHECK(cntRemoveTxd == 1 && cntRemoveSlot == 1);
    Reset();
    g_txdSlot = -1;
    LS::Shutdown(true); // no textures, no slot: nothing removed
    CHECK(cntDelete == 0 && cntRemoveTxd == 0 && cntRemoveSlot == 0);

    // NewChunkLoaded: percentage before increment
    Reset();
    LS::m_bActive = true;
    LS::m_numChunksLoaded = 70;
    LS::m_nChunksToLoad = 140;
    LS::m_currDisplayedSplash = 1; // 2 would index m_aSplashes OOB
    GiveSplashTexture(1, "mobilesc3");
    LS::NewChunkLoaded();
    CHECK_F(LS::m_PercentLoaded, 49.9995f);
    CHECK(LS::m_numChunksLoaded == 71);
    CHECK(LS::m_chunkBarAppeared == 1);
    CHECK(cntBegin == 1); // DisplayPCScreen ran
    Reset();
    LS::NewChunkLoaded(); // inactive: no-op
    CHECK(cntBegin == 0 && LS::m_numChunksLoaded == -1);

    // DisplayPCScreen loading-bar gating
    Reset();
    GiveSplashTexture(1, "mobilesc3");
    LS::m_currDisplayedSplash = 1;
    LS::m_bFading = true;
    LS::DisplayPCScreen();
    CHECK(cntBegin == 1 && cntEnd == 1 && cntShow == 1);
    CHECK(cntDefined == 1 && cntDropAlt == 1);
    CHECK(cntBarChart == 0); // curr==1 while fading: no bar
    LS::m_bFading = false;
    LS::DisplayPCScreen();
    CHECK(cntBarChart == 1);
    LS::m_currDisplayedSplash = 0;
    LS::DisplayPCScreen(); // RenderSplash reloads and sets curr=1,
    CHECK(cntBarChart == 2); // so the bar check after it passes
    CHECK(LS::m_currDisplayedSplash == 1);
    Reset();
    g_cameraOk = false;
    LS::DisplayPCScreen();
    CHECK(cntBegin == 1 && cntEnd == 0 && cntShow == 0);

    // RenderSplash crop branch (16:9, mobilesc3 -> crop 0.5)
    Reset();
    LS::m_currDisplayedSplash = 1;
    GiveSplashTexture(1, "mobilesc3");
    LS::RenderSplash();
    CHECK(cntInitPerFrame == 1 && cntDrawRect == 1 && cntDraw == 1);
    CHECK(lastDrawColour.r == 0 && lastDrawColour.a == 255);
    CHECK_F(lastDrawRectRect.right, 1920.0f);
    CHECK_F(lastDrawRectRect.top, 1080.0f);
    // f = 1080 - 0.75*1920 = -360; bottom = 0.5*f, top = 1080-0.5*f
    CHECK_F(lastDrawRect2.left, 0.0f);
    CHECK_F(lastDrawRect2.right, 1920.0f);
    CHECK_F(lastDrawRect2.bottom, -180.0f);
    CHECK_F(lastDrawRect2.top, 1260.0f);
    CHECK(lastDrawThis == &LS::m_aSplashes[1]);
    CHECK(cntGamma == 1 && lastGamma == 0);
    // ready to delete: splash itself not drawn
    LS::m_bReadyToDelete = true;
    LS::RenderSplash();
    CHECK(cntDraw == 1 && cntDrawRect == 2);

    // RenderSplash narrow aspect: horizontal letterbox branch
    Reset();
    stubRsGlobal.maximumWidth = 720;
    stubRsGlobal.maximumHeight = 1280;
    LS::m_currDisplayedSplash = 1;
    GiveSplashTexture(1, "mobilesc3");
    LS::RenderSplash();
    CHECK_F(lastDrawRect2.left, 360.0f - 2560.0f / 3.0f);
    CHECK_F(lastDrawRect2.right, 360.0f + 2560.0f / 3.0f);
    CHECK_F(lastDrawRect2.top, 1280.0f);
    CHECK_F(lastDrawRect2.bottom, 0.0f);

    // RenderSplash unknown splash id: crop 0.5 fallback
    Reset();
    LS::m_currDisplayedSplash = 1;
    GiveSplashTexture(1, "somethingelse");
    LS::RenderSplash();
    CHECK_F(lastDrawRect2.bottom, -180.0f);

    // DoPCTitleFadeIn / FadeOut
    Reset();
    GiveSplashTexture(1, "mobilesc3");
    LS::m_currDisplayedSplash = 5;
    LS::DoPCTitleFadeIn();
    CHECK(cntBegin == 51);
    CHECK(LS::m_currDisplayedSplash == 1); // reloaded on first frame
    CHECK(LS::m_FadeAlpha == 255 && !LS::m_bFading);
    CHECK(LS::m_bFadeInNextSplashFromBlack);
    Reset();
    GiveSplashTexture(1, "mobilesc3");
    LS::DoPCTitleFadeOut();
    CHECK(cntBegin == 250);
    CHECK(LS::m_FadeAlpha == 5);   // quirk
    CHECK(LS::m_bFading);          // quirk: left set
    CHECK(LS::m_bFadeInNextSplashFromBlack);

    // DoPCScreenChange
    Reset();
    GiveSplashTexture(1, "mobilesc3");
    LS::m_currDisplayedSplash = 0;
    LS::DoPCScreenChange(0, 1);
    CHECK(LS::m_currDisplayedSplash == 1);
    CHECK(LS::m_numChunksLoaded == -1 && LS::m_nChunksToLoad == 140);
    CHECK_F(LS::m_PercentLoaded, 0.0f);
    CHECK(LS::m_bActive && !LS::m_bFading);
    CHECK(LS::m_FadeAlpha == 255);
    CHECK(cntBegin == 1 && cntDelete == 0);
    Reset();
    GiveSplashTexture(0, "a");
    GiveSplashTexture(1, "mobilesc3");
    LS::m_currDisplayedSplash = 1;
    LS::m_numChunksLoaded = 42;
    LS::DoPCScreenChange(1, 0);
    CHECK(!LS::m_bActive);
    CHECK(LS::m_bFadeOutCurrSplashToBlack);
    CHECK(LS::m_numChunksLoaded == 42); // untouched on last-one path
    CHECK(cntDelete == 2 && cntRemoveTxd == 1 && cntRemoveSlot == 1);

    // RenderLoadingBar
    Reset();
    LS::m_PercentLoaded = 50.0f;
    g_timerMs = 3000;
    LS::RenderLoadingBar();
    CHECK(cntGetRGBA == 3 && cntTitleSafe == 1 && cntBarChart == 1);
    CHECK_F(barX, 1080.0f / 448.0f * 10.0f);
    CHECK_F(barY, 1046.25f);
    CHECK(barW == 1871 && barH == 24);
    CHECK_F(barPct, 50.0f);
    CHECK(barProgress == 0 && barDrawPct == 0 && barBorder == 1);
    CHECK(barColour1.r == 10 && barColour1.g == 20 &&
          barColour1.b == 30 && barColour1.a == 255);
    CHECK(barColour2.r == 0 && barColour2.a == 0);
    CHECK_F(LS::m_TimeBarAppeared, 3.0f);
    Reset();
    LS::m_PercentLoaded = 101.0f;
    LS::RenderLoadingBar();
    CHECK(cntBarChart == 0 && cntGetRGBA == 3 && cntTitleSafe == 1);
    Reset();
    LS::m_PercentLoaded = 50.0f;
    LS::m_bLegalScreen = true;
    LS::RenderLoadingBar();
    CHECK(cntBarChart == 0);

    // DisplayNextSplash guards
    Reset();
    GiveSplashTexture(1, "mobilesc3");
    LS::m_currDisplayedSplash = 1;
    LS::DisplayNextSplash();
    CHECK(cntBegin == 0 && LS::m_currDisplayedSplash == 1);
    LS::m_currDisplayedSplash = 0;
    LS::m_bFading = true;
    LS::DisplayNextSplash();
    CHECK(cntBegin == 0 && LS::m_currDisplayedSplash == 0);
    LS::m_bFading = false;
    LS::DisplayNextSplash();
    // RenderSplash bumps 0->1, then DisplayNextSplash increments.
    CHECK(cntBegin == 1 && LS::m_currDisplayedSplash == 2);
    CHECK(LS::m_FadeAlpha == 255);

    // DisplayMessage / SetLoadingBarMsg
    Reset();
    LS::DisplayMessage("hi");
    CHECK(std::string(LS::m_PopUpMessage) == "hi");
    LS::SetLoadingBarMsg("AB", nullptr);
    CHECK(LS::m_LoadingGxtMsg1[0] == 'A' &&
          LS::m_LoadingGxtMsg1[1] == 'B' &&
          LS::m_LoadingGxtMsg1[2] == 0);
    CHECK(LS::m_LoadingGxtMsg2[0] == 0);
    LS::SetLoadingBarMsg(nullptr, "C");
    CHECK(LS::m_LoadingGxtMsg1[0] == 0);
    CHECK(LS::m_LoadingGxtMsg2[0] == 'C');

    // Update: time-based percentage
    Reset();
    LS::m_bReadyToDelete = true;
    LS::m_TimeBarAppeared = 10.0f;
    LS::m_TimeStartedLoading = 0.0f;
    g_timerMs = 19000;
    LS::Update();
    CHECK_F(LS::m_PercentLoaded, 900.0f / 26.0f);
    CHECK(LS::m_FadeAlpha == 255); // not fading
    CHECK(cntTune == 1);
    CHECK_F(lastTuneVolume, 1.0f);

    // Update: signal delete starts the fade-out
    Reset();
    LS::m_bSignalDelete = true;
    LS::m_PercentLoaded = 100.0f;
    g_timerMs = 2000;
    LS::Update();
    CHECK(LS::m_bReadyToDelete && LS::m_bFadeOutCurrSplashToBlack);
    CHECK(LS::m_bFading);
    CHECK_F(LS::m_StartFadeTime, 2.0f);
    CHECK(LS::m_FadeAlpha == 0); // fadeTime 0
    CHECK_F(lastTuneVolume, 1.0f); // (255-0)/255

    // Update: mid-fade alpha + fade-in volume
    Reset();
    LS::m_bReadyToDelete = true;
    LS::m_bFading = true;
    LS::m_bFadeInNextSplashFromBlack = true;
    LS::m_currDisplayedSplash = 1;
    LS::m_StartFadeTime = 0.0f;
    g_timerMs = 300; // fadeTime 0.3 of 0.6 duration
    LS::Update();
    CHECK(LS::m_bFading);
    CHECK(LS::m_FadeAlpha == 127); // (int)(0.5*255)
    CHECK_F(lastTuneVolume, 127.0f / 255.0f);

    // Update: fade finished on the legal screen
    Reset();
    GiveSplashTexture(1, "mobilesc3");
    LS::m_bReadyToDelete = true;
    LS::m_bFading = true;
    LS::m_bLegalScreen = true;
    LS::m_bFadeOutCurrSplashToBlack = true;
    LS::m_currDisplayedSplash = 1;
    g_timerMs = 1000; // fadeTime 1 > 0.6
    LS::Update();
    CHECK(!LS::m_bFading && LS::m_FadeAlpha == 255);
    CHECK(!LS::m_bLegalScreen && !LS::m_bFadeOutCurrSplashToBlack);
    CHECK(LS::m_bFadeInNextSplashFromBlack);
    CHECK(cntTune == 1);
    CHECK_F(lastTuneVolume, 1.0f);

    // Update: legal screen timeout advances splash, no tune
    Reset();
    GiveSplashTexture(1, "mobilesc3");
    LS::m_bLegalScreen = true;
    LS::m_currDisplayedSplash = 0;
    g_timerMs = 6000; // 6 > 5.5
    LS::Update();
    CHECK(LS::m_currDisplayedSplash == 2); // 0->1 in RenderSplash, +1
    CHECK(cntTune == 0); // legal screen returns early

    // StartFading
    Reset();
    g_timerMs = 1500;
    LS::m_PauseTime = 0.5f;
    LS::StartFading();
    CHECK(LS::m_bFading && LS::m_FadeAlpha == 0);
    CHECK_F(LS::m_StartFadeTime, 1.0f);

    if (failures == 0)
        std::printf("test_loading_screen: all checks passed\n");
    return failures ? 1 : 0;
}
