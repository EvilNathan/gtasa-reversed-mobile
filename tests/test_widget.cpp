// Host tests for CWidget (reversed, not device-verified).
// External symbols are stubbed here only; none of them is reversed
// in the repo yet, so no weak stubs are needed.

#include "../source/game/HUD/Widget.h"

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

// ---- stub control state -------------------------------------------
static bool touchDown[4];
static CVector2D touchPos[4];
static bool hidImplements, hidReplaces, hidPressed, hidReleased,
    hidDouble;
static int32 keyboardState;
static double timeQueue[4];
static int timeIndex;
static int loadDbCount, unloadDbCount, setTextureCount;
static int drawRectCount, drawCircleCount, printCount;
static int holdCtorCount, holdDtorCount;
static uint32 lastCondition;
static int queueProcessCount, queueFlushCount;
static char lastTextureName[64];

struct FakeTexture {
    char pad[0x20];
    char name[32];
};
static FakeTexture fakeTexture;

// ---- stubs ---------------------------------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
CSprite2d::~CSprite2d() {}
void CSprite2d::SetTexture(char* name) {
    setTextureCount++;
    if (name) {
        std::strncpy(fakeTexture.name, name,
                     sizeof(fakeTexture.name) - 1);
        std::strncpy(lastTextureName, name,
                     sizeof(lastTextureName) - 1);
        m_pTexture = &fakeTexture;
    } else {
        m_pTexture = nullptr;
    }
}
void CSprite2d::DrawRect(CRect const&, CRGBA const&) {
    drawRectCount++;
}
void CSprite2d::DrawCircleAtNearClip(CVector2D const&, float,
                                     CRGBA const&, int32) {
    drawCircleCount++;
}

CHoldEffect::CHoldEffect(char const*, bool square, CRGBA colour,
                         bool explicitRender)
    : m_pPrev(nullptr),
      m_pNext(nullptr),
      m_fProgress(0.0f),
      m_bSquare(square),
      m_Color(colour),
      m_bExplicitRender(explicitRender) {
    holdCtorCount++;
}
CHoldEffect::~CHoldEffect() { holdDtorCount++; }

CWidget* CTouchInterface::m_pWidgets[190];
TextureDatabaseRuntime* CTouchInterface::LoadTextureDB() {
    loadDbCount++;
    return reinterpret_cast<TextureDatabaseRuntime*>(0x1);
}
void CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*) {
    unloadDbCount++;
}
CVector2D CTouchInterface::GetTouchPosition(int32 index) {
    return touchPos[index];
}
bool CTouchInterface::IsTouchDown(int32 index) {
    return touchDown[index];
}

bool CHID::Implements(HIDMapping) { return hidImplements; }
bool CHID::Replaces(HIDMapping) { return hidReplaces; }
bool CHID::IsPressed(HIDMapping, float*) { return hidPressed; }
bool CHID::IsReleased(HIDMapping) { return hidReleased; }
bool CHID::IsDoubleTapped(HIDMapping) { return hidDouble; }
static int hidDrawHelpCount;
void CHID::DrawHelpIcon(char const*, HIDMapping, float, float,
                        float, int32, bool) {
    hidDrawHelpCount++;
}

void CFont::SetFontStyle(uint8) {}
void CFont::SetBackground(uint8, uint8) {}
void CFont::SetWrapx(float) {}
void CFont::SetScale(float) {}
void CFont::SetOrientation(uint8) {}
void CFont::SetCentreSize(float) {}
void CFont::SetProportional(uint8) {}
void CFont::SetColor(CRGBA) {}
void CFont::SetDropColor(CRGBA) {}
void CFont::SetEdge(int8) {}
void CFont::PrintString(float, float, uint16*) { printCount++; }

void CorrectAspect(float&, float&, float&, float&)
    asm("_Z13CorrectAspectRfS_S_S_");
void CorrectAspect(float&, float&, float&, float&) {}
int32 LIB_KeyboardState(int32) asm("_Z17LIB_KeyboardState13OSKeyboardKey");
int32 LIB_KeyboardState(int32) { return keyboardState; }
int32 skipFrame asm("skipFrame");
void AsciiToGxtChar(char const*, uint16*)
    asm("_Z14AsciiToGxtCharPKcPt");
