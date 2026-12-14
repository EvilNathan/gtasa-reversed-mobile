// Host tests for CWidgetRegionMove (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and come first; no libc/libm/std::/new/delete/
// vtable/typeinfo stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionMove.h"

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
static bool g_implements[128], g_pressed[128], g_released[128];
static bool g_replaces[128];
static float g_pressedValue[128];
static int g_pressedCalls;
static int g_regionUpdateCount, g_baseInitialCount;
static bool g_touchDown, g_baseTouched;
static int g_baseTouchedCalls;
static int32 g_regionFlags;
static HIDMapping g_regionMapping;
static char g_texName[64];
static void* g_texSprite;
static bool g_texForce;
static char g_helpName[64];
static HIDMapping g_helpMapping;
static float g_helpX, g_helpY, g_helpZ;
static int32 g_helpType;
static bool g_helpFlag;
static int g_helpCalls;
static int32 g_numTaps;
static float g_numTapsTime;
static void* g_drawSprite[4];
static CRect g_drawRect[4];
static int g_drawCalls;
alignas(8) static uint8 g_padBuf[0x200];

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

struct BoolSeq {
    bool v[8];
    int n, idx, calls;
    void Reset() { n = idx = calls = 0; }
    void Push(bool b) { v[n++] = b; }
    bool Next() {
        calls++;
        if (!n)
            return false;
        return v[idx < n ? idx++ : n - 1];
    }
};
static BoolSeq g_inside;

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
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
      m_RectScreen(0.0f, 100.0f, 200.0f, 0.0f),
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
                              bool force) {
    g_texSprite = &sprite;
    std::strncpy(g_texName, name, sizeof(g_texName) - 1);
    g_texForce = force;
}
WEAK int32 CWidget::GetNumTapsInTime(float time) {
    g_numTapsTime = time;
    return g_numTaps;
}
WEAK bool CWidget::CoordsAreInsideWidget(CVector2D const&, bool) {
    return g_inside.Next();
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
WEAK bool CWidget::IsTouched(CVector2D*) {
    g_baseTouchedCalls++;
    return g_baseTouched;
}
WEAK void CWidget::OnInitialTouch() { g_baseInitialCount++; }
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
WEAK bool CTouchInterface::IsTouchDown(int32) {
    return g_touchDown;
}

WEAK bool CHID::Implements(HIDMapping m) { return g_implements[m]; }
WEAK bool CHID::Replaces(HIDMapping m) { return g_replaces[m]; }
WEAK bool CHID::IsPressed(HIDMapping m, float* value) {
    g_pressedCalls++;
    if (value)
        *value = g_pressedValue[m];
    return g_pressed[m];
}
WEAK bool CHID::IsReleased(HIDMapping m) { return g_released[m]; }
WEAK void CHID::DrawHelpIcon(char const* name, HIDMapping mapping,
                             float x, float y, float z, int32 type,
                             bool flag) {
    std::strncpy(g_helpName, name, sizeof(g_helpName) - 1);
    g_helpMapping = mapping;
    g_helpX = x;
    g_helpY = y;
    g_helpZ = z;
    g_helpType = type;
    g_helpFlag = flag;
    g_helpCalls++;
}

// CWidgetRegion: not reversed yet, minimal stubs. Strong (not weak):
// collision_stubs.cpp has weak inert stubs for these symbols and the
// linker may pick those over weak test doubles, leaving fields
// uninitialised (suite segfault).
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

// ---- weak stubs: external asm-labelled symbols ---------------------
WEAK void* GetPadStub(int32) asm("_ZN4CPad6GetPadEi");
WEAK void* GetPadStub(int32) { return g_padBuf; }
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const&)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const&) {
    if (g_drawCalls < 4) {
        g_drawSprite[g_drawCalls] = sprite;
        g_drawRect[g_drawCalls] = rect;
    }
    g_drawCalls++;
}
struct RsGlobalStubType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalStubType RsGlobalStub asm("RsGlobal");

// ---- fixture --------------------------------------------------------
static CWidgetRegionMove* Make() {
    // scaleX 200 at width 640: touch radius = 0.45 * 200 = 90.
    CWidgetRegionMove* w = new CWidgetRegionMove(
        "tex", WidgetPosition(0.0f, 0.0f, 200.0f, 200.0f));
    w->m_bEnabled = true;
    return w;
}

