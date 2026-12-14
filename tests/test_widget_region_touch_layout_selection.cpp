// Host tests for CWidgetRegionTouchLayoutSelection (reversed,
// not device-verified). Stubs for symbols already reversed in
// the repo are weak; not-yet-reversed externals that have weak
// inert stubs in collision_stubs.cpp are strong here. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs for the
// class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionTouchLayoutSelection.h"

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
static int g_drawCalls;
static CRect g_xluRect[4];
static CRGBA g_xluColour[4][4];
static int g_xluCalls;
static char g_printKeys[8][64];
static float g_printX[8], g_printY[8];
static int g_printCalls;
static float g_stringWidth; // returned for every key
static float g_fontScale;
static int g_setScaleCalls;
static float g_wrapx, g_centreSize;
static int g_fontStyle, g_orientation;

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
    return g_textBuf;
}
alignas(8) char TheTextStub[64] asm("TheText");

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
    if (g_printCalls < 8) {
        std::strncpy(g_printKeys[g_printCalls], (char*)text, 63);
        g_printX[g_printCalls] = x;
        g_printY[g_printCalls] = y;
    }
    g_printCalls++;
}

// ---- weak stubs: external asm-labelled symbols ---------------------
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCalls < 24) {
        g_drawSprite[g_drawCalls] = sprite;
        g_drawRect[g_drawCalls] = rect;
        g_drawColour[g_drawCalls] = colour;
    }
    g_drawCalls++;
}
WEAK void DrawRectXLUStub(CRect const& rect, CRGBA const& c1,
                          CRGBA const& c2, CRGBA const& c3,
                          CRGBA const& c4)
    asm("_ZN9CSprite2d11DrawRectXLUERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRectXLUStub(CRect const& rect, CRGBA const& c1,
                          CRGBA const& c2, CRGBA const& c3,
                          CRGBA const& c4) {
    if (g_xluCalls < 4) {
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
    g_regionUpdateCount = g_manageAlphaCount = 0;
    g_texCalls = 0;
    g_drawCalls = g_xluCalls = g_printCalls = 0;
    g_stringWidth = 10.0f;
    g_setScaleCalls = 0;
    g_touchPos.Reset();
    CWidget::m_pInitialTouchWidget[0] = nullptr;
    RsGlobalStub.maximumWidth = 640;
    RsGlobalStub.maximumHeight = 448;
}

int main() {
    // ---- ctor / name / rects ----
    Reset();
    g_time = 1000.0;
    CWidgetRegionTouchLayoutSelection* w =
        new CWidgetRegionTouchLayoutSelection(
            "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_regionFlags == 0);
    CHECK(g_regionMapping == HID_MAPPING_UNKNOWN);
    CHECK_F(w->m_fFadeRate, 1024.0f);
    CHECK(w->m_nCurrentSelection == -1);
    CHECK(w->m_nInitialSelection == -1);
    CHECK(w->GetCurrentSelection() == -1);
    CHECK(std::strcmp(w->GetName(), "Touch Layout Selection") == 0);
    CHECK(w->IsRegion());
    CHECK(g_texCalls == 7);
    CHECK(std::strcmp(g_texNames[0], "white") == 0);
    CHECK(g_texSprites[0] == &w->mSpriteOverlay);
    CHECK(std::strcmp(g_texNames[1], "punch") == 0);
    CHECK(g_texSprites[1] == &w->mSpriteAttack);
    CHECK(std::strcmp(g_texNames[2], "hud_crouch") == 0);
    CHECK(g_texSprites[2] == &w->mSpriteCrouch);
    CHECK(std::strcmp(g_texNames[3], "sprint") == 0);
    CHECK(g_texSprites[3] == &w->mSpriteSprint);
    CHECK(std::strcmp(g_texNames[4], "hud_circle") == 0);
    CHECK(g_texSprites[4] == &w->mSpriteSprintRim);
    CHECK(std::strcmp(g_texNames[5], "sprint") == 0);
    CHECK(g_texSprites[5] == &w->mSpriteRunningMan);
    CHECK(std::strcmp(g_texNames[6], "CornerGradient") == 0);
    CHECK(g_texSprites[6] == &w->mSpriteRunningManBack);
    // screen rect 0..640 x 0..448: 15% / 56.25% splits
    CHECK_F(w->mTitle.bottom, 0.0f);
    CHECK_F(w->mTitle.top, 67.2f);
    CHECK_F(w->mClassicSelection.bottom, 67.2f);
    CHECK_F(w->mClassicSelection.top, 252.0f);
    CHECK_F(w->mAdvancedSelection.bottom, 252.0f);
    CHECK_F(w->mAdvancedSelection.top, 448.0f);
    CHECK_F(w->mTitle.left, 0.0f);
    CHECK_F(w->mTitle.right, 640.0f);

    // BuildRects follows a moved screen rect
    w->m_RectScreen = CRect(100.0f, 500.0f, 300.0f, 100.0f);
    w->BuildRects();
    CHECK_F(w->mTitle.top, 160.0f);
    CHECK_F(w->mClassicSelection.top, 325.0f);
    CHECK_F(w->mAdvancedSelection.top, 500.0f);
    CHECK_F(w->mAdvancedSelection.left, 100.0f);
    w->m_RectScreen = CRect(0.0f, 448.0f, 640.0f, 0.0f);
    w->BuildRects();

    // ---- OnInitialTouch ----
    Reset();
    g_touchPos.Push(320.0f, 100.0f); // classic
    w->OnInitialTouch();
    CHECK(w->m_nInitialSelection == 0);
    CHECK(g_touchPos.calls == 1);
    Reset();
    g_touchPos.Push(320.0f, 300.0f); // advanced, fetched twice
    w->OnInitialTouch();
    CHECK(w->m_nInitialSelection == 1);
    CHECK(g_touchPos.calls == 2);
    Reset();
    g_touchPos.Push(320.0f, 10.0f); // title: neither
    w->OnInitialTouch();
    CHECK(w->m_nInitialSelection == -1);
    CHECK(g_touchPos.calls == 2);

    // ---- IsReleased ----
    Reset();
    CHECK(!w->IsReleased(nullptr));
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
    CHECK(g_xluCalls == 3);
    CHECK_F(g_xluRect[0].top, 67.2f);
    CHECK_F(g_xluRect[1].top, 252.0f);
    CHECK_F(g_xluRect[2].top, 448.0f);
    CHECK(g_xluColour[0][0].a == 150);
    CHECK(g_xluColour[0][1].a == 150);
    CHECK(g_xluColour[0][2].a == 255);
    CHECK(g_xluColour[0][3].a == 255);
    CHECK_F(g_centreSize, 640.0f);
    CHECK(g_printCalls == 5);
    CHECK(std::strcmp(g_printKeys[0], "TOU_HEA") == 0);
    CHECK_F(g_printX[0], 320.0f);
    CHECK_F(g_printY[0], 33.6f - 10.0f);
    CHECK(std::strcmp(g_printKeys[1], "TOU_C") == 0);
    CHECK_F(g_printX[1], 32.0f);
    CHECK_F(g_printY[1], 67.2f + 18.48f);
    CHECK(std::strcmp(g_printKeys[2], "TOU_A") == 0);
    CHECK_F(g_printY[2], 252.0f + 19.6f);
    CHECK(std::strcmp(g_printKeys[3], "TOU_CLA") == 0);
    CHECK_F(g_printY[3], 67.2f + 64.68f);
    CHECK(std::strcmp(g_printKeys[4], "TOU_ADV") == 0);
    CHECK_F(g_printY[4], 252.0f + 68.6f);
    CHECK_F(g_wrapx, 432.0f); // 640 * 0.675, last SetWrapx
    // classic 8 + adapted 5 + overlay 1
    CHECK(g_drawCalls == 14);
    CHECK(g_drawSprite[0] == &w->mSpriteCrouch);
    CHECK(g_drawSprite[1] == &w->mSpriteCrouch); // drawn twice
    CHECK_F(g_drawRect[0].right, 632.608f);
    CHECK_F(g_drawRect[0].left, 554.068f);
    CHECK_F(g_drawRect[0].top, 157.29f);
    CHECK_F(g_drawRect[0].bottom, 78.75f);
    CHECK(g_drawColour[0].a == 255);
    CHECK(g_drawSprite[2] == &w->mSpriteAttack);
    CHECK_F(g_drawRect[2].right, 546.676f);
    CHECK_F(g_drawRect[2].left, 468.136f);
    CHECK(g_drawSprite[4] == &w->mSpriteSprintRim);
    CHECK(g_drawSprite[6] == &w->mSpriteSprint);
    CHECK_F(g_drawRect[6].top, 245.07f);
    CHECK(g_drawSprite[8] == &w->mSpriteAttack); // adapted
    CHECK(g_drawSprite[10] == &w->mSpriteRunningMan);
    CHECK_F(g_drawRect[10].right, 632.16f);
    CHECK_F(g_drawRect[10].left, 507.21f);
    CHECK(g_drawSprite[12] == &w->mSpriteRunningManBack);
    CHECK(g_drawColour[12].a == 100);
    CHECK_F(g_drawRect[12].left, 493.0f);
    CHECK_F(g_drawRect[12].bottom, 301.0f);
    CHECK(g_drawSprite[13] == &w->mSpriteOverlay);
    CHECK_F(g_drawRect[13].top, 252.0f); // classic panel
    CHECK(g_drawColour[13].a == 75);

    // selection 1 overlays advanced; -1 overlays nothing
    Reset();
    w->m_nCurrentSelection = 1;
    w->Draw();
    CHECK(g_drawCalls == 14);
    CHECK_F(g_drawRect[13].top, 448.0f);
    Reset();
    w->m_nCurrentSelection = -1;
    w->Draw();
    CHECK(g_drawCalls == 13);

    // font scale shrinks when strings are too wide
    Reset();
    g_stringWidth = 100000.0f;
    w->Draw();
    CHECK(g_setScaleCalls > 2);
    CHECK(g_fontScale < 67.2f * 0.019f);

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
    g_touchPos.Push(320.0f, 100.0f);
    w->Update();
    CHECK(w->m_nCurrentSelection == 0);
    Reset();
    CWidget::m_pInitialTouchWidget[0] = w;
    g_baseTouched = true;
    w->m_nInitialSelection = 0;
    g_touchPos.Push(320.0f, 300.0f); // slid to advanced: deselect
    w->Update();
    CHECK(w->m_nCurrentSelection == -1);
    Reset();
    CWidget::m_pInitialTouchWidget[0] = w;
    g_baseTouched = true;
    w->m_nInitialSelection = 1;
    g_touchPos.Push(320.0f, 300.0f);
    w->Update();
    CHECK(w->m_nCurrentSelection == 1);
    // not touched, not released: deselect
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

    // ---- Update: HID menu navigation ----
    Reset();
    w->m_nCurrentSelection = 0;
    g_implements[HID_MAPPING_MENU_UP] = true;
    g_hidReleased[HID_MAPPING_MENU_UP] = true;
    w->Update();
    CHECK(w->m_nCurrentSelection == 1); // wraps below 0
    Reset();
    w->m_nCurrentSelection = 1;
    g_implements[HID_MAPPING_MENU_DOWN] = true;
    g_hidReleased[HID_MAPPING_MENU_DOWN] = true;
    w->Update();
    CHECK(w->m_nCurrentSelection == 0); // wraps at 2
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
    CHECK(w->m_nCurrentSelection == 1);
    g_time = 2000.1; // inside throttle window
    w->Update();
    CHECK(w->m_nCurrentSelection == 1);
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
