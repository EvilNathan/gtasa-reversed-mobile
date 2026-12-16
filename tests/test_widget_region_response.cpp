// Host tests for CWidgetRegionResponse (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs, and the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRegionResponse.h"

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
#define WEAK __attribute__((weak))

static bool Near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}

// ---- stub control state -------------------------------------------
static int g_regionUpdateCount, g_regionDrawCount;
static int g_findPedCount, g_doubleTapCount, g_releasedCount;
static int g_headFootCount, g_calcCount, g_setRectCount;
static int32 g_ctorFlags, g_doubleTapId, g_releasedId;
static int32 g_doubleTapPriority, g_releasedPriority;
static HIDMapping g_ctorMapping;
static char g_ctorName[64];
static bool g_pedPresent, g_doubleTapped, g_released;
static bool g_doubleTapShowEffect, g_headFootFlag;
static bool g_calcHeadOk = true, g_calcFootOk = true;
static CVector2D* g_releasedCoords;
static CRect g_lastRect;
static int g_dummyPed;

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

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
}
WEAK CWidget::~CWidget() {}
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::SetEnabled(bool enabled) {
    m_bEnabled = enabled;
}
WEAK void CWidget::SetScreenRect(CRect const& rect) {
    g_setRectCount++;
    g_lastRect = rect;
    m_RectScreen = rect;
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
WEAK void CWidget::Update() {}
WEAK void CWidget::Visualize() {}

WEAK CWidgetRegion::CWidgetRegion(char const* textureName,
                                  WidgetPosition const& pos,
                                  int32 flags, HIDMapping mapping)
    : CWidget(textureName, pos, (uint32)flags, mapping) {
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK void CWidgetRegion::Update() { g_regionUpdateCount++; }
WEAK void CWidgetRegion::Draw() { g_regionDrawCount++; }
WEAK void CWidgetRegion::DrawFrame(float, CRect, float) {}
WEAK float CWidgetRegion::StretchX(float value) { return value; }
WEAK float CWidgetRegion::StretchY(float value) { return value; }

WEAK CWidget* CTouchInterface::m_pWidgets[190];

// ---- weak stubs: externals reached via asm labels -----------------
WEAK bool IsDoubleTappedStub(int32 id, bool showEffect,
                             int32 priority)
    asm("_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi");
WEAK bool IsDoubleTappedStub(int32 id, bool showEffect,
                             int32 priority) {
    g_doubleTapCount++;
    g_doubleTapId = id;
    g_doubleTapShowEffect = showEffect;
    g_doubleTapPriority = priority;
    return g_doubleTapped;
}
WEAK bool IsReleasedStub(int32 id, CVector2D* coords,
                         int32 priority)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
WEAK bool IsReleasedStub(int32 id, CVector2D* coords,
                         int32 priority) {
    g_releasedCount++;
    g_releasedId = id;
    g_releasedCoords = coords;
    g_releasedPriority = priority;
    return g_released;
}
WEAK void* FindPlayerPedStub(int32 player)
    asm("_Z13FindPlayerPedi");
WEAK void* FindPlayerPedStub(int32 player) {
    g_findPedCount++;
    CHECK(player == -1);
    return g_pedPresent ? (void*)&g_dummyPed : nullptr;
}
WEAK void GetHeadAndFootPositionsStub(void* ped, CVector& head,
                                      CVector& foot, bool flag)
    asm("_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b");
WEAK void GetHeadAndFootPositionsStub(void* ped, CVector& head,
                                      CVector& foot, bool flag) {
    g_headFootCount++;
    CHECK(ped == (void*)&g_dummyPed);
    g_headFootFlag = flag;
    head = CVector(1.0f, 2.0f, 3.0f);
    foot = CVector(4.0f, 5.0f, 6.0f);
}
WEAK bool CalcScreenCoorsStub(CVector const& pos, CVector* screen,
                              float* scaleX, float* scaleY, bool a,
                              bool b)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
WEAK bool CalcScreenCoorsStub(CVector const& pos, CVector* screen,
                              float* scaleX, float* scaleY, bool a,
                              bool b) {
    g_calcCount++;
    CHECK(scaleX == nullptr && scaleY == nullptr && a && b);
    if (pos.x == 1.0f) { // head
        *screen = CVector(10.0f, 20.0f, 0.0f);
        return g_calcHeadOk;
    }
    *screen = CVector(30.0f, 40.0f, 0.0f); // foot
    return g_calcFootOk;
}
WEAK float g_timeStepStub asm("_ZN6CTimer12ms_fTimeStepE");

int main() {
    // Replay widget slot: raw zeroed storage, ResponseWidgetActive
    // is the byte at +0xB0 (checked there, no vptr assert).
    alignas(16) static uint8 replayStorage[0xC0];
    std::memset(replayStorage, 0, sizeof(replayStorage));
    CTouchInterface::m_pWidgets[159] =
        reinterpret_cast<CWidget*>(replayStorage);

    WidgetPosition pos(0.5f, 0.25f, 0.1f, 0.2f);
    CWidgetRegionResponse resp("resptex", pos);
    CHECK(std::strcmp(g_ctorName, "resptex") == 0);
    CHECK(g_ctorFlags == 8);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(std::strcmp(resp.GetName(), "Response") == 0);
    CHECK(resp.IsRegion());
    CHECK(!resp.GetTapped() && !resp.GetDoubleTapped());

    // Draw is empty: the region Draw is not called.
    resp.Draw();
    CHECK(g_regionDrawCount == 0);

    // Disabled: region update + replay mirror still run, then
    // early-out before FindPlayerPed; tapped flags untouched.
    resp.m_bEnabled = false;
    resp.m_bTapped = true;
    replayStorage[0xB0] = 1;
    resp.Update();
    CHECK(g_regionUpdateCount == 1);
    CHECK(replayStorage[0xB0] == 0);
    CHECK(g_findPedCount == 0);
    CHECK(resp.m_bTapped);

    // Enabled but no player ped: mirror set, then early-out.
    resp.m_bEnabled = true;
    g_pedPresent = false;
    resp.Update();
    CHECK(replayStorage[0xB0] == 1);
    CHECK(g_findPedCount == 1);
    CHECK(resp.m_bTapped); // still not cleared (quirk)
    CHECK(g_setRectCount == 0);

    // Full frame, no tap: flags cleared, FindPlayerPed called
    // twice (quirk), rect = head.x / foot.y / foot.x / head.y.
    g_pedPresent = true;
    g_timeStepStub = 1.0f;
    resp.Update();
    CHECK(!resp.m_bTapped && !resp.m_bDoubleTapped);
    CHECK(g_findPedCount == 3);
    CHECK(g_doubleTapId == 157 && !g_doubleTapShowEffect &&
          g_doubleTapPriority == 1);
    CHECK(g_releasedId == 157 && g_releasedCoords == nullptr &&
          g_releasedPriority == 1);
    CHECK(g_headFootFlag);
    CHECK(g_setRectCount == 1);
    CHECK(Near(g_lastRect.left, 10.0f));
    CHECK(Near(g_lastRect.top, 40.0f));
    CHECK(Near(g_lastRect.right, 30.0f));
    CHECK(Near(g_lastRect.bottom, 20.0f));

    // Single tap: release arms bWait/bTapped; the tap is only
    // reported after the 0.33s wait times out.
    g_released = true;
    resp.Update();
    CHECK(!resp.m_bTapped);
    g_released = false;
    g_timeStepStub = 50.0f; // +1.0 > 0.33: wait ends
    resp.Update();
    CHECK(!resp.m_bTapped); // timeout frame itself reports none
    resp.Update();
    CHECK(resp.m_bTapped && !resp.m_bDoubleTapped);
    resp.Update();
    CHECK(!resp.m_bTapped); // reported exactly once

    // Double tap: reported immediately and clears the pending
    // single tap, so nothing is reported after the wait.
    g_released = true;
    resp.Update(); // arm bWait/bTapped again
    g_released = false;
    g_doubleTapped = true;
    g_timeStepStub = 1.0f; // wait timer advances slowly
    resp.Update();
    CHECK(resp.m_bDoubleTapped && !resp.m_bTapped);
    g_doubleTapped = false;
    g_timeStepStub = 50.0f;
    resp.Update(); // wait times out
    resp.Update();
    CHECK(!resp.m_bTapped && !resp.m_bDoubleTapped);

    // CalcScreenCoors failure (head, then foot): no rect push,
    // and the foot call is skipped when the head fails.
    int rectsBefore = g_setRectCount;
    int calcBefore = g_calcCount;
    g_calcHeadOk = false;
    resp.Update();
    CHECK(g_setRectCount == rectsBefore);
    CHECK(g_calcCount == calcBefore + 1);
    g_calcHeadOk = true;
    g_calcFootOk = false;
    resp.Update();
    CHECK(g_setRectCount == rectsBefore);
    CHECK(g_calcCount == calcBefore + 3);
    g_calcFootOk = true;

    CTouchInterface::m_pWidgets[159] = nullptr;
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
