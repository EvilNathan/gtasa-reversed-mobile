// Host tests for CWidgetRegionRhythmSelect (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak and out-of-line; CRGBA and the platform
// pointer functions are not reversed yet and have weak
// inert stubs in collision_stubs.cpp, so their stubs here
// are strong (as are the AudioEngine/pActiveScripts data
// symbols). No libc/libm/std::/new/delete/vtable/typeinfo
// stubs for the class under test.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRegionRhythmSelect.h"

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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static HIDMapping g_ctorMapping;
static int g_buttonUpdateCount, g_buttonDrawCount;
static void* g_texSprite[32];
static char g_texName[32][32];
static int g_texCalls;
static void* g_drawSprite[16];
static CRect g_drawRect[16];
static CRGBA g_drawColour[16];
static float g_drawAngle[16];
static bool g_drawRotated[16];
static int g_drawCalls;
static int32 g_pointerButton;
static int32 g_pointerX, g_pointerY;

// tBeatInfo mirror (layout TERAMATI, see the .cpp).
struct BeatInfoStub {
    int32 window[20][2]; // Time, Type
    int32 present;
    int32 typeThisFrame;
    int32 beatNumber;
};
static BeatInfoStub g_beat;
static char g_script[0x130];

// ---- strong stubs: not yet reversed / weak-inert data ---------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

int32 PointerGetButtonStub(int32, int32)
    asm("_Z20LIB_PointerGetButtonii");
int32 PointerGetButtonStub(int32, int32) {
    return g_pointerButton;
}
void PointerGetCoordinatesStub(int32, int32* x, int32* y,
                               float*)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
void PointerGetCoordinatesStub(int32, int32* x, int32* y,
                               float*) {
    *x = g_pointerX;
    *y = g_pointerY;
}
alignas(8) char AudioEngineStub[64] asm("AudioEngine");
void* pActiveScriptsStub asm("_ZN11CTheScripts14pActiveScriptsE");

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
WEAK void CSprite2d::SetTexture(char* name) {
    if (g_texCalls < 32) {
        g_texSprite[g_texCalls] = this;
        std::strncpy(g_texName[g_texCalls], name, 31);
        g_texCalls++;
    }
}
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCalls < 16) {
        g_drawSprite[g_drawCalls] = sprite;
        g_drawRect[g_drawCalls] = rect;
        g_drawColour[g_drawCalls] = colour;
        g_drawRotated[g_drawCalls] = false;
        g_drawCalls++;
    }
}
WEAK void SpriteDrawRotatedStub(void* sprite, CRect& rect,
                                float angle,
                                CRGBA const& colour)
    asm("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA");
WEAK void SpriteDrawRotatedStub(void* sprite, CRect& rect,
                                float angle,
                                CRGBA const& colour) {
    if (g_drawCalls < 16) {
        g_drawSprite[g_drawCalls] = sprite;
        g_drawRect[g_drawCalls] = rect;
        g_drawColour[g_drawCalls] = colour;
        g_drawAngle[g_drawCalls] = angle;
        g_drawRotated[g_drawCalls] = true;
        g_drawCalls++;
    }
}
WEAK void* GetBeatInfoStub(void*)
    asm("_ZN12CAudioEngine11GetBeatInfoEv");
WEAK void* GetBeatInfoStub(void*) { return &g_beat; }

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_RectScreen(10.0f, 110.0f, 210.0f, 10.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(1, 2, 3, 42),
      m_bEnabled(true), m_bCachedEnabled(true),
      m_nTouchIndex(0), m_nFrameCount(0), m_nFlags(flags),
      m_fUserData(0.0f), m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}
WEAK CWidget::~CWidget() {}
WEAK bool CWidget::CoordsAreInsideWidget(CVector2D const&,
                                        bool) {
    return false;
}
WEAK void CWidget::DrawHelpIcon(char const*, float, float,
                                float, int32) {}
WEAK void CWidget::Draw() {}
WEAK float CWidget::GetPinchDistance() { return 0.0f; }
WEAK float CWidget::GetWidgetValue() { return 0.0f; }
WEAK void CWidget::GetWidgetValue2(float*, float*) {}
WEAK bool CWidget::IsButton() { return false; }
WEAK bool CWidget::IsDoubleTapped() { return false; }
WEAK bool CWidget::IsHeldDown() { return false; }
WEAK bool CWidget::IsPinchZooming(CVector2D*) {
    return false;
}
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
WEAK void CWidget::SetWidgetInfo(char*, float, bool, bool,
                                 bool, bool, int32) {}
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32,
                                  char*, char*) {}
WEAK void CWidget::Update() {}
WEAK void CWidget::Visualize() {}

