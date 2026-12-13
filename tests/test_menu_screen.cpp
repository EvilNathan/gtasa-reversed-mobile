// Host tests for MenuScreen (source/game/HUD/MenuScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_menu_screen.cpp source/game/HUD/MenuScreen.cpp
//       -o /tmp/test_menu_screen
// Stubs for already-reversed symbols (CRGBA, CFont, CHID,
// MobileMenu, TextureDatabaseRuntime) are weak and come first;
// the rest are strong test doubles. No libc/std/new/delete/
// vtable/typeinfo stubs.
#include "../source/game/HUD/MenuScreen.h"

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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static RwTexture stubTex;
static int cntDestroyTex, cntRenderState, cntPrimitive, cntPrint;
static int cntProcessPending, cntRemoveTop, lastRemoveOnlyTop;
static int cntMobileQuad, cntMobileQuadPtr, cntMobileSprite;
static float stubStringWidth = 100.0f, stubFontHeight = 20.0f;
static float lastPrintX, lastPrintY, lastWrapx, lastScale;
static int lastEdge, cntSetColor;
static CRGBA lastColor, lastDropColor;
static std::string lastTag, lastAscii;
static bool stubImplements[256];
static int32 stubInputType = 0;
static RwTexture* stubHelpTex = nullptr;
static CVector2D lastMobileQuadA, lastMobileQuadB;

// ---- weak stubs for already-reversed symbols -------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}

#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(RwTexture*, TextureDatabaseGetTexture,
     "_ZN22TextureDatabaseRuntime10GetTextureEPKc", (const char*)) {
    return &stubTex;
}
WEXT(void, MobileMenuDrawQuad,
     "_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA",
     (CVector2D a, CVector2D b, CRGBA*)) {
    cntMobileQuad++;
    lastMobileQuadA = a;
    lastMobileQuadB = b;
}
WEXT(void, MobileMenuDrawQuadPtr,
     "_ZN10MobileMenu8DrawQuadEP9CVector2DP5CRGBA",
     (CVector2D*, CRGBA*)) {
    cntMobileQuadPtr++;
}
WEXT(void, MobileMenuDrawSprite,
     "_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA",
     (RwTexture*, CVector2D*, CVector2D*, CRGBA*)) {
    cntMobileSprite++;
}
WEXT(void, MobileMenuProcessPending, "_ZN10MobileMenu14ProcessPendingEv",
     (void*)) {
    cntProcessPending++;
}
WEXT(void, MobileMenuRemoveTopScreen,
     "_ZN10MobileMenu15RemoveTopScreenEbb",
     (void*, bool onlyTop, bool)) {
    cntRemoveTop++;
    lastRemoveOnlyTop = onlyTop;
}
WEXT(void, CFontSetScale, "_ZN5CFont8SetScaleEf", (float s)) {
    lastScale = s;
}
WEXT(float, CFontGetHeight, "_ZN5CFont9GetHeightEb", (bool)) {
    return stubFontHeight;
}
WEXT(void, CFontSetFontStyle, "_ZN5CFont12SetFontStyleEh", (uint8)) {}
WEXT(float, CFontGetStringWidth, "_ZN5CFont14GetStringWidthEPthh",
     (uint16*, uint8, uint8)) {
    return stubStringWidth;
}
WEXT(void, CFontSetWrapx, "_ZN5CFont8SetWrapxEf", (float w)) {
    lastWrapx = w;
}
WEXT(void, CFontSetDropColor, "_ZN5CFont12SetDropColorE5CRGBA",
     (CRGBA c)) {
    lastDropColor = c;
}
WEXT(void, CFontSetEdge, "_ZN5CFont7SetEdgeEa", (int8 e)) { lastEdge = e; }
WEXT(void, CFontSetColor, "_ZN5CFont8SetColorE5CRGBA", (CRGBA c)) {
    cntSetColor++;
    lastColor = c;
}
WEXT(int32, CFontGetNumberLines, "_ZN5CFont14GetNumberLinesEffPt",
     (float, float, uint16*)) {
    return 3;
}
WEXT(void, CFontPrintString, "_ZN5CFont11PrintStringEffPt",
     (float x, float y, uint16*)) {
    cntPrint++;
    lastPrintX = x;
    lastPrintY = y;
}
WEXT(void, CFontRenderFontBuffer, "_ZN5CFont16RenderFontBufferEv", ()) {}
WEXT(bool, CHIDImplements, "_ZN4CHID10ImplementsE10HIDMapping",
     (int32 m)) {
    return stubImplements[m & 0xFF];
}
WEXT(int32, CHIDGetInputType, "_ZN4CHID12GetInputTypeEv", ()) {
    return stubInputType;
}
WEXT(RwTexture**, CHIDGetHelpSprite,
     "_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_",
     (const char*, int32, CVector2D*, CVector2D*)) {
    return stubHelpTex ? &stubHelpTex : nullptr;
}

