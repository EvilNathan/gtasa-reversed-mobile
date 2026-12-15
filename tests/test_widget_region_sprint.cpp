// Host tests for CWidgetRegionSprint (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and come first; the not-yet-reversed base
// CWidgetRegion is strong (collision_stubs.cpp carries weak
// inert stubs for it). No libc/libm/std::/new/delete/vtable/
// typeinfo stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionSprint.h"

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
static bool g_implements[128], g_released[128];
static bool g_touchDown, g_baseTouched, g_baseDouble;
static int g_regionUpdateCount, g_regionDrawCount;
static int g_baseInitialCount, g_baseTouchedCalls, g_baseDoubleCalls;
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
    float uv[8];
    bool hasUV;
};
static DrawCall g_draw[8];
static int g_drawCalls;

alignas(16) static uint8 g_pedBuf[0x600];
alignas(16) static uint8 g_intelBuf[0x40];
alignas(16) static uint8 g_playerDataBuf[0x80];
alignas(16) static uint8 g_padBuf[0x40];
static bool g_pedPresent = true;
static void* g_swimTask;
static void* g_swimIntel;
static int16 g_walkLR, g_walkUD;
static float g_boneSeedZ, g_boneZ;
static uint32 g_boneId;
static float g_modifier;
static int32 g_modifierAbility;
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
    if (g_texCalls < 8) {
        g_tex[g_texCalls].sprite = &sprite;
        std::strncpy(g_tex[g_texCalls].name, name, 63);
        g_tex[g_texCalls].force = force;
    }
    g_texCalls++;
}
WEAK int32 CWidget::GetNumTapsInTime(float) { return 0; }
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
WEAK bool CWidget::IsDoubleTapped() {
    g_baseDoubleCalls++;
    return g_baseDouble;
}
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

WEAK bool CTouchInterface::IsTouchDown(int32) { return g_touchDown; }
WEAK bool CHID::Implements(HIDMapping m) { return g_implements[m]; }
WEAK bool CHID::IsReleased(HIDMapping m) { return g_released[m]; }

// CWidgetRegion: not reversed yet, minimal stubs. Strong (not
// weak): collision_stubs.cpp has weak inert stubs for these
// symbols and the linker may pick those over weak test doubles.
CWidgetRegion::CWidgetRegion(char const* name,
                             WidgetPosition const& pos, int32 flags,
                             HIDMapping mapping)
    : CWidget(name, pos, (uint32)flags, mapping) {
    g_regionFlags = flags;
    g_regionMapping = mapping;
}
void CWidgetRegion::Draw() { g_regionDrawCount++; }
char const* CWidgetRegion::GetName() { return "Region"; }
bool CWidgetRegion::IsRegion() { return true; }
void CWidgetRegion::Update() { g_regionUpdateCount++; }

// ---- weak stubs: external asm-labelled symbols --------------------
WEAK void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
WEAK void* FindPlayerPedStub(int32) {
    g_findPedCalls++;
    return g_pedPresent ? (void*)g_pedBuf : nullptr;
}
WEAK void* GetTaskSwimStub(void const*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
WEAK void* GetTaskSwimStub(void const* intel) {
    g_swimIntel = const_cast<void*>(intel);
    return g_swimTask;
}
WEAK void* GetPadFromPlayerStub(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
WEAK void* GetPadFromPlayerStub(void*) { return g_padBuf; }
WEAK int16 GetPedWalkLeftRightStub(void*)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
WEAK int16 GetPedWalkLeftRightStub(void*) { return g_walkLR; }
WEAK int16 GetPedWalkUpDownStub(void*)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
WEAK int16 GetPedWalkUpDownStub(void*) { return g_walkUD; }
struct RwV3dStub {
    float x, y, z;
};
WEAK void GetTransformedBonePositionStub(void*, RwV3dStub&, uint32,
                                         bool)
    asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb");
WEAK void GetTransformedBonePositionStub(void*, RwV3dStub& pos,
                                         uint32 bone, bool) {
    g_boneSeedZ = pos.z;
    g_boneId = bone;
    pos.z = g_boneZ;
}
WEAK float GetFatAndMuscleModifierStub(int32)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
WEAK float GetFatAndMuscleModifierStub(int32 ability) {
    g_modifierAbility = ability;
    return g_modifier;
}
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCalls < 8) {
        g_draw[g_drawCalls].sprite = &sprite;
        g_draw[g_drawCalls].rect = rect;
        g_draw[g_drawCalls].colour = colour;
        g_draw[g_drawCalls].hasUV = false;
    }
    g_drawCalls++;
}
WEAK void SpriteDrawUVStub(CSprite2d& sprite, CRect const& rect,
                           CRGBA const& colour, float u1, float v1,
                           float u2, float v2, float u3, float v3,
                           float u4, float v4)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
