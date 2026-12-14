// Host tests for FlowScreen (source/game/HUD/FlowScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_flow_screen.cpp source/game/HUD/FlowScreen.cpp
//       -o /tmp/test_flow_screen
// Stubs for already-reversed symbols (MenuScreen, MobileMenu,
// CHID, CFont, CAudioEngine, TextureDatabaseRuntime) are weak
// and come first; the rest are strong test doubles (several
// have weak inert stubs in collision_stubs.cpp). No libc/std/
// new/delete/vtable/typeinfo stubs.
#include "../source/game/HUD/FlowScreen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static bool stubPlaying = false, stubAmazon = false;
static bool stubLeft = false, stubRight = false, stubBack = false;
static bool stubImplements[256];
static bool stubReleased[256];
static int32 stubInputType = 0;
static int32 stubTimeMS = 10000;
static RwTexture* stubHelpTex = nullptr;
static std::vector<int> soundEvents;
static int cntDestroyTex, cntStreaming, cntRemoveTop, cntDrawBack;
static int cntBaseUpdate, cntPrimitive, cntRenderState;
static float lastStreamingDt;
static std::string lastTag;
static int cntSpriteRect, cntSpritePos, cntSpriteUv, cntQuad, cntText;
static RwTexture* lastSpriteTex;
static CRGBA lastSpriteColour, lastTextColour;
static CVector2D lastSpriteA, lastSpriteB, lastTextPos, lastTextSize;
static bool lastSpriteKeepAlpha, lastTextShadow;
static int32 lastTextAlign, lastTextFont;
static std::vector<uint8> quadAlphas;
static std::vector<CVector2D> quadFirstPos;
static int cntStatsCtor, cntBriefCtor, cntFakeSetPrev;
static MenuScreen* fakePrevArg = nullptr;
static int cntItemSelected[8];

// Texture pool keyed by name (GetTexture stub).
struct TexEntry {
    std::string name;
    RwTexture tex;
};
static std::vector<TexEntry*> texPool;
static RwTexture* TexFor(const char* name) {
    for (auto* e : texPool)
        if (e->name == name)
            return &e->tex;
    auto* e = new TexEntry();
    e->name = name;
    std::memset(&e->tex, 0, sizeof(e->tex));
    texPool.push_back(e);
    return &e->tex;
}

// ---- weak stubs for already-reversed symbols -------------------------------
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(RwTexture*, TextureDatabaseGetTexture,
     "_ZN22TextureDatabaseRuntime10GetTextureEPKc",
     (const char* name)) {
    return TexFor(name);
}
WEXT(void, TextureDatabaseUpdateStreaming,
     "_ZN22TextureDatabaseRuntime15UpdateStreamingEfb",
     (float dt, bool)) {
    cntStreaming++;
    lastStreamingDt = dt;
}
WEXT(bool, CHIDImplements, "_ZN4CHID10ImplementsE10HIDMapping",
     (int32 m)) {
    return stubImplements[m & 0xFF];
}
WEXT(bool, CHIDIsReleased, "_ZN4CHID10IsReleasedE10HIDMapping",
     (int32 m)) {
    return stubReleased[m & 0xFF];
}
WEXT(int32, CHIDGetInputType, "_ZN4CHID12GetInputTypeEv", ()) {
    return stubInputType;
}
WEXT(RwTexture**, CHIDGetHelpSprite,
     "_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_",
     (const char*, int32, CVector2D*, CVector2D*)) {
    return stubHelpTex ? &stubHelpTex : nullptr;
}
WEXT(void, CFontSetScale, "_ZN5CFont8SetScaleEf", (float)) {}
WEXT(float, CFontGetHeight, "_ZN5CFont9GetHeightEb", (bool)) {
    return 20.0f;
}
WEXT(void, CAudioEngineReportFrontendAudioEvent,
     "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     (void*, int32 event, float, float)) {
    soundEvents.push_back(event);
}
WEXT(void, MobileMenuRemoveTopScreen,
     "_ZN10MobileMenu15RemoveTopScreenEbb", (void*, bool, bool)) {
    cntRemoveTop++;
}