// ---- strong doubles for not-yet-reversed symbols ----------------------------
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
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
    "_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi",
    (int32, void*, int32)) {
    cntPrimitive++;
}
static uint16 stubGxt[64];
EXT(uint16*, CTextGet, "_ZN5CText3GetEPKc", (void*, const char* tag)) {
    lastTag = tag;
    return stubGxt;
}
EXT(int32, OSScreenGetWidth, "_Z17OS_ScreenGetWidthv", ()) { return 1920; }
EXT(void, AsciiToGxtChar, "_Z14AsciiToGxtCharPKcPt",
    (const char* src, uint16* dst)) {
    lastAscii = src;
    for (int i = 0; src[i]; i++)
        dst[i] = static_cast<uint16>(src[i]);
}

// ---- globals ---------------------------------------------------------------
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");
alignas(16) uint8 stubRsGlobal[0x20] asm("RsGlobal");
RwOpenGLVertex stubMaVertices[8] asm("maVertices");
alignas(16) uint8 stubTheText[0x10] asm("TheText");
bool stubIsDownloadBack asm("IsDownloadBack");
int32 stubLastDevice asm("lastDevice");
float stubMapModeOpacity asm("mapModeOpacity");
bool stubHideBlips asm("_ZN11CTheScripts23HideAllFrontEndMapBlipsE");
bool stubOffMap asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");

struct TestScreen : MenuScreen {
    int drawBacks = 0, gained = 0;
    MenuScreen* prev = nullptr;
    explicit TestScreen(bool back = true) : MenuScreen(back) {}
    void Render(int) override { MenuScreen::Render(0); }
    void DrawBack(bool) override { drawBacks++; }
    void GainedFocus() override { gained++; }
    void SetPreviousScreen(MenuScreen* p) override { prev = p; }
    using MenuScreen::hasBack;
    using MenuScreen::opacity;
    using MenuScreen::PopScreen;
    using MenuScreen::PushScreen;
    using MenuScreen::Update;
    void BaseGainedFocus() { MenuScreen::GainedFocus(); }
};

static MenuScreen** StackData() {
    return *reinterpret_cast<MenuScreen***>(stubMobileMenu + 0x28);
}
static uint32& StackEntries() {
    return *reinterpret_cast<uint32*>(stubMobileMenu + 0x24);
}
static MenuScreen*& Pending() {
    return *reinterpret_cast<MenuScreen**>(stubMobileMenu + 0x30);
}

