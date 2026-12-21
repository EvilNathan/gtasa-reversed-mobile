// MobileMenu — FrontEnd/MobileMenu.cpp (+ InitGameVars from
// MobileMenuImpl.cpp). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - Initialize/Update bg re-randomise: bgTargetCoords is the
//   candidate that passed the distance test (TERAMATI r16
//   device A/B: Initialize on a zeroed self writes
//   bgTargetCoords.x, orig byte @8 = 0x11 vs reversed 0x00
//   when the candidate was discarded).
// - Render/Update read InitializedForSignOut and (in Update's
//   tap test) pointerState/pointerPress from the global
//   gMobileMenu, not from `this`.
// - Render: when CAdjustableHUD::m_pInstance is set, the top
//   screen, font buffer and title-safe area are not drawn.
// - UpdateDownload writes the progress int at +0x60 of
//   screenStack[0] (the DownloadScreen) with no bounds check.
// - Load/Unload call TextureDatabaseRuntime::UpdateStreaming
//   with (0.01f, true); Load bumps each texture refCount (+0x64)
//   by hand instead of calling RwTextureAddRef.
// - RemoveTopScreen's empty-stack tail duplicates Exit()'s
//   body (Unload + delete-all + switch-off) instead of calling
//   it; Exit() itself does not clear pendingScreen's screen.
#include "MobileMenu.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {

// ---- external types (minimal, asm-labelled to original symbols) ----
struct FlowScreenRaw { uint8 pad[0x78]; };
struct MainMenuScreenRaw { uint8 pad[0x78]; };
struct DownloadScreenRaw { uint8 pad[0x68]; };
struct CharSelectScreenRaw { uint8 pad[0x80]; };
struct SelectScreenRaw { uint8 pad[0x68]; };
struct MenuSelectionRaw { uint8 pad[0x20]; };

extern "C" {
void FlowScreenCtor(void* self, bool a, bool b)
    asm("_ZN10FlowScreenC2Ebb");
void MainMenuAddAllItems(void* self)
    asm("_ZN14MainMenuScreen11AddAllItemsEv");
void DownloadScreenCtor(void* self) asm("_ZN14DownloadScreenC2Ev");
void CharSelectScreenCtor(void* self, const char* title, bool a)
    asm("_ZN16CharSelectScreenC2EPKcb");
void SelectScreenAddItem(void* self, void* item)
    asm("_ZN12SelectScreen7AddItemEPNS_13MenuSelectionE");
void MenuPopulateSaves(bool a) asm("_Z18Menu_PopulateSavesb");
void CachePlayerControls() asm("_Z19CachePlayerControlsv");
bool OSServiceAppCommand(const char* cmd, const char* arg)
    asm("_Z20OS_ServiceAppCommandPKcS0_");
bool MenuIsPlayingGame(bool a) asm("_Z18Menu_IsPlayingGameb");
void MenuSwitchOffToGame() asm("_Z20Menu_SwitchOffToGamev");
void MenuSwitchOnFromGame() asm("_Z21Menu_SwitchOnFromGamev");
void MenuMapRender() asm("_Z14Menu_MapRenderv");
void MenuMapUpdate(float dt) asm("_Z14Menu_MapUpdatef");
void MenuMapInitPause() asm("_Z17Menu_MapInitPausev");
bool NeedsAmazonDownload() asm("_Z19NeedsAmazonDownloadv");
bool BackPressed() asm("_Z11BackPressedv");
bool LeftPressed() asm("_Z11LeftPressedv");
bool RightPressed() asm("_Z12RightPressedv");
bool UpPressed() asm("_Z9UpPressedv");
bool DownPressed() asm("_Z11DownPressedv");
bool EmuIsAltRenderTarget() asm("_Z21emu_IsAltRenderTargetv");
void EmuFlushAltRenderTarget() asm("_Z24emu_FlushAltRenderTargetv");
void DefinedState2d() asm("_Z14DefinedState2dv");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void RwIm2DRenderPrimitiveBugfix(int32 type, RwOpenGLVertex* verts,
                                int32 count)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");
void RwTextureDestroy(RwTexture* tex) asm("_Z16RwTextureDestroyP9RwTexture");
double OSTimeAccurate() asm("_Z15OS_TimeAccuratev");
uint32 OSTimeMS() asm("_Z9OS_TimeMSv");
int32 OSPointerGetType(int32 i) asm("_Z17OS_PointerGetTypei");
void LIBPointerGetCoordinates(int32 i, int32* x, int32* y, float* z)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
int32 LIBPointerGetButton(int32 i, int32 button)
    asm("_Z20LIB_PointerGetButtonii");
void CFontSetAlphaFade(float a) asm("_ZN5CFont12SetAlphaFadeEf");
void CFontInitPerFrame() asm("_ZN5CFont12InitPerFrameEv");
void CFontSetBackground(uint8 a, uint8 b) asm("_ZN5CFont13SetBackgroundEhh");
void CFontSetWrapx(float w) asm("_ZN5CFont8SetWrapxEf");
void CFontSetOrientation(uint8 o) asm("_ZN5CFont14SetOrientationEh");
void CFontSetCentreSize(float s) asm("_ZN5CFont13SetCentreSizeEf");
void CFontSetProportional(uint8 p) asm("_ZN5CFont15SetProportionalEh");
void CFontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
void CSprite2dInitPerFrame() asm("_ZN9CSprite2d12InitPerFrameEv");
void CWidgetDrawTitleSafeArea() asm("_ZN7CWidget17DrawTitleSafeAreaEv");
bool CHIDIsReleased(int32 mapping) asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool CHIDIsReleasedPositive(int32 mapping)
    asm("_ZN4CHID18IsReleasedPositiveE10HIDMapping");
void CHIDCheckForInputChange() asm("_ZN4CHID19CheckForInputChangeEv");
void* CPadGetPad(int32 i) asm("_ZN4CPad6GetPadEi");
bool CPadGetEscapeJustDown(void* pad) asm("_ZN4CPad17GetEscapeJustDownEv");
void CCutsceneMgrSkipCutscene() asm("_ZN12CCutsceneMgr12SkipCutsceneEv");
void CCutsceneMgrDeleteCutsceneData()
    asm("_ZN12CCutsceneMgr18DeleteCutsceneDataEv");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 ev,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void CAudioEngineService(void* self) asm("_ZN12CAudioEngine7ServiceEv");
void* TextureDatabaseGetDatabase(const char* name)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
RwTexture* TextureDatabaseGetTexture(const char* name)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");
void TextureDatabaseRegister(void* db)
    asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
void TextureDatabaseUnregister(void* db)
    asm("_ZN22TextureDatabaseRuntime10UnregisterEPS_");
void TextureDatabaseUpdateStreaming(float dt, bool a)
    asm("_ZN22TextureDatabaseRuntime15UpdateStreamingEfb");
void CTimerStartUserPause() asm("_ZN6CTimer14StartUserPauseEv");
void CTimerEndUserPause() asm("_ZN6CTimer12EndUserPauseEv");
float CAdjustableHUDGetTopAreaHeight(void* self)
    asm("_ZN14CAdjustableHUD16GetTopAreaHeightEv");
void CAdjustableHUDDraw(void* self) asm("_ZN14CAdjustableHUD4DrawEv");
void CAdjustableHUDUpdate(void* self) asm("_ZN14CAdjustableHUD6UpdateEv");
} // extern "C"

} // namespace

