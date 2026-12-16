// Host tests for CWidgetRegionHydraulics (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and come first; no libc/libm/std::/new/delete/
// vtable/typeinfo stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionHydraulics.h"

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
static bool g_touchDown[4];
static CVector2D g_touchPos[4];
static bool g_baseTouched;
static bool g_anchorInside[2];
static int g_regionUpdateCount, g_regionDrawCount;
static int32 g_regionFlags;
static HIDMapping g_regionMapping;
struct TexCall {
    void* sprite;
    char name[64];
    bool force;
};
static TexCall g_tex[8];
static int g_texCalls;
struct DrawCall {
    void* sprite;
    CRect rect;
    CRGBA colour;
};
static DrawCall g_draw[8];
static int g_drawCalls;

alignas(16) static uint8 g_vehicleBuf[0x600];
alignas(16) static uint8 g_pedBuf[0x600];
alignas(16) static uint8 g_scriptBuf[0x40];
static bool g_vehiclePresent, g_pedPresent;
static int g_findPedCalls;

template <typename T>
static T& At(void* base, uintptr_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}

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
      m_fFadeRate(100.0f),
      m_RectScreen(100.0f, 300.0f, 300.0f, 100.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(255, 255, 255, 0),
      m_bEnabled(true),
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
    if (g_texCalls < 8) {
        g_tex[g_texCalls].sprite = &sprite;
        std::strncpy(g_tex[g_texCalls].name, name, 63);
        g_tex[g_texCalls].force = force;
    }
    g_texCalls++;
}
WEAK bool CWidget::CoordsAreInsideWidget(CVector2D const& coords,
                                         bool) {
    if (&coords == &CWidget::m_vecTouchAnchor[0])
        return g_anchorInside[0];
    if (&coords == &CWidget::m_vecTouchAnchor[1])
        return g_anchorInside[1];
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

WEAK CWidgetRegion::CWidgetRegion(char const* name,
                                  WidgetPosition const& pos,
                                  int32 flags, HIDMapping mapping)
    : CWidget(name, pos, (uint32)flags, mapping) {
    g_regionFlags = flags;
    g_regionMapping = mapping;
}
WEAK void CWidgetRegion::Draw() { g_regionDrawCount++; }
WEAK void CWidgetRegion::Update() { g_regionUpdateCount++; }

WEAK bool CTouchInterface::IsTouchDown(int32 index) {
    return g_touchDown[index];
}
WEAK CVector2D CTouchInterface::GetTouchPosition(int32 index) {
    return g_touchPos[index];
}

// ---- weak stubs: external asm-labelled symbols --------------------
WEAK void* FindPlayerVehicleStub(int32, bool)
    asm("_Z17FindPlayerVehicleib");
WEAK void* FindPlayerVehicleStub(int32, bool) {
    return g_vehiclePresent ? (void*)g_vehicleBuf : nullptr;
}
WEAK void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
WEAK void* FindPlayerPedStub(int32) {
    g_findPedCalls++;
    return g_pedPresent ? (void*)g_pedBuf : nullptr;
}
WEAK void* g_pActiveScripts asm("_ZN11CTheScripts14pActiveScriptsE");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCalls < 8) {
        g_draw[g_drawCalls].sprite = &sprite;
        g_draw[g_drawCalls].rect = rect;
        g_draw[g_drawCalls].colour = colour;
    }
    g_drawCalls++;
}

