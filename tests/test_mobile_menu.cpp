// Host tests for MobileMenu (source/game/HUD/MobileMenu.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_mobile_menu.cpp source/game/HUD/MobileMenu.cpp
//       -o /tmp/test_mobile_menu
// Stubs for already-reversed classes (CSprite2d, CFont, CTimer,
// CPad, CHID, CAudioEngine, CWidget) are weak; the rest are
// strong test doubles. No libc/std/new/delete/vtable stubs.
#include "../source/game/HUD/MobileMenu.h"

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

// ---- stub state ------------------------------------------------------------
static int cntRenderState, cntPrimitive, cntGainedFocus, cntDeleted;
static int cntSwitchOff, cntSwitchOn, cntLoadTex, cntDestroyTex;
static int cntAddItem, cntPopulateSaves, cntReportEvent, lastReportEvent;
static int cntFontBuffer, cntTitleSafe, cntMapRender, cntMapUpdate;
static bool stubPlaying = true, stubEscape = false, stubAmazon = false;
static bool stubBack = false, stubHIDReleased = false;
static double stubTime = 100.0;
static uint32 stubTimeMS = 1000;
static int32 stubPointerX = 960, stubPointerY = 540, stubButton = 0;
static std::string stubLastTex, stubLastCommand;
static RwTexture stubTextures[8];
static int stubTexIndex = 0;

// ---- globals ---------------------------------------------------------------
alignas(16) uint8 stubRsGlobal[0x20] asm("RsGlobal");
RwOpenGLVertex stubMaVertices[8] asm("maVertices");
float stubMapModeOpacity asm("mapModeOpacity");
int32 stubLastDevice asm("lastDevice");
int32 stubSkipFrame asm("skipFrame");
int32 stubGameToSkip asm("GameToSKip");
int32 stubAllowMissionReplay asm("AllowMissionReplay");
alignas(16) uint8 stubAudioEngine[0x100] asm("AudioEngine");
void* stubAdjustableHud asm("_ZN14CAdjustableHUD11m_pInstanceE");
bool stubCutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE");
bool stubCutsceneProcessing asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
void* stubTouchWidgets[512] asm("_ZN15CTouchInterface10m_pWidgetsE");
int32 stubEntryExitState asm("_ZN17CEntryExitManager17ms_exitEnterStateE");

// Fake vtables: every slot points at a benign stub; slot 1 (D0)
// frees, GainedFocus counts. Address point is +0x10 (index 2).
static void FakeDelete(void* p) { cntDeleted++; operator delete(p); }
static void FakeGainedFocus(void*) { cntGainedFocus++; }
static bool FakeTrue(void*) { return true; }
static void FakeNoop(void*) {}
static void* fakeVtableSlots[32];
#define FAKE_VTABLE(name, sym)                                             \
    alignas(16) void* name[32] asm(sym)
FAKE_VTABLE(vtblMainMenu, "_ZTV14MainMenuScreen");
FAKE_VTABLE(vtblSaveSelect, "_ZTV16SaveSelectScreen");
FAKE_VTABLE(vtblSave, "_ZTV10SaveScreen");
FAKE_VTABLE(vtblSaveSelection, "_ZTVN10SaveScreen19SaveScreenSelectionE");
FAKE_VTABLE(vtblYesNo, "_ZTV11YesNoScreen");
FAKE_VTABLE(vtblActionSelection, "_ZTVN12SelectScreen15ActionSelectionE");
FAKE_VTABLE(vtblOk, "_ZTV8OkScreen");
static void InitFakeVtables() {
    for (int i = 0; i < 32; i++)
        fakeVtableSlots[i] = reinterpret_cast<void*>(&FakeNoop);
    // index: 2=D2 3=D0 4=Update 5=Render 6=GainedFocus ... 13=IsFlow
    fakeVtableSlots[3] = reinterpret_cast<void*>(&FakeDelete);
    fakeVtableSlots[6] = reinterpret_cast<void*>(&FakeGainedFocus);
    fakeVtableSlots[13] = reinterpret_cast<void*>(&FakeTrue);
    void** tables[] = {vtblMainMenu, vtblSaveSelect, vtblSave,
                       vtblSaveSelection, vtblYesNo,
                       vtblActionSelection, vtblOk};
    for (void** t : tables)
        std::memcpy(t, fakeVtableSlots, sizeof(fakeVtableSlots));
}
#define FAKE_FUNC(name, sym)                                               \
    extern "C" void name(void*) asm(sym);                                  \
    extern "C" void name(void*) {}