void AsciiToGxtChar(char const*, uint16* out) { out[0] = 0; }
uint32 OS_ScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
uint32 OS_ScreenGetWidth() { return 1920; }
double OS_TimeAccurate() asm("_Z15OS_TimeAccuratev");
double OS_TimeAccurate() { return timeQueue[timeIndex++ & 3]; }
void OS_MutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void OS_MutexObtain(void*) {}
void OS_MutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void OS_MutexRelease(void*) {}
static uint8 queueBuffer[0x1000];
void* renderQueue asm("renderQueue");
void RenderQueue_Process(void*) asm("_ZN11RenderQueue7ProcessEv");
void RenderQueue_Process(void*) { queueProcessCount++; }
void RenderQueue_Flush(void*) asm("_ZN11RenderQueue5FlushEv");
void RenderQueue_Flush(void*) { queueFlushCount++; }
void HelpConditionSatisfied(uint32)
    asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj");
void HelpConditionSatisfied(uint32 c) { lastCondition = c; }

struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalType RsGlobal asm("RsGlobal");

// ---- test widgets ---------------------------------------------------
class TestWidget : public CWidget {
public:
    TestWidget(uint32 flags = 0,
               HIDMapping mapping = HID_MAPPING_UNKNOWN,
               char const* texture = nullptr)
        : CWidget(texture, WidgetPosition(320.0f, 224.0f, 32.0f,
                                          16.0f),
                  flags, mapping) {}
    char const* GetName() override { return "test"; }
};

class CountingWidget : public TestWidget {
public:
    int initial = 0, released = 0, swiped = 0, pinch = 0,
        pulsate = 0;
    bool button = false;
    explicit CountingWidget(uint32 flags = 0) : TestWidget(flags) {}
    void OnInitialTouch() override { initial++; }
    void OnReleasedTouch() override { released++; }
    void OnSwipeTouch() override { swiped++; }
    void OnPinchZoomStart() override { pinch++; }
    void Pulsate() override { pulsate++; }
    bool IsButton() override { return button; }
};

static void ResetState() {
    std::memset(touchDown, 0, sizeof(touchDown));
    for (auto& p : touchPos)
        p = CVector2D(0.0f, 0.0f);
    hidImplements = hidReplaces = hidPressed = hidReleased =
        hidDouble = false;
    keyboardState = 0;
    skipFrame = 0;
    for (int i = 0; i < 4; i++) {
        CWidget::m_pInitialTouchWidget[i] = nullptr;
        CWidget::m_pReleasedWidget[i] = nullptr;
        CWidget::m_pSwipedWidget[i] = nullptr;
        CWidget::m_vecTouchAnchor[i] = CVector2D(0.0f, 0.0f);
    }
    CWidget::m_pPinchZoomWidget = nullptr;
    CWidget::m_fTime = 100.0;
    CWidget::m_fElapsedTime = 0.016;
    CWidget::SWIPE_DISTANCE = 20.0f;
    std::memset(CTouchInterface::m_pWidgets, 0,
                sizeof(CTouchInterface::m_pWidgets));
    RsGlobal.maximumWidth = 640;
    RsGlobal.maximumHeight = 448;
}

