// Host tests for CWidgetRegionSwipeRadio (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak, out-of-line and come first; no libc/libm/std::/
// new/delete/vtable/typeinfo stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionSwipeRadio.h"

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
static int32 g_regionFlags;
static HIDMapping g_regionMapping;
static char g_regionTex[64];
static bool g_replaces[128], g_implements[128], g_released[128];
static int g_replacesCalls, g_implementsCalls, g_releasedCalls;
static HIDMapping g_lastHidMapping;
static bool g_baseLeft, g_baseRight;
static int g_baseLeftCalls, g_baseRightCalls;
static int g_widgetDtorCount, g_spriteDtorCount;
static int g_helpCalls;
static char g_helpName[128];
static HIDMapping g_helpMapping;
static float g_helpX, g_helpY, g_helpZ;
static int32 g_helpType;
static bool g_helpFlag;

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }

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
WEAK bool CWidget::IsSwipedLeft() {
    g_baseLeftCalls++;
    return g_baseLeft;
}
WEAK bool CWidget::IsSwipedRight() {
    g_baseRightCalls++;
    return g_baseRight;
}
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

// CWidgetRegion is reversed (HUD/WidgetRegion.h): weak stubs.
WEAK CWidgetRegion::CWidgetRegion(char const* name,
                                  WidgetPosition const& pos,
                                  int32 flags, HIDMapping mapping)
    : CWidget(name, pos, (uint32)flags, mapping) {
    g_regionFlags = flags;
    g_regionMapping = mapping;
    std::strncpy(g_regionTex, name, sizeof(g_regionTex) - 1);
}
WEAK void CWidgetRegion::Draw() {}
WEAK void CWidgetRegion::Update() {}

// CHID is reversed (HUD/HID.cpp): weak stubs for what is called.
WEAK bool CHID::Replaces(HIDMapping m) {
    g_replacesCalls++;
    g_lastHidMapping = m;
    return g_replaces[m];
}
WEAK bool CHID::Implements(HIDMapping m) {
    g_implementsCalls++;
    g_lastHidMapping = m;
    return g_implements[m];
}
WEAK bool CHID::IsReleased(HIDMapping m) {
    g_releasedCalls++;
    g_lastHidMapping = m;
    return g_released[m];
}
WEAK void CHID::DrawHelpIcon(char const* name, HIDMapping mapping,
                             float x, float y, float z, int32 type,
                             bool flag) {
    g_helpCalls++;
    std::strncpy(g_helpName, name, sizeof(g_helpName) - 1);
    g_helpMapping = mapping;
    g_helpX = x;
    g_helpY = y;
    g_helpZ = z;
    g_helpType = type;
    g_helpFlag = flag;
}

// ---- fixture --------------------------------------------------------
static void Reset() {
    std::memset(g_replaces, 0, sizeof(g_replaces));
    std::memset(g_implements, 0, sizeof(g_implements));
    std::memset(g_released, 0, sizeof(g_released));
    g_replacesCalls = g_implementsCalls = g_releasedCalls = 0;
    g_lastHidMapping = HID_MAPPING_UNKNOWN;
    g_baseLeft = g_baseRight = false;
    g_baseLeftCalls = g_baseRightCalls = 0;
    g_helpCalls = 0;
    g_helpName[0] = '\0';
    g_helpMapping = HID_MAPPING_UNKNOWN;
    g_helpX = g_helpY = g_helpZ = -1.0f;
    g_helpType = -1;
    g_helpFlag = true;
}