FAKE_FUNC(FnRetry, "_Z24Menu_RetryMissionWrappedPv")
FAKE_FUNC(FnDontRetry, "_Z21Menu_DontRetryMissionPv")
FAKE_FUNC(FnNo, "_ZN11YesNoScreen6NoFuncEP12SelectScreeni")
FAKE_FUNC(FnYes, "_ZN11YesNoScreen7YesFuncEP12SelectScreeni")
FAKE_FUNC(FnOk, "_ZN8OkScreen6OkFuncEP12SelectScreeni")
FAKE_FUNC(FnLoadFailedOK, "_Z17Menu_LoadFailedOKPv")
FAKE_FUNC(FnSaveFailedOK, "_Z17Menu_SaveFailedOKPv")
FAKE_FUNC(FnRateGame, "_Z13Menu_RateGamePv")

// ---- CRGBA / MenuScreen (not reversed yet: strong doubles) -----------------
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
MenuScreen::MenuScreen(bool hasBack_) : arrowTex(nullptr), opacity(1.0f),
                                        hasBack(hasBack_) {}
MenuScreen::~MenuScreen() { cntDeleted++; }
void MenuScreen::Update(float) {}
void MenuScreen::Render(int) {}
void MenuScreen::GainedFocus() { cntGainedFocus++; }
void MenuScreen::SetPreviousScreen(MenuScreen*) {}
bool MenuScreen::IsFlowScreen() { return false; }
bool MenuScreen::IsPauseScreen() { return false; }
bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
void MenuScreen::OnBack() {}
void MenuScreen::DrawBack(bool) {}
bool MenuScreen::IsFlow() { return false; }

struct FakeScreen : MenuScreen {
    bool flow = false;
    int updates = 0, renders = 0;
    FakeScreen() : MenuScreen(true) {}
    void Update(float) override { updates++; }
    void Render(int) override { renders++; }
    bool IsFlow() override { return flow; }
};
struct TestMenu : MobileMenu {
    using MobileMenu::AddScreen;
    using MobileMenu::pendingScreen;
    using MobileMenu::ProcessPending;
    using MobileMenu::RemoveTopScreen;
    using MobileMenu::screenStack;
    RwTexture* BgTex() { return bgTex; }
};

// ---- external function doubles ---------------------------------------------
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
EXT(void, FlowScreenCtor, "_ZN10FlowScreenC2Ebb",
    (void* self, bool, bool)) {
    std::memset(self, 0, 0x78);
    static_cast<MenuScreen*>(self)->opacity = 1.0f;
}
EXT(void, MainMenuAddAllItems, "_ZN14MainMenuScreen11AddAllItemsEv",
    (void*)) {}
