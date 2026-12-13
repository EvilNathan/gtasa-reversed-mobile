// Host tests for CWidgetList (reversed, not device-verified).
// Stubs for symbols already reversed in the repo are weak; no
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/Core/Pad.h"
#include "../source/game/HUD/WidgetList.h"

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
static int32 g_inputType;
static bool g_menuDown, g_menuUp, g_pressedPos, g_pressedNeg;
static bool g_baseReleased, g_baseSwipeLeft, g_baseSwipeRight;
static bool g_inside, g_touchDown, g_cheatMenu;
static bool g_key79, g_key80;
static CVector2D g_touchPos;
static int g_baseUpdateCount, g_manageAlphaCount, g_scissorCount;
static int g_drawRectCount, g_drawRect4Count;
static CRGBA g_lastRectColour{0, 0, 0, 0};
static CRGBA g_lastRect4Left{0, 0, 0, 0};
static CRGBA g_lastRect4Right{0, 0, 0, 0};
static CRect g_lastScissor;
static float g_stringWidth = 100.0f, g_fontScale;
static bool g_textNull;
static uint16 g_textBuffer[64];

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
WEAK void CSprite2d::DrawRect(CRect const&, CRGBA const& colour) {
    g_drawRectCount++;
    g_lastRectColour = colour;
}

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos, uint32,
                      HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255), m_bEnabled(true),
      m_bCachedEnabled(true), m_nTouchIndex(0), m_nFrameCount(0),
      m_nFlags(0), m_fUserData(0.0f), m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK void CWidget::SetScissor(CRect& rect) {
    g_scissorCount++;
    g_lastScissor = rect;
}
WEAK bool CWidget::CoordsAreInsideWidget(CVector2D const&, bool) {
    return g_inside;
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
WEAK bool CWidget::IsReleased(CVector2D*) { return g_baseReleased; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return g_baseSwipeLeft; }
WEAK bool CWidget::IsSwipedRight() { return g_baseSwipeRight; }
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
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32, char*,
                                  char*) {}
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::Visualize() {}
WEAK CWidget* CWidget::m_pInitialTouchWidget[4];
WEAK CVector2D CWidget::m_vecTouchAnchor[4];
WEAK double CWidget::m_fTime;
WEAK double CWidget::m_fElapsedTime;

WEAK CVector2D CTouchInterface::GetTouchPosition(int32) {
    return g_touchPos;
}
WEAK bool CTouchInterface::IsTouchDown(int32) { return g_touchDown; }
WEAK bool CHID::IsReleased(HIDMapping mapping) {
    return mapping == HID_MAPPING_MENU_DOWN ? g_menuDown
           : mapping == HID_MAPPING_MENU_UP ? g_menuUp
                                            : false;
}
WEAK void CFont::SetScale(float scale) { g_fontScale = scale; }
WEAK void AsciiToGxtChar(char const* ascii, uint16* gxt) {
    int i = 0;
    while (ascii[i]) {
        gxt[i] = (uint8)ascii[i];
        i++;
    }
    gxt[i] = 0;
}

alignas(CPad) static unsigned char g_padStorage[sizeof(CPad)];
WEAK CPad* CPad::GetPad(int32) {
    return reinterpret_cast<CPad*>(g_padStorage);
}
WEAK CMouseControllerState CPad::NewMouseControllerState;