WEAK void SpriteDrawUVStub(CSprite2d& sprite, CRect const& rect,
                           CRGBA const& colour, float u1, float v1,
                           float u2, float v2, float u3, float v3,
                           float u4, float v4) {
    if (g_drawCalls < 8) {
        DrawCall& d = g_draw[g_drawCalls];
        d.sprite = &sprite;
        d.rect = rect;
        d.colour = colour;
        d.uv[0] = u1; d.uv[1] = v1; d.uv[2] = u2; d.uv[3] = v2;
        d.uv[4] = u3; d.uv[5] = v3; d.uv[6] = u4; d.uv[7] = v4;
        d.hasUV = true;
    }
    g_drawCalls++;
}

struct RsGlobalStub {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalStub g_RsGlobal asm("RsGlobal");
struct BuoyancyStub {
    uint8 pad00[0x74];
    float waterHeight;
};
WEAK BuoyancyStub g_modBuoyancy asm("mod_Buoyancy");

// ---- tests ---------------------------------------------------------
int main() {
    At<void*>(g_pedBuf, 0x538) = g_intelBuf;
    At<void*>(g_pedBuf, 0x540) = g_playerDataBuf;
    At<float>(g_playerDataBuf, 0x24) = 50.0f; // sprint energy
    g_modifier = 250.0f;
    g_RsGlobal.maximumWidth = 1000;
    g_RsGlobal.maximumHeight = 500;
    g_modBuoyancy.waterHeight = 10.0f;
    CWidget::m_fElapsedTime = 1.0; // fadeRate stub = 100

    WidgetPosition pos(0.5f, 0.5f, 0.1f, 0.1f);
    CWidgetRegionSprint w("sprint", pos);

    // Ctor: base flags 0 / sprint mapping, textures forced,
    // flag bit 8 OR-ed in, members zeroed.
    CHECK(g_regionFlags == 0);
    CHECK(g_regionMapping == HID_MAPPING_SPRINT);
    CHECK(!w.m_bTouched);
    CHECK(w.m_nCornerAlpha == 0);
    CHECK(w.m_nFlags == 8);
    CHECK(g_texCalls == 2);
    CHECK(g_tex[0].sprite == &w.mSpriteCorner);
    CHECK(std::strcmp(g_tex[0].name, "CornerGradient") == 0);
    CHECK(g_tex[0].force);
    CHECK(g_tex[1].sprite == &w.mSpriteCornerIcon);
    CHECK(std::strcmp(g_tex[1].name, "sprint") == 0);
    CHECK(g_tex[1].force);
    CHECK(std::strcmp(w.GetName(), "Sprint") == 0);
    CHECK(w.IsRegion());

    // OnInitialTouch latches m_bTouched via CWidget directly.
    w.OnInitialTouch();
    CHECK(g_baseInitialCount == 1);
    CHECK(w.m_bTouched);

    // IsTouched: latched flag unless HID implements sprint.
    CHECK(w.IsTouched(nullptr));
    CHECK(g_baseTouchedCalls == 0);
    g_implements[HID_MAPPING_SPRINT] = true;
    g_baseTouched = false;
    CHECK(!w.IsTouched(nullptr));
    CHECK(g_baseTouchedCalls == 1);
    g_implements[HID_MAPPING_SPRINT] = false;

    // IsDoubleTapped: jump mapping quirk.
    g_baseDouble = true;
    CHECK(w.IsDoubleTapped());
    CHECK(g_baseDoubleCalls == 1);
    g_implements[HID_MAPPING_JUMP] = true;
    g_released[HID_MAPPING_JUMP] = false;
    CHECK(!w.IsDoubleTapped());
    CHECK(g_baseDoubleCalls == 1);
    g_released[HID_MAPPING_JUMP] = true;
    CHECK(w.IsDoubleTapped());
    g_implements[HID_MAPPING_JUMP] = false;

    // Update, touched + walking + above water: fade in by
    // elapsed*fadeRate*0.39 = 39, icon stays "sprint",
    // percentage = (50+150)/(250+150) = 0.5.
    g_texCalls = 0;
    g_touchDown = true;
    g_walkLR = 64;
    g_walkUD = 0;
    g_boneZ = 20.0f;
    w.m_nCornerAlpha = 10;
    w.Update();
    CHECK(g_regionUpdateCount == 1);
    CHECK(g_swimIntel == g_intelBuf);
    CHECK(g_texCalls == 1);
    CHECK(std::strcmp(g_tex[0].name, "sprint") == 0);
    CHECK(!g_tex[0].force);
    CHECK(g_tex[0].sprite == &w.mSpriteCornerIcon);
    CHECK_F(g_boneSeedZ, 0.1f);
    CHECK(g_boneId == 5);
    CHECK(w.m_nCornerAlpha == 49);
    CHECK(g_modifierAbility == 7);
    CHECK_F(w.m_fSprintEnergyPercentage, 0.5f);

    // Swim task swaps the icon; fade-in clamps at 100.
    g_swimTask = g_intelBuf;
    g_texCalls = 0;
    w.m_nCornerAlpha = 90;
    w.Update();
    CHECK(std::strcmp(g_tex[0].name, "hud_swim") == 0);
    CHECK(w.m_nCornerAlpha == 100);
    g_swimTask = nullptr;

    // Below water height: alpha left untouched entirely.
    g_boneZ = 5.0f;
    w.m_nCornerAlpha = 42;
    w.Update();
    CHECK(w.m_nCornerAlpha == 42);

    // Not walking (both axes zero): fade out by 69.
    g_boneZ = 20.0f;
    g_walkLR = 0;
    g_walkUD = 0;
    w.m_nCornerAlpha = 80;
    w.Update();
    CHECK(w.m_nCornerAlpha == 11);
    CHECK(w.m_bTouched); // still latched while touch is down

    // Walk up/down alone also fades in.
    g_walkUD = -64;
    w.Update();
    CHECK(w.m_nCornerAlpha == 50);
    g_walkUD = 0;

    // Touch up: latch cleared, fade out clamps at 0.
    g_touchDown = false;
    w.m_nCornerAlpha = 30;
    w.Update();
    CHECK(!w.m_bTouched);
    CHECK(w.m_nCornerAlpha == 0);

    // Draw: disabled or alpha < 2 draws nothing extra.
    w.m_bEnabled = false;
    w.m_nCornerAlpha = 40;
    w.m_fSprintEnergyPercentage = 0.5f;
    g_drawCalls = 0;
    g_regionDrawCount = 0;
    w.Draw();
    CHECK(g_regionDrawCount == 1);
    CHECK(g_drawCalls == 0);
    w.m_bEnabled = true;
    w.m_nCornerAlpha = 1;
    w.Draw();
    CHECK(g_drawCalls == 0);

    // Draw at 1000x500, alpha 40, pct 0.5: cornerWidth 100,
    // topInner 490, splitY 440, right 985, left 885,
    // bottomWhite 390, scaled alpha (int)(40*2.55) = 102.
    w.m_nCornerAlpha = 40;
    w.Draw();
    CHECK(g_drawCalls == 3);
    CHECK(g_draw[0].hasUV);
    CHECK(g_draw[0].sprite == &w.mSpriteCornerIcon);
    CHECK_F(g_draw[0].rect.left, 885.0f);
    CHECK_F(g_draw[0].rect.top, 440.0f);
    CHECK_F(g_draw[0].rect.right, 985.0f);
    CHECK_F(g_draw[0].rect.bottom, 390.0f);
    CHECK(g_draw[0].colour.r == 255 && g_draw[0].colour.g == 255 &&
          g_draw[0].colour.b == 255 && g_draw[0].colour.a == 102);
    CHECK_F(g_draw[0].uv[0], 0.0f);
    CHECK_F(g_draw[0].uv[1], 0.0f);
    CHECK_F(g_draw[0].uv[2], 1.0f);
    CHECK_F(g_draw[0].uv[3], 0.0f);
    CHECK_F(g_draw[0].uv[4], 0.0f);
    CHECK_F(g_draw[0].uv[5], 0.5f);
    CHECK_F(g_draw[0].uv[6], 1.0f);
    CHECK_F(g_draw[0].uv[7], 0.5f);
    CHECK(g_draw[1].hasUV);
    CHECK(g_draw[1].sprite == &w.mSpriteCornerIcon);
    CHECK_F(g_draw[1].rect.left, 885.0f);
    CHECK_F(g_draw[1].rect.top, 490.0f);
    CHECK_F(g_draw[1].rect.right, 985.0f);
    CHECK_F(g_draw[1].rect.bottom, 440.0f);
    CHECK(g_draw[1].colour.r == 0x99 && g_draw[1].colour.g == 0xCC &&
          g_draw[1].colour.b == 0x99 && g_draw[1].colour.a == 102);
    CHECK_F(g_draw[1].uv[0], 0.0f);
    CHECK_F(g_draw[1].uv[1], 0.5f);
    CHECK_F(g_draw[1].uv[2], 1.0f);
    CHECK_F(g_draw[1].uv[3], 0.5f);
    CHECK_F(g_draw[1].uv[4], 0.0f);
    CHECK_F(g_draw[1].uv[5], 1.0f);
    CHECK_F(g_draw[1].uv[6], 1.0f);
    CHECK_F(g_draw[1].uv[7], 1.0f);
    CHECK(!g_draw[2].hasUV);
    CHECK(g_draw[2].sprite == &w.mSpriteCorner);
    CHECK_F(g_draw[2].rect.left, 875.0f);
    CHECK_F(g_draw[2].rect.top, 500.0f);
    CHECK_F(g_draw[2].rect.right, 1000.0f);
    CHECK_F(g_draw[2].rect.bottom, 375.0f);
    CHECK(g_draw[2].colour.r == 255 && g_draw[2].colour.a == 40);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
