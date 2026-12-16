// Host tests for CWidgetMap (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak and come first, out-of-line; CRGBA is
// not reversed yet and has a weak inert stub in
// collision_stubs.cpp, so its stub here is strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetMap.h"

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
static char g_baseName[64];
static uint32 g_baseFlags;
static HIDMapping g_baseMapping;
static int g_spriteCtorCount, g_spriteDtorCount, g_baseDtorCount;
static int g_deltaCalls;
static int32 g_deltaIndex;
static CVector2D g_deltaResult;
static CWidgetMap* g_mutateOnDelta; // set m_nTouchIndex in delta
static int32 g_mutateTo;

static void Reset() {
    g_baseName[0] = '\0';
    g_baseFlags = 0;
    g_baseMapping = HID_MAPPING_RADAR; // not UNKNOWN: ctor must set
    g_spriteCtorCount = g_spriteDtorCount = g_baseDtorCount = 0;
    g_deltaCalls = 0;
    g_deltaIndex = -99;
    g_deltaResult = CVector2D(3.5f, -2.25f);
    g_mutateOnDelta = nullptr;
    g_mutateTo = 0;
    for (int i = 0; i < 4; i++)
        CWidget::m_pInitialTouchWidget[i] = nullptr;
}

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {
    g_spriteCtorCount++;
}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }

WEAK CWidget* CWidget::m_pInitialTouchWidget[4];

WEAK CVector2D GetTouchDeltaStub(int32 index)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi");
WEAK CVector2D GetTouchDeltaStub(int32 index) {
    g_deltaCalls++;
    g_deltaIndex = index;
    if (g_mutateOnDelta)
        g_mutateOnDelta->m_nTouchIndex = g_mutateTo;
    return g_deltaResult;
}

WEAK CWidget::CWidget(char const* name, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
      m_RectScreen(10.0f, 100.0f, 210.0f, 20.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(200, 150, 100, 0),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {
    std::strncpy(g_baseName, name, sizeof(g_baseName) - 1);
    g_baseFlags = flags;
    g_baseMapping = mapping;
}
WEAK CWidget::~CWidget() { g_baseDtorCount++; }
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

int main() {
    // Ctor: base args only (flags 4, HID_MAPPING_UNKNOWN).
    Reset();
    WidgetPosition pos(0.1f, 0.2f, 0.3f, 0.4f);
    CWidgetMap* w = new CWidgetMap("map_bg", pos);
    CHECK(std::strcmp(g_baseName, "map_bg") == 0);
    CHECK(g_baseFlags == 4);
    CHECK(g_baseMapping == HID_MAPPING_UNKNOWN);
    CHECK(w->m_nFlags == 4);
    CHECK(w->m_HIDMapping == HID_MAPPING_UNKNOWN);
    CHECK_F(w->m_fOriginX, 0.1f);
    CHECK_F(w->m_fOriginY, 0.2f);
    CHECK_F(w->m_fScaleX, 0.3f);
    CHECK_F(w->m_fScaleY, 0.4f);
    CHECK(g_spriteCtorCount == 1); // base sprite only, no own
    CHECK(std::strcmp(w->GetName(), "Map") == 0);
    CWidget* base = w;
    CHECK(std::strcmp(base->GetName(), "Map") == 0);

    // IsTouched: not the initial-touch widget -> false, but
    // *coords still receives the touch delta (quirk).
    Reset();
    w->m_nTouchIndex = 2;
    CVector2D coords(-1.0f, -1.0f);
    CHECK(!w->IsTouched(&coords));
    CHECK(g_deltaCalls == 1);
    CHECK(g_deltaIndex == 2);
    CHECK_F(coords.x, 3.5f);
    CHECK_F(coords.y, -2.25f);

    // Initial-touch widget for its index -> true, via the
    // base pointer too (virtual dispatch).
    CWidget::m_pInitialTouchWidget[2] = w;
    coords = CVector2D(-1.0f, -1.0f);
    CHECK(w->IsTouched(&coords));
    CHECK(base->IsTouched(&coords));
    CHECK_F(coords.x, 3.5f);
    CHECK_F(coords.y, -2.25f);

    // A different widget in the slot -> false.
    CWidgetMap other("other", pos);
    CWidget::m_pInitialTouchWidget[2] = &other;
    CHECK(!w->IsTouched(&coords));

    // Null coords: no delta fetch, result still by slot.
    Reset();
    CWidget::m_pInitialTouchWidget[2] = w;
    CHECK(w->IsTouched(nullptr));
    CHECK(g_deltaCalls == 0);
    CWidget::m_pInitialTouchWidget[2] = nullptr;
    CHECK(!w->IsTouched(nullptr));
    CHECK(g_deltaCalls == 0);

    // No enabled check: disabled but in the slot -> true.
    w->m_bEnabled = false;
    CWidget::m_pInitialTouchWidget[2] = w;
    CHECK(w->IsTouched(&coords));

    // m_nTouchIndex is reloaded after GetTouchDelta: if the
    // delta call changes it, the comparison uses the new
    // index (slot 1 holds w, slot 2 does not).
    Reset();
    w->m_nTouchIndex = 2;
    CWidget::m_pInitialTouchWidget[1] = w;
    CWidget::m_pInitialTouchWidget[2] = nullptr;
    g_mutateOnDelta = w;
    g_mutateTo = 1;
    CHECK(w->IsTouched(&coords));
    CHECK(g_deltaIndex == 2); // delta fetched with the old index
    CHECK(w->m_nTouchIndex == 1);

    // Deleting through the base destructs sprite + base.
    Reset();
    delete base;
    CHECK(g_spriteDtorCount == 1);
    CHECK(g_baseDtorCount == 1);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