static void Reset() {
    std::memset(g_implements, 0, sizeof(g_implements));
    std::memset(g_pressed, 0, sizeof(g_pressed));
    std::memset(g_released, 0, sizeof(g_released));
    std::memset(g_replaces, 0, sizeof(g_replaces));
    std::memset(g_pressedValue, 0, sizeof(g_pressedValue));
    std::memset(g_padBuf, 0, sizeof(g_padBuf));
    g_pressedCalls = 0;
    g_regionUpdateCount = 0;
    g_baseInitialCount = 0;
    g_touchDown = false;
    g_baseTouched = false;
    g_baseTouchedCalls = 0;
    g_helpCalls = 0;
    g_numTaps = 0;
    g_drawCalls = 0;
    g_touchPos.Reset();
    g_inside.Reset();
    CWidget::m_vecTouchAnchor[0] = CVector2D(100.0f, 100.0f);
    CWidget::m_fElapsedTime = 0.0;
    RsGlobalStub.maximumWidth = 640;
    RsGlobalStub.maximumHeight = 448;
}

int main() {
    // ---- ctor / name ----
    Reset();
    CWidgetRegionMove* w = Make();
    CHECK(g_regionFlags == 32);
    CHECK(g_regionMapping == HID_MAPPING_PED_MOVE_X);
    CHECK(std::strcmp(g_texName, "hud_analognub") == 0);
    CHECK(g_texSprite == &w->m_SpriteIndicator);
    CHECK(g_texForce);
    CHECK_F(w->m_fRadians, 0.0f);
    CHECK_F(w->m_fTouchLimit, 0.45f);
    CHECK_F(w->m_vecIndicatorOrigin.x, 0.0f);
    CHECK_F(w->m_vecTouchAnchorInternal.x, 0.0f);
    CHECK(std::strcmp(w->GetName(), "Move") == 0);
    CHECK(w->IsRegion());
    CHECK_F(w->GetRadians(), 0.0f);

    // ---- ClampInternalTouchAnchor ----
    Reset();
    CWidget::m_vecTouchAnchor[0] = CVector2D(10.0f, 1000.0f);
    w->ClampInternalTouchAnchor();
    CHECK_F(w->m_vecTouchAnchorInternal.x, 90.0f);
    CHECK_F(w->m_vecTouchAnchorInternal.y, 358.0f);
    // quirk: right/top sides are not clamped
    CWidget::m_vecTouchAnchor[0] = CVector2D(500.0f, -50.0f);
    w->ClampInternalTouchAnchor();
    CHECK_F(w->m_vecTouchAnchorInternal.x, 500.0f);
    CHECK_F(w->m_vecTouchAnchorInternal.y, -50.0f);

    // ---- Update: full alpha, indicator clamped to radius ----
    Reset();
    g_touchDown = true;
    g_inside.Push(true);
    g_touchPos.Push(280.0f, 100.0f); // dx 180, clamped to 90
    w->Update();
    CHECK(g_regionUpdateCount == 1);
    CHECK_F(w->m_fTouchLimit, 0.45f);
    CHECK_F(w->m_vecTouchAnchorInternal.x, 100.0f);
    CHECK(w->m_Color.a == 255);
    CHECK(g_inside.calls == 1);
    CHECK_F(w->m_vecIndicatorOrigin.x, 190.0f);
    CHECK_F(w->m_vecIndicatorOrigin.y, 100.0f);
    CHECK_F(w->m_fRadians, 1.5707964f);

    // jetpack widens the limit (radius 99)
    Reset();
    g_padBuf[0x145] = 1;
    CWidget::m_vecTouchAnchor[0] = CVector2D(10.0f, 100.0f);
    g_inside.Push(false);
    g_touchPos.Push(99.0f, 100.0f);
    w->Update();
    CHECK_F(w->m_fTouchLimit, 0.495f);
    CHECK_F(w->m_vecTouchAnchorInternal.x, 99.0f);
    CHECK(w->m_Color.a == 0); // outside: alpha 0

    // fade path: inside but not enabled/touched
    Reset();
    w->m_Color.a = 200;
    w->m_fFadeRate = 100.0f;
    CWidget::m_fElapsedTime = 0.1;
    g_inside.Push(true);
    g_touchPos.Push(100.0f, 10.0f); // dy -90
    w->m_vecIndicatorOrigin = CVector2D(1.0f, 2.0f);
    w->Update();
    CHECK(w->m_Color.a == 190);
    CHECK(g_inside.calls == 1);
    // not touched: indicator stays, radians still recomputed
    CHECK_F(w->m_vecIndicatorOrigin.x, 1.0f);
    CHECK_F(w->m_fRadians, 0.0f);

    // fade clamps at 0
    Reset();
    w->m_Color.a = 10;
    w->m_fFadeRate = 1000.0f;
    CWidget::m_fElapsedTime = 1.0;
    g_inside.Push(true);
    g_touchPos.Push(100.0f, 100.0f);
    w->Update();
    CHECK(w->m_Color.a == 0);
    CHECK_F(w->m_fRadians, 0.0f); // dx == dy == 0

    // quirk: CoordsAreInsideWidget called twice when the first
    // full-alpha check fails on it
    Reset();
    g_touchDown = true;
    w->m_Color.a = 200;
    w->m_fFadeRate = 100.0f;
    CWidget::m_fElapsedTime = 0.1;
    g_inside.Push(false);
    g_inside.Push(true);
    g_touchPos.Push(100.0f, 100.0f);
    w->Update();
    CHECK(g_inside.calls == 2);
    CHECK(w->m_Color.a == 190);

    // radians: left = pi + pi/2; down-left wraps by 2pi
    Reset();
    g_inside.Push(false);
    g_touchPos.Push(10.0f, 100.0f);
    w->Update();
    CHECK_F(w->m_fRadians, 4.712389f);
    Reset();
    g_inside.Push(false);
    g_touchPos.Push(50.0f, 50.0f);
    w->Update();
    CHECK_F(w->m_fRadians, 5.497787f);

    // ---- Draw ----
    Reset();
    w->m_Color.a = 0;
    w->Draw();
    CHECK(g_drawCalls == 0);
    w->m_Color.a = 128;
    w->m_fTouchLimit = 0.45f;
    w->m_vecTouchAnchorInternal = CVector2D(100.0f, 100.0f);
    w->m_vecIndicatorOrigin = CVector2D(150.0f, 60.0f);
    w->Draw();
    CHECK(g_drawCalls == 2);
    CHECK(g_drawSprite[0] == &w->m_Sprite);
    CHECK_F(g_drawRect[0].left, 10.0f);
    CHECK_F(g_drawRect[0].top, 190.0f);
    CHECK_F(g_drawRect[0].right, 190.0f);
    CHECK_F(g_drawRect[0].bottom, 10.0f);
    CHECK(g_drawSprite[1] == &w->m_SpriteIndicator);
    CHECK_F(g_drawRect[1].left, 120.0f); // nub radius 30
    CHECK_F(g_drawRect[1].top, 90.0f);
    CHECK_F(g_drawRect[1].right, 180.0f);
    CHECK_F(g_drawRect[1].bottom, 30.0f);

    // ---- IsTouched: HID path ----
    Reset();
    g_implements[HID_MAPPING_PED_MOVE_X] = true;
    g_implements[HID_MAPPING_PED_MOVE_Y] = true;
    g_pressed[HID_MAPPING_PED_MOVE_X] = true;
    g_pressedValue[HID_MAPPING_PED_MOVE_X] = 0.5f;
    g_pressedValue[HID_MAPPING_PED_MOVE_Y] = -0.25f;
    CVector2D coords(0.0f, 0.0f);
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, 64.0f);
    CHECK_F(coords.y, -32.0f);
    CHECK(g_pressedCalls == 3); // X, Y, then X again (quirk)
    CHECK(g_baseTouchedCalls == 0);
    CHECK(w->IsTouched(nullptr));

    // HID implemented but neither pressed: touch path
    Reset();
    g_implements[HID_MAPPING_PED_MOVE_X] = true;
    g_implements[HID_MAPPING_PED_MOVE_Y] = true;
    g_baseTouched = true;
    w->m_fTouchLimit = 0.45f;
    w->m_vecTouchAnchorInternal = CVector2D(100.0f, 100.0f);
    w->m_vecIndicatorOrigin = CVector2D(190.0f, 55.0f);
    coords = CVector2D(0.0f, 0.0f);
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, 128.0f);
    CHECK_F(coords.y, -64.0f);
    CHECK(g_baseTouchedCalls == 1);

    // no HID, null coords: straight to base
    Reset();
    CHECK(!w->IsTouched(nullptr));
    CHECK(g_baseTouchedCalls == 1);

    // ---- IsDoubleTapped ----
    Reset();
    g_replaces[HID_MAPPING_CROUCH] = true;
    g_released[HID_MAPPING_CROUCH] = true;
    CHECK(w->IsDoubleTapped());
    Reset();
    g_replaces[HID_MAPPING_CROUCH] = true;
    g_numTaps = 5;
    CHECK(!w->IsDoubleTapped()); // replaces: HID result wins
    Reset();
    g_implements[HID_MAPPING_CROUCH] = true;
    g_released[HID_MAPPING_CROUCH] = true;
    CHECK(w->IsDoubleTapped());
    Reset();
    g_numTaps = 2;
    CHECK(w->IsDoubleTapped());
    CHECK_F(g_numTapsTime, 0.33f);
    Reset();
    g_numTaps = 1;
    CHECK(!w->IsDoubleTapped());

    // ---- DrawHelpIcon ----
    Reset();
    w->DrawHelpIcon("widget_ped_move_left", 1.0f, 2.0f, 3.0f, 4);
    CHECK(g_helpMapping == HID_MAPPING_PED_MOVE_X && g_helpFlag);
    CHECK_F(g_helpX, 1.0f);
    CHECK_F(g_helpY, 2.0f);
    CHECK_F(g_helpZ, 3.0f);
    CHECK(g_helpType == 4);
    w->DrawHelpIcon("widget_vehicle_steer_left", 0, 0, 0, 0);
    CHECK(g_helpMapping == HID_MAPPING_PED_MOVE_X && g_helpFlag);
    w->DrawHelpIcon("widget_ped_move_right", 0, 0, 0, 0);
    CHECK(g_helpMapping == HID_MAPPING_PED_MOVE_X && !g_helpFlag);
    w->DrawHelpIcon("widget_vehicle_steer_right", 0, 0, 0, 0);
    CHECK(g_helpMapping == HID_MAPPING_PED_MOVE_X && !g_helpFlag);
    w->DrawHelpIcon("widget_ped_move_up", 0, 0, 0, 0);
    CHECK(g_helpMapping == HID_MAPPING_PED_MOVE_Y && g_helpFlag);
    w->DrawHelpIcon("widget_ped_move_down", 0, 0, 0, 0);
    CHECK(g_helpMapping == HID_MAPPING_PED_MOVE_Y && !g_helpFlag);
    w->DrawHelpIcon("widget_ped_move", 0, 0, 0, 0);
    CHECK(g_helpMapping == HID_MAPPING_PED_MOVE_X && !g_helpFlag);
    CHECK(g_helpCalls == 7);
    w->DrawHelpIcon("widget_something_else", 0, 0, 0, 0);
    CHECK(g_helpCalls == 7);

    // ---- OnInitialTouch ----
    Reset();
    CWidget::m_vecTouchAnchor[0] = CVector2D(10.0f, 1000.0f);
    w->m_fTouchLimit = 0.45f;
    w->OnInitialTouch();
    CHECK(g_baseInitialCount == 1);
    CHECK_F(w->m_vecTouchAnchorInternal.x, 90.0f);
    CHECK_F(w->m_vecTouchAnchorInternal.y, 358.0f);
    CHECK_F(w->m_vecIndicatorOrigin.x, 90.0f);
    CHECK_F(w->m_vecIndicatorOrigin.y, 358.0f);

    // ---- GetWidgetValue2: x from 1st call, y from 2nd ----
    Reset();
    g_baseTouched = true;
    w->m_vecTouchAnchorInternal = CVector2D(100.0f, 100.0f);
    g_touchPos.Push(130.0f, 999.0f);
    g_touchPos.Push(999.0f, 70.0f);
    float a = 0.0f, b = 0.0f;
    w->GetWidgetValue2(&a, &b);
    CHECK_F(a, 30.0f);
    CHECK_F(b, -30.0f);
    CHECK(g_touchPos.calls == 2);
    Reset();
    a = b = 9.0f;
    w->GetWidgetValue2(&a, &b);
    CHECK_F(a, 0.0f);
    CHECK_F(b, 0.0f);

    delete w;
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
