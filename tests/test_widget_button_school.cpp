// Host tests for CWidgetButtonSchool (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonSchool.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static int g_buttonDrawCount;
static int g_widgetDtorCount;
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static bool g_touched;
static int g_touchedCount;
static std::string g_seq; // font/text call sequence
static float g_scales[4];
static int g_scaleCount;
static CRGBA g_dropColor(0, 0, 0, 0), g_color(0, 0, 0, 0);
static float g_stringWidth, g_fontHeight;
static float g_printX, g_printY;
static uint16* g_printText;
static char g_lastKey[300];
static uint16 g_fakeText[4] = {1, 2, 3, 0};

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255),
      m_bEnabled(true), m_bCachedEnabled(true), m_nTouchIndex(0),
      m_nFrameCount(0), m_nFlags(flags), m_fUserData(0.0f),
      m_pHoldEffect(nullptr), m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}
WEAK CWidget::~CWidget() { g_widgetDtorCount++; }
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
WEAK bool CWidget::IsReleased(CVector2D*) { return false; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return false; }
WEAK bool CWidget::IsSwipedRight() { return false; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D* coords) {
    CHECK(coords == nullptr);
    g_touchedCount++;
    return g_touched;
}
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

WEAK CWidgetButton::CWidgetButton(char const* textureName,
                                  WidgetPosition const& pos,
                                  uint32 buttonFlags,
                                  uint32 widgetFlags,
                                  HIDMapping mapping)
    : CWidget(textureName, pos,
              widgetFlags | WIDGET_FLAG_CIRCULAR |
                  WIDGET_FLAG_PRESERVE_ASPECT,
              mapping),
      m_nButtonFlags(buttonFlags), m_fPulssateTime(0.0f),
      m_fFillLevel(0.0f), m_fTVTop(0.0f), m_fTVBottom(1.0f) {
    g_ctorButtonFlags = buttonFlags;
    g_ctorWidgetFlags = widgetFlags;
}
WEAK void CWidgetButton::Update() {}
WEAK void CWidgetButton::Draw() {
    g_buttonDrawCount++;
    g_seq += "draw;";
}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}

// CFont statics (reversed in HUD/Font.cpp): weak recording stubs.
WEAK void CFont::SetFontStyle(uint8 style) {
    CHECK(style == 2);
    g_seq += "style;";
}
WEAK void CFont::SetBackground(uint8 bg, uint8 bgOnly) {
    CHECK(bg == 0 && bgOnly == 0);
    g_seq += "bg;";
}
WEAK void CFont::SetWrapx(float) {}
WEAK void CFont::SetScale(float scale) {
    if (g_scaleCount < 4)
        g_scales[g_scaleCount] = scale;
    g_scaleCount++;
    g_seq += "scale;";
}
WEAK void CFont::SetOrientation(uint8 orientation) {
    CHECK(orientation == 0);
    g_seq += "orient;";
}
WEAK void CFont::SetCentreSize(float) {}
WEAK void CFont::SetProportional(uint8 proportional) {
    CHECK(proportional == 1);
    g_seq += "prop;";
}
WEAK void CFont::SetColor(CRGBA colour) {
    g_color = colour;
    g_seq += "color;";
}
WEAK void CFont::SetDropColor(CRGBA colour) {
    g_dropColor = colour;
    g_seq += "drop;";
}
WEAK void CFont::SetEdge(int8 edge) {
    CHECK(edge == 0);
    g_seq += "edge;";
}
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    g_printX = x;
    g_printY = y;
    g_printText = text;
    g_seq += "print;";
}

