// MenuScreen — FrontEnd/MobileMenu.cpp. Reversed from the
// arm64 disassembly of the locked target; NOT verified on
// device.
//
// Quirks preserved (TERAMATI):
// - DrawQuad/DrawSprite scale alpha by opacity in place: the
//   caller's CRGBA/position arrays are mutated, so drawing
//   twice with the same arrays fades twice.
// - DrawTextDirect TA_Center ignores pos.x (centres on the OS
//   screen width); TA_Right subtracts an extra 0.5. Text is
//   only printed when the unscaled colour alpha is non-zero.
// - DoesTextWrap compares against size.x * screenWidth / 640
//   while the font scale uses screenHeight / 480.
// - DrawBack recomputes the title-safe top identically when
//   it is below 440.5 (inlined helper, same SetScale value).
// - DrawSlider's second bool is unused; the percent text is
//   drawn twice (right-aligned light, left-aligned dark) with
//   complementary alphas driven by the middle segment.
// - PushScreen/PopScreen/OnBack operate on gMobileMenu's
//   stack, not on `this` (Push/Pop are static).
#include "MenuScreen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// gMobileMenu fields this TU touches (offsets TERAMATI; the
// canonical MobileMenu definition is in MobileMenu.h, which
// cannot be included here until its minimal MenuScreen is
// replaced by MenuScreen.h — see header note).
struct RawMobileMenu {
    uint8 pad00[0x20];
    uint32 stackNumAlloced; // 0x20
    uint32 stackNumEntries; // 0x24
    MenuScreen** stackData; // 0x28
    MenuScreen* pendingScreen; // 0x30
    uint8 pad38[0x40 - 0x38];
    RwTexture* sliderEmpty; // 0x40
    RwTexture* sliderFull;  // 0x48
    RwTexture* sliderNub;   // 0x50
    uint8 pad58[0x68 - 0x58];
    int32 waypointBlip;     // 0x68
    uint8 pad6C[0x8D - 0x6C];
    bool isMapMode;         // 0x8D
    bool pointerMode;       // 0x8E
    uint8 pad8F[0x90 - 0x8F];
    CVector2D pointerCoords[4]; // 0x90
    int32 pointerState[4];      // 0xB0
};

namespace {

extern "C" {
RwTexture* TextureDatabaseGetTexture(const char* name)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");
void RwTextureDestroy(RwTexture* tex) asm("_Z16RwTextureDestroyP9RwTexture");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void RwIm2DRenderPrimitiveBugfix(int32 type, void* verts, int32 count)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");
void MobileMenuDrawQuad(CVector2D a, CVector2D b, CRGBA* colours)
    asm("_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA");
void MobileMenuDrawQuadPtr(CVector2D* pos, CRGBA* colours)
    asm("_ZN10MobileMenu8DrawQuadEP9CVector2DP5CRGBA");
void MobileMenuDrawSprite(RwTexture* tex, CVector2D* pos, CVector2D* uv,
                          CRGBA* colours)
    asm("_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA");
void MobileMenuProcessPending(void* self)
    asm("_ZN10MobileMenu14ProcessPendingEv");
void MobileMenuRemoveTopScreen(void* self, bool onlyTop, bool keepIfEmpty)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
uint16* CTextGet(void* self, const char* tag) asm("_ZN5CText3GetEPKc");
void CFontSetScale(float scale) asm("_ZN5CFont8SetScaleEf");
float CFontGetHeight(bool a) asm("_ZN5CFont9GetHeightEb");
void CFontSetFontStyle(uint8 style) asm("_ZN5CFont12SetFontStyleEh");
float CFontGetStringWidth(uint16* text, uint8 a, uint8 b)
    asm("_ZN5CFont14GetStringWidthEPthh");
void CFontSetWrapx(float w) asm("_ZN5CFont8SetWrapxEf");
void CFontSetDropColor(CRGBA colour) asm("_ZN5CFont12SetDropColorE5CRGBA");
void CFontSetEdge(int8 edge) asm("_ZN5CFont7SetEdgeEa");
void CFontSetColor(CRGBA colour) asm("_ZN5CFont8SetColorE5CRGBA");
int32 CFontGetNumberLines(float x, float y, uint16* text)
    asm("_ZN5CFont14GetNumberLinesEffPt");
void CFontPrintString(float x, float y, uint16* text)
    asm("_ZN5CFont11PrintStringEffPt");
void CFontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
bool CHIDImplements(int32 mapping) asm("_ZN4CHID10ImplementsE10HIDMapping");
int32 CHIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
RwTexture** CHIDGetHelpSprite(const char* name, int32 mapping,
                              CVector2D* uvA, CVector2D* uvB)
    asm("_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_");
int32 OSScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
void AsciiToGxtChar(const char* src, uint16* dst)
    asm("_Z14AsciiToGxtCharPKcPt");
} // extern "C"

} // namespace