// MenuScreen base (reversed): weak definitions.
WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() {}
WEAK void MenuScreen::Update(float dt) {
    cntBaseUpdate++;
    if (opacity < 1.0f) {
        opacity += dt * 5.0f;
        if (opacity > 1.0f)
            opacity = 1.0f;
    }
}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen*) {}
WEAK bool MenuScreen::IsFlowScreen() { return false; }
WEAK bool MenuScreen::IsPauseScreen() { return false; }
WEAK bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
WEAK void MenuScreen::OnBack() {}
WEAK void MenuScreen::DrawBack(bool) { cntDrawBack++; }
WEAK bool MenuScreen::IsFlow() { return false; }
WEAK void MenuScreen::DrawQuad(CVector2D* pos, CRGBA* colours) {
    cntQuad++;
    quadFirstPos.push_back(pos[0]);
    quadAlphas.push_back(colours[0].a);
    // Mimic the real in-place mutation so callers' second
    // draws observe it.
    for (int i = 0; i < 4; i++) {
        pos[i].x += 1000.0f;
        pos[i].y += 1000.0f;
        colours[i].a = static_cast<uint8>(colours[i].a / 2);
    }
}
WEAK void MenuScreen::DrawSprite(RwTexture* tex, CVector2D*,
                                 CVector2D*, CRGBA* colours,
                                 bool keepAlpha) {
    cntSpritePos++;
    lastSpriteTex = tex;
    lastSpriteColour = colours[0];
    lastSpriteKeepAlpha = keepAlpha;
}
WEAK void MenuScreen::DrawSprite(RwTexture* tex, CRGBA colour,
                                 CVector2D a, CVector2D b,
                                 CVector2D, CVector2D) {
    cntSpriteUv++;
    lastSpriteTex = tex;
    lastSpriteColour = colour;
    lastSpriteA = a;
    lastSpriteB = b;
}
WEAK void MenuScreen::DrawSprite(RwTexture* tex, CRGBA colour,
                                 CVector2D a, CVector2D b,
                                 bool keepAlpha) {
    cntSpriteRect++;
    lastSpriteTex = tex;
    lastSpriteColour = colour;
    lastSpriteA = a;
    lastSpriteB = b;
    lastSpriteKeepAlpha = keepAlpha;
}
WEAK CVector2D MenuScreen::DrawTextDirect(uint16*, TextAlign align,
                                          int font, CRGBA colour,
                                          bool shadow, CVector2D pos,
                                          CVector2D size, bool,
                                          int*) {
    cntText++;
    lastTextAlign = align;
    lastTextFont = font;
    lastTextColour = colour;
    lastTextShadow = shadow;
    lastTextPos = pos;
    lastTextSize = size;
    return CVector2D(0, 0);
}

// ---- globals (strong data; weak inert copies exist in
// collision_stubs.cpp) ------------------------------------------------------
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");
alignas(16) uint8 stubRsGlobal[0x20] asm("RsGlobal");
RwOpenGLVertex stubMaVertices[8] asm("maVertices");
alignas(16) uint8 stubTheText[0x10] asm("TheText");
alignas(16) uint8 stubAudioEngine[0x10] asm("AudioEngine");
alignas(16) uint8 stubPreviousBriefs[0x30]
    asm("_ZN9CMessages14PreviousBriefsE");
int32 stubLastDevice asm("lastDevice");
float stubMapModeOpacity asm("mapModeOpacity");

// PushScreen (reversed, weak): link previous + set pending.
WEAK void MenuScreen::PushScreen(MenuScreen* screen, bool immediate) {
    uint32 entries =
        *reinterpret_cast<uint32*>(stubMobileMenu + 0x24);
    MenuScreen** data =
        *reinterpret_cast<MenuScreen***>(stubMobileMenu + 0x28);
    if (entries != 0)
        screen->SetPreviousScreen(data[entries - 1]);
    if (!immediate)
        *reinterpret_cast<MenuScreen**>(stubMobileMenu + 0x30) =
            screen;
}

