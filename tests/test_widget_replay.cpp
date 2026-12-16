// Host tests for CWidgetReplay (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; OS_TimeMS / isRecording /
// MobileSettings::settings (not yet reversed, weak inert
// stubs in collision_stubs.cpp where present) are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and the
// vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetReplay.h"
#include "../source/game/Core/Timer.h"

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
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static int g_baseUpdateCount, g_manageAlphaCount;
static int g_setTextureCount, g_spriteDrawCount;
static int g_spriteDtorCount, g_osTimeCount;
static uint32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static char g_ctorName[64], g_textureName[64];
static bool g_textureForce;
static CSprite2d* g_textureSprite;
static uint32 g_osTime = 123456;

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }

WEAK CWidget::CWidget(char const* textureName,
                      WidgetPosition const& pos, uint32 flags,
                      HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255),
      m_bEnabled(true), m_bCachedEnabled(true), m_nTouchIndex(0),
      m_nFrameCount(0), m_nFlags(flags), m_fUserData(0.0f),
      m_pHoldEffect(nullptr), m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
    std::strncpy(g_ctorName, textureName ? textureName : "",
                 sizeof(g_ctorName) - 1);
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    g_setTextureCount++;
    g_textureSprite = &sprite;
    g_textureForce = force;
    std::strncpy(g_textureName, name ? name : "",
                 sizeof(g_textureName) - 1);
}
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
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32,
                                  char*, char*) {}
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::Visualize() {}

WEAK bool CTimer::m_UserPause = false;
WEAK bool CTimer::m_CodePause = false;
WEAK void CTimer::StartUserPause() { m_UserPause = true; }
WEAK void CTimer::EndUserPause() { m_UserPause = false; }

// CSprite2d::Draw(CRect, CRGBA), reversed in Sprite2d.cpp but
// not declared in HUD/Widget.h, so asm-labelled here.
WEAK void SpriteDrawStub(CSprite2d&, CRect const&, CRGBA const&)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d&, CRect const&, CRGBA const&) {
    g_spriteDrawCount++;
}

// ---- strong stubs: not yet reversed -------------------------------
uint32 OS_TimeMSStub() asm("_Z9OS_TimeMSv");
uint32 OS_TimeMSStub() {
    g_osTimeCount++;
    return g_osTime;
}
bool isRecordingStub asm("isRecording");
alignas(16) char MobileSettings_settingsStub[0x600]
    asm("_ZN14MobileSettings8settingsE");

static void SetReplayKit(int32 value) {
    *reinterpret_cast<int32*>(MobileSettings_settingsStub +
                              0x5B0) = value;
}