// Vtables stamped by hand in the original (derived ctor inlined
// into the allocation site); +0x10 is the address point.
extern uint8 vtblMainMenuScreen[] asm("_ZTV14MainMenuScreen");
extern uint8 vtblSaveSelectScreen[] asm("_ZTV16SaveSelectScreen");
extern uint8 vtblSaveScreen[] asm("_ZTV10SaveScreen");
extern uint8 vtblSaveScreenSelection[]
    asm("_ZTVN10SaveScreen19SaveScreenSelectionE");
extern uint8 vtblYesNoScreen[] asm("_ZTV11YesNoScreen");
extern uint8 vtblActionSelection[]
    asm("_ZTVN12SelectScreen15ActionSelectionE");
extern uint8 vtblOkScreen[] asm("_ZTV8OkScreen");

// Function pointers stored into screen/selection objects.
extern uint8 fnMenuRetryMissionWrapped[] asm("_Z24Menu_RetryMissionWrappedPv");
extern uint8 fnMenuDontRetryMission[] asm("_Z21Menu_DontRetryMissionPv");
extern uint8 fnYesNoNoFunc[] asm("_ZN11YesNoScreen6NoFuncEP12SelectScreeni");
extern uint8 fnYesNoYesFunc[] asm("_ZN11YesNoScreen7YesFuncEP12SelectScreeni");
extern uint8 fnOkOkFunc[] asm("_ZN8OkScreen6OkFuncEP12SelectScreeni");
extern uint8 fnMenuLoadFailedOK[] asm("_Z17Menu_LoadFailedOKPv");
extern uint8 fnMenuSaveFailedOK[] asm("_Z17Menu_SaveFailedOKPv");
extern uint8 fnMenuRateGame[] asm("_Z13Menu_RateGamePv");

// Globals. RsGlobal: width at +8, height at +0xC (TERAMATI here;
// Sprite2d.cpp names +0xC maximumWidth — dedupe, see header).
extern uint8 rsGlobalRaw[] asm("RsGlobal");
extern RwOpenGLVertex maVertices[] asm("maVertices"); // 0x8BE868
extern float mapModeOpacity asm("mapModeOpacity");
extern int32 lastDevice asm("lastDevice");
extern int32 skipFrame asm("skipFrame");
extern int32 gameToSkip asm("GameToSKip");
extern int32 allowMissionReplay asm("AllowMissionReplay");
extern uint8 audioEngineRaw[] asm("AudioEngine");
extern void* adjustableHudInstance asm("_ZN14CAdjustableHUD11m_pInstanceE");
extern bool cutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE");
extern bool cutsceneProcessing asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
extern void* touchWidgets[] asm("_ZN15CTouchInterface10m_pWidgetsE");
extern int32 entryExitState asm("_ZN17CEntryExitManager17ms_exitEnterStateE");