// ---- strong doubles for not-yet-reversed symbols ---------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}

#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
EXT(bool, MenuIsPlayingGame, "_Z18Menu_IsPlayingGameb", (bool)) {
    return stubPlaying;
}
EXT(bool, NeedsAmazonDownload, "_Z19NeedsAmazonDownloadv", ()) {
    return stubAmazon;
}
EXT(bool, LeftPressed, "_Z11LeftPressedv", ()) { return stubLeft; }
EXT(bool, RightPressed, "_Z12RightPressedv", ()) { return stubRight; }
EXT(bool, BackPressed, "_Z11BackPressedv", ()) { return stubBack; }
EXT(int32, OSTimeMS, "_Z9OS_TimeMSv", ()) { return stubTimeMS; }
EXT(int32, OSScreenGetWidth, "_Z17OS_ScreenGetWidthv", ()) {
    return 1920;
}
EXT(int32, OSScreenGetHeight, "_Z18OS_ScreenGetHeightv", ()) {
    return 1080;
}
EXT(void, RwTextureDestroy, "_Z16RwTextureDestroyP9RwTexture",
    (RwTexture*)) {
    cntDestroyTex++;
}
EXT(int32, RwRenderStateSet, "_Z16RwRenderStateSet13RwRenderStatePv",
    (int32, void*)) {
    cntRenderState++;
    return 0;
}
EXT(void, RwIm2DRenderPrimitiveBugfix,
    "_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveType"
    "P14RwOpenGLVertexi",
    (int32, RwOpenGLVertex*, int32)) {
    cntPrimitive++;
}
static uint16 stubGxt[64];
EXT(uint16*, CTextGet, "_ZN5CText3GetEPKc",
    (void*, const char* tag)) {
    lastTag = tag;
    return stubGxt;
}
// StatsScreen/BriefScreen ctors: install a fake vtable whose
// SetPreviousScreen slot (5) records the call.
static void FakeSetPrev(void*, MenuScreen* prev) {
    cntFakeSetPrev++;
    fakePrevArg = prev;
}
static void* fakeVtable[16];
static void InstallFakeVtable(void* self) {
    std::memset(fakeVtable, 0, sizeof(fakeVtable));
    fakeVtable[5] = reinterpret_cast<void*>(&FakeSetPrev);
    *reinterpret_cast<void**>(self) = fakeVtable;
}
EXT(void, StatsScreenCtor, "_ZN11StatsScreenC2Ev", (void* self)) {
    cntStatsCtor++;
    InstallFakeVtable(self);
}
EXT(void, BriefScreenCtor, "_ZN11BriefScreenC2Ev", (void* self)) {
    cntBriefCtor++;
    InstallFakeVtable(self);
}

// ---- test screens ----------------------------------------------------------
struct TestScreen : FlowScreen {
    TestScreen(bool back = true, bool pause = false)
        : FlowScreen(back, pause) {}
    using FlowScreen::AddItem;
    using FlowScreen::curCharTex;
    using FlowScreen::curItemOffset;
    using FlowScreen::hasBriefs;
    using FlowScreen::isPauseScreen;
    using FlowScreen::IsFlowScreen;
    using FlowScreen::items;
    using FlowScreen::lastMouseCoords;
    using FlowScreen::newCharTex;
    using FlowScreen::OnBriefs;
    using FlowScreen::OnStats;
    using FlowScreen::panelFlip;
    using FlowScreen::presentsTex;
    using FlowScreen::selectedItem;
    using FlowScreen::selectOnScroll;
    using FlowScreen::SetPreviousScreen;
    using FlowScreen::statsStart;
    using FlowScreen::briefsEnd;
    using FlowScreen::timeClicked;
    using FlowScreen::totalOffset;
    using MenuScreen::hasBack;
    using MenuScreen::opacity;
    float& CharCountdown() { return charCountdown; }
};