int main() {
    // ---- ctor / name / region ----
    Reset();
    CWidgetRegionSwipeRadio* w = new CWidgetRegionSwipeRadio(
        "widget_swipe_radio_up",
        WidgetPosition(0.5f, 0.5f, 1.0f, 1.0f));
    CHECK(g_regionFlags == 0);
    CHECK(g_regionMapping == HID_MAPPING_UNKNOWN);
    CHECK(std::strcmp(g_regionTex, "widget_swipe_radio_up") == 0);
    CHECK(std::strcmp(w->GetName(), "Radio") == 0);
    CHECK(w->IsRegion());

    // ---- IsSwipedLeft: no HID -> base touch swipe (prev=12) ----
    Reset();
    g_baseLeft = true;
    CHECK(w->IsSwipedLeft());
    CHECK(g_lastHidMapping == HID_MAPPING_RADIO_PREV_STATION);
    CHECK(g_replacesCalls == 1 && g_implementsCalls == 1);
    CHECK(g_releasedCalls == 0); // not implemented: never asked
    CHECK(g_baseLeftCalls == 1 && g_baseRightCalls == 0);
    Reset();
    CHECK(!w->IsSwipedLeft());
    CHECK(g_baseLeftCalls == 1);

    // implemented + released counts without the base
    Reset();
    g_implements[HID_MAPPING_RADIO_PREV_STATION] = true;
    g_released[HID_MAPPING_RADIO_PREV_STATION] = true;
    CHECK(w->IsSwipedLeft());
    CHECK(g_releasedCalls == 1);
    CHECK(g_baseLeftCalls == 0);

    // implemented but not released falls back to the base
    Reset();
    g_implements[HID_MAPPING_RADIO_PREV_STATION] = true;
    g_baseLeft = true;
    CHECK(w->IsSwipedLeft());
    CHECK(g_releasedCalls == 1);
    CHECK(g_baseLeftCalls == 1);
    Reset();
    g_implements[HID_MAPPING_RADIO_PREV_STATION] = true;
    CHECK(!w->IsSwipedLeft());
    CHECK(g_baseLeftCalls == 1);

    // quirk: Replaces decides alone; no touch fallback, and
    // Implements is not even consulted
    Reset();
    g_replaces[HID_MAPPING_RADIO_PREV_STATION] = true;
    g_released[HID_MAPPING_RADIO_PREV_STATION] = true;
    g_baseLeft = false;
    CHECK(w->IsSwipedLeft());
    CHECK(g_implementsCalls == 0 && g_baseLeftCalls == 0);
    Reset();
    g_replaces[HID_MAPPING_RADIO_PREV_STATION] = true;
    g_baseLeft = true; // touch swipe ignored while replaced
    CHECK(!w->IsSwipedLeft());
    CHECK(g_implementsCalls == 0 && g_baseLeftCalls == 0);

    // ---- IsSwipedRight: same structure, next=13 ----
    Reset();
    g_baseRight = true;
    CHECK(w->IsSwipedRight());
    CHECK(g_lastHidMapping == HID_MAPPING_RADIO_NEXT_STATION);
    CHECK(g_releasedCalls == 0);
    CHECK(g_baseRightCalls == 1 && g_baseLeftCalls == 0);
    Reset();
    g_implements[HID_MAPPING_RADIO_NEXT_STATION] = true;
    g_released[HID_MAPPING_RADIO_NEXT_STATION] = true;
    CHECK(w->IsSwipedRight());
    CHECK(g_baseRightCalls == 0);
    Reset();
    g_implements[HID_MAPPING_RADIO_NEXT_STATION] = true;
    g_baseRight = true;
    CHECK(w->IsSwipedRight());
    CHECK(g_baseRightCalls == 1);
    Reset();
    g_replaces[HID_MAPPING_RADIO_NEXT_STATION] = true;
    g_baseRight = true;
    CHECK(!w->IsSwipedRight());
    CHECK(g_implementsCalls == 0 && g_baseRightCalls == 0);
    Reset();
    g_replaces[HID_MAPPING_RADIO_NEXT_STATION] = true;
    g_released[HID_MAPPING_RADIO_NEXT_STATION] = true;
    CHECK(w->IsSwipedRight());
    CHECK(g_baseRightCalls == 0);

    // left/right mappings do not cross-talk
    Reset();
    g_replaces[HID_MAPPING_RADIO_NEXT_STATION] = true;
    g_released[HID_MAPPING_RADIO_NEXT_STATION] = true;
    g_baseLeft = true;
    CHECK(w->IsSwipedLeft()); // prev not replaced: base decides
    CHECK(g_baseLeftCalls == 1);

    // ---- DrawHelpIcon: substring picks prev, else next ----
    Reset();
    w->DrawHelpIcon("widget_swipe_radio_up", 1.5f, 2.5f, 3.5f, 7);
    CHECK(g_helpCalls == 1);
    CHECK(std::strcmp(g_helpName, "widget_swipe_radio_up") == 0);
    CHECK(g_helpMapping == HID_MAPPING_RADIO_PREV_STATION);
    CHECK(g_helpX == 1.5f && g_helpY == 2.5f && g_helpZ == 3.5f);
    CHECK(g_helpType == 7);
    CHECK(!g_helpFlag);

    // quirk: substring anywhere, not equality
    Reset();
    w->DrawHelpIcon("xx_widget_swipe_radio_up_yy", 0.0f, 0.0f,
                    0.0f, 0);
    CHECK(g_helpMapping == HID_MAPPING_RADIO_PREV_STATION);

    Reset();
    w->DrawHelpIcon("widget_swipe_radio_down", 4.0f, 5.0f, 6.0f,
                    3);
    CHECK(g_helpMapping == HID_MAPPING_RADIO_NEXT_STATION);
    CHECK(g_helpX == 4.0f && g_helpY == 5.0f && g_helpZ == 6.0f);
    CHECK(g_helpType == 3);
    CHECK(!g_helpFlag);

    // near-miss and empty names fall through to next
    Reset();
    w->DrawHelpIcon("widget_swipe_radio_u", 0.0f, 0.0f, 0.0f, 0);
    CHECK(g_helpMapping == HID_MAPPING_RADIO_NEXT_STATION);
    Reset();
    w->DrawHelpIcon("", 0.0f, 0.0f, 0.0f, 0);
    CHECK(g_helpMapping == HID_MAPPING_RADIO_NEXT_STATION);

    // ---- destructor destroys base (and its sprite) ----
    g_spriteDtorCount = 0;
    g_widgetDtorCount = 0;
    delete w;
    CHECK(g_spriteDtorCount == 1); // CWidget::m_Sprite only
    CHECK(g_widgetDtorCount == 1);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
