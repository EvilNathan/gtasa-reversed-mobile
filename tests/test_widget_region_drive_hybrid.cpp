// Host tests for CWidgetRegionDriveHybrid (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and come first; no libc/libm/std::/new/delete/
// vtable/typeinfo stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionDriveHybrid.h"
#include "../source/game/Core/Vector.h"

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
static int32 g_regionFlags;
static HIDMapping g_regionMapping;
static int g_regionUpdateCount;
static char g_texName[2][64];
static void* g_texSprite[2];
static int g_texCalls;
static bool g_baseTouched, g_doubleTapped;
static int g_setEnabledCalls;
static bool g_setEnabledValue;

alignas(16) static char g_vehicle[0x740];
static float g_matrix[16];
static bool g_hasVehicle;
static int g_findVehicleCalls;
static CVector g_speed;
alignas(16) static char g_pad[0x150];
static char g_ped[16];
static bool g_flyingRC, g_isDriver, g_handbrakeTouched;
static int g_touchIsTouchedCalls;
alignas(16) static char g_script[0x40];
static bool g_hasScript;
static void* g_drawSprite[4];
static CRect g_drawRect[4];
static CRGBA g_drawColour[4];
static int g_drawCalls;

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
                              bool) {
    if (g_texCalls < 2) {
        g_texSprite[g_texCalls] = &sprite;
        std::strncpy(g_texName[g_texCalls], name, 63);
    }
    g_texCalls++;
}
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::SetEnabled(bool enabled) {
    g_setEnabledCalls++;
    g_setEnabledValue = enabled;
    m_bEnabled = enabled;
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
WEAK bool CWidget::IsDoubleTapped() { return g_doubleTapped; }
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
WEAK double CWidget::m_fElapsedTime;
WEAK CWidget* CTouchInterface::m_pWidgets[190];

WEAK CWidgetRegion::CWidgetRegion(char const* name,
                                  WidgetPosition const& pos,
                                  int32 flags, HIDMapping mapping)
    : CWidget(name, pos, (uint32)flags, mapping) {
    g_regionFlags = flags;
    g_regionMapping = mapping;
}
WEAK void CWidgetRegion::Draw() {}
WEAK void CWidgetRegion::Update() { g_regionUpdateCount++; }

// ---- weak stubs: external asm-labelled symbols ---------------------
WEAK void* FindPlayerVehicleStub(int32, bool)
    asm("_Z17FindPlayerVehicleib");
WEAK void* FindPlayerVehicleStub(int32, bool) {
    g_findVehicleCalls++;
    return g_hasVehicle ? (void*)g_vehicle : nullptr;
}
WEAK void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
WEAK void* FindPlayerPedStub(int32) { return g_ped; }
WEAK void* GetPadFromPlayerStub(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
WEAK void* GetPadFromPlayerStub(void*) { return g_pad; }
WEAK void* GetPadStub(int32) asm("_ZN4CPad6GetPadEi");
WEAK void* GetPadStub(int32) { return g_pad; }
WEAK bool IsFlyingRCVehicleStub(void*)
    asm("_ZN4CPad17IsFlyingRCVehicleEv");
WEAK bool IsFlyingRCVehicleStub(void*) { return g_flyingRC; }
WEAK bool VehicleIsDriverStub(void const*, void const*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
WEAK bool VehicleIsDriverStub(void const*, void const*) {
    return g_isDriver;
}
WEAK CVector GetSpeedStub(void*, CVector)
    asm("_ZN9CPhysical8GetSpeedE7CVector");
WEAK CVector GetSpeedStub(void*, CVector) { return g_speed; }
WEAK bool TouchIsTouchedStub(int32 id, CVector2D*, int32)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
WEAK bool TouchIsTouchedStub(int32 id, CVector2D*, int32) {
    g_touchIsTouchedCalls++;
    CHECK(id == 4);
    return g_handbrakeTouched;
}
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCalls < 4) {
        g_drawSprite[g_drawCalls] = sprite;
        g_drawRect[g_drawCalls] = rect;
        g_drawColour[g_drawCalls] = colour;
    }
    g_drawCalls++;
}
struct RsGlobalStubType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalStubType RsGlobalStub asm("RsGlobal");
WEAK void* pActiveScriptsStub
    asm("_ZN11CTheScripts14pActiveScriptsE");

// Fake brake/handbrake button for IsTouched suppression.
struct FakeWidget : CWidgetRegion {
    bool touched = false;
    FakeWidget()
        : CWidgetRegion("fake", WidgetPosition(0, 0, 1, 1), 0,
                        HID_MAPPING_UNKNOWN) {}
    char const* GetName() override { return "Fake"; }
    bool IsTouched(CVector2D*) override { return touched; }
};

static void SetVehicleType(int32 type) {
    std::memcpy(g_vehicle + 0x738, &type, 4);
}
static uint8& PadByte(int32 offset) {
    return reinterpret_cast<uint8&>(g_pad[offset]);
}

static CWidgetRegionDriveHybrid* g_w;
static void Reset() {
    g_regionUpdateCount = 0;
    g_baseTouched = false;
    g_doubleTapped = false;
    g_setEnabledCalls = 0;
    g_hasVehicle = true;
    g_findVehicleCalls = 0;
    g_speed = CVector(0.0f, 0.0f, 0.0f);
    std::memset(g_pad, 0, sizeof(g_pad));
    std::memset(g_matrix, 0, sizeof(g_matrix));
    g_matrix[5] = 1.0f; // up row (0,1,0) at +0x10
    float* matrix = g_matrix;
    std::memcpy(g_vehicle + 0x18, &matrix, sizeof(matrix));
    SetVehicleType(0);
    g_flyingRC = false;
    g_isDriver = true;
    g_handbrakeTouched = false;
    g_touchIsTouchedCalls = 0;
    g_hasScript = false;
    pActiveScriptsStub = nullptr;
    g_drawCalls = 0;
    CWidget::m_fElapsedTime = 0.0;
    CTouchInterface::m_pWidgets[3] = nullptr;
    CTouchInterface::m_pWidgets[4] = nullptr;
    RsGlobalStub.maximumWidth = 640;
    RsGlobalStub.maximumHeight = 448;
    g_w->m_bEnabled = true;
    g_w->m_nAlpha = 0;
    g_w->m_fFadeRate = 100.0f;
}

int main() {
    // ---- ctor / name ----
    g_texCalls = 0;
    g_w = new CWidgetRegionDriveHybrid(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_regionFlags == 0);
    CHECK(g_regionMapping == HID_MAPPING_ACCELERATE);
    CHECK(g_w->m_nAlpha == 0);
    CHECK(g_texCalls == 2);
    CHECK(std::strcmp(g_texName[0], "CornerGradient") == 0);
    CHECK(g_texSprite[0] == &g_w->m_SpriteCornerGradient);
    CHECK(std::strcmp(g_texName[1], "accelerate_solo") == 0);
    CHECK(g_texSprite[1] == &g_w->m_SpriteAccelerate);
    CHECK(std::strcmp(g_w->GetName(), "Drive Hybrid") == 0);
    CHECK(g_w->IsRegion());

    // ---- Update: no vehicle fades out ----
    Reset();
    g_hasVehicle = false;
    g_w->m_nAlpha = 100;
    CWidget::m_fElapsedTime = 1.0;
    g_w->Update();
    CHECK(g_regionUpdateCount == 1);
    CHECK(g_w->m_nAlpha == 31); // 100 - 100*0.69

    // ---- Update: touched fast shows, alpha clamps 100 ----
    Reset();
    g_baseTouched = true;
    g_speed = CVector(0.0f, 0.1f, 0.0f); // 18 > 15
    g_w->m_nAlpha = 90;
    CWidget::m_fElapsedTime = 1.0;
    g_w->Update();
    CHECK(g_w->m_nAlpha == 100); // 90 + 39 clamped
    CHECK(PadByte(0x11B) == 0);

    // ---- Update: touched slow, no double tap shows ----
    Reset();
    g_baseTouched = true;
    g_speed = CVector(0.0f, 0.05f, 0.0f); // 9
    CWidget::m_fElapsedTime = 1.0;
    g_w->Update();
    CHECK(g_w->m_nAlpha == 39);

    // ---- Update: double tap forces gas+brake (type 0) ----
    Reset();
    g_baseTouched = true;
    g_doubleTapped = true;
    g_speed = CVector(0.0f, 0.05f, 0.0f);
    g_w->Update();
    CHECK(PadByte(0x11B) == 1);
    CHECK(PadByte(0x11C) == 1);

    // ---- Update: double tap type 10 / 4 does not force ----
    Reset();
    g_baseTouched = true;
    g_doubleTapped = true;
    SetVehicleType(10);
    g_w->Update();
    CHECK(PadByte(0x11B) == 0);
    Reset();
    g_baseTouched = true;
    g_doubleTapped = true;
    SetVehicleType(4);
    g_w->Update();
    CHECK(PadByte(0x11B) == 0);

    // ---- Update: untouched moving clears forced bytes ----
    Reset();
    PadByte(0x11B) = 1;
    PadByte(0x11C) = 1;
    g_speed = CVector(0.0f, 0.05f, 0.0f);
    g_w->Update();
    CHECK(PadByte(0x11B) == 0);
    CHECK(PadByte(0x11C) == 0);
    CHECK(g_touchIsTouchedCalls == 0);

    // ---- Update: untouched stopped, handbrake held keeps ----
    Reset();
    PadByte(0x11B) = 1;
    g_speed = CVector(0.0f, 0.001f, 0.0f); // dead-zone -> 0
    g_handbrakeTouched = true;
    g_w->Update();
    CHECK(PadByte(0x11B) == 1);
    CHECK(g_touchIsTouchedCalls == 1);

    // ---- Update: untouched stopped, no handbrake clears ----
    Reset();
    PadByte(0x11C) = 1;
    g_w->Update();
    CHECK(PadByte(0x11C) == 0);
    CHECK(g_touchIsTouchedCalls == 1);

    // ---- Update: type 3/4, RC, lowgame exempt-clear ----
    Reset();
    PadByte(0x11B) = 1;
    SetVehicleType(3);
    g_speed = CVector(0.0f, 0.05f, 0.0f);
    g_w->Update();
    CHECK(PadByte(0x11B) == 0); // gate path still clears
    Reset();
    PadByte(0x11B) = 1;
    g_flyingRC = true;
    g_w->Update();
    CHECK(PadByte(0x11B) == 0);
    Reset();
    PadByte(0x11B) = 1;
    std::memset(g_script, 0, sizeof(g_script));
    std::strcpy(g_script + 0x10, "lowgame");
    pActiveScriptsStub = g_script;
    g_w->Update();
    CHECK(PadByte(0x11B) == 0);
    CHECK(g_touchIsTouchedCalls == 0);

    // ---- IsTouched: no vehicle, no jetpack/train disables ----
    Reset();
    g_hasVehicle = false;
    g_baseTouched = true;
    CHECK(!g_w->IsTouched(nullptr));
    CHECK(g_setEnabledCalls == 1);
    CHECK(!g_setEnabledValue);
    Reset();
    g_hasVehicle = false;
    g_baseTouched = true;
    PadByte(0x145) = 1; // jetpack
    CHECK(g_w->IsTouched(nullptr));
    Reset();
    g_hasVehicle = false;
    g_baseTouched = true;
    PadByte(0x147) = 1; // train passenger
    CHECK(g_w->IsTouched(nullptr));

    // ---- IsTouched: brake/handbrake button suppresses ----
    FakeWidget brake, handbrake;
    Reset();
    g_baseTouched = true;
    brake.m_bEnabled = true;
    brake.touched = true;
    CTouchInterface::m_pWidgets[3] = &brake;
    CHECK(!g_w->IsTouched(nullptr));
    Reset();
    g_baseTouched = true;
    brake.touched = false;
    handbrake.m_bEnabled = true;
    handbrake.touched = true;
    CTouchInterface::m_pWidgets[3] = &brake;
    CTouchInterface::m_pWidgets[4] = &handbrake;
    CHECK(!g_w->IsTouched(nullptr));
    Reset();
    g_baseTouched = true;
    handbrake.m_bEnabled = false; // disabled: no suppression
    CTouchInterface::m_pWidgets[4] = &handbrake;
    CHECK(g_w->IsTouched(nullptr));

    // ---- Draw ----
    Reset();
    g_w->m_nAlpha = 40;
    g_w->Draw();
    CHECK(g_drawCalls == 2);
    CHECK(g_drawSprite[0] == &g_w->m_SpriteAccelerate);
    CHECK_F(g_drawRect[0].left, 590.4f);
    CHECK_F(g_drawRect[0].top, 439.04f);
    CHECK_F(g_drawRect[0].right, 630.4f);
    CHECK_F(g_drawRect[0].bottom, 401.632f);
    CHECK(g_drawColour[0].a == 102); // 40 * 2.55
    CHECK(g_drawSprite[1] == &g_w->m_SpriteCornerGradient);
    CHECK_F(g_drawRect[1].left, 560.0f);
    CHECK_F(g_drawRect[1].top, 448.0f);
    CHECK_F(g_drawRect[1].right, 640.0f);
    CHECK_F(g_drawRect[1].bottom, 373.184f);
    CHECK(g_drawColour[1].a == 40); // raw alpha quirk

    Reset();
    g_w->m_nAlpha = 1; // below 2: nothing
    g_w->Draw();
    CHECK(g_drawCalls == 0);
    Reset();
    g_w->m_nAlpha = 40;
    g_isDriver = false;
    g_w->Draw();
    CHECK(g_drawCalls == 0);
    Reset();
    g_w->m_nAlpha = 40;
    g_w->m_bEnabled = false;
    g_w->Draw();
    CHECK(g_drawCalls == 0);

    delete g_w;
    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures != 0;
}