extern RawMobileMenu gMobileMenuRaw asm("gMobileMenu");
extern uint8 rsGlobalRaw[] asm("RsGlobal"); // width +8, height +0xC
extern RwOpenGLVertex maVertices[] asm("maVertices");
extern uint8 theTextRaw[] asm("TheText");
extern bool isDownloadBack asm("IsDownloadBack");
extern int32 lastDevice asm("lastDevice");
extern float mapModeOpacity asm("mapModeOpacity");
extern bool hideAllFrontEndMapBlips
    asm("_ZN11CTheScripts23HideAllFrontEndMapBlipsE");
extern bool bPlayerIsOffTheMap asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");

namespace {

float ScreenWidth() {
    return static_cast<float>(*reinterpret_cast<int32*>(rsGlobalRaw + 8));
}
float ScreenHeight() {
    return static_cast<float>(*reinterpret_cast<int32*>(rsGlobalRaw + 0xC));
}

// Menu coords (640x480 centred) to screen pixels.
CVector2D ToScreen(CVector2D p) {
    float h = ScreenHeight();
    return CVector2D(ScreenWidth() * 0.5f + (p.x - 320.0f) * h / 480.0f,
                     p.y * h / 480.0f);
}

uint8 ScaleAlpha(float opacity, uint8 a) {
    return static_cast<uint8>(
        static_cast<int32>(opacity * static_cast<float>(a)));
}

void ScaleAlphas(float opacity, CRGBA* colours) {
    for (int i = 0; i < 4; i++)
        colours[i].a = ScaleAlpha(opacity, colours[i].a);
}

void FillQuad(const CVector2D pos[4], const CVector2D uv[4],
              const CRGBA colours[4], void* raster) {
    RwRenderStateSet(1, raster);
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

// Rect from corners a/b with uv corners uvA/uvB, one colour.
void DrawRect(RwTexture* tex, CRGBA colour, CVector2D a, CVector2D b,
              CVector2D uvA, CVector2D uvB) {
    CVector2D pos[4] = {{a.x, a.y}, {b.x, a.y}, {a.x, b.y}, {b.x, b.y}};
    CVector2D uv[4] = {{uvA.x, uvA.y}, {uvB.x, uvA.y},
                       {uvA.x, uvB.y}, {uvB.x, uvB.y}};
    CRGBA colours[4] = {colour, colour, colour, colour};
    FillQuad(pos, uv, colours, tex ? tex->raster : nullptr);
}

float Clamp01(float v) {
    float m = std::fmin(v, 1.0f);
    return v < 0.0f ? 0.0f : m;
}

// OSArray<MenuScreen*> pushBack, inlined in the original.
void PushBack(RawMobileMenu& menu, MenuScreen* screen) {
    if (menu.stackNumAlloced < menu.stackNumEntries + 1) {
        uint32 newCap = 4 * (menu.stackNumEntries + 1) / 3 + 3;
        auto* buf = static_cast<MenuScreen**>(
            std::malloc(newCap * sizeof(MenuScreen*)));
        if (menu.stackData) {
            std::memcpy(buf, menu.stackData,
                        menu.stackNumEntries * sizeof(MenuScreen*));
            std::free(menu.stackData);
        }
        menu.stackNumAlloced = newCap;
        menu.stackData = buf;
    }
    menu.stackData[menu.stackNumEntries++] = screen;
}

// Previous-screen link shared by PopScreen/OnBack.
void LinkPrevious() {
    RawMobileMenu& menu = gMobileMenuRaw;
    if (menu.stackNumEntries >= 2)
        menu.stackData[menu.stackNumEntries - 2]->SetPreviousScreen(
            menu.stackData[menu.stackNumEntries - 1]);
}

} // namespace

// 0x35387C
MenuScreen::MenuScreen(bool hasBack_) : hasBack(hasBack_) {
    arrowTex = TextureDatabaseGetTexture("menu_selector");
    arrowTex->refCount++;
    opacity = 0.0f;
}

// 0x3538D0 (D0 in the locked build is a `brk #1` trap)
MenuScreen::~MenuScreen() {
    if (arrowTex) {
        RwTextureDestroy(arrowTex);
        arrowTex = nullptr;
    }
}

// 0x353910 — opacity stored before clamping to 1.
void MenuScreen::Update(float dt) {
    if (opacity < 1.0f) {
        opacity += dt * 5.0f;
        if (opacity > 1.0f)
            opacity = 1.0f;
    }
}

// 0x3544CC — pure virtual, defined out-of-line.
void MenuScreen::Render(int) {
    if (hasBack)
        DrawBack(true);
}

// 0x357E0C
void MenuScreen::GainedFocus() {}

// 0x3544E8
void MenuScreen::PushScreen(MenuScreen* screen, bool immediate) {
    RawMobileMenu& menu = gMobileMenuRaw;
    if (menu.stackNumEntries != 0)
        screen->SetPreviousScreen(
            menu.stackData[menu.stackNumEntries - 1]);
    if (menu.pendingScreen)
        MobileMenuProcessPending(&menu);
    if (!immediate) {
        menu.pendingScreen = screen;
        return;
    }
    PushBack(menu, screen);
    screen->GainedFocus();
}

// 0x3546DC
void MenuScreen::PopScreen(bool onlyTop) {
    LinkPrevious();
    MobileMenuRemoveTopScreen(&gMobileMenuRaw, onlyTop, false);
}

// 0x357E10
void MenuScreen::SetPreviousScreen(MenuScreen*) {}

// 0x357E14
bool MenuScreen::IsFlowScreen() { return false; }

// 0x357E1C
bool MenuScreen::IsPauseScreen() { return false; }

// 0x357E24
bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }

