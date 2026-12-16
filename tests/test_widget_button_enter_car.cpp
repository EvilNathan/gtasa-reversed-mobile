// Host tests for CWidgetButtonEnterCar (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA, FindPlayerPed/Vehicle,
// CPedIntelligence::GetTaskJetPack and TheCamera are not
// reversed yet and have weak inert stubs in
// collision_stubs.cpp, so their stubs here are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonEnterCar.h"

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
static int g_buttonDrawCount;
static char g_textureLog[16][32];
static void* g_textureSprite[16];
static bool g_textureForce[16];
static int g_textureCount;
static int g_loadCount, g_unloadCount;
static void* g_unloadedDb;
static int g_drawRotatedCount;
static void* g_drawRotatedSprite;
static CRect* g_drawRotatedRect;
static float g_drawRotatedAngle;
static CRGBA const* g_drawRotatedColour;
static void* g_ped;
static int g_findPedCount;
static void* g_vehicle;
static int g_findVehicleCount;
static bool g_findVehicleFlag;
static void* g_jetPackTask;
static void const* g_jetPackIntel;

static void LogTexture(void* sprite, char const* name, bool force) {
    if (g_textureCount < 16) {
        std::strncpy(g_textureLog[g_textureCount], name, 31);
        g_textureSprite[g_textureCount] = sprite;
        g_textureForce[g_textureCount] = force;
    }
    g_textureCount++;
}
static bool LastTexture(char const* name) {
    return g_textureCount > 0 &&
           std::strcmp(g_textureLog[g_textureCount - 1], name) == 0;
}

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerPedStub(int32) {
    g_findPedCount++;
    return g_ped;
}
void* FindPlayerVehicleStub(int32, bool flag)
    asm("_Z17FindPlayerVehicleib");
void* FindPlayerVehicleStub(int32, bool flag) {
    g_findVehicleCount++;
    g_findVehicleFlag = flag;
    return g_vehicle;
}
void* GetTaskJetPackStub(void const* intel)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* GetTaskJetPackStub(void const* intel) {
    g_jetPackIntel = intel;
    return g_jetPackTask;
}
struct CameraStub {
    uint8 pad00[0x14];
    float heading;
    float const* matrix;
    uint8 pad20[0x40];
};
CameraStub TheCameraStub asm("TheCamera");

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255),
      m_bEnabled(true), m_bCachedEnabled(true), m_nTouchIndex(0),
      m_nFrameCount(0), m_nFlags(flags), m_fUserData(0.0f),
      m_pHoldEffect(nullptr), m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    LogTexture(&sprite, name, force);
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

WEAK TextureDatabaseRuntime* CTouchInterface::LoadTextureDB() {
    g_loadCount++;
    return reinterpret_cast<TextureDatabaseRuntime*>(0x1234);
}
WEAK void CTouchInterface::UnloadTextureDB(
    TextureDatabaseRuntime* db) {
    g_unloadCount++;
    g_unloadedDb = db;
}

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
}
WEAK void CWidgetButton::Update() {}
WEAK void CWidgetButton::Draw() { g_buttonDrawCount++; }
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const*, float, float) {}

WEAK void SpriteDrawRotatedStub(CSprite2d& sprite, CRect& rect,
                                float angle, CRGBA const& colour)
    asm("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA");
WEAK void SpriteDrawRotatedStub(CSprite2d& sprite, CRect& rect,
                                float angle, CRGBA const& colour) {
    g_drawRotatedCount++;
    g_drawRotatedSprite = &sprite;
    g_drawRotatedRect = &rect;
    g_drawRotatedAngle = angle;
    g_drawRotatedColour = &colour;
}

static void ResetControls() {
    g_buttonDrawCount = 0;
    g_textureCount = 0;
    g_loadCount = g_unloadCount = 0;
    g_unloadedDb = nullptr;
    g_drawRotatedCount = 0;
    g_ped = nullptr;
    g_findPedCount = 0;
    g_vehicle = nullptr;
    g_findVehicleCount = 0;
    g_jetPackTask = nullptr;
    g_jetPackIntel = nullptr;
    TheCameraStub.heading = 0.0f;
    TheCameraStub.matrix = nullptr;
}

// Fake ped: transform pos at +0x8, matrix ptr +0x18,
// intelligence +0x538.
alignas(16) static uint8 g_pedBuf[0x600];
alignas(16) static uint8 g_vehicleBuf[0x100];
static float g_pedMatrix[16];
static float g_camMatrix[12];