// ---- tests ---------------------------------------------------------
int main() {
    CWidget::m_fElapsedTime = 0.1;
    WidgetPosition pos(0.5f, 0.5f, 0.1f, 0.1f);
    CWidgetRegionHydraulics w("hydra", pos);

    // Ctor: flags 0, LOOK_X mapping quirk, forced textures,
    // fade floored at 0.075, everything else zeroed.
    CHECK(g_regionFlags == 0);
    CHECK(g_regionMapping == HID_MAPPING_LOOK_X);
    CHECK(g_texCalls == 2);
    CHECK(g_tex[0].sprite == &w.m_Sprite);
    CHECK(std::strcmp(g_tex[0].name, "fadeinbox") == 0);
    CHECK(g_tex[0].force);
    CHECK(g_tex[1].sprite == &w.m_SpriteLock);
    CHECK(std::strcmp(g_tex[1].name, "lock") == 0);
    CHECK(g_tex[1].force);
    CHECK(!w.m_bActive && !w.m_bLocked);
    CHECK(w.m_eHydraulicState == CWidgetRegionHydraulics::INACTIVE);
    CHECK(w.GetHydraulicState() == 0);
    CHECK_F(w.m_fFade, 0.075f);
    CHECK_F(w.m_fDeltaX, 0.0f);
    CHECK_F(w.OldTouchPosition.x, 0.0f);
    CHECK_F(w.vLastTouchPos[1].y, 0.0f);
    CHECK(std::strcmp(w.GetName(), "Hydraulics") == 0);
    CHECK(w.IsRegion());

    // Reset: unlocked clears state, locked keeps it; fade
    // decays by elapsed*0.5 floored at 0.075.
    w.m_bActive = true;
    w.m_eHydraulicState = 5;
    w.m_fDeltaX = 3.0f;
    w.m_fFade = 0.2f;
    w.ResetHydraulicRegion();
    CHECK(!w.m_bActive);
    CHECK(w.m_eHydraulicState == 0);
    CHECK_F(w.m_fDeltaX, 0.0f);
    CHECK_F(w.m_fFade, 0.15f);
    w.m_bLocked = true;
    w.m_eHydraulicState = 7;
    w.m_fFade = 0.08f;
    w.ResetHydraulicRegion();
    CHECK(w.m_eHydraulicState == 7);
    CHECK_F(w.m_fFade, 0.075f);
    w.m_bLocked = false;

    // Draw disabled: nothing, lock rect untouched.
    w.m_bEnabled = false;
    w.m_RectLock = CRect(1.0f, 2.0f, 3.0f, 4.0f);
    g_drawCalls = 0;
    w.Draw();
    CHECK(g_drawCalls == 0);
    CHECK_F(w.m_RectLock.left, 1.0f);
    CHECK(g_regionDrawCount == 0); // no base draw ever

    // Draw enabled: rect screen 100..300 wide, top 300.
    // Fade sprite rect (100,300,300,175), alpha (int)(0.2*255)
    // = 51; lock side 35, lock rect (100,300,135,265).
    w.m_bEnabled = true;
    w.m_fFade = 0.2f;
    w.Draw();
    CHECK(g_drawCalls == 2);
    CHECK(g_draw[0].sprite == &w.m_Sprite);
    CHECK_F(g_draw[0].rect.left, 100.0f);
    CHECK_F(g_draw[0].rect.top, 300.0f);
    CHECK_F(g_draw[0].rect.right, 300.0f);
    CHECK_F(g_draw[0].rect.bottom, 175.0f);
    CHECK(g_draw[0].colour.r == 255 && g_draw[0].colour.a == 51);
    CHECK(g_draw[1].sprite == &w.m_SpriteLock);
    CHECK_F(w.m_RectLock.left, 100.0f);
    CHECK_F(w.m_RectLock.right, 135.0f);
    CHECK_F(w.m_RectLock.bottom, 265.0f);
    CHECK(g_draw[1].colour.r == 255 && g_draw[1].colour.g == 255 &&
          g_draw[1].colour.a == 51);
    // Locked: red at alpha 122.
    w.m_bLocked = true;
    g_drawCalls = 0;
    w.Draw();
    CHECK(g_draw[1].colour.r == 255 && g_draw[1].colour.g == 0 &&
          g_draw[1].colour.b == 0 && g_draw[1].colour.a == 122);
    w.m_bLocked = false;

    // Update, no vehicle: main body skipped, tail resets
    // (not touched) and clears vLastTouchPos.
    g_vehiclePresent = false;
    g_baseTouched = false;
    w.m_bActive = true;
    w.m_eHydraulicState = 3;
    w.vLastTouchPos[0] = CVector2D(9.0f, 9.0f);
    int regionUpdates = g_regionUpdateCount;
    w.Update();
    CHECK(g_regionUpdateCount == regionUpdates + 1);
    CHECK(!w.m_bActive);
    CHECK(w.m_eHydraulicState == 0);
    CHECK_F(w.vLastTouchPos[0].x, 0.0f);

    // Incapable model: same tail-only behaviour.
    g_vehiclePresent = true;
    At<int16>(g_vehicleBuf, 0x32) = 0x100;
    At<uint8>(g_vehicleBuf, 0x4BA) = 0;
    w.m_eHydraulicState = 4;
    w.Update();
    CHECK(w.m_eHydraulicState == 0);

    // Capable via flag bit, touched, not active: activation
    // needs ped present + ped flag bit 0 + anchor inside.
    At<uint8>(g_vehicleBuf, 0x4BA) = 2;
    g_baseTouched = true;
    g_pedPresent = true;
    At<uint8>(g_pedBuf, 0x585) = 0;
    g_anchorInside[0] = true;
    CWidget::m_vecTouchAnchor[0] = CVector2D(150.0f, 200.0f);
    w.m_fFade = 0.1f;
    g_findPedCalls = 0;
    w.Update();
    CHECK(!w.m_bActive); // ped flag bit clear
    CHECK(g_findPedCalls == 2);
    // Fade rose by elapsed*2 in the touched branch, then the
    // inlined reset decayed it by elapsed*0.5: 0.1+0.2-0.05,
    // clamped to 0.25 first: 0.25-0.05 = 0.20.
    CHECK_F(w.m_fFade, 0.20f);

    At<uint8>(g_pedBuf, 0x585) = 1;
    w.Update();
    CHECK(w.m_bActive);
    CHECK_F(w.OldTouchPosition.x, 150.0f);
    CHECK_F(w.OldTouchPosition.y, 200.0f);

    // Active swipe, flag-capable vehicle = flipped directions:
    // raw (+30,-30) becomes dir (-1,+1) = BACK_LEFT (7).
    g_touchPos[0] = CVector2D(180.0f, 170.0f);
    w.m_nTouchIndex = 0;
    w.Update();
    CHECK(w.m_eHydraulicState ==
          CWidgetRegionHydraulics::BACK_LEFT_ACTIVE);
    CHECK_F(w.m_fDeltaX, 30.0f);
    CHECK_F(w.m_fDeltaY, -30.0f);
    CHECK_F(w.OldTouchPosition.x, 180.0f);

    // Dead zone: exactly 10 px is not > 10, state unchanged.
    g_touchPos[0] = CVector2D(190.0f, 170.0f);
    w.Update();
    CHECK(w.m_eHydraulicState ==
          CWidgetRegionHydraulics::BACK_LEFT_ACTIVE);
    CHECK_F(w.m_fDeltaX, 10.0f);

    // Unflipped model 0x1E6: raw (+30,0) = RIGHT_2 (4).
    At<uint8>(g_vehicleBuf, 0x4BA) = 0;
    At<int16>(g_vehicleBuf, 0x32) = 0x1E6;
    g_touchPos[0] = CVector2D(220.0f, 170.0f);
    w.Update();
    CHECK(w.m_eHydraulicState ==
          CWidgetRegionHydraulics::RIGHT_2_ACTIVE);
    // Flipped model 0x208: raw (0,-30) -> dir (0,+1) = BACK_2.
    At<int16>(g_vehicleBuf, 0x32) = 0x208;
    g_touchPos[0] = CVector2D(220.0f, 140.0f);
    w.Update();
    CHECK(w.m_eHydraulicState ==
          CWidgetRegionHydraulics::BACK_2_ACTIVE);

    // Lock toggle: touch 0 down inside lock rect records
    // vLastTouchPos, release with anchor+last inside toggles.
    w.m_bActive = false;
    g_baseTouched = false;
    w.m_RectLock = CRect(100.0f, 300.0f, 135.0f, 265.0f);
    CWidget::m_vecTouchAnchor[0] = CVector2D(110.0f, 280.0f);
    g_touchDown[0] = true;
    g_touchPos[0] = CVector2D(112.0f, 282.0f);
    w.Update();
    CHECK_F(w.vLastTouchPos[0].x, 112.0f);
    CHECK(!w.m_bLocked);
    g_touchDown[0] = false;
    w.Update();
    CHECK(w.m_bLocked);
    CHECK_F(w.vLastTouchPos[0].x, 0.0f); // tail cleanup
    // Release outside the lock rect does not toggle.
    g_touchDown[0] = true;
    g_touchPos[0] = CVector2D(500.0f, 282.0f);
    w.Update();
    g_touchDown[0] = false;
    w.Update();
    CHECK(w.m_bLocked);

    // Disabled widget: tail clears the lock.
    w.m_bEnabled = false;
    w.Update();
    CHECK(!w.m_bLocked);
    w.m_bEnabled = true;

    // Tail script check: touched + "lowgame" resets, touched +
    // other script does not. (Main body: not active, anchor
    // outside, so no activation; state set by hand after.)
    g_baseTouched = true;
    g_anchorInside[0] = false;
    g_anchorInside[1] = false;
    std::strcpy((char*)g_scriptBuf + 0x10, "lowgame");
    g_pActiveScripts = g_scriptBuf;
    w.m_bActive = true;
    w.m_eHydraulicState = 6;
    g_touchPos[0] = CVector2D(220.0f, 140.0f);
    w.OldTouchPosition = CVector2D(220.0f, 140.0f);
    w.Update(); // main: dead zone, state stays 6; tail resets
    CHECK(!w.m_bActive);
    CHECK(w.m_eHydraulicState == 0);
    std::strcpy((char*)g_scriptBuf + 0x10, "other");
    w.m_bActive = true;
    w.m_eHydraulicState = 6;
    w.OldTouchPosition = CVector2D(220.0f, 140.0f);
    w.Update();
    CHECK(w.m_bActive);
    CHECK(w.m_eHydraulicState == 6);
    g_pActiveScripts = nullptr;

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