// 0x354858
void MenuScreen::DrawQuad(CVector2D a, CVector2D b, CRGBA* colours) {
    ScaleAlphas(opacity, colours);
    MobileMenuDrawQuad(ToScreen(a), ToScreen(b), colours);
}

// 0x354A30
void MenuScreen::DrawQuad(CVector2D a, CVector2D b, CRGBA colour) {
    colour.a = ScaleAlpha(opacity, colour.a);
    DrawRect(nullptr, colour, ToScreen(a), ToScreen(b),
             CVector2D(0.0f, 0.0f), CVector2D(1.0f, 1.0f));
}

// 0x354B74 — pos transformed in place.
void MenuScreen::DrawQuad(CVector2D* pos, CRGBA* colours) {
    ScaleAlphas(opacity, colours);
    for (int i = 0; i < 4; i++)
        pos[i] = ToScreen(pos[i]);
    MobileMenuDrawQuadPtr(pos, colours);
}

// 0x354390 — pos transformed in place.
void MenuScreen::DrawSprite(RwTexture* tex, CVector2D* pos, CVector2D* uv,
                            CRGBA* colours, bool keepAlpha) {
    if (!keepAlpha)
        ScaleAlphas(opacity, colours);
    for (int i = 0; i < 4; i++)
        pos[i] = ToScreen(pos[i]);
    MobileMenuDrawSprite(tex, pos, uv, colours);
}

// 0x35422C
void MenuScreen::DrawSprite(RwTexture* tex, CRGBA colour, CVector2D a,
                            CVector2D b, CVector2D uvA, CVector2D uvB) {
    colour.a = ScaleAlpha(opacity, colour.a);
    DrawRect(tex, colour, ToScreen(a), ToScreen(b), uvA, uvB);
}