static void SetupPed(float x, float y, float z, bool useMatrix) {
    std::memset(g_pedBuf, 0, sizeof(g_pedBuf));
    float* pos = reinterpret_cast<float*>(g_pedBuf + 0x8);
    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    if (useMatrix) {
        std::memset(g_pedMatrix, 0, sizeof(g_pedMatrix));
        float* mpos = g_pedMatrix + 0x30 / sizeof(float);
        mpos[0] = x;
        mpos[1] = y;
        mpos[2] = z;
        *reinterpret_cast<float**>(g_pedBuf + 0x18) = g_pedMatrix;
    }
    *reinterpret_cast<void**>(g_pedBuf + 0x538) =
        reinterpret_cast<void*>(0x777);
    g_ped = g_pedBuf;
}

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonEnterCar w("enter", pos);
    // Hardcoded flags/mapping (TERAMATI); ctor sets the arrow
    // texture on the indicator, zeroes the rect, then runs
    // SetEnterCarVehicleType(0, 0, false, zero, -1): no ped /
    // vehicle, so the plain car icon on the main sprite.
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 0);
    CHECK(w.m_HIDMapping == HID_MAPPING_ENTER_CAR);
    CHECK(std::strcmp(w.GetName(), "BTN EC") == 0);
    CHECK_F(w.m_fRadians, 0.0f);
    CHECK_F(w.m_RectDot.left, 0.0f);
    CHECK_F(w.m_RectDot.top, 0.0f);
    CHECK_F(w.m_RectDot.right, 0.0f);
    CHECK_F(w.m_RectDot.bottom, 0.0f);
    CHECK(g_textureCount == 2);
    CHECK(std::strcmp(g_textureLog[0], "hud_arrow") == 0);
    CHECK(g_textureSprite[0] == &w.m_SpriteIndicator);
    CHECK(g_textureForce[0]);
    CHECK(std::strcmp(g_textureLog[1], "hud_car") == 0);
    CHECK(g_textureSprite[1] == &w.m_Sprite);
    CHECK(g_loadCount == 1 && g_unloadCount == 1);
    CHECK(g_unloadedDb == reinterpret_cast<void*>(0x1234));

    // Icon table, inVehicle branch, zero target (no arrow).
    static struct {
        int32 type;
        char const* icon;
    } const kIcons[] = {
        {-2, "hud_car"}, {-1, "hud_car"}, {0, "hud_car"},
        {1, "hud_monstertruck"}, {2, "hud_bike"},
        {3, "hud_chopper"}, {4, "hud_plane"}, {5, "hud_boat"},
        {6, "hud_train"}, {7, "hud_car"}, {8, "hud_plane"},
        {9, "hud_bike"}, {10, "hud_bicycle"}, {11, "hud_trailer"},
        {12, "hud_car"},
    };
    for (auto const& tc : kIcons) {
        ResetControls();
        w.SetEnterCarVehicleType(tc.type, 0, true, CVector(), -1);
        CHECK(LastTexture(tc.icon));
        CHECK(g_loadCount == 1 && g_unloadCount == 1);
        CHECK_F(w.m_RectDot.left, 0.0f); // zero target: no arrow
    }
    // Hydraulic override: type 0 + bit 17 only.
    ResetControls();
    w.SetEnterCarVehicleType(0, 1 << 17, true, CVector(), -1);
    CHECK(g_textureCount == 2);
    CHECK(LastTexture("hydraulicCar"));
    ResetControls();
    w.SetEnterCarVehicleType(1, 1 << 17, true, CVector(), -1);
    CHECK(g_textureCount == 1);
    CHECK(LastTexture("hud_monstertruck"));
    ResetControls();
    w.SetEnterCarVehicleType(0, 1 << 16, true, CVector(), -1);
    CHECK(g_textureCount == 1 && LastTexture("hud_car"));
    // Model 539 forces boat, hydraulic tail still applies.
    ResetControls();
    w.SetEnterCarVehicleType(2, 0, true, CVector(), 539);
    CHECK(g_textureCount == 1 && LastTexture("hud_boat"));
    ResetControls();
    w.SetEnterCarVehicleType(0, 1 << 17, true, CVector(), 539);
    CHECK(g_textureCount == 2 && LastTexture("hydraulicCar"));
    ResetControls();
    w.SetEnterCarVehicleType(2, 1 << 17, true, CVector(), 539);
    CHECK(g_textureCount == 1 && LastTexture("hud_boat"));

    // Not in vehicle: jetpack task wins, ped looked up twice.
    ResetControls();
    SetupPed(0, 0, 0, false);
    g_jetPackTask = reinterpret_cast<void*>(0x999);
    w.SetEnterCarVehicleType(2, 0, false, CVector(1, 1, 0), -1);
    CHECK(LastTexture("hud_drop_jetpack"));
    CHECK(g_findPedCount == 2);
    CHECK(g_jetPackIntel == reinterpret_cast<void*>(0x777));
    CHECK(g_findVehicleCount == 0);
    CHECK_F(w.m_RectDot.left, 0.0f);
    // Boat vehicle (model 539 at +0x32), vehicle looked up twice.
    ResetControls();
    SetupPed(0, 0, 0, false);
    std::memset(g_vehicleBuf, 0, sizeof(g_vehicleBuf));
    *reinterpret_cast<uint16*>(g_vehicleBuf + 0x32) = 539;
    g_vehicle = g_vehicleBuf;
    w.SetEnterCarVehicleType(2, 0, false, CVector(1, 1, 0), -1);
    CHECK(LastTexture("hud_boat"));
    CHECK(g_findVehicleCount == 2);
    CHECK(!g_findVehicleFlag);
    // Other model: falls to the type icon, no arrow for bike.
    *reinterpret_cast<uint16*>(g_vehicleBuf + 0x32) = 400;
    ResetControls();
    g_vehicle = g_vehicleBuf;
    SetupPed(10, 0, 0, false);
    w.m_fRadians = 1.25f;
    w.SetEnterCarVehicleType(2, 0, false, CVector(9, 0, 0), -1);
    CHECK(LastTexture("hud_bike"));
    CHECK_F(w.m_RectDot.left, 0.0f);
    CHECK_F(w.m_fRadians, 1.25f); // untouched (quirk)

    // Arrow math, heading fallback (no camera matrix):
    // ped (10,0,0), target (9,0,0), heading 0 -> angle 0.
    w.m_RectScreen = CRect(0.0f, 100.0f, 200.0f, 0.0f);
    ResetControls();
    SetupPed(10, 0, 0, false);
    w.SetEnterCarVehicleType(4, 0, false, CVector(9, 0, 0), -1);
    CHECK(LastTexture("hud_plane")); // plane falls through
    CHECK_F(w.m_fRadians, 0.0f);
    CHECK_F(w.m_RectDot.left, 178.5f);
    CHECK_F(w.m_RectDot.top, 71.5f);
    CHECK_F(w.m_RectDot.right, 222.5f);
    CHECK_F(w.m_RectDot.bottom, 27.5f);
    // Type 8 plane too, ped position via matrix (+0x30).
    ResetControls();
    SetupPed(10, 0, 0, true);
    w.SetEnterCarVehicleType(8, 0, false, CVector(9, 0, 0), -1);
    CHECK_F(w.m_RectDot.left, 178.5f);
    // Heading pi/2: rightDot=0, upDot=-1 -> angle -pi/2.
    ResetControls();
    SetupPed(10, 0, 0, false);
    TheCameraStub.heading = 1.5707964f;
    w.SetEnterCarVehicleType(0, 0, true, CVector(9, 0, 0), -1);
    CHECK_F(w.m_fRadians, -1.5707964f);
    CHECK_F(w.m_RectDot.left, 98.5f - 22.0f);
    CHECK_F(w.m_RectDot.top, 49.5f - 51.0f + 22.0f);
    // Camera matrix: right=(0,1,0), up=(-1,0,0) -> -pi/2,
    // heading ignored.
    ResetControls();
    SetupPed(10, 0, 0, false);
    std::memset(g_camMatrix, 0, sizeof(g_camMatrix));
    g_camMatrix[1] = 1.0f;  // right.y
    g_camMatrix[4] = -1.0f; // up.x
    TheCameraStub.matrix = g_camMatrix;
    TheCameraStub.heading = 0.0f;
    w.SetEnterCarVehicleType(0, 0, true, CVector(9, 0, 0), -1);
    CHECK_F(w.m_fRadians, -1.5707964f);
    // Zero x/y target (z nonzero) and missing ped: no arrow.
    ResetControls();
    SetupPed(10, 0, 0, false);
    w.m_fRadians = 0.5f;
    w.SetEnterCarVehicleType(0, 0, true, CVector(0, 0, 5), -1);
    CHECK_F(w.m_fRadians, 0.5f);
    CHECK_F(w.m_RectDot.left, 0.0f);
    ResetControls();
    w.SetEnterCarVehicleType(0, 0, true, CVector(9, 0, 0), -1);
    CHECK_F(w.m_RectDot.left, 0.0f);

    // Draw: zero rect -> base only; nonzero -> rotated sprite.
    ResetControls();
    w.m_RectDot = CRect(0, 0, 0, 0);
    w.Draw();
    CHECK(g_buttonDrawCount == 1);
    CHECK(g_drawRotatedCount == 0);
    w.m_RectDot = CRect(1, 2, 3, 4);
    w.m_fRadians = 0.25f;
    w.Draw();
    CHECK(g_buttonDrawCount == 2);
    CHECK(g_drawRotatedCount == 1);
    CHECK(g_drawRotatedSprite == &w.m_SpriteIndicator);
    CHECK(g_drawRotatedRect == &w.m_RectDot);
    CHECK_F(g_drawRotatedAngle, 0.25f - 1.5707964f);
    CHECK(g_drawRotatedColour == &w.m_Color);
    // A single nonzero component is enough.
    w.m_RectDot = CRect(0, 0, 0, 4);
    w.Draw();
    CHECK(g_drawRotatedCount == 2);

    if (failures == 0)
        std::printf("test_widget_button_enter_car: OK\n");
    return failures ? 1 : 0;
}