namespace {
int32 ScreenWidth() { return *reinterpret_cast<int32*>(rsGlobalRaw + 8); }
int32 ScreenHeight() { return *reinterpret_cast<int32*>(rsGlobalRaw + 0xC); }

// OSArray<MenuScreen*> pushBack, inlined everywhere in the
// original (growth formula TERAMATI).
void PushScreen(OSArray<MenuScreen*>& stack, MenuScreen* screen) {
    if (stack.numAlloced < stack.numEntries + 1) {
        uint32 newCap = 4 * (stack.numEntries + 1) / 3 + 3;
        auto* buf = static_cast<MenuScreen**>(
            std::malloc(newCap * sizeof(MenuScreen*)));
        if (stack.dataPtr) {
            std::memcpy(buf, stack.dataPtr,
                        stack.numEntries * sizeof(MenuScreen*));
            std::free(stack.dataPtr);
        }
        stack.numAlloced = newCap;
        stack.dataPtr = buf;
    }
    stack.dataPtr[stack.numEntries++] = screen;
}

MenuScreen* MakeMainMenuScreen(bool a, bool b) {
    void* mem = operator new(0x78);
    FlowScreenCtor(mem, a, b);
    *reinterpret_cast<uint8**>(mem) = vtblMainMenuScreen + 0x10;
    MainMenuAddAllItems(mem);
    return static_cast<MenuScreen*>(mem);
}

// SelectScreen::ActionSelection item: vtable, text, func, 0.
void AddActionItem(void* screen, const char* text, uint8* func) {
    void* item = operator new(0x20);
    auto** words = static_cast<void**>(item);
    words[0] = vtblActionSelection + 0x10;
    words[1] = const_cast<char*>(text);
    words[2] = func;
    *reinterpret_cast<int32*>(static_cast<uint8*>(item) + 0x18) = 0;
    SelectScreenAddItem(screen, item);
}

void FillQuad(const CVector2D pos[4], const CVector2D uv[4],
              const CRGBA colours[4]) {
    for (int i = 0; i < 4; i++) {
        RwOpenGLVertex& v = maVertices[i];
        v.x = pos[i].x;
        v.y = pos[i].y;
        v.z = 1.0f;
        v.rhw = 1.0f;
        v.r = colours[i].r;
        v.g = colours[i].g;
        v.b = colours[i].b;
        v.a = colours[i].a;
        v.s = uv[i].x;
        v.t = uv[i].y;
    }
    RwIm2DRenderPrimitiveBugfix(4, maVertices, 4);
}

const CVector2D kQuadUV[4] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}};

void DrawRectQuad(CVector2D a, CVector2D b, const CRGBA colours[4]) {
    CVector2D pos[4] = {{a.x, a.y}, {b.x, a.y}, {a.x, b.y}, {b.x, b.y}};
    FillQuad(pos, kQuadUV, colours);
}