// 0x354FF4
void MenuScreen::DrawSprite(RwTexture* tex, CRGBA colour, CVector2D a,
                            CVector2D b, bool keepAlpha) {
    if (!keepAlpha)
        colour.a = ScaleAlpha(opacity, colour.a);
    DrawRect(tex, colour, ToScreen(a), ToScreen(b),
             CVector2D(0.0f, 0.0f), CVector2D(1.0f, 1.0f));
}

// 0x35525C
bool MenuScreen::DoesTextWrap(uint16* text, int font, CVector2D size) {
    CFontSetFontStyle(static_cast<uint8>(font));
    CFontSetScale(size.y * 0.05f * ScreenHeight() / 480.0f);
    CFontSetWrapx(ScreenWidth());
    float width = CFontGetStringWidth(text, 1, 0);
    return width > size.x * ScreenWidth() / 640.0f;
}

// 0x3552F8
CVector2D MenuScreen::DrawTextDirect(uint16* text, TextAlign align,
                                     int font, CRGBA colour, bool shadow,
                                     CVector2D pos, CVector2D size,
                                     bool wrap, int* numLines) {
    uint8 alpha = ScaleAlpha(opacity, colour.a);
    if (shadow) {
        CFontSetDropColor(CRGBA(0, 0, 0, alpha));
        CFontSetEdge(1);
    } else {
        CFontSetDropColor(CRGBA(0, 0, 0, 0));
        CFontSetEdge(0);
    }
    CFontSetColor(CRGBA(colour.r, colour.g, colour.b, alpha));
    CFontSetFontStyle(static_cast<uint8>(font));
    float h = ScreenHeight();
    float scale = size.y * 0.05f * h / 480.0f;
    float sizeX = size.x * h / 480.0f;
    CFontSetScale(scale);
    float width = CFontGetStringWidth(text, 1, 0);
    float height = CFontGetHeight(false);
    bool wrapTooWide = width > sizeX && wrap;
    if (width > sizeX && !wrap) {
        CFontSetScale(scale * sizeX / width);
        float newHeight = CFontGetHeight(false);
        pos.y += (height - newHeight) * 0.5f;
        width = sizeX;
    }
    float x = ScreenWidth() * 0.5f + (pos.x - 320.0f) * h / 480.0f;
    CFontSetWrapx(wrapTooWide ? sizeX + x : ScreenWidth());
    float y = pos.y * h / 480.0f;
    int32 osWidth = OSScreenGetWidth();
    if (align == TA_Right) {
        x += sizeX - width - 0.5f;
    } else if (align == TA_Center) {
        x = (static_cast<float>(osWidth) - width) * 0.5f;
    }
    if (numLines)
        *numLines = static_cast<int16>(CFontGetNumberLines(x, y, text));
    if (colour.a != 0)
        CFontPrintString(x, y, text);
    float w = ScreenWidth();
    // Menu-coord left/right of the printed text. The sign was
    // mirrored (r17 hud: orig 120.889, rev 519.111 = 640-orig
    // at 1920x1080, centre x 512, width 896).
    return CVector2D((x * 480.0f - w * 240.0f) / h + 320.0f,
                     ((width + x) * 480.0f - w * 240.0f) / h +
                         320.0f);
}

// 0x35417C
CVector2D MenuScreen::DrawText(const char* tag, TextAlign align, int font,
                               CRGBA colour, bool shadow, CVector2D pos,
                               CVector2D size, bool wrap) {
    return DrawTextDirect(CTextGet(theTextRaw, tag), align, font, colour,
                          shadow, pos, size, wrap, nullptr);
}

// 0x3555A8
CVector2D MenuScreen::DrawText(uint16* text, TextAlign align, int font,
                               CRGBA colour, bool shadow, CVector2D pos,
                               CVector2D size, bool wrap) {
    return DrawTextDirect(text, align, font, colour, shadow, pos, size,
                          wrap, nullptr);
}