WEAK CWidgetButton::CWidgetButton(char const* textureName,
                                  WidgetPosition const& pos,
                                  uint32 buttonFlags,
                                  uint32 widgetFlags,
                                  HIDMapping mapping)
    : CWidget(textureName, pos, widgetFlags, mapping),
      m_nButtonFlags(buttonFlags), m_fPulssateTime(0.0f),
      m_fFillLevel(0.0f), m_fTVTop(0.0f), m_fTVBottom(1.0f) {
    g_ctorButtonFlags = buttonFlags;
    g_ctorWidgetFlags = widgetFlags;
    g_ctorMapping = mapping;
}
WEAK void CWidgetButton::Update() { g_buttonUpdateCount++; }
WEAK void CWidgetButton::Draw() { g_buttonDrawCount++; }
WEAK void CWidgetButton::DrawHelpIcon(char const*, float,
                                      float, float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const*, float,
                                       float) {}

static void ResetControls() {
    g_buttonUpdateCount = 0;
    g_buttonDrawCount = 0;
    g_texCalls = 0;
    g_drawCalls = 0;
    g_pointerButton = 0;
    g_pointerX = 0;
    g_pointerY = 0;
    std::memset(&g_beat, 0, sizeof(g_beat));
    g_beat.present = 1;
    g_beat.window[10][0] = 100; // Time
    g_beat.window[10][1] = 5;   // Type: no direction
    std::memset(g_script, 0, sizeof(g_script));
    pActiveScriptsStub = nullptr;
}

static void SetScriptName(char const* name) {
    std::memset(g_script, 0, sizeof(g_script));
    std::strncpy(g_script + 0x10, name, 7);
    pActiveScriptsStub = g_script;
}

static bool ColourEq(CRGBA const& c, int r, int g, int b,
                     int a) {
    return c.r == r && c.g == g && c.b == b && c.a == a;
}

