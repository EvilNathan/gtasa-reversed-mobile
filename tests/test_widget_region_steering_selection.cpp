// Host tests for CWidgetRegionSteeringSelection (reversed,
// not device-verified). Stubs for symbols already reversed in
// the repo are weak; not-yet-reversed externals that have weak
// inert stubs in collision_stubs.cpp are strong here. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs for the
// class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionSteeringSelection.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static bool g_implements[128], g_replaces[128], g_hidReleased[128];
static bool g_pressedPos, g_pressedNeg;
static bool g_baseTouched, g_baseReleased;
static bool g_keyboard;
static int32 g_keyboardKey;
static int g_regionUpdateCount, g_manageAlphaCount;
static int32 g_regionFlags;
static HIDMapping g_regionMapping;
static char g_texNames[8][64];
static void* g_texSprites[8];
static int g_texCalls;
static double g_time;

struct Seq {
    CVector2D v[8];
    int n, idx, calls;
    void Reset() { n = idx = calls = 0; }
    void Push(float x, float y) { v[n++] = CVector2D(x, y); }
    CVector2D Next() {
        calls++;
        if (!n)
            return CVector2D(0.0f, 0.0f);
        return v[idx < n ? idx++ : n - 1];
    }
};
static Seq g_touchPos;

static void* g_drawSprite[24];
static CRect g_drawRect[24];
static CRGBA g_drawColour[24];
static float g_drawAngle[24];
static int g_drawCalls;
static CRect g_xluRect[8];
static CRGBA g_xluColour[8][4];
static int g_xluCalls;
static char g_printKeys[16][64];
static float g_printX[16], g_printY[16];
static int g_printCalls;
static float g_stringWidth; // returned for every key
static float g_fontScale;
static int g_setScaleCalls;
static float g_wrapx, g_centreSize;
static int g_fontStyle, g_orientation;
static int16 g_lines;
static int g_numberLinesCalls;
static char g_numberLinesKeys[16][64];
static float g_numberLinesX[16], g_numberLinesY[16];

// ---- strong stubs: not yet reversed, weak stub in
// collision_stubs.cpp ----------------------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

CWidgetRegion::CWidgetRegion(char const* name,
                             WidgetPosition const& pos,
                             int32 flags, HIDMapping mapping)
    : CWidget(name, pos, (uint32)flags, mapping) {
    g_regionFlags = flags;
    g_regionMapping = mapping;
}
void CWidgetRegion::Draw() {}
char const* CWidgetRegion::GetName() { return "Region"; }
bool CWidgetRegion::IsRegion() { return true; }
void CWidgetRegion::Update() { g_regionUpdateCount++; }

static char g_textBuf[64];
void* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
void* TextGetStub(void*, char const* key) {
    std::strncpy(g_textBuf, key, sizeof(g_textBuf) - 1);
    g_textBuf[sizeof(g_textBuf) - 1] = '\0';
    return g_textBuf;
}
alignas(8) char TheTextStub[64] asm("TheText");

bool KeyboardStateStub(int32 key)
    asm("_Z17LIB_KeyboardState13OSKeyboardKey");
bool KeyboardStateStub(int32 key) {
    g_keyboardKey = key;
    return g_keyboard;
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
      m_RectScreen(0.0f, 448.0f, 640.0f, 0.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(255, 255, 255, 0),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool) {
    if (g_texCalls < 8) {
        std::strncpy(g_texNames[g_texCalls], name, 63);
        g_texSprites[g_texCalls] = &sprite;
    }
    g_texCalls++;
}
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK bool CWidget::CoordsAreInsideWidget(CVector2D const&, bool) {
    return false;
}
WEAK void CWidget::DrawHelpIcon(char const*, float, float, float,
                                int32) {}
WEAK void CWidget::Draw() {}
WEAK float CWidget::GetPinchDistance() { return 0.0f; }
WEAK float CWidget::GetWidgetValue() { return 0.0f; }
WEAK void CWidget::GetWidgetValue2(float*, float*) {}
WEAK bool CWidget::IsButton() { return false; }
WEAK bool CWidget::IsDoubleTapped() { return false; }
WEAK bool CWidget::IsHeldDown() { return false; }
WEAK bool CWidget::IsPinchZooming(CVector2D*) { return false; }
WEAK bool CWidget::IsReleased(CVector2D*) { return g_baseReleased; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return false; }
WEAK bool CWidget::IsSwipedRight() { return false; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D*) { return g_baseTouched; }
WEAK void CWidget::OnInitialTouch() {}
WEAK void CWidget::OnPinchZoomStart() {}
WEAK void CWidget::OnReleasedTouch() {}
WEAK void CWidget::OnSwipeTouch() {}
WEAK void CWidget::Pulsate() {}
WEAK void CWidget::SetEquippedItem(int32) {}
WEAK void CWidget::SetSliderRange(float, float) {}
WEAK void CWidget::SetWidgetValue(float) {}
WEAK void CWidget::SetWidgetValue2(float, float) {}
WEAK void CWidget::SetWidgetValue3(float, float, float) {}
WEAK void CWidget::SetWidgetInfo(char*, float, bool, bool, bool,
                                 bool, int32) {}
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32,
                                  char*, char*) {}