struct NonFlowScreen : MenuScreen {
    NonFlowScreen() : MenuScreen(true) {}
    void Render(int) override {}
};

static void Item0() { cntItemSelected[0]++; }
static void Item1() { cntItemSelected[1]++; }
static void Item2() { cntItemSelected[2]++; }

static MenuScreen* stackBuf[4];
static void SetStack(std::vector<MenuScreen*> screens) {
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
    for (size_t i = 0; i < screens.size(); i++)
        stackBuf[i] = screens[i];
    *reinterpret_cast<uint32*>(stubMobileMenu + 0x24) =
        static_cast<uint32>(screens.size());
    *reinterpret_cast<MenuScreen***>(stubMobileMenu + 0x28) =
        stackBuf;
}
static MenuScreen*& Pending() {
    return *reinterpret_cast<MenuScreen**>(stubMobileMenu + 0x30);
}
static void SetPointer(bool mode, int32 state, CVector2D coords) {
    stubMobileMenu[0x8E] = mode;
    *reinterpret_cast<CVector2D*>(stubMobileMenu + 0x90) = coords;
    *reinterpret_cast<int32*>(stubMobileMenu + 0xB0) = state;
}
static void ResetInputs() {
    stubLeft = stubRight = stubBack = false;
    std::memset(stubImplements, 0, sizeof(stubImplements));
    std::memset(stubReleased, 0, sizeof(stubReleased));
    soundEvents.clear();
}