float Dist(CVector2D a, CVector2D b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace

MobileMenu gMobileMenu;

// 0x355DA8
MobileMenu::MobileMenu() {
    WantsToLoad = false;
    isMapMode = false;
    screenStack.numAlloced = 0;
    screenStack.numEntries = 0;
    screenStack.dataPtr = nullptr;
    pendingScreen = nullptr;
    bgTex = nullptr; // +0x38, zeroed by the ctor's pair store
    NEW_MAP_SCALE = 1100.0f; // 0x44898000 (r5: byte +0x79
    // orig=0x80 rev=0x40; pair store at +0x78)
    MAP_OFFSET_X = 320.0f;   // 0x43A00000
    MAP_OFFSET_Y = 224.0f;   // 0x43600000
    CurrentGameNotResumable = false;
    InitializedForSignOut = false;
    InitGameVars();
    pointerMode = true;
}

// 0x357C60 — OSArray dtor inlined; screens are NOT deleted.
MobileMenu::~MobileMenu() {
    screenStack.numEntries = 0;
    if (screenStack.dataPtr) {
        std::free(screenStack.dataPtr);
        screenStack.dataPtr = nullptr;
    }
    screenStack.numAlloced = 0;
}

// 0x367A34
void MobileMenu::InitGameVars() {
    waypoint_blip = 0;
    m_WantsToRestartGame = 0;
}

// 0x355D10
CVector2D MobileMenu::CalcBGUVSize() {
    return CVector2D(static_cast<float>(ScreenWidth()) * 0.4f /
                         static_cast<float>(ScreenHeight()),
                     0.4f);
}

// 0x355D38
CVector2D MobileMenu::GetRandomBGCoords() {
    CVector2D out;
    out.x = (1.0f - bgUVSize.x) * (static_cast<float>(std::rand()) *
                                   4.656612873077393e-10f);
    out.y = (1.0f - bgUVSize.y) * (static_cast<float>(std::rand()) *
                                   4.656612873077393e-10f);
    return out;
}

// 0x3568E0 — only the upper edge is clamped (TERAMATI).
void MobileMenu::ClampBGCoords(CVector2D& coords) {
    if (coords.x + bgUVSize.x > 1.0f)
        coords.x = 1.0f - bgUVSize.x;
    if (coords.y + bgUVSize.y > 1.0f)
        coords.y = 1.0f - bgUVSize.y;
}

// Shared by Initialize and the Update re-randomise (inlined in
// both). bgTargetCoords ends up the accepted candidate. The
// 0.15 advance exists only in Initialize (disasm 0x355CB0);
// Update's inline copy (0x356BF8) goes straight to pointer
// handling after accepting the candidate, so advance=false
// there (batch46, MobileMenu::Update diff @16).
namespace {
void RandomiseBG(MobileMenu& menu, CVector2D& cur, CVector2D& start,
                 CVector2D& target, bool advance) {
    CVector2D candidate;
    do {
        cur = menu.GetRandomBGCoords();
        start = cur;
        candidate = menu.GetRandomBGCoords();
        target = candidate;
    } while (Dist(start, candidate) < 0.35f);
    if (!advance) return;
    float dx = candidate.x - cur.x;
    float dy = candidate.y - cur.y;
    float inv = 1.0f / std::sqrt(dx * dx + dy * dy);
    cur.x += dx * inv * 0.15f;
    cur.y += dy * inv * 0.15f;
}
} // namespace

// 0x355B74
void MobileMenu::Initialize() {
    if (ScreenHeight() == 0) {
        *reinterpret_cast<int32*>(rsGlobalRaw + 8) = 2436;
        *reinterpret_cast<int32*>(rsGlobalRaw + 0xC) = 1125;
        bgUVSize.x = 974.4f / 1125.0f;
    } else {
        bgUVSize.x = static_cast<float>(ScreenWidth()) * 0.4f /
                     static_cast<float>(ScreenHeight());
    }
    bgUVSize.y = 0.4f;
    RandomiseBG(*this, bgCurCoords, bgStartCoords, bgTargetCoords,
                true);
}

// 0x3545F8
void MobileMenu::AddScreen(MenuScreen* screen, bool immediate) {
    if (pendingScreen)
        ProcessPending();
    if (!immediate) {
        pendingScreen = screen;
        return;
    }
    PushScreen(screenStack, screen);
    screen->GainedFocus();
}

// 0x356920
void MobileMenu::ProcessPending() {
    uint32 n = screenStack.numEntries;
    if (n >= 2 && pendingScreen == screenStack.dataPtr[n - 2]) {
        MenuScreen* top = screenStack.dataPtr[n - 1];
        screenStack.numEntries = n - 1;
        delete top;
        screenStack.dataPtr[screenStack.numEntries - 1]->GainedFocus();
    } else {
        PushScreen(screenStack, pendingScreen);
        pendingScreen->GainedFocus();
        if (pointerMode)
            pointerMode = false;
    }
    pendingScreen = nullptr;
}

// 0x354738
void MobileMenu::RemoveTopScreen(bool onlyTop, bool keepIfEmpty) {
    if (screenStack.numEntries == 0)
        return;
    if (pendingScreen)
        ProcessPending();
    uint32 idx;
    if (onlyTop) {
        idx = screenStack.numEntries - 1;
    } else {
        if (screenStack.numEntries != 1) {
            pendingScreen = screenStack.dataPtr[screenStack.numEntries - 2];
            return;
        }
        idx = 0;
    }
    MenuScreen* removed = screenStack.dataPtr[idx];
    screenStack.numEntries = idx;
    delete removed;
    if (screenStack.numEntries != 0) {
        screenStack.dataPtr[screenStack.numEntries - 1]->GainedFocus();
        return;
    }
    if (keepIfEmpty)
        return;
    // Exit() body inlined (TERAMATI).
    Unload();
    isMapMode = false;
    pendingScreen = nullptr;
    while (screenStack.numEntries != 0) {
        MenuScreen* s =
            screenStack.dataPtr[screenStack.numEntries - 1];
        screenStack.numEntries--;
        delete s;
    }
    MenuSwitchOffToGame();
    if (MenuIsPlayingGame(true))
        skipFrame = 2;
}

// 0x356A40
void MobileMenu::PopAllScreens() {
    while (screenStack.numEntries != 0)
        RemoveTopScreen(true, false);
}

// 0x357214
bool MobileMenu::IsMainMenuScreen() {
    return screenStack.numEntries == 1;
}

// 0x352E04
void MobileMenu::UpdateDownload(int progress, bool finished) {
    if (pendingScreen)
        return;
    if (!finished) {
        *reinterpret_cast<int32*>(
            reinterpret_cast<uint8*>(screenStack.dataPtr[0]) + 0x60) =
            progress;
        return;
    }
    if (screenStack.numEntries == 1) {
        MenuScreen* s = screenStack.dataPtr[0];
        screenStack.numEntries = 0;
        delete s;
    } else if (screenStack.numEntries != 0) {
        pendingScreen = screenStack.dataPtr[screenStack.numEntries - 2];
    }
    MenuScreen* screen = MakeMainMenuScreen(false, false);
    if (pendingScreen)
        ProcessPending();
    PushScreen(screenStack, screen);
    screen->GainedFocus();
}

// 0x35491C
void MobileMenu::DrawQuad(CVector2D a, CVector2D b, CRGBA* colours) {
    RwRenderStateSet(1, nullptr);
    DrawRectQuad(a, b, colours);
}

// 0x354CA4
void MobileMenu::DrawQuad(CVector2D* pos, CRGBA* colours) {
    RwRenderStateSet(1, nullptr);
    FillQuad(pos, kQuadUV, colours);
}

// 0x354DA4
void MobileMenu::DrawSprite(RwTexture* tex, CVector2D* pos,
                            CVector2D* uv, CRGBA* colours) {
    RwRenderStateSet(1, tex->raster);
    FillQuad(pos, uv, colours);
}

// 0x354EC4
void MobileMenu::DrawSprite(RwTexture* tex, CRGBA colour, CVector2D a,
                            CVector2D b, CVector2D uvA, CVector2D uvB) {
    RwRenderStateSet(1, tex->raster);
    CVector2D pos[4] = {{a.x, a.y}, {b.x, a.y}, {a.x, b.y}, {b.x, b.y}};
    CVector2D uv[4] = {{uvA.x, uvA.y}, {uvB.x, uvA.y},
                       {uvA.x, uvB.y}, {uvB.x, uvB.y}};
    CRGBA colours[4] = {colour, colour, colour, colour};
    FillQuad(pos, uv, colours);
}

// 0x355144
void MobileMenu::DrawSprite(RwTexture* tex, CRGBA colour,
                            CVector2D a, CVector2D b) {
    RwRenderStateSet(1, tex->raster);
    CRGBA colours[4] = {colour, colour, colour, colour};
    DrawRectQuad(a, b, colours);
}

// 0x356818
void MobileMenu::PrepareToRender() {
    CFontSetAlphaFade(255.0f);
    CSprite2dInitPerFrame();
    CFontInitPerFrame();
    CFontSetBackground(0, 0);
    CFontSetWrapx(static_cast<float>(ScreenWidth()));
    CFontSetOrientation(1);
    CFontSetCentreSize(static_cast<float>(ScreenWidth()));
    CFontSetProportional(1);
    DefinedState2d();
    RwRenderStateSet(6, nullptr);
    RwRenderStateSet(8, nullptr);
    RwRenderStateSet(14, nullptr);
    RwRenderStateSet(10, reinterpret_cast<void*>(5));
    RwRenderStateSet(11, reinterpret_cast<void*>(6));
    RwRenderStateSet(12, reinterpret_cast<void*>(1));
    RwRenderStateSet(9, reinterpret_cast<void*>(2));
    RwRenderStateSet(2, reinterpret_cast<void*>(3));
}

// 0x355DFC
void MobileMenu::Render() {
    if (screenStack.numEntries == 0 && !pendingScreen)
        return;
    if (EmuIsAltRenderTarget())
        EmuFlushAltRenderTarget();
    CRGBA fade[4] = {CRGBA(0, 0, 0, 0), CRGBA(0, 0, 0, 0),
                     CRGBA(0, 0, 0, 255), CRGBA(0, 0, 0, 255)};
    CRGBA black[4] = {CRGBA(0, 0, 0, 255), CRGBA(0, 0, 0, 255),
                      CRGBA(0, 0, 0, 255), CRGBA(0, 0, 0, 255)};
    float w = static_cast<float>(ScreenWidth());
    float h = static_cast<float>(ScreenHeight());
    MenuScreen* top = screenStack.numEntries
                          ? screenStack.dataPtr[screenStack.numEntries - 1]
                          : nullptr;
    if (top && top->IsFlow() && MenuIsPlayingGame(true) &&
        !gMobileMenu.InitializedForSignOut) {
        MenuMapRender();
        PrepareToRender();
        if (mapModeOpacity < 1.0f) {
            float scale = 1.0f - mapModeOpacity;
            for (int i = 0; i < 4; i++) {
                fade[i].a = static_cast<uint8>(
                    scale * static_cast<float>(fade[i].a));
                black[i].a = static_cast<uint8>(
                    scale * static_cast<float>(black[i].a));
            }
            DrawQuad(CVector2D(0, 0), CVector2D(w, h * 0.85f), fade);
            DrawQuad(CVector2D(0, h * 0.85f), CVector2D(w, h), black);
        }
        if (mapModeOpacity > 0.0f) {
            float saved = top->opacity;
            top->opacity = mapModeOpacity;
            top->DrawBack(true);
            top->opacity = saved;
        }
    } else {
        PrepareToRender();
        float dStart = Dist(bgCurCoords, bgStartCoords);
        float dTarget = Dist(bgCurCoords, bgTargetCoords);
        float v = std::fmin(dStart * 35.0f, 1.0f) *
                  std::fmin(dTarget * 25.0f, 1.0f) * 50.0f;
        uint8 grey = static_cast<uint8>(static_cast<int32>(v));
        DrawSprite(bgTex, CRGBA(grey, grey, grey, 255),
                   CVector2D(0, 0), CVector2D(w, h), bgCurCoords,
                   CVector2D(bgCurCoords.x + bgUVSize.x,
                             bgCurCoords.y + bgUVSize.y));
        DrawQuad(CVector2D(0, 0), CVector2D(w, h), fade);
    }
    if (adjustableHudInstance) {
        float x0 = w * 0.5f + h * -427.0f / 480.0f;
        float x1 = w * 0.5f + h * 427.0f / 480.0f;
        float topArea = CAdjustableHUDGetTopAreaHeight(adjustableHudInstance);
        RwTexture* tex = *reinterpret_cast<int32*>(adjustableHudInstance) == 1
                             ? controlsBack
                             : controlsBack2;
        float yMid = h + h * -0.067f;
        CRGBA grey(128, 128, 128, 255);
        CRGBA white(255, 255, 255, 255);
        CVector2D pos[4];
        CVector2D uv[4];
        CRGBA colours[4];
        auto strip = [&](float y0, float y1, float v0, float v1,
                         CRGBA colour) {
            pos[0] = CVector2D(x0, y0); pos[1] = CVector2D(x1, y0);
            pos[2] = CVector2D(x0, y1); pos[3] = CVector2D(x1, y1);
            uv[0] = CVector2D(0, v0); uv[1] = CVector2D(1, v0);
            uv[2] = CVector2D(0, v1); uv[3] = CVector2D(1, v1);
            for (int i = 0; i < 4; i++) colours[i] = colour;
            DrawSprite(tex, pos, uv, colours);
        };
        strip(0.0f, topArea, 0.0f, 0.235f, grey);
        strip(topArea, yMid, 0.235f, 0.933f, white);
        strip(yMid, h, 0.933f, 1.0f, grey);
        CAdjustableHUDDraw(adjustableHudInstance);
        return;
    }
    if (top && (!isMapMode || top->opacity > 0.0f))
        top->Render(0);
    CFontRenderFontBuffer();
    CWidgetDrawTitleSafeArea();
}

// 0x356A7C
void MobileMenu::Update() {
    if (screenStack.numEntries == 0 && !pendingScreen) {
        void* pad = CPadGetPad(0);
        if (!cutsceneRunning && CPadGetEscapeJustDown(pad))
            InitForPause();
        return;
    }
    static double lastTime; // 0x8BE860 in the locked build
    double now = OSTimeAccurate();
    double delta = now - lastTime;
    lastTime = now;
    float dt = (delta > 0.0 && delta < 0.1)
                   ? static_cast<float>(delta)
                   : 0.0f;
    bgUVSize = CalcBGUVSize();
    ClampBGCoords(bgCurCoords);
    ClampBGCoords(bgTargetCoords);
    float step = dt * 0.009f;
    if (Dist(bgCurCoords, bgTargetCoords) > step) {
        float dx = bgTargetCoords.x - bgCurCoords.x;
        float dy = bgTargetCoords.y - bgCurCoords.y;
        float inv = 1.0f / std::sqrt(dx * dx + dy * dy);
        bgCurCoords.x += step * dx * inv;
        bgCurCoords.y += step * dy * inv;
    } else {
        RandomiseBG(*this, bgCurCoords, bgStartCoords,
                    bgTargetCoords, false);
    }
    isMouse = OSPointerGetType(0) == 1;
    bool moved = false;
    for (int i = 0; i < 4; i++) {
        int32 px, py;
        LIBPointerGetCoordinates(i, &px, &py, nullptr);
        int32 button = LIBPointerGetButton(i, 0);
        if ((button | 1) == 3)
            lastDevice = i;
        CVector2D coords(
            (480.0f * static_cast<float>(px) -
             240.0f * static_cast<float>(ScreenWidth())) /
                    static_cast<float>(ScreenHeight()) +
                320.0f,
            480.0f * static_cast<float>(py) /
                static_cast<float>(ScreenHeight()));
        if (pointerMode) {
            pointerCoords[i] = coords;
        } else if (Dist(coords, pointerCoords[i]) > 1.0f) {
            pointerCoords[i] = coords;
            moved = true;
        } else {
            pointerState[i] = OSPointerState_1;
            continue;
        }
        pointerState[i] = static_cast<OSPointerState>(
            LIBPointerGetButton(i, 0));
        if (pointerState[i] == OSPointerState_2)
            pointerPress[i] = OSTimeMS();
    }
    if (pointerMode) {
        if (!moved && (LeftPressed() || RightPressed() ||
                       UpPressed() || DownPressed()))
            pointerMode = false;
    } else if (moved || pointerState[lastDevice] == OSPointerState_2) {
        pointerMode = true;
    }
    if (adjustableHudInstance) {
        CAdjustableHUDUpdate(adjustableHudInstance);
        return;
    }
    if (pendingScreen) {
        if (screenStack.numEntries == 0 ||
            screenStack.dataPtr[screenStack.numEntries - 1]->opacity ==
                0.0f) {
            ProcessPending();
            if (screenStack.numEntries == 0) {
                mapModeOpacity = std::fmax(
                    std::fmin(mapModeOpacity - dt * 5.0f, 1.0f), 0.0f);
                CHIDCheckForInputChange();
                return;
            }
        } else {
            MenuScreen* top =
                screenStack.dataPtr[screenStack.numEntries - 1];
            top->opacity -= dt * 5.0f;
            if (top->opacity < 0.0f)
                top->opacity = 0.0f;
        }
    } else if (!isMapMode) {
        screenStack.dataPtr[screenStack.numEntries - 1]->Update(dt);
        if (screenStack.numEntries == 0) {
            mapModeOpacity = std::fmax(
                std::fmin(mapModeOpacity - dt * 5.0f, 1.0f), 0.0f);
            CHIDCheckForInputChange();
            return;
        }
    }
    MenuScreen* top = screenStack.numEntries
                          ? screenStack.dataPtr[screenStack.numEntries - 1]
                          : nullptr;
    if (!top || !top->IsFlow() || !MenuIsPlayingGame(true) ||
        (pendingScreen && !pendingScreen->IsFlow()) ||
        gMobileMenu.InitializedForSignOut) {
        mapModeOpacity = std::fmax(
            std::fmin(mapModeOpacity - dt * 5.0f, 1.0f), 0.0f);
        CHIDCheckForInputChange();
        return;
    }
    if (isMapMode) {
        top->opacity = std::fmax(top->opacity - dt * 5.0f, 0.0f);
        mapModeOpacity = std::fmax(
            std::fmin(mapModeOpacity + dt * 5.0f, 1.0f), 0.0f);
        MenuMapUpdate(dt);
        if (CHIDIsReleased(0x42) || CHIDIsReleasedPositive(0x42) ||
            BackPressed()) {
            isMapMode = false;
            if (!NeedsAmazonDownload())
                CAudioEngineReportFrontendAudioEvent(audioEngineRaw, 2,
                                                    0.0f, 1.0f);
        }
    } else {
        mapModeOpacity = std::fmax(
            std::fmin(mapModeOpacity - dt * 5.0f, 1.0f), 0.0f);
        bool enterMap = CHIDIsReleased(0x42) ||
                        CHIDIsReleasedPositive(0x42);
        if (!enterMap &&
            gMobileMenu.pointerState[lastDevice] == OSPointerState_0 &&
            OSTimeMS() - gMobileMenu.pointerPress[lastDevice] <=
                0xC7u &&
            pointerCoords[lastDevice].y < 320.0f)
            enterMap = true;
        if (enterMap) {
            isMapMode = true;
            if (!NeedsAmazonDownload())
                CAudioEngineReportFrontendAudioEvent(audioEngineRaw, 1,
                                                    0.0f, 1.0f);
        }
    }
    CHIDCheckForInputChange();
}

// 0x35729C
void MobileMenu::Load() {
    OSServiceAppCommand("resetinput", nullptr);
    void* db = TextureDatabaseGetDatabase("menu");
    TextureDatabaseUpdateStreaming(0.01f, true);
    TextureDatabaseRegister(db);
    auto loadTex = [](const char* name) {
        RwTexture* tex = TextureDatabaseGetTexture(name);
        tex->refCount++;
        return tex;
    };
    bgTex = loadTex("menu_bgmap");
    sliderEmpty = loadTex("menu_sliderempty");
    sliderFull = loadTex("menu_sliderfull");
    sliderNub = loadTex("menu_slidernub");
    controlsBack = loadTex("menu_adjback");
    controlsBack2 = loadTex("menu_adjback2");
    CTimerStartUserPause();
    for (int i = 0; i < 4; i++) {
        int32 px, py;
        LIBPointerGetCoordinates(i, &px, &py, nullptr);
        pointerCoords[i] = CVector2D(
            (480.0f * static_cast<float>(px) -
             240.0f * static_cast<float>(ScreenWidth())) /
                    static_cast<float>(ScreenHeight()) +
                320.0f,
            480.0f * static_cast<float>(py) /
                static_cast<float>(ScreenHeight()));
    }
}

// 0x3574EC
void MobileMenu::Unload() {
    TextureDatabaseUnregister(TextureDatabaseGetDatabase("menu"));
    RwTexture** textures[6] = {&bgTex, &sliderEmpty, &sliderFull,
                               &sliderNub, &controlsBack, &controlsBack2};
    for (RwTexture** slot : textures) {
        if (*slot) {
            RwTextureDestroy(*slot);
            *slot = nullptr;
        }
    }
    TextureDatabaseUpdateStreaming(0.01f, true);
    CTimerEndUserPause();
}

// 0x357224
void MobileMenu::Exit() {
    Unload();
    isMapMode = false;
    pendingScreen = nullptr;
    while (screenStack.numEntries != 0) {
        MenuScreen* s = screenStack.dataPtr[screenStack.numEntries - 1];
        screenStack.numEntries--;
        delete s;
    }
    MenuSwitchOffToGame();
    if (MenuIsPlayingGame(true))
        skipFrame = 2;
}

// 0x357588
void MobileMenu::InitForTitle() {
    InitializedForSignOut = false;
    Load();
    MenuScreen* screen = MakeMainMenuScreen(false, false);
    if (pendingScreen)
        ProcessPending();
    pendingScreen = screen;
}

// 0x3575F0
void MobileMenu::InitForDownload() {
    InitializedForSignOut = false;
    Load();
    void* mem = operator new(0x68);
    DownloadScreenCtor(mem);
    if (pendingScreen)
        ProcessPending();
    pendingScreen = static_cast<MenuScreen*>(mem);
}

// 0x357638
void MobileMenu::InitForSignedOut() {
    InitializedForSignOut = true;
    allowMissionReplay = 0;
    while (screenStack.numEntries != 0) {
        MenuScreen* s = screenStack.dataPtr[screenStack.numEntries - 1];
        screenStack.numEntries--;
        delete s;
    }
    if (cutsceneProcessing) {
        CCutsceneMgrSkipCutscene();
        CCutsceneMgrDeleteCutsceneData();
    }
    CTimerEndUserPause();
    Load();
    MenuScreen* screen = MakeMainMenuScreen(false, false);
    if (pendingScreen)
        ProcessPending();
    pendingScreen = screen;
}

// 0x357130
void MobileMenu::InitForPause() {
    InitializedForSignOut = false;
    CAudioEngineReportFrontendAudioEvent(audioEngineRaw, 0, 0.0f, 1.0f);
    CAudioEngineService(audioEngineRaw);
    MenuSwitchOnFromGame();
    MenuMapInitPause();
    Load();
    MenuScreen* screen = MakeMainMenuScreen(true, true);
    if (pendingScreen)
        ProcessPending();
    pendingScreen = screen;
    void* widget = touchWidgets[0x508 / sizeof(void*)];
    if (widget &&
        static_cast<uint32>(entryExitState - 1) >= 2 &&
        *reinterpret_cast<float*>(static_cast<uint8*>(widget) + 0x50) >
            0.66f) {
        isMapMode = true;
        screen->opacity = 1.0f;
    }
}

// 0x357700
void MobileMenu::InitForSave() {
    InitializedForSignOut = false;
    Load();
    void* mem = operator new(0x68);
    CharSelectScreenCtor(mem, "FET_SG", true);
    *reinterpret_cast<uint8**>(mem) = vtblSaveSelectScreen + 0x10;
    MenuPopulateSaves(false);
    *reinterpret_cast<void**>(static_cast<uint8*>(mem) + 0x60) = nullptr;
    *reinterpret_cast<uint8**>(mem) = vtblSaveScreen + 0x10;
    if (gameToSkip <= 7) {
        for (int32 i = 0; i < 8 - gameToSkip; i++) {
            void* item = operator new(0x20);
            auto** words = static_cast<void**>(item);
            words[0] = vtblSaveScreenSelection + 0x10;
            words[1] = const_cast<char*>("");
            *reinterpret_cast<int32*>(static_cast<uint8*>(item) + 0x10) = i;
            *reinterpret_cast<uint8*>(static_cast<uint8*>(item) + 0x14) = 0;
            words[3] = mem;
            SelectScreenAddItem(mem, item);
        }
    }
    if (pendingScreen)
        ProcessPending();
    pendingScreen = static_cast<MenuScreen*>(mem);
}

// 0x357830
void MobileMenu::InitForRetry() {
    InitializedForSignOut = false;
    Load();
    void* mem = operator new(0x80);
    CharSelectScreenCtor(mem, "FESZ_MF", false);
    auto** words = static_cast<void**>(mem);
    words[0] = vtblYesNoScreen + 0x10;
    words[0x60 / 8] = const_cast<char*>("FESZ_RM");
    words[0x68 / 8] = fnMenuRetryMissionWrapped;
    words[0x70 / 8] = nullptr;
    words[0x78 / 8] = fnMenuDontRetryMission;
    CachePlayerControls();
    AddActionItem(mem, "FEM_NO", fnYesNoNoFunc);
    AddActionItem(mem, "FEM_YES", fnYesNoYesFunc);
    if (pendingScreen)
        ProcessPending();
    pendingScreen = static_cast<MenuScreen*>(mem);
}

// 0x357940
void MobileMenu::LoadFailed() {
    InitializedForSignOut = false;
    Load();
    void* mem = operator new(0x78);
    CharSelectScreenCtor(mem, "FET_LG", true);
    auto** words = static_cast<void**>(mem);
    words[0] = vtblOkScreen + 0x10;
    words[0x60 / 8] = const_cast<char*>("FES_LCE");
    words[0x68 / 8] = fnMenuLoadFailedOK;
    words[0x70 / 8] = nullptr;
    AddActionItem(mem, "FEM_OK", fnOkOkFunc);
    static_cast<MenuScreen*>(mem)->hasBack = false;
    if (pendingScreen)
        ProcessPending();
    pendingScreen = static_cast<MenuScreen*>(mem);
}

// 0x357A04
void MobileMenu::SaveFailed() {
    InitializedForSignOut = false;
    Load();
    void* mem = operator new(0x78);
    CharSelectScreenCtor(mem, "FES_SVF", true);
    auto** words = static_cast<void**>(mem);
    words[0] = vtblOkScreen + 0x10;
    words[0x60 / 8] = const_cast<char*>("FES_CMP");
    words[0x68 / 8] = fnMenuSaveFailedOK;
    words[0x70 / 8] = nullptr;
    AddActionItem(mem, "FEM_OK", fnOkOkFunc);
    if (pendingScreen)
        ProcessPending();
    pendingScreen = static_cast<MenuScreen*>(mem);
}

// 0x357AF4
void MobileMenu::InitForNag() {
    InitializedForSignOut = false;
    if (OSServiceAppCommand("IsAmazonBuild", ""))
        return;
    Load();
    void* mem = operator new(0x80);
    CharSelectScreenCtor(mem, "FEH_RTE", false);
    auto** words = static_cast<void**>(mem);
    words[0] = vtblYesNoScreen + 0x10;
    words[0x60 / 8] = const_cast<char*>("SA_RATE");
    words[0x68 / 8] = fnMenuRateGame;
    words[0x70 / 8] = nullptr;
    words[0x78 / 8] = nullptr;
    CachePlayerControls();
    AddActionItem(mem, "FEM_NO", fnYesNoNoFunc);
    AddActionItem(mem, "FEM_YES", fnYesNoYesFunc);
    if (pendingScreen)
        ProcessPending();
    pendingScreen = static_cast<MenuScreen*>(mem);
}
