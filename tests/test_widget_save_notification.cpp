// Host tests for CWidgetSaveNotification (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; RsGlobal (not yet reversed, weak-inert stub in
// collision_stubs.cpp) is strong. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs for this class.

#undef NDEBUG
#include "../source/game/HUD/WidgetSaveNotification.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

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
static uint32 g_ctorFlags;
static int32 g_ctorMapping;
static int g_baseUpdateCount, g_manageAlphaCount;
static int g_fontSetup[16];
static int g_fontSetupCount;
static float g_scales[8];
static int g_scaleCount;
static CRGBA g_color, g_dropColor;
static float g_wrapx, g_centreSize, g_rightJustifyWrap;
static float g_fontHeight = 10.0f;
static float g_stringWidth = 100.0f;
static int g_textGetCount;
static char g_lastTextKey[32];
static uint16 g_gxt[64];
static int g_printCount;
static float g_printX, g_printY;
static int g_drawRectCount;
static CRect g_drawRect;
static CRGBA g_drawRectColors[4];

static void NoteSetup(int code) {
    if (g_fontSetupCount < 16)
        g_fontSetup[g_fontSetupCount++] = code;
}
static void ResetLog() {
    g_baseUpdateCount = g_manageAlphaCount = 0;
    g_fontSetupCount = g_scaleCount = 0;
    g_textGetCount = 0;
    g_printCount = 0;
    g_drawRectCount = 0;
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

WEAK double CWidget::m_fTime;
WEAK double CWidget::m_fElapsedTime;

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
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
      m_fHoldEffectPeriod(1.2f) {
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::Update() { g_baseUpdateCount++; }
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
WEAK bool CWidget::IsReleased(CVector2D*) { return false; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return false; }
WEAK bool CWidget::IsSwipedRight() { return false; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D*) { return false; }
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
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32, char*,
                                  char*) {}
WEAK void CWidget::Visualize() {}

WEAK void CFont::SetBackground(uint8, uint8) { NoteSetup(1); }
WEAK void CFont::SetProportional(uint8) { NoteSetup(2); }
WEAK void CFont::SetFontStyle(uint8 s) { NoteSetup(10 + s); }
WEAK void CFont::SetOrientation(uint8 o) { NoteSetup(20 + o); }
WEAK void CFont::SetEdge(int8) { NoteSetup(3); }
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetCentreSize(float s) { g_centreSize = s; }
WEAK void CFont::SetScale(float scale) {
    if (g_scaleCount < 8)
        g_scales[g_scaleCount++] = scale;
}
WEAK void CFont::SetColor(CRGBA colour) { g_color = colour; }
WEAK void CFont::SetDropColor(CRGBA colour) { g_dropColor = colour; }
WEAK void CFont::PrintString(float x, float y, uint16*) {
    g_printCount++;
    g_printX = x;
    g_printY = y;
}

// ---- weak stubs: asm-labelled externals, already reversed ---------
WEAK void FontSetRightJustifyWrapStub(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
WEAK void FontSetRightJustifyWrapStub(float wrap) {
    NoteSetup(4);
    g_rightJustifyWrap = wrap;
}
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontGetStringWidthStub(uint16*, uint8 whole, uint8) {
    CHECK(whole == 1);
    return g_stringWidth;
}
WEAK float FontGetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontGetHeightStub(bool) { return g_fontHeight; }
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4) {
    g_drawRectCount++;
    g_drawRect = rect;
    g_drawRectColors[0] = c1;
    g_drawRectColors[1] = c2;
    g_drawRectColors[2] = c3;
    g_drawRectColors[3] = c4;
}
WEAK char g_theText[16] asm("TheText");
WEAK uint16* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const* key) {
    g_textGetCount++;
    std::strncpy(g_lastTextKey, key, sizeof(g_lastTextKey) - 1);
    int i = 0;
    while (key[i] && i < 63) {
        g_gxt[i] = (uint8)key[i];
        i++;
    }
    g_gxt[i] = 0;
    return g_gxt;
}

// ---- strong stub: not yet reversed (weak-inert in collision) ------
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;
};
RsGlobalType g_rsGlobal asm("RsGlobal");