WEAK void CWidget::Update() {}
WEAK void CWidget::Visualize() {}
WEAK float CWidget::SWIPE_DISTANCE = 10.0f;
WEAK CWidget* CWidget::m_pInitialTouchWidget[4];
WEAK CWidget* CWidget::m_pReleasedWidget[4];
WEAK CWidget* CWidget::m_pSwipedWidget[4];
WEAK CWidget* CWidget::m_pPinchZoomWidget;
WEAK CVector2D CWidget::m_vecTouchAnchor[4];
WEAK double CWidget::m_fTime;
WEAK double CWidget::m_fElapsedTime;
WEAK bool CWidget::m_bInsidePause;

WEAK CVector2D CTouchInterface::GetTouchPosition(int32) {
    return g_touchPos.Next();
}
WEAK bool CHID::Implements(HIDMapping m) { return g_implements[m]; }
WEAK bool CHID::Replaces(HIDMapping m) { return g_replaces[m]; }
WEAK bool CHID::IsReleased(HIDMapping m) {
    return g_hidReleased[m];
}

// CFont statics declared in Widget.h.
WEAK void CFont::SetFontStyle(uint8 s) { g_fontStyle = s; }
WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetScale(float s) {
    g_fontScale = s;
    g_setScaleCalls++;
}
WEAK void CFont::SetOrientation(uint8 o) { g_orientation = o; }
WEAK void CFont::SetCentreSize(float s) { g_centreSize = s; }
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetColor(CRGBA) {}
WEAK void CFont::SetDropColor(CRGBA) {}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    if (g_printCalls < 16) {
        std::strncpy(g_printKeys[g_printCalls], (char*)text, 63);
        g_printX[g_printCalls] = x;
        g_printY[g_printCalls] = y;
    }
    g_printCalls++;
}

// ---- weak stubs: external asm-labelled symbols ---------------------
static void RecordDraw(void* sprite, CRect const& rect,
                       CRGBA const& colour, float angle) {
    if (g_drawCalls < 24) {
        g_drawSprite[g_drawCalls] = sprite;
        g_drawRect[g_drawCalls] = rect;
        g_drawColour[g_drawCalls] = colour;
        g_drawAngle[g_drawCalls] = angle;
    }
    g_drawCalls++;
}
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour) {
    RecordDraw(sprite, rect, colour, -999.0f);
}
WEAK void SpriteDrawRotatedStub(void* sprite, CRect& rect,
                                float angle, CRGBA const& colour)
    asm("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA");
WEAK void SpriteDrawRotatedStub(void* sprite, CRect& rect,
                                float angle, CRGBA const& colour) {
    RecordDraw(sprite, rect, colour, angle);
}
WEAK void DrawRectXLUStub(CRect const& rect, CRGBA const& c1,
                          CRGBA const& c2, CRGBA const& c3,
                          CRGBA const& c4)
    asm("_ZN9CSprite2d11DrawRectXLUERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRectXLUStub(CRect const& rect, CRGBA const& c1,
                          CRGBA const& c2, CRGBA const& c3,
                          CRGBA const& c4) {
    if (g_xluCalls < 8) {
        g_xluRect[g_xluCalls] = rect;
        g_xluColour[g_xluCalls][0] = c1;
        g_xluColour[g_xluCalls][1] = c2;
        g_xluColour[g_xluCalls][2] = c3;
        g_xluColour[g_xluCalls][3] = c4;
    }
    g_xluCalls++;
}
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8) {
    return g_stringWidth;
}
WEAK float FontGetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontGetHeightStub(bool) { return 20.0f; }
WEAK int16 FontGetNumberLinesStub(float x, float y, uint16* text)
    asm("_ZN5CFont14GetNumberLinesEffPt");