// 0x3555DC
void MenuScreen::DrawSlider(CVector2D pos, CVector2D end, float frac,
                            bool drawNub, uint8 alpha, bool) {
    float width = end.x - pos.x;
    float height = end.y - pos.y;
    float ratio = height / width;
    float left = Clamp01(frac / ratio);
    float mid = Clamp01((frac - ratio) / (1.0f - 2.0f * ratio));
    float right = Clamp01((frac - (1.0f - ratio)) / ratio);
    RawMobileMenu& menu = gMobileMenuRaw;
    CRGBA white(255, 255, 255, alpha);
    float midX = pos.x + height;
    float rightX = pos.x + width - height;
    float bottom = pos.y + height;
    if (left != 0.0f)
        DrawSprite(menu.sliderFull, white, pos,
                   CVector2D(pos.x + height * left, bottom),
                   CVector2D(0.0f, 0.0f),
                   CVector2D(static_cast<float>(left * 0.2), 1.0f));
    if (mid != 0.0f)
        DrawSprite(menu.sliderFull, white, CVector2D(midX, pos.y),
                   CVector2D(midX + (width - 2.0f * height) * mid, bottom),
                   CVector2D(0.2f, 0.0f),
                   CVector2D(0.2f + 0.6f * mid, 1.0f));
    if (right != 0.0f)
        DrawSprite(menu.sliderFull, white, CVector2D(rightX, pos.y),
                   CVector2D(rightX + height * right, bottom),
                   CVector2D(0.8f, 0.0f),
                   CVector2D(0.8f + 0.2f * right, 1.0f));
    if (left != 1.0f)
        DrawSprite(menu.sliderEmpty, white,
                   CVector2D(pos.x + height * left, pos.y),
                   CVector2D(midX, bottom),
                   CVector2D(0.2f * left, 0.0f), CVector2D(0.2f, 1.0f));
    if (mid != 1.0f)
        DrawSprite(menu.sliderEmpty, white,
                   CVector2D(midX + (width - 2.0f * height) * mid, pos.y),
                   CVector2D(rightX, bottom),
                   CVector2D(static_cast<float>(0.6f * mid + 0.2), 0.0f),
                   CVector2D(0.8f, 1.0f));
    if (right != 1.0f)
        DrawSprite(menu.sliderEmpty, white,
                   CVector2D(rightX + height * right, pos.y),
                   CVector2D(pos.x + width, bottom),
                   CVector2D(0.8f + 0.2f * right, 0.0f),
                   CVector2D(1.0f, 1.0f));
    char buf[16];
    uint16 gxt[16];
    std::sprintf(buf, "%d%%", static_cast<int32>(frac * 100.0f));
    AsciiToGxtChar(buf, gxt);
    float light = Clamp01(5.0f - 5.0f * mid);
    CVector2D textPos(pos.x + 4.0f, pos.y + 3.0f);
    CVector2D textSize(width - 8.0f, height - 5.0f);
    if (light != 0.0f)
        DrawTextDirect(gxt, TA_Right, 1,
                       CRGBA(240, 240, 240,
                             ScaleAlpha(light, alpha)),
                       false, textPos, textSize, false, nullptr);
    if (1.0f - light != 0.0f)
        DrawTextDirect(gxt, TA_Left, 1,
                       CRGBA(0, 0, 0, ScaleAlpha(1.0f - light, alpha)),
                       false, textPos, textSize, false, nullptr);
    CFontRenderFontBuffer();
    if (drawNub) {
        float nubX = pos.x + (width - height) * frac;
        DrawSprite(menu.sliderNub, white, CVector2D(nubX, pos.y),
                   CVector2D(nubX + height, bottom), false);
    }
}

// 0x355AFC
void MenuScreen::OnBack() {
    LinkPrevious();
    MobileMenuRemoveTopScreen(&gMobileMenuRaw, false, false);
}

namespace {

// Help sprite for a HID mapping, drawn 20x20 at (x, y).
void DrawHelpSprite(MenuScreen* screen, int32 mapping, float x, float y) {
    CVector2D uvA(0.0f, 0.0f);
    CVector2D uvB(1.0f, 1.0f);
    RwTexture** tex = CHIDGetHelpSprite(nullptr, mapping, &uvA, &uvB);
    if (tex)
        screen->DrawSprite(*tex, CRGBA(255, 255, 255, 255),
                           CVector2D(x, y), CVector2D(x + 20.0f, y + 20.0f),
                           uvA, uvB);
}

} // namespace