EXT(void, DownloadScreenCtor, "_ZN14DownloadScreenC2Ev", (void* self)) {
    std::memset(self, 0, 0x68);
    *static_cast<void**>(self) = vtblMainMenu + 2;
    static_cast<MenuScreen*>(self)->opacity = 1.0f;
}
EXT(void, CharSelectScreenCtor, "_ZN16CharSelectScreenC2EPKcb",
    (void* self, const char*, bool)) {
    std::memset(self, 0, 0x68);
    *static_cast<void**>(self) = vtblMainMenu + 2;
    static_cast<MenuScreen*>(self)->opacity = 1.0f;
    static_cast<MenuScreen*>(self)->hasBack = true;
}
EXT(void, SelectScreenAddItem, "_ZN12SelectScreen7AddItemEPNS_13MenuSelectionE",
    (void*, void* item)) {
    cntAddItem++;
    operator delete(item);
}
EXT(void, MenuPopulateSaves, "_Z18Menu_PopulateSavesb", (bool)) {
    cntPopulateSaves++;
}
EXT(void, CachePlayerControls, "_Z19CachePlayerControlsv", ()) {}
EXT(bool, OSServiceAppCommand, "_Z20OS_ServiceAppCommandPKcS0_",
    (const char* cmd, const char*)) {
    stubLastCommand = cmd;
    return stubAmazon;
}
EXT(bool, MenuIsPlayingGame, "_Z18Menu_IsPlayingGameb", (bool)) {
    return stubPlaying;
}
EXT(void, MenuSwitchOffToGame, "_Z20Menu_SwitchOffToGamev", ()) {
    cntSwitchOff++;
}
EXT(void, MenuSwitchOnFromGame, "_Z21Menu_SwitchOnFromGamev", ()) {
    cntSwitchOn++;
}
EXT(void, MenuMapRender, "_Z14Menu_MapRenderv", ()) { cntMapRender++; }
EXT(void, MenuMapUpdate, "_Z14Menu_MapUpdatef", (float)) { cntMapUpdate++; }
EXT(void, MenuMapInitPause, "_Z17Menu_MapInitPausev", ()) {}
EXT(bool, NeedsAmazonDownload, "_Z19NeedsAmazonDownloadv", ()) {
    return false;
}
EXT(bool, BackPressed, "_Z11BackPressedv", ()) { return stubBack; }
EXT(bool, LeftPressed, "_Z11LeftPressedv", ()) { return false; }
EXT(bool, RightPressed, "_Z12RightPressedv", ()) { return false; }
EXT(bool, UpPressed, "_Z9UpPressedv", ()) { return false; }
EXT(bool, DownPressed, "_Z11DownPressedv", ()) { return false; }
EXT(bool, EmuIsAlt, "_Z21emu_IsAltRenderTargetv", ()) { return false; }
EXT(void, EmuFlushAlt, "_Z24emu_FlushAltRenderTargetv", ()) {}
EXT(void, DefinedState2d, "_Z14DefinedState2dv", ()) {}
EXT(int32, RwRenderStateSet, "_Z16RwRenderStateSet13RwRenderStatePv",
    (int32, void*)) {
    cntRenderState++;
    return 0;
}
EXT(void, RwPrimitive,
    "_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi",
    (int32, RwOpenGLVertex*, int32)) {
    cntPrimitive++;
}
EXT(void, RwTextureDestroy, "_Z16RwTextureDestroyP9RwTexture",
    (RwTexture*)) {
    cntDestroyTex++;
}
EXT(double, OSTimeAccurate, "_Z15OS_TimeAccuratev", ()) { return stubTime; }
EXT(uint32, OSTimeMS, "_Z9OS_TimeMSv", ()) { return stubTimeMS; }
EXT(int32, OSPointerGetType, "_Z17OS_PointerGetTypei", (int32)) { return 1; }
EXT(void, LIBPointerGetCoordinates, "_Z25LIB_PointerGetCoordinatesiPiS_Pf",
    (int32, int32* x, int32* y, float*)) {
    *x = stubPointerX;
    *y = stubPointerY;
}
EXT(int32, LIBPointerGetButton, "_Z20LIB_PointerGetButtonii",
    (int32, int32)) {
    return stubButton;
}
// Weak: already-reversed classes.
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(void, CFontSetAlphaFade, "_ZN5CFont12SetAlphaFadeEf", (float)) {}
WEXT(void, CFontInitPerFrame, "_ZN5CFont12InitPerFrameEv", ()) {}
WEXT(void, CFontSetBackground, "_ZN5CFont13SetBackgroundEhh",
    (uint8, uint8)) {}
WEXT(void, CFontSetWrapx, "_ZN5CFont8SetWrapxEf", (float)) {}
WEXT(void, CFontSetOrientation, "_ZN5CFont14SetOrientationEh", (uint8)) {}
WEXT(void, CFontSetCentreSize, "_ZN5CFont13SetCentreSizeEf", (float)) {}
WEXT(void, CFontSetProportional, "_ZN5CFont15SetProportionalEh", (uint8)) {}
WEXT(void, CFontRenderFontBuffer, "_ZN5CFont16RenderFontBufferEv", ()) {
    cntFontBuffer++;
}
WEXT(void, CSprite2dInitPerFrame, "_ZN9CSprite2d12InitPerFrameEv", ()) {}
WEXT(void, CWidgetDrawTitleSafeArea, "_ZN7CWidget17DrawTitleSafeAreaEv",
    ()) {
    cntTitleSafe++;
}
WEXT(bool, CHIDIsReleased, "_ZN4CHID10IsReleasedE10HIDMapping", (int32)) {
    return stubHIDReleased;
}
WEXT(bool, CHIDIsReleasedPositive, "_ZN4CHID18IsReleasedPositiveE10HIDMapping",
    (int32)) {
    return false;
}
WEXT(void, CHIDCheckForInputChange, "_ZN4CHID19CheckForInputChangeEv",
    ()) {}