WEAK int16 FontGetNumberLinesStub(float x, float y, uint16* text) {
    if (g_numberLinesCalls < 16) {
        std::strncpy(g_numberLinesKeys[g_numberLinesCalls],
                     (char*)text, 63);
        g_numberLinesX[g_numberLinesCalls] = x;
        g_numberLinesY[g_numberLinesCalls] = y;
    }
    g_numberLinesCalls++;
    int16 lines = g_lines;
    if (g_lines > 2)
        g_lines--; // shrinking scale eventually fits
    return lines;
}
WEAK void FontRenderFontBufferStub()
    asm("_ZN5CFont16RenderFontBufferEv");
WEAK void FontRenderFontBufferStub() {}
WEAK bool HIDPosStub(HIDMapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
WEAK bool HIDPosStub(HIDMapping) { return g_pressedPos; }
WEAK bool HIDNegStub(HIDMapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
WEAK bool HIDNegStub(HIDMapping) { return g_pressedNeg; }
WEAK double OSTimeStub() asm("_Z15OS_TimeAccuratev");
WEAK double OSTimeStub() { return g_time; }
struct RsGlobalStubType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalStubType RsGlobalStub asm("RsGlobal");

// ---- fixture --------------------------------------------------------
static void Reset() {
    std::memset(g_implements, 0, sizeof(g_implements));
    std::memset(g_replaces, 0, sizeof(g_replaces));
    std::memset(g_hidReleased, 0, sizeof(g_hidReleased));
    g_pressedPos = g_pressedNeg = false;
    g_baseTouched = g_baseReleased = false;
    g_keyboard = true;
    g_keyboardKey = -1;
    g_regionUpdateCount = g_manageAlphaCount = 0;
    g_texCalls = 0;
    g_drawCalls = g_xluCalls = g_printCalls = 0;
    g_stringWidth = 10.0f;
    g_setScaleCalls = 0;
    g_lines = 1;
    g_numberLinesCalls = 0;
    g_touchPos.Reset();
    CWidget::m_pInitialTouchWidget[0] = nullptr;
    RsGlobalStub.maximumWidth = 640;
    RsGlobalStub.maximumHeight = 448;
}

int main() {
    // ---- ctor / name / rects ----
    Reset();
    g_time = 1000.0;
    CWidgetRegionSteeringSelection* w =
        new CWidgetRegionSteeringSelection(
            "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_regionFlags == 8192);
    CHECK(g_regionMapping == HID_MAPPING_UNKNOWN);
    CHECK_F(w->m_fFadeRate, 768.0f); // untouched by this ctor
    CHECK(w->m_nCurrentSelection == -1);
    CHECK(w->m_nInitialSelection == -1);
    CHECK(w->GetCurrentSelection() == -1);
    CHECK(std::strcmp(w->GetName(), "Steering Selection") == 0);
    CHECK(w->IsRegion());
    CHECK(g_texCalls == 6);
    CHECK(std::strcmp(g_texNames[0], "white") == 0);
    CHECK(g_texSprites[0] == &w->mSpriteOverlay);
    CHECK(std::strcmp(g_texNames[1], "hud_analognub") == 0);
    CHECK(g_texSprites[1] == &w->mSpriteNub);
    CHECK(std::strcmp(g_texNames[2], "hud_circle") == 0);
    CHECK(g_texSprites[2] == &w->mSpriteCircle);
    CHECK(std::strcmp(g_texNames[3], "hud_left") == 0);
    CHECK(g_texSprites[3] == &w->mSpriteLeft);
    CHECK(std::strcmp(g_texNames[4], "hud_right") == 0);
    CHECK(g_texSprites[4] == &w->mSpriteRight);
    CHECK(std::strcmp(g_texNames[5], "Arrow") == 0);
    CHECK(g_texSprites[5] == &w->mSpriteArrow);
    // screen 0..640 x 0..448, h' = 444: 17.5/10/27.5/22.5/22.5%
    // with 1px gaps
    CHECK_F(w->mTitle.bottom, 0.0f);
    CHECK_F(w->mTitle.top, 77.7f);
    CHECK_F(w->mInfo.bottom, 78.7f);
    CHECK_F(w->mInfo.top, 123.1f);
    CHECK_F(w->mAnalogSelection.bottom, 124.1f);
    CHECK_F(w->mAnalogSelection.top, 246.2f);
    CHECK_F(w->mDigitalSelection.bottom, 247.2f);
    CHECK_F(w->mDigitalSelection.top, 347.1f);
    CHECK_F(w->mFlickSelection.bottom, 348.1f);
    CHECK_F(w->mFlickSelection.top, 448.0f);
    CHECK_F(w->mTitle.left, 0.0f);
    CHECK_F(w->mFlickSelection.right, 640.0f);

    // BuildRects follows a moved screen rect
    w->m_RectScreen = CRect(100.0f, 500.0f, 300.0f, 100.0f);
    w->BuildRects();
    CHECK_F(w->mTitle.top, 100.0f + 396.0f * 0.175f);
    CHECK_F(w->mFlickSelection.top, 500.0f);
    CHECK_F(w->mAnalogSelection.left, 100.0f);
    w->m_RectScreen = CRect(0.0f, 448.0f, 640.0f, 0.0f);
    w->BuildRects();

    // ---- OnInitialTouch (refetch per panel) ----
    Reset();
    g_touchPos.Push(320.0f, 180.0f); // analog
    w->OnInitialTouch();
    CHECK(w->m_nInitialSelection == 0);
    CHECK(g_touchPos.calls == 1);
    Reset();
    g_touchPos.Push(320.0f, 300.0f); // digital, fetched twice
    w->OnInitialTouch();
    CHECK(w->m_nInitialSelection == 1);
    CHECK(g_touchPos.calls == 2);
    Reset();
    g_touchPos.Push(320.0f, 400.0f); // flick, fetched 3 times
    w->OnInitialTouch();
    CHECK(w->m_nInitialSelection == 2);
    CHECK(g_touchPos.calls == 3);
    Reset();
    g_touchPos.Push(320.0f, 10.0f); // title: none
    w->OnInitialTouch();
    CHECK(w->m_nInitialSelection == -1);
    CHECK(g_touchPos.calls == 3);

    // ---- IsReleased (keyboard quirk) ----
    Reset();
    w->m_nCurrentSelection = 2;
    CHECK(!w->IsReleased(nullptr));
    CHECK(g_keyboardKey == 0);
    CHECK(w->m_nCurrentSelection == 2); // keyboard true: kept
    g_keyboard = false;
    CHECK(!w->IsReleased(nullptr));
    CHECK(w->m_nCurrentSelection == 0); // forced to 0
    Reset();
    g_baseReleased = true;
    CHECK(w->IsReleased(nullptr));
    Reset();
    g_implements[HID_MAPPING_ACCEPT] = true;
    CHECK(!w->IsReleased(nullptr));
    g_hidReleased[HID_MAPPING_ACCEPT] = true;
    CHECK(w->IsReleased(nullptr));

    // ---- Draw: alpha 0 draws nothing ----
    Reset();
    w->m_Color.a = 0;
    w->Draw();
    CHECK(g_xluCalls == 0 && g_drawCalls == 0 && g_printCalls == 0);

    // ---- Draw: full alpha, selection 0 ----
    Reset();
    w->m_Color.a = 255;
    w->m_nCurrentSelection = 0;
    w->Draw();
    CHECK(g_xluCalls == 5);
    CHECK_F(g_xluRect[0].top, 77.7f);
    CHECK_F(g_xluRect[1].top, 123.1f);
    CHECK_F(g_xluRect[2].top, 246.2f);
    CHECK_F(g_xluRect[3].top, 347.1f);
    CHECK_F(g_xluRect[4].top, 448.0f);
    CHECK(g_xluColour[0][0].a == 150);
    CHECK(g_xluColour[0][2].a == 255);
    CHECK_F(g_centreSize, 640.0f);
    CHECK(g_orientation == 1);
    CHECK(g_printCalls == 8);
    const char* keys[8] = {"STR_HEA", "STR_TXT", "STR_A",
                           "STR_B",   "STR_F",   "STR_ANA",
                           "STR_BUT", "STR_FLI"};
    for (int i = 0; i < 8; i++)
        CHECK(std::strcmp(g_printKeys[i], keys[i]) == 0);
    CHECK_F(g_printX[0], 22.4f); // inset = 640 * 0.035
    CHECK_F(g_printY[0], 38.85f - 10.0f);
    CHECK_F(g_printY[1], 100.9f - 10.0f);
    CHECK_F(g_printY[2], 124.1f + 12.21f);  // 10% of 122.1
    CHECK_F(g_printY[3], 247.2f + 9.99f);   // 10% of 99.9
    CHECK_F(g_printY[4], 348.1f + 9.99f);
    CHECK_F(g_printY[5], 124.1f + 122.1f * 0.395f);
    CHECK_F(g_printY[6], 247.2f + 99.9f * 0.395f);
    CHECK_F(g_printY[7], 348.1f + 99.9f * 0.395f);
    CHECK_F(g_wrapx, 416.0f); // 640 * 0.65, last SetWrapx
    // description shrink measured at digital panel for all 3
    CHECK(g_numberLinesCalls == 3);
    for (int i = 0; i < 3; i++) {
        CHECK_F(g_numberLinesX[i], 22.4f);
        CHECK_F(g_numberLinesY[i], 247.2f + 99.9f * 0.35f);
    }
    // buttons 10 + overlay 1
    CHECK(g_drawCalls == 11);
    CHECK(g_drawSprite[0] == &w->mSpriteRight);
    CHECK(g_drawSprite[1] == &w->mSpriteRight); // drawn twice
    CHECK_F(g_drawRect[0].right, 617.6f);
    CHECK_F(g_drawRect[0].left, 552.665f);
    CHECK_F(g_drawRect[0].top, 329.6175f);
    CHECK_F(g_drawRect[0].bottom, 264.6825f);
    CHECK(g_drawColour[0].a == 255);
    CHECK(g_drawSprite[2] == &w->mSpriteLeft);
    CHECK_F(g_drawRect[2].right, 541.465f);
    CHECK_F(g_drawRect[2].left, 476.53f);
    CHECK(g_drawSprite[4] == &w->mSpriteArrow);
    CHECK_F(g_drawAngle[4], 0.0f);
    CHECK_F(g_drawRect[4].left, 559.1585f);
    CHECK_F(g_drawRect[4].right, 611.1065f);
    CHECK_F(g_drawRect[4].top, 424.024f);
    CHECK_F(g_drawRect[4].bottom, 372.076f);
    CHECK(g_drawSprite[5] == &w->mSpriteArrow);
    CHECK_F(g_drawAngle[5], 3.14f); // sic, not pi
    CHECK_F(g_drawRect[5].left, 483.0235f);
    CHECK(g_drawSprite[6] == &w->mSpriteCircle);
    CHECK(g_drawSprite[7] == &w->mSpriteCircle);
    CHECK_F(g_drawRect[6].left, 496.69875f);
    CHECK_F(g_drawRect[6].right, 597.43125f);
    CHECK_F(g_drawRect[6].top, 235.51625f);
    CHECK_F(g_drawRect[6].bottom, 134.78375f);
    CHECK(g_drawSprite[8] == &w->mSpriteNub);
    CHECK(g_drawSprite[9] == &w->mSpriteNub);
    CHECK_F(g_drawRect[8].left, 513.640125f);
    CHECK_F(g_drawRect[8].right, 550.270125f);
    CHECK_F(g_drawRect[8].top, 188.355125f);
    CHECK_F(g_drawRect[8].bottom, 151.725125f);
    CHECK(g_drawSprite[10] == &w->mSpriteOverlay);
    CHECK_F(g_drawRect[10].top, 246.2f); // analog panel
    CHECK(g_drawColour[10].a == 75);

    // selections 1/2 overlay digital/flick; -1 nothing
    Reset();
    w->m_nCurrentSelection = 1;
    w->Draw();
    CHECK(g_drawCalls == 11);
    CHECK_F(g_drawRect[10].top, 347.1f);
    Reset();
    w->m_nCurrentSelection = 2;
    w->Draw();
    CHECK_F(g_drawRect[10].top, 448.0f);
    Reset();
    w->m_nCurrentSelection = -1;
    w->Draw();
    CHECK(g_drawCalls == 10);

    // font scale shrinks when strings are too wide
    Reset();
    g_stringWidth = 100000.0f;
    w->Draw();
    CHECK(g_setScaleCalls > 4);

    // description shrink loop: 5 lines * 20 >= 57.4425 keeps
    // shrinking by 0.98 until the stub line count fits
    Reset();
    g_lines = 5;
    w->Draw();
    CHECK(g_numberLinesCalls == 6); // 4 for STR_ANA, 1+1 after
    CHECK_F(g_fontScale,
            99.9f * 0.05f * 0.65f * 0.25f * 0.98f * 0.98f *
                0.98f);

    // ---- Update: disabled still builds rects / manages alpha --
    Reset();
    w->m_bEnabled = false;
    w->m_nCurrentSelection = 1;
    g_implements[HID_MAPPING_MENU_UP] = true;
    g_hidReleased[HID_MAPPING_MENU_UP] = true;
    w->Update();
    CHECK(g_manageAlphaCount == 1);
    CHECK(g_regionUpdateCount == 1);
    CHECK(w->m_nCurrentSelection == 1); // HID not processed

    // ---- Update: touch selection ----
    Reset();
    w->m_bEnabled = true;
    CWidget::m_pInitialTouchWidget[0] = w;
    g_baseTouched = true;
    w->m_nInitialSelection = 0;
    g_touchPos.Push(320.0f, 180.0f);
    w->Update();
    CHECK(w->m_nCurrentSelection == 0);
    Reset();
    CWidget::m_pInitialTouchWidget[0] = w;
    g_baseTouched = true;
    w->m_nInitialSelection = 0;
    g_touchPos.Push(320.0f, 300.0f); // slid to digital: deselect
    w->Update();
    CHECK(w->m_nCurrentSelection == -1);
    Reset();
    CWidget::m_pInitialTouchWidget[0] = w;
    g_baseTouched = true;
    w->m_nInitialSelection = 2;
    g_touchPos.Push(320.0f, 400.0f);
    w->Update();
    CHECK(w->m_nCurrentSelection == 2);
    // not touched, not released: deselect (keyboard true here)
    Reset();
    CWidget::m_pInitialTouchWidget[0] = w;
    w->m_nCurrentSelection = 1;
    w->Update();
    CHECK(w->m_nCurrentSelection == -1);
    // not touched but released: keep
    Reset();
    CWidget::m_pInitialTouchWidget[0] = w;
    g_baseReleased = true;
    w->m_nCurrentSelection = 1;
    w->Update();
    CHECK(w->m_nCurrentSelection == 1);

    // ---- Update: HID menu navigation (wrap over 3) ----
    Reset();
    w->m_nCurrentSelection = 0;
    g_implements[HID_MAPPING_MENU_UP] = true;
    g_hidReleased[HID_MAPPING_MENU_UP] = true;
    w->Update();
    CHECK(w->m_nCurrentSelection == 2); // wraps below 0
    Reset();
    w->m_nCurrentSelection = 2;
    g_implements[HID_MAPPING_MENU_DOWN] = true;
    g_hidReleased[HID_MAPPING_MENU_DOWN] = true;
    w->Update();
    CHECK(w->m_nCurrentSelection == 0); // wraps at 3
    // replaces clamps -1 to 0 before navigation
    Reset();
    w->m_nCurrentSelection = -1;
    g_implements[HID_MAPPING_MENU_DOWN] = true;
    g_replaces[HID_MAPPING_MENU_DOWN] = true;
    w->Update();
    CHECK(w->m_nCurrentSelection == 0);
    // no HID implemented: nothing happens
    Reset();
    w->m_nCurrentSelection = -1;
    g_hidReleased[HID_MAPPING_MENU_DOWN] = true;
    w->Update();
    CHECK(w->m_nCurrentSelection == -1);

    // analog stick with 0.25s throttle (static last time)
    Reset();
    g_time = 2000.0;
    w->m_nCurrentSelection = 0;
    g_implements[HID_MAPPING_PED_MOVE_Y] = true;
    g_pressedNeg = true;
    w->Update();
    CHECK(w->m_nCurrentSelection == 2);
    g_time = 2000.1; // inside throttle window
    w->Update();
    CHECK(w->m_nCurrentSelection == 2);
    g_time = 2000.3;
    g_pressedNeg = false;
    g_pressedPos = true;
    w->Update();
    CHECK(w->m_nCurrentSelection == 0);

    delete w;
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