WEAK float FontGetHeightStub(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");
WEAK float FontGetHeightStub(bool useRenderState) {
    CHECK(useRenderState == false);
    g_seq += "height;";
    return g_fontHeight;
}
WEAK float FontGetStringWidthStub(uint16* text, uint8 wholeString,
                                  uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontGetStringWidthStub(uint16* text, uint8 wholeString,
                                  uint8 script) {
    CHECK(text == g_fakeText);
    CHECK(wholeString == 1 && script == 0);
    g_seq += "width;";
    return g_stringWidth;
}
WEAK char TheTextStub asm("TheText");
WEAK uint16* TextGetStub(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void* self, char const* key) {
    CHECK(self == (void*)&TheTextStub);
    std::strcpy(g_lastKey, key);
    g_seq += "get;";
    return g_fakeText;
}

static void ResetDraw() {
    g_seq.clear();
    g_scaleCount = 0;
    g_buttonDrawCount = 0;
    g_touchedCount = 0;
}

int main() {
    CHECK(sizeof(CWidgetButtonSchool) == 0x1C8);
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);

    // Ctor: button flags hardcoded to TURNS_RED (1),
    // widgetFlags/mapping pass through, text copied,
    // m_fFadeRate 2560, CIRCULAR cleared back off even
    // though the base forced it on (quirks, TERAMATI).
    CWidgetButtonSchool school("tex", pos, "SCHOOL_KEY",
                               (int32)(WIDGET_FLAG_CIRCULAR |
                                       WIDGET_FLAG_PULSATE),
                               HID_MAPPING_ACCEPT);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags ==
          (WIDGET_FLAG_CIRCULAR | WIDGET_FLAG_PULSATE));
    CHECK(school.m_nButtonFlags == 1);
    CHECK(school.m_HIDMapping == HID_MAPPING_ACCEPT);
    CHECK(std::strcmp(school.m_szText, "SCHOOL_KEY") == 0);
    CHECK_F(school.m_fFadeRate, 2560.0f);
    CHECK((school.m_nFlags & WIDGET_FLAG_CIRCULAR) == 0);
    CHECK((school.m_nFlags & WIDGET_FLAG_PRESERVE_ASPECT) != 0);
    CHECK((school.m_nFlags & WIDGET_FLAG_PULSATE) != 0);
    CHECK(std::strcmp(school.GetName(), "BTN SCHOOL") == 0);

    // Null text becomes "" (TERAMATI); negative widgetFlags
    // pass through as uint32 with CIRCULAR still cleared.
    CWidgetButtonSchool nullText("tex", pos, nullptr, -1,
                                 HID_MAPPING_UNKNOWN);
    CHECK(nullText.m_szText[0] == '\0');
    CHECK(g_ctorWidgetFlags == 0xFFFFFFFFu);
    CHECK(nullText.m_nFlags == 0xFFFFFFFEu);
    CHECK_F(nullText.m_fFadeRate, 2560.0f);

    // Draw, untouched, string fits: rect left=100 right=300
    // top=200 bottom=100 (height 100 -> scale 1.0, max width
    // 0.65*200=130). Full call sequence TERAMATI.
    school.m_RectScreen = CRect(100.0f, 200.0f, 300.0f, 100.0f);
    school.m_Color.a = 200;
    g_touched = false;
    g_stringWidth = 100.0f;
    g_fontHeight = 20.0f;
    ResetDraw();
    school.Draw();
    CHECK(g_seq == "draw;bg;prop;style;orient;edge;drop;color;"
                   "scale;get;width;height;get;print;");
    CHECK(g_buttonDrawCount == 1 && g_touchedCount == 1);
    CHECK(g_dropColor.r == 0 && g_dropColor.g == 0 &&
          g_dropColor.b == 0 && g_dropColor.a == 200);
    CHECK(g_color.r == 255 && g_color.g == 255 &&
          g_color.b == 255 && g_color.a == 200);
    CHECK(g_scaleCount == 1);
    CHECK_F(g_scales[0], 1.0f);
    CHECK(std::strcmp(g_lastKey, "SCHOOL_KEY") == 0);
    CHECK_F(g_printX, 200.0f);        // centre x
    CHECK_F(g_printY, 150.0f - 10.0f); // centre y - height/2
    CHECK(g_printText == g_fakeText);

    // Touched: red text; width 260 > max 130, so scale is
    // shrunk to 130/260*1.0 = 0.5 in a second SetScale.
    g_touched = true;
    g_stringWidth = 260.0f;
    ResetDraw();
    school.Draw();
    CHECK(g_seq == "draw;bg;prop;style;orient;edge;drop;color;"
                   "scale;get;width;scale;height;get;print;");
    CHECK(g_color.r == 255 && g_color.g == 0 && g_color.b == 0 &&
          g_color.a == 200);
    CHECK(g_scaleCount == 2);
    CHECK_F(g_scales[0], 1.0f);
    CHECK_F(g_scales[1], 0.5f);

    // Width exactly at the max: no shrink (b.le, TERAMATI).
    g_stringWidth = 130.0f;
    ResetDraw();
    school.Draw();
    CHECK(g_scaleCount == 1);

    // Inverted rect (top<bottom, right<left): fabs keeps
    // scale/maxWidth positive; centre is still the midpoint.
    school.m_RectScreen = CRect(300.0f, 100.0f, 100.0f, 200.0f);
    g_stringWidth = 100.0f;
    ResetDraw();
    school.Draw();
    CHECK(g_scaleCount == 1);
    CHECK_F(g_scales[0], 1.0f);
    CHECK_F(g_printX, 200.0f);
    CHECK_F(g_printY, 140.0f);
    school.m_RectScreen = CRect(100.0f, 200.0f, 300.0f, 100.0f);

    // Alpha 0: base still draws, no font work at all.
    school.m_Color.a = 0;
    ResetDraw();
    school.Draw();
    CHECK(g_seq == "draw;");
    CHECK(g_touchedCount == 0);
    school.m_Color.a = 200;

    // Empty text: base draws, then early return.
    ResetDraw();
    nullText.m_RectScreen = school.m_RectScreen;
    nullText.Draw();
    CHECK(g_seq == "draw;");
    CHECK(g_touchedCount == 0);

    // Virtual dispatch through the base (no vptr assert).
    CWidget* base = &school;
    CHECK(std::strcmp(base->GetName(), "BTN SCHOOL") == 0);
    ResetDraw();
    g_touched = false;
    g_stringWidth = 100.0f;
    base->Draw();
    CHECK(g_buttonDrawCount == 1);
    CHECK(g_seq.find("print;") != std::string::npos);

    // Deleting destructor path (real new/delete): the base
    // destructor runs exactly once for the heap object.
    int dtorsBefore = g_widgetDtorCount;
    CWidgetButtonSchool* heap =
        new CWidgetButtonSchool("tex", pos, "K", 0,
                                HID_MAPPING_UNKNOWN);
    delete heap;
    CHECK(g_widgetDtorCount == dtorsBefore + 1);

    if (failures == 0)
        std::printf("test_widget_button_school: OK\n");
    return failures ? 1 : 0;
}
