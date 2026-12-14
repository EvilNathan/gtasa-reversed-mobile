// Host tests for CWidgetRegionLook (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and come first; no libc/libm/std::/new/delete/
// vtable/typeinfo stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionLook.h"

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
static int32 g_inputType, g_inputTypeCalls;
static int g_regionUpdateCount, g_baseInitialCount;
static int g_findPedCalls;
static bool g_basePinch, g_baseSwipedLeft, g_baseSwipedRight;
static bool g_touchDown, g_using1stPerson;
static void* g_ped, *g_vehicle, *g_task;
static char g_holdName[64];
static bool g_holdSquare, g_holdExplicit;
static CRGBA g_holdColour;
static int32 g_regionFlags;
static HIDMapping g_regionMapping;
static char g_helpName[64];
static HIDMapping g_helpMapping;
static float g_helpX, g_helpY, g_helpZ;
static int32 g_helpType;
static bool g_helpFlag;
static int g_tapCount;
static void* g_tapPed;
static float g_tapX, g_tapY;
static bool g_tapFlag;
static int32 g_weaponInfoType;
static bool g_weaponInfoFlag;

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
static Seq g_touchPos, g_touchDelta;

alignas(8) static uint8 g_holdStorage[1400];
alignas(8) static uint8 g_pedBuf[0x900], g_intelBuf[0x40];
alignas(8) static uint8 g_padBuf[0x200], g_weaponInfoBuf[0x40];
alignas(8) static uint8 g_vehicleBuf[0x40], g_cameraBuf[0x1000];
alignas(8) static uint8 g_scriptBuf[0x40];