WEXT(void*, CPadGetPad, "_ZN4CPad6GetPadEi", (int32)) { return nullptr; }
WEXT(bool, CPadGetEscapeJustDown, "_ZN4CPad17GetEscapeJustDownEv", (void*)) {
    return stubEscape;
}
EXT(void, CCutsceneSkip, "_ZN12CCutsceneMgr12SkipCutsceneEv", ()) {}
EXT(void, CCutsceneDelete, "_ZN12CCutsceneMgr18DeleteCutsceneDataEv",
    ()) {}
WEXT(void, CAudioReport, "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
    (void*, int32 ev, float, float)) {
    cntReportEvent++;
    lastReportEvent = ev;
}
WEXT(void, CAudioService, "_ZN12CAudioEngine7ServiceEv", (void*)) {}
EXT(void*, TexDbGetDatabase, "_ZN22TextureDatabaseRuntime11GetDatabaseEPKc",
    (const char*)) {
    return nullptr;
}
EXT(RwTexture*, TexDbGetTexture, "_ZN22TextureDatabaseRuntime10GetTextureEPKc",
    (const char* name)) {
    cntLoadTex++;
    stubLastTex = name;
    RwTexture* tex = &stubTextures[stubTexIndex++ % 8];
    tex->raster = nullptr;
    tex->refCount = 0;
    return tex;
}
EXT(void, TexDbRegister, "_ZN22TextureDatabaseRuntime8RegisterEPS_",
    (void*)) {}
EXT(void, TexDbUnregister, "_ZN22TextureDatabaseRuntime10UnregisterEPS_",
    (void*)) {}
EXT(void, TexDbUpdateStreaming, "_ZN22TextureDatabaseRuntime15UpdateStreamingEfb",
    (float, bool)) {}
WEXT(void, CTimerStartUserPause, "_ZN6CTimer14StartUserPauseEv", ()) {}
WEXT(void, CTimerEndUserPause, "_ZN6CTimer12EndUserPauseEv", ()) {}
EXT(float, CAdjustableTopArea, "_ZN14CAdjustableHUD16GetTopAreaHeightEv",
    (void*)) {
    return 10.0f;
}
EXT(void, CAdjustableDraw, "_ZN14CAdjustableHUD4DrawEv", (void*)) {}
EXT(void, CAdjustableUpdate, "_ZN14CAdjustableHUD6UpdateEv", (void*)) {}