int main() {
    ResetControls();
    g_beat.present = 0;
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetRegionRhythmSelect w("rhythm", pos);

    // Ctor (TERAMATI): base flags, initial state, textures
    // in cring/next/current/prev order.
    CHECK(g_ctorButtonFlags == 0);
    CHECK(g_ctorWidgetFlags == 4);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(w.nCurrDir == -1);
    CHECK(w.nSpritePrevAlpha == 0);
    CHECK(!w.bRhythm);
    CHECK_F(w.fRadians, 3.1415927f);
    CHECK_F(w.fCurRadians, 3.1415927f);
    CHECK(ColourEq(w.SpriteNextColor, 255, 255, 255, 255));
    CHECK(ColourEq(w.SpritePrevColor, 255, 255, 255, 255));
    CHECK(std::strcmp(w.GetName(), "Rhythm") == 0);
    CHECK(w.GetCurrDir() == -1);
    CHECK(!w.GetIsRhythm());
    CHECK(g_texCalls == 4);
    CHECK(g_texSprite[0] == &w.m_Sprite);
    CHECK(std::strcmp(g_texName[0], "cring") == 0);
    CHECK(g_texSprite[1] == &w.mSpriteNext);
    CHECK(g_texSprite[2] == &w.mSpriteCurrent);
    CHECK(g_texSprite[3] == &w.mSpritePrev);
    for (int i = 1; i < 4; i++)
        CHECK(std::strcmp(g_texName[i], "up") == 0);

    // No beat, no script: early return, nCurrDir untouched.
    ResetControls();
    g_beat.present = 0;
    w.nCurrDir = 2;
    w.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(!w.bRhythm);
    CHECK(w.nCurrDir == 2);

    // Beat type 3 = up (dir 0); pointer up so no score and
    // nCurrDir is forced back to -1.
    ResetControls();
    g_beat.beatNumber = 1;
    g_beat.window[10][1] = 3;
    w.nCurrDir = -1;
    w.Update();
    CHECK(w.bRhythm);
    CHECK(w.GetIsRhythm());
    CHECK(g_texCalls == 1);
    CHECK(g_texSprite[0] == &w.mSpriteNext);
    CHECK(std::strcmp(g_texName[0], "up") == 0);
    CHECK(ColourEq(w.SpriteNextColor, 255, 255, 255, 255));
    CHECK(w.nCurrDir == -1);
    CHECK(w.SpritePrevColor.a == 0);

    // Same beat, current dir matches: score. Alpha 255 is
    // faded by 10 in the same frame (window[9] time 0).
    ResetControls();
    g_beat.beatNumber = 1;
    g_beat.window[10][1] = 3;
    w.nCurrDir = 0;
    w.Update();
    CHECK(g_texCalls == 2);
    CHECK(g_texSprite[1] == &w.mSpritePrev);
    CHECK(std::strcmp(g_texName[1], "up") == 0);
    CHECK(w.nPrevDir == 0);
    CHECK(w.GetPrevDir() == 0);
    CHECK(ColourEq(w.SpriteNextColor, 255, 255, 0, 255));
    CHECK(ColourEq(w.SpritePrevColor, 255, 255, 0, 245));
    CHECK(w.nSpritePrevAlpha == 245);

    // Same beat again: bScore recolours and re-arms alpha
    // even though nCurrDir was reset to -1.
    ResetControls();
    g_beat.beatNumber = 1;
    g_beat.window[10][1] = 3;
    w.Update();
    CHECK(ColourEq(w.SpriteNextColor, 255, 255, 0, 255));
    CHECK(w.nSpritePrevAlpha == 245);

    // New beat: bScore/nPrevDir reset, white next colour,
    // alpha keeps fading from 245.
    ResetControls();
    g_beat.beatNumber = 2;
    g_beat.window[10][1] = 3;
    w.Update();
    CHECK(w.nPrevDir == -1);
    CHECK(ColourEq(w.SpriteNextColor, 255, 255, 255, 255));
    CHECK(w.nSpritePrevAlpha == 235);
    CHECK(w.SpritePrevColor.a == 235);

    // Window[9] in the future: alpha drops instantly.
    // Type 5 sets no texture.
    ResetControls();
    g_beat.beatNumber = 3;
    g_beat.window[9][0] = 5;
    w.nSpritePrevAlpha = 100;
    w.Update();
    CHECK(w.bRhythm);
    CHECK(g_texCalls == 0);
    CHECK(w.nSpritePrevAlpha == 0);
    CHECK(w.SpritePrevColor.a == 0);

    // Script enables rhythm without beat info; the alpha
    // fade is skipped on that path (quirk).
    ResetControls();
    g_beat.present = 0;
    SetScriptName("lowgame");
    w.nSpritePrevAlpha = 77;
    w.SpritePrevColor.a = 200;
    w.Update();
    CHECK(w.bRhythm);
    CHECK(w.nSpritePrevAlpha == 77);
    CHECK(w.SpritePrevColor.a == 200);
    CHECK(w.nCurrDir == -1);

    ResetControls();
    g_beat.present = 0;
    SetScriptName("bdisply");
    w.Update();
    CHECK(w.bRhythm);

    ResetControls();
    g_beat.present = 0;
    SetScriptName("other");
    w.nCurrDir = 3;
    w.Update();
    CHECK(!w.bRhythm);
    CHECK(w.nCurrDir == 3); // early return

    // Beat time past 3499: script is not even checked and
    // the beat check fails (TERAMATI gate order).
    ResetControls();
    g_beat.beatNumber = 4;
    g_beat.window[10][0] = 4000;
    g_beat.window[10][1] = 3;
    SetScriptName("lowgame");
    w.Update();
    CHECK(!w.bRhythm);

    // Beat time 0 without a matching script also fails.
    ResetControls();
    g_beat.beatNumber = 5;
    g_beat.window[10][0] = 0;
    g_beat.window[10][1] = 3;
    w.Update();
    CHECK(!w.bRhythm);

    // Direction table: type -> dir/texture/colour, scored
    // when nCurrDir matches. Fresh beat number each time
    // so bScore/nPrevDir reset first.
    struct DirCase {
        int32 type, dir;
        char const* tex;
        int r, g, b;
    };
    DirCase cases[] = {
        {1, 1, "down", 0, 0, 255},   {14, 1, "down", 0, 0, 255},
        {2, 2, "left", 0, 255, 0},   {9, 2, "left", 0, 255, 0},
        {3, 0, "up", 255, 255, 0},   {13, 0, "up", 255, 255, 0},
        {4, 3, "right", 255, 165, 0},
        {10, 3, "right", 255, 165, 0},
    };
    int32 beat = 10;
    for (DirCase const& c : cases) {
        ResetControls();
        g_beat.beatNumber = beat++;
        g_beat.window[10][1] = c.type;
        w.nCurrDir = c.dir;
        w.Update();
        CHECK(w.bRhythm);
        CHECK(g_texCalls == 2);
        CHECK(std::strcmp(g_texName[0], c.tex) == 0);
        CHECK(std::strcmp(g_texName[1], c.tex) == 0);
        CHECK(w.nPrevDir == c.dir);
        CHECK(ColourEq(w.SpriteNextColor, c.r, c.g, c.b, 255));
        CHECK(w.nSpritePrevAlpha == 245);
    }

    // Touch swipe: anchor, 22px dead zone, atan2(-dx, dy).
    ResetControls();
    g_beat.beatNumber = beat;
    g_pointerButton = 3;
    g_pointerX = 100;
    g_pointerY = 100;
    w.fRadians = 3.1415927f;
    w.Update(); // anchor set, angle unchanged -> dir 0
    CHECK_F(w.vCurrAnchor.x, 100.0f);
    CHECK_F(w.vCurrAnchor.y, 100.0f);
    CHECK_F(w.fRadians, 3.1415927f);
    CHECK(w.nCurrDir == 0);

    g_pointerY = 200; // dy +100 -> atan2(0, 100) = 0
    w.Update();
    CHECK_F(w.fRadians, 0.0f);
    CHECK(w.nCurrDir == 1);
    CHECK_F(w.vCurrAnchor.y, 200.0f);

    g_pointerX = 0; // dx -100 -> atan2(100, 0) = pi/2
    w.Update();
    CHECK_F(w.fRadians, 1.5707964f);
    CHECK(w.nCurrDir == 2);

    g_pointerX = 200; // dx +200 from anchor x=0 -> -pi/2
    w.Update();
    CHECK_F(w.fRadians, -1.5707964f);
    CHECK(w.nCurrDir == 3);

    g_pointerY = 100; // dy -100 -> atan2(-0, -100) = -pi
    w.Update();
    CHECK_F(w.fRadians, -3.1415927f);
    CHECK(w.nCurrDir == 0);

    g_pointerX = 205; // inside dead zone: nothing moves
    g_pointerY = 105;
    w.Update();
    CHECK_F(w.fRadians, -3.1415927f);
    CHECK_F(w.vCurrAnchor.x, 200.0f);
    CHECK_F(w.vCurrAnchor.y, 100.0f);

    // Release resets anchor and dir; next press re-anchors
    // without changing the angle.
    g_pointerButton = 0;
    w.Update();
    CHECK(w.nCurrDir == -1);
    g_pointerButton = 3;
    g_pointerX = 500;
    g_pointerY = 500;
    w.Update();
    CHECK_F(w.vCurrAnchor.x, 500.0f);
    CHECK_F(w.fRadians, -3.1415927f);
    CHECK(w.nCurrDir == 0);

    // Angle sectors, pointer held at the anchor. Down (1)
    // is the broad fall-through sector (quirk).
    struct AngleCase {
        float f;
        int32 dir;
    };
    AngleCase angles[] = {
        {1.3f, 2},  {1.9f, 2},  {1.91f, 1}, {-1.3f, 3},
        {-1.9f, 3}, {-1.91f, 1}, {-0.3f, 1}, {0.3f, 1},
        {0.31f, 1}, {2.9f, 0},  {-3.0f, 1}, {-3.01f, 0},
        {3.14f, 0},
    };
    for (AngleCase const& c : angles) {
        w.fRadians = c.f;
        w.Update();
        CHECK(w.nCurrDir == c.dir);
    }

    // Draw: gated on bRhythm, alpha forced, inset rect
    // (height 100, width 200 -> left 18, top 188,
    // right 103, bottom 18).
    ResetControls();
    w.bRhythm = false;
    w.m_Color.a = 42;
    w.Draw();
    CHECK(g_buttonDrawCount == 0);
    CHECK(g_drawCalls == 0);
    CHECK(w.m_Color.a == 42);

    w.bRhythm = true;
    w.SpriteNextColor = CRGBA(10, 20, 30, 40);
    w.SpritePrevColor = CRGBA(50, 60, 70, 0);
    w.Draw();
    CHECK(g_buttonDrawCount == 1);
    CHECK(w.m_Color.a == 255);
    CHECK(g_drawCalls == 1);
    CHECK(g_drawSprite[0] == &w.mSpriteNext);
    CHECK(!g_drawRotated[0]);
    CHECK_F(g_drawRect[0].left, 18.0f);
    CHECK_F(g_drawRect[0].top, 188.0f);
    CHECK_F(g_drawRect[0].right, 103.0f);
    CHECK_F(g_drawRect[0].bottom, 18.0f);
    CHECK(ColourEq(g_drawColour[0], 10, 20, 30, 40));

    w.SpritePrevColor.a = 90;
    w.fRadians = 0.5f;
    w.Draw(); // pointer up: prev drawn, no rotated current
    CHECK(g_drawCalls == 3);
    CHECK(g_drawSprite[2] == &w.mSpritePrev);
    CHECK(ColourEq(g_drawColour[2], 50, 60, 70, 90));

    ResetControls();
    g_pointerButton = 3;
    w.Draw();
    CHECK(g_drawCalls == 3);
    CHECK(g_drawSprite[2] == &w.mSpriteCurrent);
    CHECK(g_drawRotated[2]);
    CHECK_F(g_drawAngle[2], 0.5f);
    CHECK(ColourEq(g_drawColour[2], 255, 255, 255, 128));

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