// ---- weak stubs: external asm-labelled symbols --------------------
WEAK int32 HIDGetInputTypeStub() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 HIDGetInputTypeStub() { return g_inputType; }
WEAK bool HIDPosStub(HIDMapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
WEAK bool HIDPosStub(HIDMapping) { return g_pressedPos; }
WEAK bool HIDNegStub(HIDMapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
WEAK bool HIDNegStub(HIDMapping) { return g_pressedNeg; }
WEAK bool KeyboardPressedStub(int32 key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
WEAK bool KeyboardPressedStub(int32 key) {
    return key == 79 ? g_key79 : key == 80 ? g_key80 : false;
}
WEAK bool IsCheatMenuOpenStub() asm("_Z15IsCheatMenuOpenv");
WEAK bool IsCheatMenuOpenStub() { return g_cheatMenu; }
WEAK float FontWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontWidthStub(uint16*, uint8, uint8) {
    return g_stringWidth;
}
WEAK void DrawRect4Stub(CRect const&, CRGBA const&, CRGBA const&,
                        CRGBA const&, CRGBA const&)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const&, CRGBA const& c1, CRGBA const& c2,
                        CRGBA const&, CRGBA const&) {
    g_drawRect4Count++;
    if (g_drawRect4Count == 1) {
        g_lastRect4Left = c1;
        g_lastRect4Right = c2;
    }
}
WEAK char TheTextStub asm("TheText");
WEAK uint16* TextGetStub(void*, char const*) asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const*) {
    return g_textNull ? nullptr : g_textBuffer;
}
struct RsGlobalStub {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalStub RsGlobalStubStorage asm("RsGlobal");

// ---- concrete subclass (CWidgetList itself is abstract) -----------
class TestList : public CWidgetList {
public:
    TestList(char const** entries, int32 numEntries, bool alphabetize,
             bool localize, bool showNumbers)
        : CWidgetList("tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f),
                      entries, numEntries, alphabetize, localize,
                      showNumbers) {}
    char const* GetName() override { return "test"; }
};

static void ResetControls() {
    g_inputType = 0;
    g_menuDown = g_menuUp = g_pressedPos = g_pressedNeg = false;
    g_baseReleased = g_baseSwipeLeft = g_baseSwipeRight = false;
    g_inside = g_touchDown = g_cheatMenu = false;
    g_key79 = g_key80 = false;
    g_touchPos = CVector2D(0.0f, 0.0f);
    CWidget::m_fTime = 100.0;
    CWidget::m_fElapsedTime = 0.0;
    CWidget::m_pInitialTouchWidget[0] = nullptr;
    CPad::NewMouseControllerState.m_fWheelMoved = 0.0f;
    std::memset(g_padStorage, 0, sizeof(g_padStorage));
}

int main() {
    RsGlobalStubStorage.maximumWidth = 640;
    RsGlobalStubStorage.maximumHeight = 448;
    ResetControls();

    // Ctor, alphabetized.
    char const* entries[] = {"banana", "Apple", "cherry"};
    TestList* list = new TestList(entries, 3, true, true, true);
    CHECK(list->m_nEntries == 3);
    CHECK(std::strcmp(list->m_ItemData[0].m_szItemName, "Apple") == 0);
    CHECK(std::strcmp(list->m_ItemData[1].m_szItemName, "banana") == 0);
    CHECK(std::strcmp(list->m_ItemData[2].m_szItemName, "cherry") == 0);
    CHECK(std::strcmp(list->m_ItemData[0].m_szItemPrice, "0") == 0);
    CHECK_F(list->m_ItemData[0].m_RectUVs.top, 1.0f);
    CHECK(list->m_bLocalize && list->m_bShowNumbers);
    CHECK(!list->m_bAlwaysHasSelection && !list->m_bScrolling);
    CHECK(list->m_nSelectedItem == -1 && list->m_nEquippedItem == -1);
    CHECK_F(list->m_fRowHeight, 15.0f);
    CHECK(list->m_ColorBorder.r == 255 && list->m_ColorBorder.a == 255);
    CHECK(list->m_ColorSelectedItemLeft.r == 192);
    CHECK(list->m_ColorEvenItem.r == 255 &&
          list->m_ColorEvenItem.a == 192);
    CHECK(list->m_ColorOddItem.r == 192);
    CHECK(list->m_ColorEquippedItem.a == 255);
    CHECK_F(list->m_RectClient.left, 1000000.0f);

    // Sort comparator quirk: equal -> -1, never 0.
    CHECK(CWidgetList::AlphabetizeSort("a", "a") == -1);
    CHECK(CWidgetList::AlphabetizeSort("a", "b") == -1);
    CHECK(CWidgetList::AlphabetizeSort("b", "a") == 1);

    // AddItem / selection accessors.
    list->AddItem("date", "$5");
    list->AddItem(nullptr, nullptr);
    CHECK(list->m_nEntries == 5);
    CHECK(std::strcmp(list->m_ItemData[3].m_szItemPrice, "$5") == 0);
    CHECK(std::strcmp(list->m_ItemData[4].m_szItemName, "0") == 0);
    char buffer[128] = "";
    CHECK(list->GetSelectedEntry(buffer) == -1 && buffer[0] == '\0');
    list->SetWidgetValue(2.9f);
    CHECK(list->m_nSelectedItem == 2);
    CHECK_F(list->GetWidgetValue(), 2.0f);
    CHECK(list->GetSelectedEntry(buffer) == 2);
    CHECK(std::strcmp(buffer, "cherry") == 0);
    CHECK(list->GetSelectedEntry(nullptr) == 2);
    list->SetEquippedItem(1);
    CHECK(list->m_nEquippedItem == 1);

    // IsReleased / swipes.
    g_baseReleased = true;
    CHECK(list->IsReleased(nullptr));
    list->m_nSelectedItem = -1;
    CHECK(!list->IsReleased(nullptr));
    g_baseSwipeLeft = true;
    g_inside = false;
    CHECK(list->IsSwipedLeft() && list->IsSwiped());
    g_inside = true;
    CHECK(!list->IsSwipedLeft() && !list->IsSwiped());
    g_baseSwipeLeft = false;
    g_baseSwipeRight = true;
    g_inside = false;
    CHECK(list->IsSwipedRight() && list->IsSwiped());
    ResetControls();

    // Geometry for alpha / touch / draw.
    list->m_nEntries = 3;
    list->m_fRowHeight = 10.0f;
    list->m_RectScreen = CRect(0.0f, 100.0f, 200.0f, 0.0f);
    list->m_RectClient = CRect(2.0f, 30.0f, 198.0f, 0.0f);
    CHECK_F(list->GetAlphaAtIndex(1), 1.0f);
    list->m_RectClient.bottom = -5.0f;
    CHECK_F(list->GetAlphaAtIndex(0), 0.5f);
    list->m_RectClient.bottom = 95.0f;
    CHECK_F(list->GetAlphaAtIndex(0), 0.5f);
    list->m_RectClient.bottom = 0.0f;

    CWidget::m_vecTouchAnchor[0] = CVector2D(50.0f, 15.0f);
    g_touchPos = CVector2D(50.0f, 15.0f);
    list->m_bScrolling = true;
    list->OnInitialTouch();
    CHECK(list->m_nSelectedItem == 1);
    CHECK_F(list->m_fLastTouchPositionY, 15.0f);
    CHECK(!list->m_bScrolling);
    CWidget::m_vecTouchAnchor[0] = CVector2D(500.0f, 15.0f);
    list->OnInitialTouch();
    CHECK(list->m_nSelectedItem == 1); // outside x: unchanged

    // Draw: border + equipped fill + 3 gradient rows.
    list->m_RectScissor = list->m_RectScreen;
    list->m_nSelectedItem = 1;
    list->m_nEquippedItem = 2;
    g_drawRectCount = g_drawRect4Count = g_scissorCount = 0;
    list->Draw();
    CHECK(g_drawRectCount == 2);
    CHECK(g_drawRect4Count == 3);
    CHECK(g_scissorCount == 3);
    CHECK_F(g_lastScissor.left, 0.0f); // cleared at the end
    CHECK(g_lastRect4Left.r == 255 && g_lastRect4Left.a == 192);
    CHECK(g_lastRect4Right.a == 192); // even row: left == right
    list->Visualize();
    CHECK(g_drawRectCount == 3 && g_lastRectColour.a == 128);

    // ShrinkTextToFit (localize on, then missing string).
    list->m_fTextScale = 2.0f;
    g_stringWidth = 100.0f;
    g_textNull = false;
    list->ShrinkTextToFit(50.0f);
    CHECK_F(list->m_fTextScale, 0.25f); // shrunk once per entry
    CHECK_F(g_fontScale, 0.25f);
    g_textNull = true;
    list->ShrinkTextToFit(50.0f);
    CHECK_F(list->m_fTextScale, 0.25f);
    list->m_bLocalize = false;
    g_textNull = false;
    list->ShrinkTextToFit(200.0f);
    CHECK_F(list->m_fTextScale, 0.25f);

    // Update: joystick input selects, client rect, menu wrap.
    ResetControls();
    g_inputType = 1;
    list->m_nSelectedItem = -1;
    list->m_fScroll = 0.0f;
    list->m_fScrollVelocity = 0.0f;
    int const baseBefore = g_baseUpdateCount;
    list->Update();
    CHECK(list->m_nSelectedItem == 0);
    CHECK(g_baseUpdateCount == baseBefore + 1);
    CHECK_F(list->m_RectClient.left, 2.0f);
    CHECK_F(list->m_RectClient.bottom, 2.0f);
    CHECK_F(list->m_RectClient.top, 32.0f);
    CHECK_F(list->m_RectClient.right, 198.0f);
    g_menuDown = true;
    list->Update();
    CHECK(list->m_nSelectedItem == 1);
    list->Update();
    CHECK(list->m_nSelectedItem == 2);
    list->Update(); // wraps
    CHECK(list->m_nSelectedItem == 0);
    CHECK_F(list->m_fScroll, 0.0f);
    g_menuDown = false;
    g_menuUp = true;
    list->Update(); // wraps to last, scroll to max (0 here)
    CHECK(list->m_nSelectedItem == 2);
    g_menuUp = false;

    // Held stick repeats only after 0.25s.
    list->m_nSelectedItem = 0;
    list->m_fLastPressTime = 100.0f;
    g_pressedPos = true;
    CWidget::m_fTime = 100.1;
    list->Update();
    CHECK(list->m_nSelectedItem == 0);
    CWidget::m_fTime = 100.3;
    list->Update();
    CHECK(list->m_nSelectedItem == 1);
    ResetControls();

    // Touch scrolling.
    list->m_nEntries = 30;
    list->m_nSelectedItem = 1;
    list->m_fScroll = 0.0f;
    list->m_fLastTouchPositionY = 50.0f;
    list->m_bScrolling = false;
    g_touchDown = true;
    CWidget::m_pInitialTouchWidget[0] = list;
    g_touchPos = CVector2D(50.0f, 40.0f); // delta -10 > 1% of 448
    list->Update();
    CHECK(list->m_bScrolling);
    CHECK(list->m_nSelectedItem == -1);
    CHECK_F(list->m_fScroll, 0.0f); // first move only arms scrolling
    g_touchPos = CVector2D(50.0f, 30.0f);
    list->Update();
    CHECK_F(list->m_fScroll, 10.0f);
    ResetControls();

    // Mouse wheel + keyboard scroll, velocity decay and clamp.
    list->m_nEntries = 30;
    list->m_fScroll = 100.0f;
    list->m_fScrollVelocity = 0.0f;
    CPad::NewMouseControllerState.m_fWheelMoved = -120.0f;
    list->Update();
    CHECK_F(list->m_fScrollVelocity, 100.0f); // rowH * 10
    ResetControls();
    list->m_fScrollVelocity = 0.0f;
    g_key79 = true;
    list->Update();
    CHECK_F(list->m_fScroll, 50.0f); // -half height
    g_key79 = false;
    g_key80 = true;
    list->Update();
    CHECK_F(list->m_fScroll, 100.0f);
    ResetControls();
    list->m_fScrollVelocity = 10000.0f;
    CWidget::m_fElapsedTime = 1.0;
    list->Update(); // clamped to rowH*50, decayed to 150
    CHECK_F(list->m_fScroll, 204.0f); // clamped to maxScroll
    CHECK_F(list->m_fScrollVelocity, 0.0f); // zeroed at the clamp
    ResetControls();
    delete list;

    // Ctor without alphabetize: null entry, entry clamp.
    char const* plain[] = {nullptr, "x"};
    TestList* list2 = new TestList(plain, 2, false, false, false);
    CHECK(std::strcmp(list2->m_ItemData[0].m_szItemName, "0") == 0);
    CHECK(!list2->m_bLocalize && !list2->m_bShowNumbers);
    delete list2;
    static char const* many[300];
    for (int i = 0; i < 300; i++)
        many[i] = "x";
    TestList* list3 = new TestList(many, 300, false, false, false);
    CHECK(list3->m_nEntries == 256);
    delete list3;

    if (failures == 0)
        std::printf("test_widget_list: all checks passed\n");
    return failures ? 1 : 0;
}