int main() {
    WidgetPosition pos(0.5f, 0.25f, 0.1f, 0.2f);
    {
        CWidgetReplay w("replay", pos);
        CHECK(std::strcmp(g_ctorName, "replay") == 0);
        CHECK(g_ctorFlags == 0x402);
        CHECK(g_ctorMapping == HID_MAPPING_REPLAY);
        CHECK(w.m_Color.r == 255 && w.m_Color.g == 0 &&
              w.m_Color.b == 0 && w.m_Color.a == 0);
        CHECK(w.m_fExtraPaddingScale == 4.0f);
        CHECK(!w.ResponseWidgetActive && !w.GangWidgetActive &&
              !w.waitingForSave && !w.screenRecordingTouched &&
              !w.displayingRecordingTexture);
        CHECK(std::strcmp(w.GetName(), "Replay") == 0);

        // Update: base + ManageAlpha always.
        CTimer::m_UserPause = CTimer::m_CodePause = false;
        SetReplayKit(0);
        w.Update();
        CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
        CHECK(g_setTextureCount == 0);

        // Paused + waitingForSave ends the user pause, even
        // when only the code pause is set (quirk).
        w.waitingForSave = true;
        CTimer::m_CodePause = true;
        w.Update();
        CHECK(!w.waitingForSave);
        CTimer::m_CodePause = false;

        // ReplayKit on + displaying: reset to "circle".
        SetReplayKit(1);
        w.displayingRecordingTexture = true;
        w.screenRecordingTouched = true;
        w.Update();
        CHECK(g_setTextureCount == 1);
        CHECK(std::strcmp(g_textureName, "circle") == 0);
        CHECK(g_textureForce && g_textureSprite == &w.m_Sprite);
        CHECK(!w.displayingRecordingTexture &&
              !w.screenRecordingTouched);
        // Not displaying: no repeat.
        w.Update();
        CHECK(g_setTextureCount == 1);

        // OnReleasedTouch while paused: only ends pause.
        CTimer::m_UserPause = true;
        w.waitingForSave = true;
        isRecordingStub = false;
        w.OnReleasedTouch();
        CHECK(!CTimer::m_UserPause && !w.waitingForSave);
        CHECK(g_setTextureCount == 1 && !isRecordingStub);

        // Response/gang active or ReplayKit off: inert.
        w.ResponseWidgetActive = true;
        w.OnReleasedTouch();
        w.ResponseWidgetActive = false;
        w.GangWidgetActive = true;
        w.OnReleasedTouch();
        w.GangWidgetActive = false;
        SetReplayKit(0);
        w.OnReleasedTouch();
        CHECK(g_setTextureCount == 1 && !isRecordingStub);
        SetReplayKit(1);

        // Start recording.
        g_osTime = 777;
        w.OnReleasedTouch();
        CHECK(g_setTextureCount == 2);
        CHECK(std::strcmp(g_textureName, "white") == 0);
        CHECK(isRecordingStub && w.screenRecordingTouched &&
              w.displayingRecordingTexture);
        CHECK(w.startRecordTime == 777);

        // Stop recording: pause + waitingForSave.
        w.OnReleasedTouch();
        CHECK(g_setTextureCount == 3);
        CHECK(std::strcmp(g_textureName, "circle") == 0);
        CHECK(!isRecordingStub && !w.screenRecordingTouched &&
              !w.displayingRecordingTexture);
        CHECK(CTimer::m_UserPause && w.waitingForSave);
        CTimer::m_UserPause = false;
        w.waitingForSave = false;

        // Touched but not recording: OS_TimeMS discarded.
        w.screenRecordingTouched = true;
        int osBefore = g_osTimeCount;
        w.OnReleasedTouch();
        CHECK(g_osTimeCount == osBefore + 1);
        CHECK(g_setTextureCount == 3 && !isRecordingStub);
        w.screenRecordingTouched = false;

        // ForceStopRecording: displaying/waiting kept (quirk).
        isRecordingStub = true;
        w.screenRecordingTouched = true;
        w.displayingRecordingTexture = true;
        w.waitingForSave = true;
        w.ForceStopRecording();
        CHECK(g_setTextureCount == 4);
        CHECK(std::strcmp(g_textureName, "circle") == 0);
        CHECK(!isRecordingStub && !w.screenRecordingTouched);
        CHECK(w.displayingRecordingTexture && w.waitingForSave);
        w.displayingRecordingTexture = false;
        w.waitingForSave = false;

        // Draw gates: alpha 0, no texture, response/gang.
        w.m_Sprite.m_pTexture = (void*)1;
        w.Draw(); // alpha still 0 from ctor
        CHECK(g_spriteDrawCount == 0);
        w.m_Color.a = 255;
        w.m_Sprite.m_pTexture = nullptr;
        w.Draw();
        CHECK(g_spriteDrawCount == 0);
        w.m_Sprite.m_pTexture = (void*)1;
        w.ResponseWidgetActive = true;
        w.Draw();
        w.ResponseWidgetActive = false;
        w.GangWidgetActive = true;
        w.Draw();
        w.GangWidgetActive = false;
        CHECK(g_spriteDrawCount == 0);
        w.Draw();
        CHECK(g_spriteDrawCount == 1);
    }
    // Base sprite + crosshairs sprite destruct.
    CHECK(g_spriteDtorCount == 2);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