int main() {
    WidgetPosition pos(0.0f, 0.0f, 1.0f, 1.0f);
    g_rsGlobal.maximumWidth = 1920;
    CWidgetSaveNotification w(nullptr, pos);

    // Ctor: flags 4, mapping unknown, timers zeroed.
    CHECK(g_ctorFlags == 4);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK_F(w.m_fTimeRemaining, 0.0f);
    CHECK_F(w.m_fTimeEnabled, 0.0f);
    CHECK(std::strcmp(w.GetName(), "Save Notify") == 0);

    // StartSave (INFERENSI body): stamps time, enables.
    CWidget::m_fTime = 10.0;
    w.m_bEnabled = false;
    w.StartSave();
    CHECK_F(w.m_fTimeEnabled, 10.0f);
    CHECK(w.m_bEnabled);

    // EndSave: 1s save leaves 1s; 3s save leaves 0; exactly 2s
    // leaves 0; clock backwards leaves more than 2 (quirk).
    CWidget::m_fTime = 11.0;
    w.EndSave();
    CHECK_F(w.m_fTimeRemaining, 1.0f);
    CWidget::m_fTime = 13.0;
    w.EndSave();
    CHECK_F(w.m_fTimeRemaining, 0.0f);
    CWidget::m_fTime = 12.0;
    w.EndSave();
    CHECK_F(w.m_fTimeRemaining, 0.0f);
    CWidget::m_fTime = 9.5;
    w.EndSave();
    CHECK_F(w.m_fTimeRemaining, 2.5f);
    // Never started: m_fTimeEnabled 0, m_fTime > 2 -> 0.
    w.m_fTimeEnabled = 0.0f;
    CWidget::m_fTime = 100.0;
    w.EndSave();
    CHECK_F(w.m_fTimeRemaining, 0.0f);

    // Update: counts down, forces enabled while remaining > 0,
    // base Update + ManageAlpha each call.
    ResetLog();
    w.m_fTimeRemaining = 1.2f;
    w.m_bEnabled = false;
    CWidget::m_fElapsedTime = 0.5;
    w.Update();
    CHECK_F(w.m_fTimeRemaining, 0.7f);
    CHECK(w.m_bEnabled);
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
    // Runs out: clamped to 0, enabled NOT cleared (quirk).
    w.m_fTimeRemaining = 0.3f;
    w.Update();
    CHECK_F(w.m_fTimeRemaining, 0.0f);
    CHECK(w.m_bEnabled);
    // Already out and disabled: stays disabled.
    w.m_bEnabled = false;
    w.Update();
    CHECK_F(w.m_fTimeRemaining, 0.0f);
    CHECK(!w.m_bEnabled);
    // NaN remaining: stored back, enabled forced on (quirk).
    w.m_fTimeRemaining = std::numeric_limits<float>::quiet_NaN();
    w.Update();
    CHECK(std::isnan(w.m_fTimeRemaining));
    CHECK(w.m_bEnabled);

    // Draw with alpha 0: no-op.
    w.m_RectScreen = CRect(100.0f, 200.0f, 300.0f, 100.0f);
    w.m_Color.a = 0;
    ResetLog();
    w.Draw();
    CHECK(g_drawRectCount == 0 && g_fontSetupCount == 0 &&
          g_printCount == 0 && g_textGetCount == 0);

    // Draw full: alpha 201 -> half truncates to 100.
    w.m_Color.a = 201;
    g_stringWidth = 100.0f; // limit 200 * 0.875 = 175, fits
    ResetLog();
    w.Draw();
    CHECK(g_drawRectCount == 1);
    CHECK_F(g_drawRect.left, 100.0f);
    CHECK_F(g_drawRect.top, 200.0f);
    CHECK_F(g_drawRect.right, 300.0f);
    CHECK_F(g_drawRect.bottom, 100.0f);
    CHECK(g_drawRectColors[0].a == 100 &&
          g_drawRectColors[1].a == 100);
    CHECK(g_drawRectColors[2].a == 201 &&
          g_drawRectColors[3].a == 201);
    CHECK(g_drawRectColors[0].r == 0 && g_drawRectColors[3].b == 0);
    // Setup order: bg, proportional, style 1, orientation 0,
    // right-justify, edge.
    const int wantSetup[] = {1, 2, 11, 20, 4, 3};
    CHECK(g_fontSetupCount == 6);
    for (int i = 0; i < 6 && i < g_fontSetupCount; i++)
        CHECK(g_fontSetup[i] == wantSetup[i]);
    CHECK_F(g_rightJustifyWrap, 0.0f);
    CHECK(g_color.r == 255 && g_color.g == 255 && g_color.b == 255 &&
          g_color.a == 201);
    CHECK(g_dropColor.r == 0 && g_dropColor.a == 201);
    CHECK_F(g_wrapx, 1920.0f);
    CHECK_F(g_centreSize, 1920.0f);
    CHECK(g_scaleCount == 1);
    CHECK_F(g_scales[0], 3.25f); // height 100 * 0.0325
    // Get called twice (quirk), key SAV_GAM both times.
    CHECK(g_textGetCount == 2);
    CHECK(std::strcmp(g_lastTextKey, "SAV_GAM") == 0);
    CHECK(g_printCount == 1);
    CHECK_F(g_printX, 200.0f); // rect centre x
    CHECK_F(g_printY, 145.0f); // centre y 150 - fontHeight/2

    // Draw shrink: string 350 wide vs limit 175 -> scale halves.
    g_stringWidth = 350.0f;
    ResetLog();
    w.Draw();
    CHECK(g_scaleCount == 2);
    CHECK_F(g_scales[0], 3.25f);
    CHECK_F(g_scales[1], 1.625f);
    CHECK(g_printCount == 1);

    if (failures == 0)
        std::printf("test_widget_save_notification: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