int main() {
    InitFakeVtables();
    *reinterpret_cast<int32*>(stubRsGlobal + 8) = 1920;
    *reinterpret_cast<int32*>(stubRsGlobal + 0xC) = 1080;
    std::srand(12345);

    // Ctor defaults (TERAMATI).
    {
        TestMenu menu;
        CHECK(menu.pointerMode);
        CHECK(!menu.WantsToLoad && !menu.isMapMode);
        CHECK_F(menu.NEW_MAP_SCALE, 1100.0f); // pair store +0x78
        CHECK_F(menu.MAP_OFFSET_X, 320.0f);   // (TERAMATI 0x355DD8)
        CHECK_F(menu.MAP_OFFSET_Y, 224.0f);
        CHECK(menu.waypoint_blip == 0 && menu.m_WantsToRestartGame == 0);
        CHECK(menu.screenStack.numEntries == 0);
        CHECK(menu.pendingScreen == nullptr);
        CHECK(!menu.IsMainMenuScreen());
    }
    // CalcBGUVSize / ClampBGCoords / Initialize quirk.
    {
        TestMenu menu;
        CVector2D uv = menu.CalcBGUVSize();
        CHECK_F(uv.x, 1920.0f * 0.4f / 1080.0f);
        CHECK_F(uv.y, 0.4f);
        menu.bgUVSize = uv;
        CVector2D c(0.9f, 0.9f);
        menu.ClampBGCoords(c);
        CHECK_F(c.x, 1.0f - uv.x);
        CHECK_F(c.y, 0.6f);
        CVector2D low(-1.0f, -1.0f);
        menu.ClampBGCoords(low); // lower edge not clamped
        CHECK_F(low.x, -1.0f);
        menu.Initialize();
        // bgTargetCoords is the accepted random candidate
        // (str d0, [x19, #8] at 0x355CA8), within the UV box.
        CHECK(menu.bgTargetCoords.x >= 0.0f &&
              menu.bgTargetCoords.x <= 1.0f);
        CHECK(menu.bgTargetCoords.y >= 0.0f &&
              menu.bgTargetCoords.y <= 1.0f);
        CHECK(menu.bgStartCoords.x >= 0.0f && menu.bgStartCoords.x <= 1.0f);
    }
    // Screen stack: add / pending / remove / pop-all.
    {
        TestMenu menu;
        auto* a = new FakeScreen();
        auto* b = new FakeScreen();
        menu.AddScreen(a, true);
        CHECK(menu.screenStack.numEntries == 1);
        CHECK(menu.IsMainMenuScreen());
        CHECK(cntGainedFocus >= 1);
        menu.AddScreen(b, false);
        CHECK(menu.pendingScreen == b);
        menu.ProcessPending();
        CHECK(menu.screenStack.numEntries == 2);
        CHECK(menu.pendingScreen == nullptr);
        CHECK(!menu.pointerMode); // cleared by ProcessPending
        int deletedBefore = cntDeleted;
        menu.RemoveTopScreen(false, false); // -> pending = a
        CHECK(menu.pendingScreen == a);
        CHECK(menu.screenStack.numEntries == 2);
        menu.ProcessPending(); // pending == stack[n-2]: delete top
        CHECK(menu.screenStack.numEntries == 1);
        CHECK(cntDeleted == deletedBefore + 1);
        int switchBefore = cntSwitchOff;
        menu.PopAllScreens(); // last removal runs Exit tail
        CHECK(menu.screenStack.numEntries == 0);
        CHECK(cntSwitchOff == switchBefore + 1);
        CHECK(stubSkipFrame == 2);
    }
    // DrawQuad / DrawSprite vertex layout.
    {
        CRGBA colours[4] = {CRGBA(1, 2, 3, 4), CRGBA(5, 6, 7, 8),
                            CRGBA(9, 10, 11, 12), CRGBA(13, 14, 15, 16)};
        MobileMenu::DrawQuad(CVector2D(10, 20), CVector2D(110, 220),
                             colours);
        CHECK_F(stubMaVertices[0].x, 10);
        CHECK_F(stubMaVertices[1].x, 110);
        CHECK_F(stubMaVertices[1].y, 20);
        CHECK_F(stubMaVertices[2].y, 220);
        CHECK(stubMaVertices[3].r == 13 && stubMaVertices[3].a == 16);
        CHECK_F(stubMaVertices[3].s, 1.0f);
        CHECK_F(stubMaVertices[3].t, 1.0f);
        RwTexture tex{};
        tex.raster = nullptr;
        MobileMenu::DrawSprite(&tex, CRGBA(9, 9, 9, 255),
                               CVector2D(0, 0), CVector2D(4, 4),
                               CVector2D(0.25f, 0.5f),
                               CVector2D(0.75f, 1.0f));
        CHECK_F(stubMaVertices[0].s, 0.25f);
        CHECK_F(stubMaVertices[1].s, 0.75f);
        CHECK_F(stubMaVertices[2].t, 1.0f);
    }
    // Load / Unload textures + pointer coords.
    {
        TestMenu menu;
        menu.Load();
        CHECK(cntLoadTex == 6);
        CHECK(stubLastTex == "menu_adjback2");
        CHECK(menu.BgTex() != nullptr && menu.BgTex()->refCount == 1);
        CHECK(stubLastCommand == "resetinput");
        // px=960,W=1920,H=1080 -> (480*960-240*1920)/1080+320 = 320
        CHECK_F(menu.pointerCoords[0].x, 320.0f);
        CHECK_F(menu.pointerCoords[0].y, 240.0f);
        int destroyBefore = cntDestroyTex;
        menu.Unload();
        CHECK(cntDestroyTex == destroyBefore + 6);
        CHECK(menu.BgTex() == nullptr);
    }
    // InitForTitle -> pending main menu; Update processes it.
    {
        TestMenu menu;
        menu.InitForTitle();
        CHECK(menu.pendingScreen != nullptr);
        stubTime += 0.016;
        menu.Update();
        CHECK(menu.screenStack.numEntries == 1);
        CHECK(menu.pendingScreen == nullptr);
        menu.Exit();
        CHECK(menu.screenStack.numEntries == 0);
    }
    // UpdateDownload progress + finish.
    {
        TestMenu menu;
        menu.InitForDownload();
        stubTime += 0.016;
        menu.Update(); // pending -> stack
        CHECK(menu.screenStack.numEntries == 1);
        menu.UpdateDownload(42, false);
        int32 progress = *reinterpret_cast<int32*>(
            reinterpret_cast<uint8*>(menu.screenStack.dataPtr[0]) + 0x60);
        CHECK(progress == 42);
        menu.UpdateDownload(100, true);
        CHECK(menu.screenStack.numEntries == 1); // main menu pushed
        menu.Exit();
    }
    // Render: empty is a no-op; bg path draws sprite + quad + screen.
    {
        TestMenu menu;
        int primBefore = cntPrimitive;
        menu.Render();
        CHECK(cntPrimitive == primBefore);
        auto* screen = new FakeScreen();
        menu.AddScreen(screen, true);
        menu.Load();
        menu.bgUVSize = CVector2D(0.5f, 0.4f);
        menu.bgCurCoords = CVector2D(0.1f, 0.1f);
        menu.bgStartCoords = CVector2D(0.1f, 0.1f);
        menu.bgTargetCoords = CVector2D(0.1f, 0.1f);
        int fontBefore = cntFontBuffer;
        menu.Render();
        CHECK(cntPrimitive >= primBefore + 2);
        CHECK(screen->renders == 1);
        CHECK(cntFontBuffer == fontBefore + 1);
        CHECK(cntTitleSafe >= 1);
        menu.Exit();
    }
    // InitForSave / Retry / Nag / LoadFailed item counts.
    {
        TestMenu menu;
        stubGameToSkip = 5;
        int itemsBefore = cntAddItem;
        menu.InitForSave();
        CHECK(cntAddItem == itemsBefore + 3); // 8 - 5 slots
        CHECK(cntPopulateSaves >= 1);
        menu.ProcessPending();
        menu.Exit();
        itemsBefore = cntAddItem;
        menu.InitForRetry();
        CHECK(cntAddItem == itemsBefore + 2);
        menu.ProcessPending();
        menu.Exit();
        stubAmazon = true;
        menu.InitForNag(); // Amazon build: no screen
        CHECK(menu.pendingScreen == nullptr);
        stubAmazon = false;
        menu.InitForNag();
        CHECK(menu.pendingScreen != nullptr);
        menu.ProcessPending();
        menu.Exit();
        menu.LoadFailed();
        CHECK(menu.pendingScreen != nullptr);
        CHECK(!menu.pendingScreen->hasBack);
        menu.ProcessPending();
        menu.Exit();
        menu.SaveFailed();
        CHECK(menu.pendingScreen != nullptr);
        menu.ProcessPending();
        menu.Exit();
    }
    // Update with no menu + escape -> InitForPause.
    {
        TestMenu menu;
        stubEscape = true;
        int switchBefore = cntSwitchOn;
        menu.Update();
        CHECK(cntSwitchOn == switchBefore + 1);
        CHECK(menu.pendingScreen != nullptr);
        stubEscape = false;
        menu.ProcessPending();
        menu.Exit();
    }
    if (failures == 0)
        std::printf("test_mobile_menu: all checks passed\n");
    return failures ? 1 : 0;
}