int main() {
    std::srand(1234);
    *reinterpret_cast<int32*>(stubRsGlobal + 8) = 1920;
    *reinterpret_cast<int32*>(stubRsGlobal + 0xC) = 1080;
    stubLastDevice = 0;

    // Ctor, not playing: presents + two distinct char textures.
    stubPlaying = false;
    {
        TestScreen s(true, true);
        CHECK(s.hasBack && s.isPauseScreen);
        CHECK(s.IsFlowScreen() && s.IsFlow() && s.IsPauseScreen());
        CHECK(s.presentsTex == TexFor("menu_mainpresents"));
        CHECK(s.presentsTex->refCount >= 1);
        CHECK(s.curCharTex && s.newCharTex &&
              s.curCharTex != s.newCharTex);
        CHECK_F(s.CharCountdown(), 5.0f);
        CHECK(s.panelFlip >= 0 && s.panelFlip < 3);
        CHECK(s.selectedItem == 0 && !s.hasBriefs);
        CHECK(s.items.numEntries == 0 && !s.items.dataPtr);
        s.AddItem("icon_a", "TAG_A", &Item0);
        s.AddItem("icon_b", "TAG_B", &Item1);
        CHECK(s.items.numEntries == 2);
        CHECK(s.items.dataPtr[0].itemTex == TexFor("icon_a"));
        CHECK(std::strcmp(s.items.dataPtr[1].text, "TAG_B") == 0);
        CHECK(s.items.dataPtr[1].selected == &Item1);
        s.selectedItem = 1;
        s.GainedFocus();
        CHECK_F(s.curItemOffset, 1.0f);
        cntDestroyTex = 0;
    }
    // presents + cur + new + 2 item textures destroyed.
    CHECK(cntDestroyTex == 5);

    // Ctor, playing: null textures, hasBriefs from PreviousBriefs.
    stubPlaying = true;
    *reinterpret_cast<void**>(stubPreviousBriefs + 8) =
        reinterpret_cast<void*>(0x1234);
    {
        TestScreen s(false, false);
        CHECK(!s.presentsTex && !s.curCharTex && !s.newCharTex);
        CHECK(s.hasBriefs);
        CHECK(!s.IsPauseScreen());
    }
    *reinterpret_cast<void**>(stubPreviousBriefs + 8) = nullptr;
    {
        TestScreen s(false, false);
        CHECK(!s.hasBriefs);
    }
    stubPlaying = false;

    // SetPreviousScreen: flow adopts, non-flow ignored.
    {
        TestScreen a, b;
        RwTexture* aCur = a.curCharTex;
        int32 refBefore = b.curCharTex->refCount;
        a.CharCountdown() = 1.0f;
        b.CharCountdown() = 2.5f;
        b.panelFlip = 2;
        cntDestroyTex = 0;
        a.SetPreviousScreen(&b);
        CHECK(a.curCharTex == b.curCharTex &&
              a.newCharTex == b.newCharTex);
        CHECK(b.curCharTex->refCount == refBefore + 1);
        CHECK(cntDestroyTex == 2); // a's old pair
        CHECK_F(a.CharCountdown(), 2.5f);
        CHECK(a.panelFlip == 2);
        (void)aCur;
        NonFlowScreen nf;
        cntDestroyTex = 0;
        a.SetPreviousScreen(&nf);
        CHECK(cntDestroyTex == 0);
        CHECK(a.curCharTex == b.curCharTex);
    }

    // OnBack links previous, removes top. OnStats/OnBriefs push.
    {
        TestScreen a, b;
        SetStack({&a, &b});
        cntRemoveTop = 0;
        b.OnBack();
        CHECK(cntRemoveTop == 1);
        // a adopted b's textures via SetPreviousScreen.
        CHECK(a.curCharTex == b.curCharTex);
        cntStatsCtor = cntFakeSetPrev = 0;
        b.OnStats();
        CHECK(cntStatsCtor == 1 && Pending() != nullptr);
        CHECK(cntFakeSetPrev == 1 && fakePrevArg == &b);
        operator delete(Pending());
        Pending() = nullptr;
        cntBriefCtor = 0;
        b.OnBriefs();
        CHECK(cntBriefCtor == 1 && Pending() != nullptr);
        operator delete(Pending());
        Pending() = nullptr;
    }

    // DrawFeatheredQuad: alpha /3, copy first, shifted second.
    {
        TestScreen s;
        CVector2D pos[4] = {{100, 100}, {200, 100}, {100, 200},
                            {200, 200}};
        CRGBA colours[4] = {CRGBA(1, 2, 3, 90), CRGBA(1, 2, 3, 90),
                            CRGBA(1, 2, 3, 90), CRGBA(1, 2, 3, 90)};
        cntQuad = 0;
        quadAlphas.clear();
        quadFirstPos.clear();
        s.DrawFeatheredQuad(pos, colours);
        CHECK(cntQuad == 2);
        CHECK(quadAlphas[0] == 30); // 90 / 3
        CHECK(quadAlphas[1] == 15); // scaled again by DrawQuad
        float dx = 640.0f / 1920.0f * 0.25f;
        CHECK_F(quadFirstPos[0].x, 100.0f - dx);
        CHECK_F(quadFirstPos[1].x, 100.0f + dx);
        CHECK(pos[0].x > 1000.0f); // caller pos mutated by 2nd
    }

    // Update: left/right clamps + error sound, nav sound.
    {
        TestScreen s;
        s.AddItem("icon_a", "TAG_A", &Item0);
        s.AddItem("icon_b", "TAG_B", &Item1);
        s.AddItem("icon_c", "TAG_C", &Item2);
        s.opacity = 1.0f;
        SetStack({&s});
        SetPointer(false, 0, CVector2D(0, 0));
        stubPlaying = true; // skip countdown
        ResetInputs();
        stubLeft = true;
        cntStreaming = 0;
        s.Update(0.016f);
        CHECK(s.selectedItem == 0);
        CHECK(soundEvents.size() == 1 && soundEvents[0] == 4);
        CHECK(cntStreaming == 1);
        CHECK_F(lastStreamingDt, 0.016f);
        ResetInputs();
        stubRight = true;
        s.Update(0.016f);
        CHECK(s.selectedItem == 1);
        CHECK(soundEvents.size() == 1 && soundEvents[0] == 3);
        ResetInputs();
        stubRight = true;
        s.Update(0.016f);
        CHECK(s.selectedItem == 2);
        ResetInputs();
        stubRight = true;
        s.Update(0.016f);
        CHECK(s.selectedItem == 2);
        CHECK(soundEvents.size() == 1 && soundEvents[0] == 4);
        // Amazon download suppresses sounds.
        stubAmazon = true;
        ResetInputs();
        stubLeft = true;
        s.Update(0.016f);
        CHECK(s.selectedItem == 1 && soundEvents.empty());
        stubAmazon = false;
    }

    // Update: select activation and back return early.
    {
        TestScreen s;
        s.AddItem("icon_a", "TAG_A", &Item0);
        s.opacity = 1.0f;
        SetStack({&s});
        SetPointer(false, 0, CVector2D(0, 0));
        ResetInputs();
        stubImplements[0x40] = stubReleased[0x40] = true;
        cntItemSelected[0] = cntStreaming = cntBaseUpdate = 0;
        s.Update(0.016f);
        CHECK(cntItemSelected[0] == 1);
        CHECK(soundEvents.size() == 1 && soundEvents[0] == 1);
        CHECK(cntStreaming == 0 && cntBaseUpdate == 0);
        // Opacity below 1 blocks activation.
        s.opacity = 0.5f;
        cntItemSelected[0] = 0;
        s.Update(0.016f);
        CHECK(cntItemSelected[0] == 0);
        s.opacity = 1.0f;
        ResetInputs();
        stubBack = true;
        cntRemoveTop = cntStreaming = 0;
        s.Update(0.016f);
        CHECK(cntRemoveTop == 1);
        CHECK(soundEvents.size() == 1 && soundEvents[0] == 2);
        CHECK(cntStreaming == 0);
    }

    // Update: pointer drag, press, tap zones, scroll-select.
    {
        TestScreen s;
        s.AddItem("icon_a", "TAG_A", &Item0);
        s.AddItem("icon_b", "TAG_B", &Item1);
        s.AddItem("icon_c", "TAG_C", &Item2);
        s.opacity = 1.0f;
        SetStack({&s});
        ResetInputs();
        stubPlaying = true;
        // Press (state 2) stamps time and zeroes totalOffset.
        s.totalOffset = 3.0f;
        SetPointer(true, 2, CVector2D(400, 400));
        s.Update(0.016f);
        CHECK_F(s.totalOffset, 0.0f);
        CHECK(s.timeClicked == stubTimeMS);
        CHECK_F(s.lastMouseCoords.x, 400.0f);
        // Drag left: x = 400-300 = 100, offset += 0.7.
        SetPointer(true, 3, CVector2D(300, 400));
        s.Update(0.016f);
        CHECK_F(s.curItemOffset, 0.7f);
        CHECK(s.selectedItem == 1);
        CHECK_F(s.totalOffset, 0.7f);
        // Release with small total: centre tap activates.
        s.totalOffset = 0.0f;
        s.timeClicked = stubTimeMS - 100;
        SetPointer(true, 0, CVector2D(320, 400));
        cntItemSelected[1] = cntStreaming = 0;
        s.Update(0.016f);
        CHECK(cntItemSelected[1] == 1 && cntStreaming == 0);
        // Left tap zone moves selection by 2 (clamped).
        s.selectedItem = 2;
        s.curItemOffset = 2.0f;
        SetPointer(true, 0, CVector2D(100, 400));
        s.Update(0.016f);
        CHECK(s.selectedItem == 0);
        // selectOnScroll + settled offset activates (state 1).
        s.selectedItem = 1;
        s.curItemOffset = 1.0f;
        s.selectOnScroll = true;
        SetPointer(true, 1, CVector2D(320, 400));
        cntItemSelected[1] = 0;
        s.Update(0.016f);
        CHECK(cntItemSelected[1] == 1 && !s.selectOnScroll);
    }

    // Update: char countdown flip when not playing.
    {
        stubPlaying = false;
        TestScreen s;
        s.opacity = 1.0f;
        SetStack({&s});
        SetPointer(false, 0, CVector2D(0, 0));
        ResetInputs();
        stubPlaying = false;
        RwTexture* oldNew = s.newCharTex;
        s.CharCountdown() = 0.01f;
        cntDestroyTex = 0;
        s.Update(1.0f);
        CHECK(s.curCharTex == oldNew);
        CHECK(s.newCharTex && s.newCharTex != s.curCharTex);
        CHECK_F(s.CharCountdown(), 5.0f);
        // Old cur destroyed; extra destroys if the random
        // re-pick collides with the new cur texture.
        CHECK(cntDestroyTex >= 1);
    }

    // Render, not playing: presents, panel cap quirk, FEH_SEL.
    {
        TestScreen s;
        s.opacity = 1.0f;
        SetStack({&s});
        stubPlaying = false;
        stubInputType = 1;
        ResetInputs();
        stubImplements[0x40] = true;
        stubHelpTex = TexFor("help");
        s.CharCountdown() = 5.0f;
        s.panelFlip = 0;
        cntSpriteRect = cntSpritePos = cntSpriteUv = cntText = 0;
        cntDrawBack = 0;
        s.Render(0);
        CHECK(cntSpriteRect == 1); // presents
        CHECK(lastSpriteTex == TexFor("help") || cntSpriteUv == 1);
        // Only first curChar piece visible at countdown 5.
        CHECK(cntSpritePos == 1);
        CHECK(lastSpriteColour.a == 255);
        CHECK(cntText == 1 && lastTag == "FEH_SEL");
        CHECK(lastTextAlign == TA_Right && lastTextShadow);
        CHECK(cntSpriteUv == 1); // help sprite
        CHECK(cntDrawBack == 1);
        // Mid-transition: more pieces, newChar fades in.
        s.CharCountdown() = 0.3f;
        cntSpritePos = 0;
        s.Render(0);
        CHECK(cntSpritePos > 2);
    }

    // Render, playing: carousel, map quad, view text, restore.
    {
        TestScreen s;
        s.AddItem("icon_a", "TAG_A", &Item0);
        s.AddItem("icon_b", "TAG_B", &Item1);
        s.opacity = 0.9f;
        s.selectedItem = 0;
        s.curItemOffset = 0.0f;
        TestScreen other;
        SetStack({&other, &s});
        stubPlaying = true;
        stubInputType = 0;
        stubMapModeOpacity = 0.25f;
        stubMaVertices[1].t = 0.777f;
        cntQuad = cntText = cntPrimitive = cntDrawBack = 0;
        cntSpriteRect = 0;
        s.Render(1);
        CHECK(cntQuad == 12); // 3 feathered quads x2 draws x2 items
        CHECK(cntSpriteRect == 2); // icons
        CHECK(cntPrimitive == 1);  // map quad
        CHECK_F(s.opacity, 0.9f);  // restored
        CHECK_F(s.statsStart, s.briefsEnd);
        CHECK(stubMaVertices[0].a == 160); // (uint8)(0.75*1920)
        CHECK_F(stubMaVertices[1].t, 0.777f); // stale
        CHECK(lastTag == "MOB_VWM");
        CHECK(lastTextAlign == TA_Center && lastTextFont == 2);
        CHECK(cntDrawBack == 1);
        stubInputType = 2;
        s.Render(1);
        CHECK(lastTag == "MOB_VW2");
        stubInputType = 1;
        ResetInputs();
        stubImplements[0x42] = true;
        stubHelpTex = TexFor("help");
        s.Render(1);
        CHECK(lastTag == "FEH_MAP");
        CHECK(lastTextAlign == TA_Left);
    }

    if (failures == 0)
        std::printf("test_flow_screen: all ok\n");
    return failures ? 1 : 0;
}