template <typename T> static T& At(void* base, int32 off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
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
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::CreateHoldEffect(char const* name, bool square,
                                    CRGBA colour, bool explicit_) {
    std::strncpy(g_holdName, name, sizeof(g_holdName) - 1);
    g_holdSquare = square;
    g_holdColour = colour;
    g_holdExplicit = explicit_;
    m_pHoldEffect =
        reinterpret_cast<CHoldEffect*>(g_holdStorage);
    m_pHoldEffect->m_fProgress = -1.0f;
    m_pHoldEffect->m_RectScreen = CRect();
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
WEAK bool CWidget::IsPinchZooming(CVector2D*) { return g_basePinch; }
WEAK bool CWidget::IsReleased(CVector2D*) { return false; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return g_baseSwipedLeft; }
WEAK bool CWidget::IsSwipedRight() { return g_baseSwipedRight; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D*) { return false; }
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

WEAK CWidget* CTouchInterface::m_pWidgets[190];
WEAK CVector2D CTouchInterface::GetTouchPosition(int32) {
    return g_touchPos.Next();
}
WEAK bool CTouchInterface::IsTouchDown(int32) {
    return g_touchDown;
}

WEAK bool CHID::Implements(HIDMapping m) { return g_implements[m]; }
WEAK bool CHID::Replaces(HIDMapping m) { return g_replaces[m]; }
WEAK bool CHID::IsPressed(HIDMapping m, float* value) {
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
WEAK void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
WEAK void* FindPlayerPedStub(int32) {
    g_findPedCalls++;
    return g_ped;
}
WEAK void* FindPlayerVehicleStub(int32, bool)
    asm("_Z17FindPlayerVehicleib");
WEAK void* FindPlayerVehicleStub(int32, bool) { return g_vehicle; }
WEAK void* GetTaskJetPackStub(void const*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
WEAK void* GetTaskJetPackStub(void const*) { return g_task; }
WEAK bool Using1stPersonStub(void*)
    asm("_ZN7CCamera24Using1stPersonWeaponModeEv");
WEAK bool Using1stPersonStub(void*) { return g_using1stPerson; }
WEAK void* GetPadStub(void*) asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
WEAK void* GetPadStub(void*) { return g_padBuf; }
WEAK void* GetWeaponInfoStub(int32 type, bool flag)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
WEAK void* GetWeaponInfoStub(int32 type, bool flag) {
    g_weaponInfoType = type;
    g_weaponInfoFlag = flag;
    return g_weaponInfoBuf;
}
WEAK void HandleTapStub(void* ped, float x, float y, bool flag)
    asm("_ZN10CPlayerPed17HandleTapToTargetEffb");
WEAK void HandleTapStub(void* ped, float x, float y, bool flag) {
    g_tapCount++;
    g_tapPed = ped;
    g_tapX = x;
    g_tapY = y;
    g_tapFlag = flag;
}
WEAK CVector2D GetTouchDeltaStub(int32)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi");
WEAK CVector2D GetTouchDeltaStub(int32) {
    return g_touchDelta.Next();
}
WEAK int32 GetInputTypeStub() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 GetInputTypeStub() {
    g_inputTypeCalls++;
    return g_inputType;
}
WEAK uint8 TheCameraStub[0x1000] asm("TheCamera");
WEAK void* pActiveScriptsStub asm("_ZN11CTheScripts14pActiveScriptsE");
struct RsGlobalStubType {
    uint8 pad00[8];
    int32 maximumWidth;
};
WEAK RsGlobalStubType RsGlobalStub asm("RsGlobal");

// ---- fixture --------------------------------------------------------
struct FakeWidget : CWidget {
    bool button = false, touched = false;
    FakeWidget()
        : CWidget("fake", WidgetPosition(0, 0, 1, 1), 0,
                  HID_MAPPING_UNKNOWN) {
        m_bEnabled = true;
    }
    char const* GetName() override { return "Fake"; }
    bool IsButton() override { return button; }
    bool IsTouched(CVector2D*) override { return touched; }
};

static CWidgetRegionLook* Make() {
    CWidgetRegionLook* w = new CWidgetRegionLook(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    w->m_bEnabled = true;
    return w;
}

static void Reset() {
    std::memset(g_implements, 0, sizeof(g_implements));
    std::memset(g_pressed, 0, sizeof(g_pressed));
    std::memset(g_released, 0, sizeof(g_released));
    std::memset(g_replaces, 0, sizeof(g_replaces));
    std::memset(g_pressedValue, 0, sizeof(g_pressedValue));
    std::memset(CTouchInterface::m_pWidgets, 0,
                sizeof(CTouchInterface::m_pWidgets));
    std::memset(CWidget::m_pInitialTouchWidget, 0,
                sizeof(CWidget::m_pInitialTouchWidget));
    CWidget::m_pPinchZoomWidget = nullptr;
    CWidget::m_vecTouchAnchor[0] = CVector2D(100.0f, 100.0f);
    CWidget::SWIPE_DISTANCE = 10.0f;
    g_inputType = 1;
    g_inputTypeCalls = 0;
    g_regionUpdateCount = 0;
    g_baseInitialCount = 0;
    g_findPedCalls = 0;
    g_basePinch = g_baseSwipedLeft = g_baseSwipedRight = false;
    g_touchDown = false;
    g_using1stPerson = false;
    g_ped = g_vehicle = g_task = nullptr;
    g_tapCount = 0;
    g_touchPos.Reset();
    g_touchDelta.Reset();
    std::memset(g_pedBuf, 0, sizeof(g_pedBuf));
    std::memset(g_padBuf, 0, sizeof(g_padBuf));
    std::memset(g_weaponInfoBuf, 0, sizeof(g_weaponInfoBuf));
    std::memset(g_cameraBuf, 0, sizeof(g_cameraBuf));
    std::memset(g_scriptBuf, 0, sizeof(g_scriptBuf));
    std::memcpy(TheCameraStub, g_cameraBuf, sizeof(g_cameraBuf));
    pActiveScriptsStub = nullptr;
    RsGlobalStub.maximumWidth = 640;
}

static void SetScript(char const* name) {
    std::memset(g_scriptBuf, 0, sizeof(g_scriptBuf));
    std::strcpy(reinterpret_cast<char*>(g_scriptBuf) + 0x10, name);
    pActiveScriptsStub = g_scriptBuf;
}

int main() {
    // ---- ctor / name ----
    Reset();
    CWidgetRegionLook* w = Make();
    CHECK(g_regionFlags == 0);
    CHECK(g_regionMapping == HID_MAPPING_CAMERA_CLOSER);
    CHECK(std::strcmp(g_holdName, "hud_ticks") == 0);
    CHECK(!g_holdSquare && !g_holdExplicit);
    CHECK(g_holdColour.r == 255 && g_holdColour.g == 255 &&
          g_holdColour.b == 255 && g_holdColour.a == 64);
    CHECK_F(w->m_fHoldEffectPeriod, 0.5f);
    CHECK(!w->m_bLookBack && !w->m_bDisableLookBack);
    CHECK(std::strcmp(w->GetName(), "Look") == 0);
    CHECK(w->IsRegion());

    // ---- Update: tap > 0.5 sets look-back, progress 0 ----
    Reset();
    w->m_fTapHoldTime = 1.0f;
    g_touchPos.Push(100.0f, 50.0f);
    w->Update();
    CHECK(g_regionUpdateCount == 1);
    CHECK(w->m_bLookBack);
    CHECK_F(w->m_pHoldEffect->m_fProgress, 0.0f);
    CHECK_F(w->m_pHoldEffect->m_RectScreen.left, 80.0f);
    CHECK_F(w->m_pHoldEffect->m_RectScreen.top, 70.0f);
    CHECK_F(w->m_pHoldEffect->m_RectScreen.right, 120.0f);
    CHECK_F(w->m_pHoldEffect->m_RectScreen.bottom, 30.0f);

    // ---- Update: progress ramp, look-back cleared ----
    Reset();
    w->m_bLookBack = true;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK(!w->m_bLookBack);
    CHECK_F(w->m_pHoldEffect->m_fProgress, 0.88f);

    // initial-touch owner keeps look-back, progress stays 0
    Reset();
    w->m_bLookBack = true;
    w->m_fTapHoldTime = 0.4f;
    CWidget::m_pInitialTouchWidget[0] = w;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK(w->m_bLookBack);
    CHECK_F(w->m_pHoldEffect->m_fProgress, 0.0f);

    // gamepad input type resets tap and look-back
    Reset();
    g_inputType = 2;
    w->m_bLookBack = true;
    w->m_fTapHoldTime = 1.0f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.0f);
    CHECK(!w->m_bLookBack);
    CHECK_F(w->m_pHoldEffect->m_fProgress, 0.0f);

    // widget 168 touched resets tap
    Reset();
    FakeWidget fake;
    fake.touched = true;
    CTouchInterface::m_pWidgets[168] = &fake;
    w->m_fTapHoldTime = 1.0f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.0f);
    CHECK(!w->m_bLookBack);

    // pinch-zoom owner resets tap
    Reset();
    CWidget::m_pPinchZoomWidget = w;
    w->m_fTapHoldTime = 1.0f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.0f);

    // camera: 1st-person weapon mode resets (input type 0 path)
    Reset();
    g_inputType = 0;
    g_using1stPerson = true;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.0f);

    // camera mode 0x35 resets; other modes do not
    Reset();
    g_inputType = 0;
    TheCameraStub[0x5F] = 1;
    At<uint16>(TheCameraStub, 0x228 + 0x186) = 0x35;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.0f);
    Reset();
    g_inputType = 0;
    TheCameraStub[0x5F] = 1;
    At<uint16>(TheCameraStub, 0x228 + 0x186) = 0x34;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.4f);

    // jetpack task skips the camera check
    Reset();
    g_inputType = 0;
    g_using1stPerson = true;
    g_ped = g_pedBuf;
    At<void*>(g_pedBuf, 0x538) = g_intelBuf;
    g_task = g_intelBuf;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.4f);
    CHECK(g_findPedCalls >= 3);

    // pool2 script / disable flag reset tap
    Reset();
    SetScript("pool2");
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.0f);
    Reset();
    w->m_bDisableLookBack = true;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.0f);
    w->m_bDisableLookBack = false;

    // ped flag bit 1 on foot resets; in vehicle it does not
    Reset();
    g_ped = g_pedBuf;
    g_pedBuf[0x585] = 2;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.0f);
    Reset();
    g_ped = g_pedBuf;
    g_pedBuf[0x585] = 2;
    g_vehicle = g_vehicleBuf;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_fTapHoldTime, 0.4f);

    // HID camera-closer pressed / disabled widget: progress 0
    Reset();
    g_implements[HID_MAPPING_CAMERA_CLOSER] = true;
    g_pressed[HID_MAPPING_CAMERA_CLOSER] = true;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_pHoldEffect->m_fProgress, 0.0f);
    Reset();
    w->m_bEnabled = false;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(0.0f, 0.0f);
    w->Update();
    CHECK_F(w->m_pHoldEffect->m_fProgress, 0.0f);
    w->m_bEnabled = true;

    // no hold effect: still updates look-back, no crash
    Reset();
    CHoldEffect* hold = w->m_pHoldEffect;
    w->m_pHoldEffect = nullptr;
    w->m_fTapHoldTime = 1.0f;
    w->Update();
    CHECK(w->m_bLookBack);
    CHECK(g_touchPos.calls == 0);
    w->m_pHoldEffect = hold;

    // radius scales with screen width
    Reset();
    RsGlobalStub.maximumWidth = 1280;
    w->m_fTapHoldTime = 0.4f;
    g_touchPos.Push(100.0f, 100.0f);
    w->Update();
    CHECK_F(w->m_pHoldEffect->m_RectScreen.left, 60.0f);
    CHECK_F(w->m_pHoldEffect->m_RectScreen.right, 140.0f);

    // ---- IsTouched ----
    Reset();
    g_implements[HID_MAPPING_LOOK_X] = true;
    g_implements[HID_MAPPING_LOOK_Y] = true;
    g_pressedValue[HID_MAPPING_LOOK_X] = 0.5f;
    g_pressedValue[HID_MAPPING_LOOK_Y] = -0.25f;
    CVector2D coords(0.0f, 0.0f);
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, 64.0f);
    CHECK_F(coords.y, -32.0f);
    CHECK(w->IsTouched(nullptr));

    Reset();
    CWidget::m_pInitialTouchWidget[0] = w;
    g_touchDelta.Push(10.0f, -30.0f);
    coords = CVector2D(0.0f, 0.0f);
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, 50.0f);
    CHECK_F(coords.y, -128.0f); // clamped

    // look-back without jetpack: coords untouched
    Reset();
    w->m_bLookBack = true;
    CWidget::m_pInitialTouchWidget[0] = w;
    g_touchDelta.Push(10.0f, 10.0f);
    coords = CVector2D(3.0f, 4.0f);
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, 3.0f);
    CHECK(g_touchDelta.calls == 0);
    // jetpack overrides that
    g_ped = g_pedBuf;
    g_padBuf[0x145] = 1;
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, 50.0f);
    w->m_bLookBack = false;

    // pinch owner: coords untouched, returns false
    Reset();
    CWidget::m_pInitialTouchWidget[0] = w;
    CWidget::m_pPinchZoomWidget = w;
    coords = CVector2D(3.0f, 4.0f);
    CHECK(!w->IsTouched(&coords));
    CHECK_F(coords.x, 3.0f);
    // not initial-touch owner: false, coords still written
    Reset();
    g_touchDelta.Push(1.0f, 1.0f);
    coords = CVector2D(0.0f, 0.0f);
    CHECK(!w->IsTouched(&coords));
    CHECK_F(coords.x, 5.0f);

    // ---- OnInitialTouch ----
    Reset();
    w->m_bDisableLookBack = true;
    w->OnInitialTouch();
    CHECK(g_baseInitialCount == 1);
    CHECK(!w->m_bDisableLookBack); // touch not down

    Reset();
    g_touchDown = true;
    FakeWidget button;
    button.button = true;
    button.m_RectScreen = CRect(0.0f, 100.0f, 200.0f, 0.0f);
    CTouchInterface::m_pWidgets[5] = &button;
    g_touchPos.Push(100.0f, 50.0f);
    g_touchPos.Push(100.0f, 50.0f);
    w->OnInitialTouch();
    CHECK(w->m_bDisableLookBack);
    CHECK(g_touchPos.calls == 2);

    // quirk: dx from first call, dy from second
    Reset();
    g_touchDown = true;
    CTouchInterface::m_pWidgets[5] = &button;
    g_touchPos.Push(100.0f, 999.0f);
    g_touchPos.Push(999.0f, 50.0f);
    w->OnInitialTouch();
    CHECK(w->m_bDisableLookBack);

    // far away / boundary (dist == width) / disabled / non-button
    Reset();
    g_touchDown = true;
    CTouchInterface::m_pWidgets[5] = &button;
    g_touchPos.Push(1000.0f, 50.0f);
    g_touchPos.Push(1000.0f, 50.0f);
    w->OnInitialTouch();
    CHECK(!w->m_bDisableLookBack);
    Reset();
    g_touchDown = true;
    CTouchInterface::m_pWidgets[5] = &button;
    g_touchPos.Push(300.0f, 50.0f);
    g_touchPos.Push(300.0f, 50.0f);
    w->OnInitialTouch();
    CHECK(!w->m_bDisableLookBack);
    Reset();
    g_touchDown = true;
    button.m_bEnabled = false;
    CTouchInterface::m_pWidgets[5] = &button;
    g_touchPos.Push(100.0f, 50.0f);
    w->OnInitialTouch();
    CHECK(!w->m_bDisableLookBack);
    button.m_bEnabled = true;
    button.button = false;
    Reset();
    g_touchDown = true;
    CTouchInterface::m_pWidgets[5] = &button;
    g_touchPos.Push(100.0f, 50.0f);
    w->OnInitialTouch();
    CHECK(!w->m_bDisableLookBack);
    button.button = true;

    // ---- OnReleasedTouch ----
    Reset();
    g_ped = g_pedBuf;
    At<int32>(g_pedBuf, 0x54C) = 1;
    At<int8>(g_pedBuf, 0x8DC) = 2;
    At<int32>(g_pedBuf, 0x730 + 2 * 0x20) = 30;
    g_weaponInfoBuf[0x18] = 1;
    g_touchPos.Push(105.0f, 100.0f);
    g_touchPos.Push(105.0f, 100.0f);
    g_touchPos.Push(7.0f, 8.0f);
    g_touchPos.Push(9.0f, 9.0f);
    w->OnReleasedTouch();
    CHECK(g_tapCount == 1);
    CHECK(g_tapPed == g_pedBuf);
    CHECK_F(g_tapX, 7.0f); // first of the last two calls (quirk)
    CHECK_F(g_tapY, 8.0f);
    CHECK(!g_tapFlag);
    CHECK(g_weaponInfoType == 30 && g_weaponInfoFlag);
    CHECK(g_touchPos.calls == 4);

    // swipe in x / y, no ped, weapon flag clear, bad ped state
    Reset();
    g_touchPos.Push(110.0f, 100.0f);
    w->OnReleasedTouch();
    CHECK(g_tapCount == 0 && g_touchPos.calls == 1);
    Reset();
    g_touchPos.Push(105.0f, 100.0f);
    g_touchPos.Push(105.0f, 115.0f);
    w->OnReleasedTouch();
    CHECK(g_tapCount == 0 && g_touchPos.calls == 2);
    Reset();
    g_touchPos.Push(105.0f, 100.0f);
    g_touchPos.Push(105.0f, 100.0f);
    w->OnReleasedTouch();
    CHECK(g_tapCount == 0); // no ped
    Reset();
    g_ped = g_pedBuf;
    At<int32>(g_pedBuf, 0x54C) = 1;
    g_touchPos.Push(105.0f, 100.0f);
    g_touchPos.Push(105.0f, 100.0f);
    w->OnReleasedTouch();
    CHECK(g_tapCount == 0); // weapon info bit 0 clear
    Reset();
    g_ped = g_pedBuf;
    At<int32>(g_pedBuf, 0x54C) = 2;
    g_weaponInfoBuf[0x18] = 1;
    g_touchPos.Push(105.0f, 100.0f);
    g_touchPos.Push(105.0f, 100.0f);
    w->OnReleasedTouch();
    CHECK(g_tapCount == 0);
    // ped state 0x16 also taps
    Reset();
    g_ped = g_pedBuf;
    At<int32>(g_pedBuf, 0x54C) = 0x16;
    g_weaponInfoBuf[0x18] = 1;
    g_touchPos.Push(100.0f, 100.0f);
    g_touchPos.Push(100.0f, 100.0f);
    g_touchPos.Push(1.0f, 2.0f);
    g_touchPos.Push(3.0f, 4.0f);
    w->OnReleasedTouch();
    CHECK(g_tapCount == 1);
    CHECK_F(g_tapX, 1.0f);

    // ---- GetWidgetValue2: x from 1st delta, y from 2nd ----
    Reset();
    g_touchDelta.Push(1.0f, 2.0f);
    g_touchDelta.Push(3.0f, 4.0f);
    float a = 0.0f, b = 0.0f;
    w->GetWidgetValue2(&a, &b);
    CHECK_F(a, 1.0f);
    CHECK_F(b, 4.0f);

    // ---- IsPinchZooming ----
    Reset();
    SetScript("barb");
    g_implements[HID_MAPPING_CAMERA_FARTHER] = true;
    g_released[HID_MAPPING_CAMERA_FARTHER] = true;
    CHECK(!w->IsPinchZooming(nullptr));
    Reset();
    g_implements[HID_MAPPING_CAMERA_FARTHER] = true;
    g_released[HID_MAPPING_CAMERA_FARTHER] = true;
    CHECK(w->IsPinchZooming(nullptr));
    Reset();
    g_basePinch = true;
    CHECK(w->IsPinchZooming(nullptr));

    // ---- IsHeldDown ----
    Reset();
    g_ped = g_pedBuf;
    At<int32>(g_pedBuf, 0x54C) = 50;
    g_implements[HID_MAPPING_VEHICLE_LOOK_LEFT] = true;
    g_implements[HID_MAPPING_VEHICLE_LOOK_RIGHT] = true;
    g_pressed[HID_MAPPING_VEHICLE_LOOK_LEFT] = true;
    g_pressed[HID_MAPPING_VEHICLE_LOOK_RIGHT] = true;
    CHECK(w->IsHeldDown());
    Reset();
    g_ped = g_pedBuf;
    At<int32>(g_pedBuf, 0x54C) = 50;
    g_implements[HID_MAPPING_VEHICLE_LOOK_BACK] = true;
    g_pressed[HID_MAPPING_VEHICLE_LOOK_BACK] = true;
    CHECK(w->IsHeldDown());
    Reset();
    g_ped = g_pedBuf;
    At<int32>(g_pedBuf, 0x54C) = 50;
    w->m_bLookBack = true;
    CHECK(w->IsHeldDown());
    w->m_bLookBack = false;
    CHECK(!w->IsHeldDown());
    Reset();
    g_implements[HID_MAPPING_CAMERA_CLOSER] = true;
    g_pressed[HID_MAPPING_CAMERA_CLOSER] = true;
    CHECK(w->IsHeldDown());
    Reset();
    CHECK(!w->IsHeldDown());

    // ---- IsSwipedLeft/Right ----
    Reset();
    g_replaces[HID_MAPPING_PREV_TARGET] = true;
    g_released[HID_MAPPING_PREV_TARGET] = true;
    CHECK(w->IsSwipedLeft());
    Reset();
    g_replaces[HID_MAPPING_PREV_TARGET] = true;
    g_baseSwipedLeft = true;
    CHECK(!w->IsSwipedLeft()); // replaces: HID result wins
    Reset();
    g_implements[HID_MAPPING_PREV_TARGET] = true;
    g_released[HID_MAPPING_PREV_TARGET] = true;
    CHECK(w->IsSwipedLeft());
    Reset();
    g_baseSwipedLeft = true;
    CHECK(w->IsSwipedLeft());
    Reset();
    g_replaces[HID_MAPPING_NEXT_TARGET] = true;
    g_released[HID_MAPPING_NEXT_TARGET] = true;
    CHECK(w->IsSwipedRight());
    Reset();
    g_implements[HID_MAPPING_NEXT_TARGET] = true;
    g_released[HID_MAPPING_NEXT_TARGET] = true;
    CHECK(w->IsSwipedRight());
    Reset();
    g_baseSwipedRight = true;
    CHECK(w->IsSwipedRight());

    // ---- DrawHelpIcon ----
    Reset();
    w->DrawHelpIcon("widget_look_left", 1.0f, 2.0f, 3.0f, 4);
    CHECK(g_helpMapping == HID_MAPPING_VEHICLE_LOOK_LEFT);
    CHECK_F(g_helpX, 1.0f);
    CHECK_F(g_helpY, 2.0f);
    CHECK_F(g_helpZ, 3.0f);
    CHECK(g_helpType == 4 && !g_helpFlag);
    w->DrawHelpIcon("widget_look_right", 0.0f, 0.0f, 0.0f, 0);
    CHECK(g_helpMapping == HID_MAPPING_VEHICLE_LOOK_RIGHT);

    delete w;
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