// 0x3539BC
void MenuScreen::DrawBack(bool drawSelectHelp) {
    float w = ScreenWidth();
    float h = ScreenHeight();
    // Title-safe left edge (inlined helper) and top.
    float left = ((w - std::fmax(w * 0.0f, 12.5f)) * 480.0f +
                  w * -240.0f) /
                 h;
    CFontSetScale(h * 1.35f / 480.0f);
    float top = (h - CFontGetHeight(false)) * 480.0f / h;
    if (top < 440.5f) {
        CFontSetScale(h * 1.35f / 480.0f);
        top = (h - CFontGetHeight(false)) * 480.0f / h;
    }
    float centreX = left + 320.0f;
    RawMobileMenu& menu = gMobileMenuRaw;
    bool hover = false;
    if (menu.pointerMode) {
        CVector2D p = menu.pointerCoords[lastDevice];
        hover = p.y <= top + 27.0f && p.y >= top &&
                p.x >= centreX - 120.0f && p.x <= centreX &&
                menu.pointerState[lastDevice] == 3;
    }
    uint8 grey = hover ? 240 : 255;
    float textX = centreX - 120.0f;
    DrawTextDirect(CTextGet(theTextRaw,
                            isDownloadBack ? "EXIT" : "FEDS_TB"),
                   TA_Right, 0, CRGBA(grey, grey, grey, 255), true,
                   CVector2D(textX, top), CVector2D(120.0f, 27.0f),
                   false, nullptr);
    if (CHIDImplements(0x41) && CHIDGetInputType() != 2) {
        DrawHelpSprite(this, 0x41, textX - 25.0f, top + 5.0f);
    } else {
        CVector2D pos[4] = {{textX - 4.0f, top + 4.0f},
                            {textX - 4.0f, top + 23.0f},
                            {textX - 32.0f, top + 4.0f},
                            {textX - 32.0f, top + 23.0f}};
        CVector2D uv[4] = {{0.0f, 0.0f}, {1.0f, 0.0f},
                           {0.0f, 1.0f}, {1.0f, 1.0f}};
        CRGBA colours[4] = {CRGBA(255, 255, 255, 255),
                            CRGBA(255, 255, 255, 255),
                            CRGBA(255, 255, 255, 255),
                            CRGBA(255, 255, 255, 255)};
        DrawSprite(arrowTex, pos, uv, colours, false);
    }
    if (CHIDImplements(0x40) && CHIDGetInputType() == 1 &&
        drawSelectHelp) {
        if (menu.isMapMode) {
            if (!(hideAllFrontEndMapBlips || bPlayerIsOffTheMap)) {
                DrawTextDirect(
                    CTextGet(theTextRaw,
                             menu.waypointBlip != 0 ? "FEH_REM"
                                                    : "FEH_WAY"),
                    TA_Right, 0, CRGBA(255, 255, 255, 255), true,
                    CVector2D(centreX - 90.0f, top - 25.0f),
                    CVector2D(90.0f, 27.0f), false, nullptr);
                DrawHelpSprite(this, 0x40, textX - 25.0f, top - 20.0f);
            }
        } else {
            DrawTextDirect(CTextGet(theTextRaw, "FEH_SEL"), TA_Right, 0,
                           CRGBA(255, 255, 255, 255), true,
                           CVector2D(textX, top - 25.0f),
                           CVector2D(120.0f, 27.0f), false, nullptr);
            DrawHelpSprite(this, 0x40, textX - 25.0f, top - 20.0f);
        }
    }
    if (menu.isMapMode && mapModeOpacity == 1.0f &&
        CHIDGetInputType() == 1 && CHIDImplements(0x60) &&
        CHIDImplements(0x61)) {
        DrawTextDirect(CTextGet(theTextRaw, "FEI_ZOO"), TA_Right, 0,
                       CRGBA(255, 255, 255, 255), true,
                       CVector2D(textX, 20.0f), CVector2D(120.0f, 27.0f),
                       false, nullptr);
        DrawHelpSprite(this, 0x61, textX - 25.0f, 25.0f);
        DrawHelpSprite(this, 0x60, textX - 45.0f, 25.0f);
    }
}

// 0x357E2C
bool MenuScreen::IsFlow() { return false; }