int main() {
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
    *reinterpret_cast<int32*>(stubRsGlobal + 8) = 1920;
    *reinterpret_cast<int32*>(stubRsGlobal + 0xC) = 1080;
    stubTex.refCount = 5;

    // Ctor / Update / Render / trivial virtuals.
    {
        TestScreen s(true);
        CHECK(s.arrowTex == &stubTex);
        CHECK(stubTex.refCount == 6);
        CHECK_F(s.opacity, 0.0f);
        CHECK(s.hasBack);
        s.Update(0.1f);
        CHECK_F(s.opacity, 0.5f);
        s.Update(1.0f);
        CHECK_F(s.opacity, 1.0f);
        s.Update(1.0f);
        CHECK_F(s.opacity, 1.0f);
        s.Render(0);
        CHECK(s.drawBacks == 1);
        CHECK(!s.IsFlowScreen() && !s.IsPauseScreen() &&
              !s.IsSaveLoadDeleteScreen() && !s.IsFlow());
        s.BaseGainedFocus();
        s.MenuScreen::SetPreviousScreen(nullptr);
    }
    CHECK(cntDestroyTex == 1);
    {
        TestScreen s(false);
        s.Render(0);
        CHECK(s.drawBacks == 0);
    }

    // PushScreen / PopScreen / OnBack on the global stack.
    TestScreen a, b, c;
    a.opacity = b.opacity = c.opacity = 1.0f;
    TestScreen::PushScreen(&a, true);
    CHECK(StackEntries() == 1 && StackData()[0] == &a && a.gained == 1);
    TestScreen::PushScreen(&b, false);
    CHECK(Pending() == &b && b.prev == &a);
    TestScreen::PushScreen(&c, true); // pending first
    CHECK(cntProcessPending == 1);
    CHECK(StackEntries() == 2 && c.prev == &a && c.gained == 1);
    Pending() = nullptr;
    TestScreen::PopScreen(true);
    CHECK(a.prev == &c); // stack[0] linked to stack[1]
    CHECK(cntRemoveTop == 1 && lastRemoveOnlyTop == 1);
    a.OnBack();
    CHECK(cntRemoveTop == 2 && lastRemoveOnlyTop == 0);

    // DrawQuad by colour: alpha scaled in place, vertices mapped.
    cntPrimitive = 0;
    CRGBA colour(10, 20, 30, 200);
    a.opacity = 0.5f;
    a.DrawQuad(CVector2D(320, 240), CVector2D(640, 480), colour);
    CHECK(colour.a == 200); // by-value temp mutated, not the variable
    CHECK(cntPrimitive == 1);
    CHECK_F(stubMaVertices[0].x, 960.0f);
    CHECK_F(stubMaVertices[0].y, 540.0f);
    CHECK_F(stubMaVertices[3].x, 1680.0f);
    CHECK_F(stubMaVertices[3].y, 1080.0f);
    CHECK(stubMaVertices[0].a == 100 && stubMaVertices[0].z == 1.0f);

    // DrawQuad array + pointer forms mutate inputs, tail to MobileMenu.
    CRGBA colours[4] = {CRGBA(1, 2, 3, 100), CRGBA(1, 2, 3, 100),
                        CRGBA(1, 2, 3, 100), CRGBA(1, 2, 3, 100)};
    a.DrawQuad(CVector2D(320, 240), CVector2D(320, 240), colours);
    CHECK(colours[0].a == 50 && cntMobileQuad == 1);
    CHECK_F(lastMobileQuadA.x, 960.0f);
    CVector2D pos[4] = {{320, 240}, {320, 240}, {320, 240}, {320, 240}};
    a.DrawQuad(pos, colours);
    CHECK_F(pos[0].x, 960.0f);
    CHECK(colours[0].a == 25); // faded twice (quirk)
    CHECK(cntMobileQuadPtr == 1);

    // DrawSprite forms.
    CVector2D uv[4] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}};
    a.DrawSprite(&stubTex, pos, uv, colours, true);
    CHECK(colours[0].a == 25 && cntMobileSprite == 1);
    a.DrawSprite(&stubTex, pos, uv, colours, false);
    CHECK(colours[0].a == 12);
    cntPrimitive = 0;
    a.opacity = 1.0f;
    a.DrawSprite(&stubTex, CRGBA(255, 255, 255, 255), CVector2D(320, 240),
                 CVector2D(640, 480), CVector2D(0.2f, 0.0f),
                 CVector2D(0.8f, 1.0f));
    CHECK(cntPrimitive == 1);
    CHECK_F(stubMaVertices[0].s, 0.2f);
    CHECK_F(stubMaVertices[3].s, 0.8f);
    a.DrawSprite(&stubTex, CRGBA(255, 255, 255, 128), CVector2D(320, 240),
                 CVector2D(640, 480), true);
    CHECK(stubMaVertices[0].a == 128);
    a.DrawSprite(&stubTex, CRGBA(255, 255, 255, 128), CVector2D(320, 240),
                 CVector2D(640, 480), false);
    CHECK(stubMaVertices[0].a == 128); // opacity 1

    // DoesTextWrap: width vs size.x * 1920 / 640.
    stubStringWidth = 300.0f;
    CHECK(!a.DoesTextWrap(stubGxt, 0, CVector2D(120, 27)));
    stubStringWidth = 400.0f;
    CHECK(a.DoesTextWrap(stubGxt, 0, CVector2D(120, 27)));

    // DrawTextDirect alignments, shadow, lines, return value.
    stubStringWidth = 100.0f;
    cntPrint = 0;
    int lines = 0;
    CVector2D r = a.DrawTextDirect(stubGxt, TA_Left, 0,
                                   CRGBA(255, 0, 0, 200), true,
                                   CVector2D(320, 240),
                                   CVector2D(120, 27), false, &lines);
    CHECK(cntPrint == 1 && lines == 3);
    CHECK_F(lastPrintX, 960.0f);
    CHECK_F(lastPrintY, 540.0f);
    CHECK(lastEdge == 1 && lastDropColor.a == 200);
    CHECK_F(r.x, 320.0f);
    CHECK_F(r.y, 320.0f - 100.0f * 480.0f / 1080.0f);
    a.DrawTextDirect(stubGxt, TA_Center, 0, CRGBA(255, 0, 0, 200), false,
                     CVector2D(0, 240), CVector2D(120, 27), false, nullptr);
    CHECK_F(lastPrintX, (1920.0f - 100.0f) * 0.5f); // pos.x ignored
    CHECK(lastEdge == 0 && lastDropColor.a == 0);
    a.DrawTextDirect(stubGxt, TA_Right, 0, CRGBA(255, 0, 0, 200), false,
                     CVector2D(320, 240), CVector2D(120, 27), false,
                     nullptr);
    CHECK_F(lastPrintX, 960.0f + 120.0f * 1080.0f / 480.0f - 100.0f - 0.5f);
    // Alpha 0: no print. Wrap-too-wide sets wrapx to x + sizeX.
    cntPrint = 0;
    stubStringWidth = 500.0f;
    a.DrawTextDirect(stubGxt, TA_Left, 0, CRGBA(255, 0, 0, 0), false,
                     CVector2D(320, 240), CVector2D(120, 27), true, nullptr);
    CHECK(cntPrint == 0);
    CHECK_F(lastWrapx, 960.0f + 270.0f);
    // DrawText wrappers.
    stubStringWidth = 100.0f;
    a.DrawText("FEDS_TB", TA_Left, 0, CRGBA(255, 255, 255, 255), false,
               CVector2D(320, 240), CVector2D(120, 27), false);
    CHECK(lastTag == "FEDS_TB");
    a.DrawText(stubGxt, TA_Left, 0, CRGBA(255, 255, 255, 255), false,
               CVector2D(320, 240), CVector2D(120, 27), false);

    // DrawSlider: segments + percent + nub.
    *reinterpret_cast<RwTexture**>(stubMobileMenu + 0x40) = &stubTex;
    *reinterpret_cast<RwTexture**>(stubMobileMenu + 0x48) = &stubTex;
    *reinterpret_cast<RwTexture**>(stubMobileMenu + 0x50) = &stubTex;
    cntPrimitive = 0;
    a.DrawSlider(CVector2D(100, 100), CVector2D(300, 130), 0.5f, true, 255,
                 false);
    CHECK(lastAscii == "50%");
    CHECK(cntPrimitive == 5); // full L+M, empty M+R, nub
    cntPrimitive = 0;
    a.DrawSlider(CVector2D(100, 100), CVector2D(300, 130), 0.0f, false, 255,
                 true);
    CHECK(lastAscii == "0%");
    CHECK(cntPrimitive == 3); // empty only, no nub

    // DrawBack: arrow + FEDS_TB, then EXIT, then help sprite.
    stubFontHeight = 20.0f;
    cntMobileSprite = 0;
    a.MenuScreen::DrawBack(true);
    CHECK(lastTag == "FEDS_TB");
    CHECK(cntMobileSprite == 1); // arrow
    stubIsDownloadBack = true;
    a.MenuScreen::DrawBack(true);
    CHECK(lastTag == "EXIT");
    stubIsDownloadBack = false;
    stubImplements[0x41] = true;
    stubInputType = 1;
    stubHelpTex = &stubTex;
    cntPrimitive = 0;
    cntMobileSprite = 0;
    a.MenuScreen::DrawBack(true);
    CHECK(cntMobileSprite == 0); // help sprite instead of arrow
    CHECK(cntPrimitive >= 1);
    stubImplements[0x41] = false;

    std::free(StackData());
    if (failures == 0)
        std::printf("test_menu_screen: all ok\n");
    return failures ? 1 : 0;
}