int main() {
    renderQueue = queueBuffer;

    // Ctor defaults.
    ResetState();
    {
        TestWidget w(WIDGET_FLAG_CIRCULAR, HID_MAPPING_ATTACK);
        CHECK(w.m_HIDMapping == HID_MAPPING_ATTACK);
        CHECK_F(w.m_fOriginX, 320.0f);
        CHECK_F(w.m_fScaleY, 16.0f);
        CHECK_F(w.m_fFadeRate, 768.0f);
        CHECK_F(w.m_RectScreen.left, 1000000.0f);
        CHECK_F(w.m_RectScreen.top, -1000000.0f);
        CHECK_F(w.m_fExtraPaddingScale, 1.0f);
        CHECK(w.m_bTaphold && !w.m_bEnabled && !w.m_bCachedEnabled);
        CHECK(w.m_Color.r == 255 && w.m_Color.a == 0);
        CHECK(w.m_nFlags == WIDGET_FLAG_CIRCULAR);
        CHECK_F(w.m_fHoldEffectPeriod, 1.2f);
        CHECK(w.m_pHoldEffect == nullptr);
        CHECK(w.GetWidgetValue() == 0.0f);
        w.SetWidgetValue(2.5f);
        CHECK_F(w.GetWidgetValue(), 2.5f);
        CHECK(!w.IsButton() && !w.IsRegion() && !w.IsHeldDown());
    }
    // Ctor with texture loads the DB once.
    {
        int before = loadDbCount;
        TestWidget w(0, HID_MAPPING_UNKNOWN, "btn");
        CHECK(loadDbCount == before + 1);
        CHECK(std::strcmp(lastTextureName, "btn") == 0);
        CHECK(w.m_Sprite.m_pTexture != nullptr);
    }

    // SetTexture gating.
    ResetState();
    {
        TestWidget w;
        CSprite2d sprite;
        int before = setTextureCount;
        w.SetTexture(sprite, (char*)"a", false); // disabled, no force
        CHECK(setTextureCount == before);
        w.SetEnabled(true);
        w.SetTexture(sprite, (char*)"a", false);
        CHECK(setTextureCount == before + 1);
        w.SetTexture(sprite, (char*)"A", false); // same name, skip
        CHECK(setTextureCount == before + 1);
        w.SetTexture(sprite, nullptr, false); // clears
        CHECK(sprite.m_pTexture == nullptr);
        CWidget::SetTextureStatic(sprite, (char*)"b");
        CHECK(sprite.m_pTexture != nullptr);
    }

    // Tap history / double tap.
    ResetState();
    {
        TestWidget w;
        CWidget::m_fTime = 10.0;
        w.OnInitialTouch();
        CWidget::m_fTime = 10.2;
        w.OnInitialTouch();
        CHECK_F(w.m_fTapHistory[0], 10.2f);
        CHECK_F(w.m_fTapHistory[1], 10.0f);
        CHECK(w.GetNumTapsInTime(0.33f) == 2);
        CHECK(w.IsDoubleTapped());
        CWidget::m_fTime = 11.0;
        CHECK(w.GetNumTapsInTime(0.33f) == 0);
        CHECK(!w.IsDoubleTapped());
        w.ClearTapHistory();
        CHECK(w.m_fTapHistory[0] == 0.0f);
        hidReplaces = true;
        hidDouble = true;
        CHECK(w.IsDoubleTapped());
    }

    // Coords inside: rect (inclusive) and circle (strict).
    ResetState();
    {
        TestWidget w;
        w.m_RectScreen = CRect(100, 200, 300, 50);
        w.m_RectPaddedScreen = CRect(90, 210, 310, 40);
        CHECK(w.CoordsAreInsideWidget(CVector2D(100, 50), false));
        CHECK(!w.CoordsAreInsideWidget(CVector2D(99, 100), false));
        CHECK(w.CoordsAreInsideWidget(CVector2D(95, 100), true));
        TestWidget c(WIDGET_FLAG_CIRCULAR);
        c.m_fExtraPaddingScale = 2.0f;
        // centre (320,224) at 640x448, radius 32 (64 padded)
        CHECK(c.CoordsAreInsideWidget(CVector2D(351, 224), false));
        CHECK(!c.CoordsAreInsideWidget(CVector2D(352, 224), false));
        CHECK(c.CoordsAreInsideWidget(CVector2D(383, 224), true));
    }
    CHECK(!CWidget::IsInsideRect(CVector2D(100, 100),
                                 CRect(100, 200, 300, 50)));
    CHECK(CWidget::IsInsideRect(CVector2D(101, 100),
                                CRect(100, 200, 300, 50)));
    CHECK(CWidget::IsInsideCircle(CVector2D(200, 125),
                                  CRect(100, 200, 300, 50)));
    CHECK(!CWidget::IsInsideCircle(CVector2D(300, 125),
                                   CRect(100, 200, 300, 50)));

    // Swipe directions.
    ResetState();
    {
        TestWidget w;
        CWidget::m_pSwipedWidget[0] = &w;
        CWidget::m_vecTouchAnchor[0] = CVector2D(100, 100);
        touchPos[0] = CVector2D(70, 100);
        CHECK(w.IsSwipedLeft() && w.IsSwiped());
        touchPos[0] = CVector2D(130, 100);
        CHECK(w.IsSwipedRight());
        touchPos[0] = CVector2D(100, 130);
        CHECK(w.IsSwipedDown());
        touchPos[0] = CVector2D(100, 70);
        CHECK(w.IsSwipedUp());
        touchPos[0] = CVector2D(100, 100);
        CHECK(!w.IsSwiped());
        CWidget::m_pSwipedWidget[0] = nullptr;
        touchPos[0] = CVector2D(0, 0);
        CHECK(!w.IsSwipedLeft());
    }

    // Static setters fire callbacks; pinch needs exactly two.
    ResetState();
    {
        CountingWidget w;
        CWidget::SetInitialTouchWidget(2, &w);
        CHECK(w.initial == 1 && w.m_nTouchIndex == 2);
        CWidget::SetReleasedWidget(0, &w);
        CWidget::SetSwipedWidget(0, &w);
        CHECK(w.released == 1 && w.swiped == 1);
        CWidget::SetPinchZoomWidget(&w); // only one touch
        CHECK(CWidget::m_pPinchZoomWidget == nullptr);
        CHECK(w.pinch == 0);
        CWidget::m_pInitialTouchWidget[1] = &w;
        CWidget::SetPinchZoomWidget(&w);
        CHECK(CWidget::m_pPinchZoomWidget == &w && w.pinch == 1);
        CHECK(w.IsPinchZooming(nullptr));
        touchPos[1] = CVector2D(30, 40);
        touchPos[2] = CVector2D(0, 0);
        CHECK_F(w.GetPinchDistance(), 50.0f);
        CWidget::SetInitialTouchWidget(1, nullptr);
        CHECK_F(w.GetPinchDistance(), 0.0f);
    }

    // IsTouched / IsReleased / AndroidBack.
    ResetState();
    {
        TestWidget w(WIDGET_FLAG_ALT_INPUT_BACK);
        w.SetEnabled(true);
        CHECK(w.AndroidBackEnabled());
        TestWidget radar;
        CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_RADAR] =
            &radar;
        radar.SetEnabled(true);
        CHECK(!w.AndroidBackEnabled());
        radar.SetEnabled(false);
        keyboardState = 2;
        CHECK(w.IsTouched(nullptr));
        skipFrame = 1;
        CHECK(!w.IsTouched(nullptr));
        keyboardState = 0;
        skipFrame = 0;
        CHECK(w.IsReleased(nullptr)); // keyboard idle
        keyboardState = 1;
        CHECK(!w.IsReleased(nullptr));
        keyboardState = 0;
        // HID replace path.
        hidReplaces = true;
        hidPressed = true;
        CHECK(w.IsTouched(nullptr));
        hidPressed = false;
        hidReleased = true;
        CHECK(w.IsReleased(nullptr));
        hidReleased = false;
        keyboardState = 1; // block the alt-back keyboard path
        CHECK(!w.IsReleased(nullptr));
        keyboardState = 0;
        hidReplaces = false;
        // Touch path.
        CWidget::m_pInitialTouchWidget[0] = &w;
        touchDown[0] = true;
        w.m_RectPaddedScreen = CRect(0, 448, 640, 0);
        touchPos[0] = CVector2D(10, 10);
        CHECK(w.IsTouched(nullptr));
        touchPos[0] = CVector2D(700, 10);
        CHECK(!w.IsTouched(nullptr));
        CWidget::m_pReleasedWidget[0] = &w;
        CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_PHONE] =
            &w;
        lastCondition = 0;
        CHECK(w.IsReleased(nullptr));
        CHECK(lastCondition == 0x80);
    }
    // Early-touch: a button owning the touch blocks it.
    ResetState();
    {
        CountingWidget owner;
        owner.button = true;
        TestWidget w(WIDGET_FLAG_ALLOW_EARLY_TOUCH);
        CWidget::m_pInitialTouchWidget[0] = &owner;
        touchDown[0] = true;
        CWidget::m_vecTouchAnchor[0] = CVector2D(10, 10);
        w.m_RectPaddedScreen = CRect(0, 448, 640, 0);
        CHECK(!w.IsTouched(nullptr));
        owner.button = false;
        CHECK(w.IsTouched(nullptr)); // anchor inside
    }

    // Update: rect math at 1280x896 (2x), tap-hold, sliding,
    // pulsate, hold-effect progress.
    ResetState();
    {
        CountingWidget w(WIDGET_FLAG_ALLLOW_SLIDING_TOUCH |
                         WIDGET_FLAG_PULSATE);
        RsGlobal.maximumWidth = 1280;
        RsGlobal.maximumHeight = 896;
        w.m_fExtraPaddingScale = 2.0f;
        w.m_RectPaddedScreen = CRect(0, 896, 1280, 0);
        touchDown[3] = true;
        touchPos[3] = CVector2D(640, 448);
        w.Update();
        CHECK_F(w.m_RectScreen.left, 640 - 64);
        CHECK_F(w.m_RectScreen.top, 448 + 32);
        CHECK_F(w.m_RectScreen.right, 640 + 64);
        CHECK_F(w.m_RectScreen.bottom, 448 - 32);
        CHECK_F(w.m_RectPaddedScreen.left, 640 - 128);
        CHECK(w.m_nTouchIndex == 3);
        CHECK(w.pulsate == 1);
        CHECK(!w.m_bTaphold); // no HID, not initial-touch owner
    }
    ResetState();
    {
        TestWidget w;
        CWidget::m_pInitialTouchWidget[0] = &w;
        CWidget::m_vecTouchAnchor[0] = CVector2D(100, 100);
        touchPos[0] = CVector2D(105, 95);
        w.m_fTapHoldTime = 0.5f;
        CWidget::m_fElapsedTime = 0.25;
        w.Update();
        CHECK(w.m_bTaphold);
        CHECK_F(w.m_fTapHoldTime, 0.75f);
        touchPos[0] = CVector2D(200, 100); // moved away
        w.Update();
        CHECK(!w.m_bTaphold && w.m_fTapHoldTime == 0.0f);
        // Hold effect progress (disabled widget quirk).
        w.CreateHoldEffect("hold", false, CRGBA(255, 0, 0, 255),
                           false);
        CHECK(holdCtorCount >= 1);
        w.m_bTaphold = true;
        w.m_fTapHoldTime = 0.675f; // (0.675-0.3)/0.75 = 0.5
        CWidget::m_fElapsedTime = 0.0;
        touchPos[0] = CVector2D(100, 100);
        w.Update();
        CHECK_F(w.m_pHoldEffect->m_fProgress, 0.5f);
        w.SetEnabled(true);
        w.Update();
        CHECK_F(w.m_pHoldEffect->m_fProgress, 0.0f);
        int dtors = holdDtorCount;
        w.CreateHoldEffect("hold2", true, CRGBA(0, 255, 0, 255),
                           true);
        CHECK(holdDtorCount == dtors + 1); // old one deleted
    }

    // Visualize smoke: rect + circle paths draw and print.
    ResetState();
    {
        TestWidget w;
        w.m_fExtraPaddingScale = 2.0f;
        w.Update();
        int rects = drawRectCount, prints = printCount;
        w.Visualize();
        CHECK(drawRectCount == rects + 3);
        CHECK(printCount == prints + 1);
        TestWidget c(WIDGET_FLAG_CIRCULAR);
        c.m_fExtraPaddingScale = 2.0f;
        int circles = drawCircleCount;
        c.Visualize();
        CHECK(drawCircleCount == circles + 2);
    }

    // ManageAlpha / DecrementFrameCount / gradient / screen rect.
    ResetState();
    {
        TestWidget w;
        w.SetEnabled(true);
        CWidget::m_fElapsedTime = 0.1; // 768*0.1 = 76.8
        w.ManageAlpha();
        CHECK(w.m_Color.a == 76);
        w.m_Color.a = 250;
        w.ManageAlpha();
        CHECK(w.m_Color.a == 255);
        w.SetEnabled(false);
        w.ManageAlpha();
        CHECK(w.m_Color.a == 178);
        w.m_nFrameCount = 2;
        w.SetEnabled(true);
        w.DecrementFrameCount();
        CHECK(w.m_nFrameCount == 1 && w.m_bEnabled);
        w.DecrementFrameCount();
        CHECK(w.m_nFrameCount == 0 && !w.m_bEnabled);
        CRGBA g0 = w.GetGradientColor(0.0f, 200);
        CHECK(g0.r == 255 && g0.g == 0 && g0.a == 200);
        CRGBA g1 = w.GetGradientColor(1.0f, 255);
        CHECK(g1.r == 127 && g1.g == 255);
        RsGlobal.maximumWidth = 1280;
        RsGlobal.maximumHeight = 896;
        w.m_fExtraPaddingScale = 2.0f;
        w.SetScreenRect(CRect(576, 480, 704, 416));
        CHECK_F(w.m_fOriginX, 320.0f);
        CHECK_F(w.m_fOriginY, 224.0f);
        CHECK_F(w.m_fScaleX, 32.0f);
        CHECK_F(w.m_fScaleY, 16.0f);
        // Padded quirk: unscaled scale*padding from pixel centre.
        CHECK_F(w.m_RectPaddedScreen.left, 640 - 64);
        CHECK_F(w.m_RectPaddedScreen.top, 448 + 32);
        CHECK(CWidget::GetScreenWidth() == 1920);
    }

    // UpdateTiming: swipe distance + double clock call.
    ResetState();
    {
        RsGlobal.maximumWidth = 1000;
        CWidget::m_fTime = 50.0;
        timeIndex = 0;
        timeQueue[0] = 50.5;
        timeQueue[1] = 50.75;
        CWidget::UpdateTiming();
        CHECK_F(CWidget::SWIPE_DISTANCE, 15.0f);
        CHECK(CWidget::m_fElapsedTime == 0.5);
        CHECK(CWidget::m_fTime == 50.75);
    }

    // DrawHelpIcon HID gate.
    ResetState();
    {
        TestWidget w(0, HID_MAPPING_ATTACK);
        int before = hidDrawHelpCount;
        w.DrawHelpIcon("x", 0, 0, 0, 0);
        CHECK(hidDrawHelpCount == before);
        hidImplements = true;
        w.DrawHelpIcon("x", 0, 0, 0, 0);
        CHECK(hidDrawHelpCount == before + 1);
    }

    // SetScissor pushes command 31 + 4 uints to the render queue.
    ResetState();
    {
        std::memset(queueBuffer, 0, sizeof(queueBuffer));
        char* cursor = (char*)queueBuffer + 0x800;
        *reinterpret_cast<char**>(queueBuffer + 0x420) = cursor;
        *reinterpret_cast<char**>(queueBuffer + 0x418) = cursor;
        *reinterpret_cast<char**>(queueBuffer + 0x400) =
            (char*)queueBuffer + 0x1000;
        CRect rect(10.9f, 200.0f, 110.0f, 50.5f);
        int process = queueProcessCount;
        CWidget::SetScissor(rect);
        uint32* words = reinterpret_cast<uint32*>(cursor);
        CHECK(words[0] == 31 && words[1] == 10 && words[2] == 50);
        CHECK(words[3] == 99 && words[4] == 149);
        CHECK(*reinterpret_cast<int32*>(queueBuffer + 0x428) == 31);
        CHECK(*reinterpret_cast<char**>(queueBuffer + 0x418) ==
              cursor + 20);
        CHECK(queueProcessCount == process + 1);
    }

    // Destructor unregisters from the statics.
    ResetState();
    {
        TestWidget* w = new TestWidget();
        CWidget::m_pInitialTouchWidget[0] = w;
        CWidget::m_pReleasedWidget[1] = w;
        CWidget::m_pSwipedWidget[2] = w;
        CWidget::m_pPinchZoomWidget = w;
        delete w;
        CHECK(CWidget::m_pInitialTouchWidget[0] == nullptr);
        CHECK(CWidget::m_pReleasedWidget[1] == nullptr);
        CHECK(CWidget::m_pSwipedWidget[2] == nullptr);
        CHECK(CWidget::m_pPinchZoomWidget == nullptr);
    }

    if (failures == 0)
        std::printf("test_widget: all checks passed\n");
    return failures ? 1 : 0;
}
