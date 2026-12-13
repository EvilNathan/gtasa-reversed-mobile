// Host tests for SelectScreen (source/game/HUD/SelectScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_select_screen.cpp source/game/HUD/SelectScreen.cpp
//       -o /tmp/test_select_screen
// Stubs for already-reversed classes (CHID, CWidget, CFont,
// CAudioEngine, CTouchInterface, CAEAudioHardware, MobileMenu)
// are weak; the rest are strong test doubles. No
// libc/std/new/delete/vtable stubs.
#include "../source/game/HUD/SelectScreen.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static bool stubBack, stubDown, stubUp, stubLeft, stubRight;
static bool stubAmazon, stubSCAvailable;
static bool stubImplements[128], stubReleased[128], stubPressed[128];
static bool stubPressedPos[128], stubPressedNeg[128];
static int cntReport, lastReport, cntStat, lastStat, cntPaused;
static int cntEnterSC, cntSetupLayout, cntApplyAudio, cntRetune;
static int32 lastRetune, cntSetHRTF, lastHRTF;
static int cntFontBuffer, cntScissor, cntRenderState, cntPrimitive;
static int cntDrawText, cntDrawSlider, cntOnBack, cntDrawBack;
static int cntMenuScreenDtor;
static double stubTime = 0.0;
static int32 stubScreenHeight = 480;
static std::string lastTextTag;
static int lastAlign, lastFont;
static CVector2D lastTextPos, lastTextSize;
static CRGBA lastTextColour{0, 0, 0, 0};
static float lastSliderFrac;
static GxtChar stubGxt[64];

// ---- globals ---------------------------------------------------------------
struct RsGlobalStub {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStub stubRsGlobal asm("RsGlobal");
int32 stubLastDevice asm("lastDevice");
alignas(16) uint8 stubAudioEngine[0x100] asm("AudioEngine");
alignas(16) uint8 stubAEAudioHardware[0x100] asm("AEAudioHardware");
alignas(16) uint8 stubTheText[0x100] asm("TheText");
RwOpenGLVertex stubMaVertices[8] asm("maVertices");
bool stubInputDialog asm("_ZL18bInputDialogActive");
bool stubSigningOut asm("SigningOutfromApp");
MobileSettingsEntry MobileSettings_settings[MS_MAX]
    asm("_ZN14MobileSettings8settingsE");
WEAK alignas(16) uint8 stubMobileMenu[sizeof(MobileMenu)]
    asm("gMobileMenu");

// ---- MenuScreen / CRGBA (not reversed yet: strong doubles) -----------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}
MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
MenuScreen::~MenuScreen() { cntMenuScreenDtor++; }
void MenuScreen::Update(float) {}
void MenuScreen::Render(int) {}
void MenuScreen::GainedFocus() {}
void MenuScreen::SetPreviousScreen(MenuScreen*) {}
bool MenuScreen::IsFlowScreen() { return false; }
bool MenuScreen::IsPauseScreen() { return false; }
bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
void MenuScreen::OnBack() { cntOnBack++; }
void MenuScreen::DrawBack(bool) { cntDrawBack++; }
bool MenuScreen::IsFlow() { return false; }

// ---- external function doubles ---------------------------------------------
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args

EXT(bool, BackPressed, "_Z11BackPressedv", ()) { return stubBack; }
EXT(bool, DownPressed, "_Z11DownPressedv", ()) { return stubDown; }
EXT(bool, UpPressed, "_Z9UpPressedv", ()) { return stubUp; }
EXT(bool, LeftPressed, "_Z11LeftPressedv", ()) { return stubLeft; }
EXT(bool, RightPressed, "_Z12RightPressedv", ()) { return stubRight; }
EXT(bool, NeedsAmazonDownload, "_Z19NeedsAmazonDownloadv", ()) {
    return stubAmazon;
}
EXT(bool, IsSCCloudAvailable, "_Z18IsSCCloudAvailablev", ()) {
    return stubSCAvailable;
}
EXT(void, AddMenuStat, "_Z11AddMenuStat8MenuStati",
    (int32 stat, int32)) {
    cntStat++;
    lastStat = stat;
}
EXT(void, SetAndroidPaused, "_Z16SetAndroidPausedi", (int32)) {
    cntPaused++;
}
EXT(void, EnterSocialCLub, "_Z15EnterSocialCLubv", ()) { cntEnterSC++; }
EXT(void, MenuApplyAudioSettings, "_Z23Menu_ApplyAudioSettingsv", ()) {
    cntApplyAudio++;
}
EXT(int32, OSScreenGetHeight, "_Z18OS_ScreenGetHeightv", ()) {
    return stubScreenHeight;
}
EXT(double, OSTimeAccurate, "_Z15OS_TimeAccuratev", ()) {
    return stubTime;
}
WEXT(bool, CHIDImplements, "_ZN4CHID10ImplementsE10HIDMapping",
     (int32 m)) {
    return stubImplements[m & 127];
}
WEXT(bool, CHIDIsReleased, "_ZN4CHID10IsReleasedE10HIDMapping",
     (int32 m)) {
    return stubReleased[m & 127];
}
WEXT(bool, CHIDIsPressed, "_ZN4CHID9IsPressedE10HIDMappingPf",
     (int32 m, float*)) {
    return stubPressed[m & 127];
}
WEXT(bool, CHIDIsPressedPositive,
     "_ZN4CHID17IsPressedPositiveE10HIDMapping", (int32 m)) {
    return stubPressedPos[m & 127];
}
WEXT(bool, CHIDIsPressedNegative,
     "_ZN4CHID17IsPressedNegativeE10HIDMapping", (int32 m)) {
    return stubPressedNeg[m & 127];
}
WEXT(void, CTouchInterfaceSetupLayoutObjects,
     "_ZN15CTouchInterface18SetupLayoutObjectsEv", ()) {
    cntSetupLayout++;
}
WEXT(void, CAudioEngineReportFrontendAudioEvent,
     "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     (void*, int32 event, float, float)) {
    cntReport++;
    lastReport = event;
}
WEXT(void, CAudioEngineRetuneRadio, "_ZN12CAudioEngine11RetuneRadioEa",
     (void*, int8 station)) {
    cntRetune++;
    lastRetune = station;
}
WEXT(void, CAEAudioHardwareSetHRTF, "_ZN16CAEAudioHardware7SetHRTFEi",
     (void*, int32 value)) {
    cntSetHRTF++;
    lastHRTF = value;
}
WEXT(void, CFontRenderFontBuffer, "_ZN5CFont16RenderFontBufferEv", ()) {
    cntFontBuffer++;
}
WEXT(void, CWidgetSetScissor, "_ZN7CWidget10SetScissorER5CRect",
     (CRect&)) {
    cntScissor++;
}
EXT(GxtChar*, CTextGet, "_ZN5CText3GetEPKc",
    (void*, const char* tag)) {
    lastTextTag = tag;
    return stubGxt;
}
EXT(void, MenuScreenDrawTextDirect,
    "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
    "9CVector2DS3_bPi",
    (void*, GxtChar*, int32 align, int32 font, CRGBA* colour, bool,
     CVector2D pos, CVector2D size, bool, int32*)) {
    cntDrawText++;
    lastAlign = align;
    lastFont = font;
    lastTextPos = pos;
    lastTextSize = size;
    lastTextColour = *colour;
}
EXT(void, MenuScreenDrawSlider,
    "_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb",
    (void*, CVector2D, CVector2D, float frac, bool, uint8, bool)) {
    cntDrawSlider++;
    lastSliderFrac = frac;
}
EXT(int32, RwRenderStateSet, "_Z16RwRenderStateSet13RwRenderStatePv",
    (int32, void*)) {
    cntRenderState++;
    return 0;
}
EXT(void, RwIm2DRenderPrimitiveBugfix,
    "_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveType"
    "P14RwOpenGLVertexi",
    (int32, RwOpenGLVertex*, int32)) {
    cntPrimitive++;
}

// ---- test fixtures ---------------------------------------------------------
struct TestScreen : SelectScreen {
    using SelectScreen::AddItem;
    using SelectScreen::GetMenuLeft;
    using SelectScreen::GetMenuRight;
    using SelectScreen::items;
    using SelectScreen::LoopSelections;
    using SelectScreen::OnRestoreDefaults;
    using SelectScreen::OnSocialClub;
    using SelectScreen::renderLastAtBottom;
    using SelectScreen::selected;
    using SelectScreen::selectedItem;
    using SelectScreen::titleTag;
    TestScreen(const char* tag, bool back) : SelectScreen(tag, back) {}
};

struct FakeItem : SelectScreen::MenuSelection {
    int handle, deselected, setDefault, renders, deleted;
    float lastAlpha;
    FakeItem(const char* tag)
        : MenuSelection(tag), handle(0), deselected(0), setDefault(0),
          renders(0), deleted(0), lastAlpha(-1.0f) {}
    ~FakeItem() override { deleted++; }
    void HandleInput(SelectScreen*, float) override { handle++; }
    void Deselected() override { deselected++; }
    void SetDefault() override { setDefault++; }
    void Render(SelectScreen*, CVector2D, CVector2D,
                float alpha) override {
        renders++;
        lastAlpha = alpha;
    }
};

static void ResetStubs() {
    stubBack = stubDown = stubUp = stubLeft = stubRight = false;
    stubAmazon = stubSCAvailable = false;
    std::memset(stubImplements, 0, sizeof(stubImplements));
    std::memset(stubReleased, 0, sizeof(stubReleased));
    std::memset(stubPressed, 0, sizeof(stubPressed));
    std::memset(stubPressedPos, 0, sizeof(stubPressedPos));
    std::memset(stubPressedNeg, 0, sizeof(stubPressedNeg));
    cntReport = cntStat = cntPaused = cntEnterSC = 0;
    cntSetupLayout = cntApplyAudio = cntRetune = cntSetHRTF = 0;
    cntFontBuffer = cntScissor = cntRenderState = cntPrimitive = 0;
    cntDrawText = cntDrawSlider = cntOnBack = cntDrawBack = 0;
    stubInputDialog = false;
    stubSigningOut = false;
    stubLastDevice = 0;
    gMobileMenu.pointerMode = false;
    gMobileMenu.pointerState[0] = OSPointerState_0;
    gMobileMenu.pointerCoords[0] = CVector2D(0, 0);
    stubRsGlobal.maximumWidth = 480;
    stubRsGlobal.maximumHeight = 480;
}

int main() {
    ResetStubs();

    // Geometry helpers.
    {
        TestScreen screen("FEH_LOA", true);
        CHECK_F(screen.GetMenuLeft(), 80.0f);
        CHECK_F(screen.GetMenuRight(), 560.0f);
        stubRsGlobal.maximumWidth = 1920;
        stubRsGlobal.maximumHeight = 1080;
        CHECK_F(screen.GetMenuLeft(), 20.0f);  // clamped
        CHECK_F(screen.GetMenuRight(), 630.0f); // clamped
        ResetStubs();
        CHECK(screen.LoopSelections());
        CHECK_F(screen.GetScrollY(), 0.0f);
        CHECK_F(screen.GetStartY(), 70.0f);
        CHECK_F(screen.GetEndY(), 430.0f);
        CHECK(!screen.IsScrolling());
        CRect rect = screen.GetScissorRect();
        CHECK(rect.left == 0 && rect.top == 0 && rect.right == 0 &&
              rect.bottom == 0);
        for (int i = 0; i < 4; i++)
            screen.AddItem(new FakeItem("X"));
        CHECK(screen.items.numEntries == 4);
        CHECK(screen.selected.numEntries == 4);
        CHECK(screen.items.numAlloced == 4);
        CHECK_F(screen.GetYSize(0), 90.0f);
        for (int i = 0; i < 16; i++)
            screen.AddItem(new FakeItem("X"));
        CHECK_F(screen.GetYSize(3), 40.0f); // capped at 9 rows
    }

    // Update: down/up wrap, selected decay, opacity, HandleInput.
    {
        ResetStubs();
        TestScreen screen("T", false);
        FakeItem* a = new FakeItem("A");
        FakeItem* b = new FakeItem("B");
        screen.AddItem(a);
        screen.AddItem(b);
        stubDown = true;
        screen.Update(0.1f);
        CHECK(screen.selectedItem == 1);
        CHECK(cntReport == 1 && lastReport == 3);
        CHECK(b->handle == 1);
        CHECK_F(screen.opacity, 0.5f);
        CHECK_F(screen.selected.dataPtr[1], 0.15f); // +0.2 -0.05
        screen.Update(0.1f);                        // wraps to 0
        CHECK(screen.selectedItem == 0);
        stubDown = false;
        stubUp = true;
        screen.Update(1.0f); // wraps to 1, opacity clamps
        CHECK(screen.selectedItem == 1);
        CHECK_F(screen.opacity, 1.0f);
        CHECK_F(screen.selected.dataPtr[1], 0.4f); // decay clamp
        stubUp = false;
        stubAmazon = true;
        stubDown = true;
        int reports = cntReport;
        screen.Update(0.0f);
        CHECK(cntReport == reports); // suppressed
    }

    // Update: back button returns early.
    {
        ResetStubs();
        TestScreen screen("T", true);
        screen.AddItem(new FakeItem("A"));
        stubBack = true;
        screen.Update(0.1f);
        CHECK(cntOnBack == 1);
        CHECK(lastReport == 2);
        CHECK_F(screen.opacity, 0.0f);
    }

    // Update: pointer hover selects, deselects, state 0 -> 1.
    {
        ResetStubs();
        TestScreen screen("T", false);
        FakeItem* a = new FakeItem("A");
        FakeItem* b = new FakeItem("B");
        screen.AddItem(a);
        screen.AddItem(b);
        gMobileMenu.pointerMode = true;
        gMobileMenu.pointerState[0] = OSPointerState_0;
        // Rows: y 70..250, 250..430; x 80..560.
        gMobileMenu.pointerCoords[0] = CVector2D(100, 300);
        screen.Update(0.0f);
        CHECK(screen.selectedItem == 1);
        CHECK(a->deselected == 1);
        CHECK(gMobileMenu.pointerState[0] == OSPointerState_1);
        gMobileMenu.pointerCoords[0] = CVector2D(100, 100);
        screen.Update(0.0f);
        CHECK(screen.selectedItem == 0);
        CHECK(b->deselected == 1);
        gMobileMenu.pointerCoords[0] = CVector2D(10, 100); // outside
        screen.Update(0.0f);
        CHECK(screen.selectedItem == -1);
        CHECK(a->deselected == 1); // quirk: no Deselected to none
    }

    // Render: title, highlight quad, items, back.
    {
        ResetStubs();
        TestScreen screen("FEH_LOA", true);
        FakeItem* a = new FakeItem("A");
        screen.AddItem(a);
        screen.opacity = 1.0f;
        screen.selected.dataPtr[0] = 0.4f;
        screen.Render(0);
        CHECK(cntDrawText == 1);
        CHECK(lastTextTag == "FEH_LOA");
        CHECK_F(lastTextPos.x, 80.0f);
        CHECK_F(lastTextPos.y, 30.0f);
        CHECK_F(lastTextSize.x, 480.0f);
        CHECK(cntPrimitive == 1 && cntRenderState == 1);
        CHECK(stubMaVertices[0].a == 102); // 0.4 * 255
        CHECK(stubMaVertices[2].a == 50);  // 0.4 * 127
        CHECK_F(stubMaVertices[0].x, 240.0f + (75.0f - 320.0f));
        CHECK(a->renders == 1);
        CHECK_F(a->lastAlpha, 1.0f);
        CHECK(cntFontBuffer == 2 && cntScissor == 2);
        CHECK(cntDrawBack == 1);
    }

    // MenuSelection basics + MOB_SCI title swap.
    {
        ResetStubs();
        SelectScreen::ActionSelection action("MOB_SCI", nullptr, 7);
        CHECK_F(action.GetTextPercent(), 1.0f);
        SelectScreen::SettingSelection probe(MS_HUD);
        CHECK_F(probe.GetTextPercent(), 0.6f);
        CRGBA colour = action.GetColor();
        CHECK(colour.r == 255 && colour.a == 255);
        action.GetTitle();
        CHECK(lastTextTag == "MOB_SCI");
        stubSCAvailable = true;
        action.GetTitle();
        CHECK(lastTextTag == "MOB_SCO");
        TestScreen screen("T", false);
        action.Render(&screen, CVector2D(10, 100), CVector2D(200, 40),
                      1.0f);
        CHECK(lastFont == 2 && lastAlign == 0);
        CHECK_F(lastTextPos.y, 111.0f); // 100+20-8-1
        CHECK_F(lastTextSize.x, 200.0f);
        CHECK_F(lastTextSize.y, 18.0f);
    }

    // ActionSelection input paths.
    {
        ResetStubs();
        static int selectedData;
        auto onSelect = [](SelectScreen*, int32 data) {
            selectedData = data;
        };
        SelectScreen::ActionSelection action("A", onSelect, 42);
        TestScreen screen("T", false);
        gMobileMenu.pointerState[0] = OSPointerState_1;
        action.HandleInput(&screen, 0.0f);
        CHECK(selectedData == 0);
        gMobileMenu.pointerState[0] = OSPointerState_0;
        action.HandleInput(&screen, 0.0f);
        CHECK(selectedData == 42);
        CHECK(lastReport == 1);
        selectedData = 0;
        gMobileMenu.pointerState[0] = OSPointerState_1;
        stubImplements[0x40] = true;
        stubReleased[0x40] = true;
        action.HandleInput(&screen, 0.0f);
        CHECK(selectedData == 42);
    }

    // SettingSelection choice: wrap both ways, apply hooks.
    {
        ResetStubs();
        MobileSettingsEntry& entry = MobileSettings_settings[MS_HRTF];
        entry = MobileSettingsEntry{"HRTF", nullptr, 1, 0, 0, 1, 0, 0};
        SelectScreen::SettingSelection setting(MS_HRTF);
        CHECK(std::strcmp(setting.tag, "HRTF") == 0);
        TestScreen screen("T", false);
        gMobileMenu.pointerState[0] = OSPointerState_1;
        stubRight = true;
        setting.HandleInput(&screen, 0.0f); // 1 -> wraps to 0
        CHECK(entry.value == 0);
        CHECK(cntSetHRTF == 1 && lastHRTF == 0);
        stubRight = false;
        stubLeft = true;
        setting.HandleInput(&screen, 0.0f); // 0 -> wraps to 1
        CHECK(entry.value == 1);
        stubLeft = false;
        setting.SetDefault();
        CHECK(entry.value == 0);
        MobileSettings_settings[MS_TouchLayout].defaultValue = 3;
        SelectScreen::SettingSelection touch(MS_TouchLayout);
        touch.SetDefault();
        CHECK(cntSetupLayout == 1);
        CHECK(MobileSettings_settings[MS_TouchLayout].value == 3);
    }

    // SettingSelection slider: keys, pointer, render.
    {
        ResetStubs();
        MobileSettingsEntry& entry =
            MobileSettings_settings[MS_SFXVolume];
        entry = MobileSettingsEntry{"SFX", nullptr, 5, 5, 0, 10, 0, 1};
        SelectScreen::SettingSelection setting(MS_SFXVolume);
        TestScreen screen("T", false);
        stubImplements[0x3F] = true;
        stubPressed[0x3F] = true;
        setting.HandleInput(&screen, 0.1f); // req 2 -> value +1
        CHECK(entry.value == 6);
        CHECK(cntApplyAudio == 1);
        CHECK(lastReport == 1);
        stubPressed[0x3F] = false;
        setting.Render(&screen, CVector2D(80, 70), CVector2D(470, 40),
                       0.0f);
        CHECK(cntDrawSlider == 1);
        CHECK_F(lastSliderFrac, 0.6f);
        CHECK_F(setting.sliderX1, 80.0f + 470.0f * 0.6f);
        CHECK_F(setting.sliderX2, 550.0f);
        gMobileMenu.pointerMode = true;
        gMobileMenu.pointerState[0] = OSPointerState_2;
        gMobileMenu.pointerCoords[0] =
            CVector2D(setting.sliderX1 + 10.0f, 0);
        setting.HandleInput(&screen, 0.0f);
        CHECK(setting.sliding);
        gMobileMenu.pointerState[0] = static_cast<OSPointerState>(3);
        gMobileMenu.pointerCoords[0] = CVector2D(550.0f, 0);
        setting.HandleInput(&screen, 0.0f);
        CHECK(entry.value == 10);
        gMobileMenu.pointerState[0] = OSPointerState_0;
        int reports = cntReport;
        setting.HandleInput(&screen, 0.0f); // Deselected via pointer
        CHECK(!setting.sliding);
        CHECK(cntReport == reports + 1);
    }

    // SettingSelection choice render + out-of-range guard.
    {
        ResetStubs();
        static const char* values[] = {"OFF", "ON"};
        MobileSettingsEntry& entry = MobileSettings_settings[MS_HUD];
        entry = MobileSettingsEntry{"HUD", values, 1, 1, 0, 1, 0, 0};
        SelectScreen::SettingSelection setting(MS_HUD);
        TestScreen screen("T", false);
        setting.Render(&screen, CVector2D(80, 70), CVector2D(470, 40),
                       0.0f);
        CHECK(lastTextTag == "ON");
        CHECK(lastAlign == 2);
        entry.value = 5;
        int draws = cntDrawText;
        setting.Render(&screen, CVector2D(80, 70), CVector2D(470, 40),
                       0.0f);
        CHECK(cntDrawText == draws + 1); // title only
    }

    // OnRestoreDefaults / OnSocialClub.
    {
        ResetStubs();
        TestScreen screen("FEC_RED", false);
        FakeItem* a = new FakeItem("A");
        screen.AddItem(a);
        TestScreen::OnRestoreDefaults(&screen, 0);
        CHECK(cntStat == 1 && lastStat == 0x1A);
        CHECK(a->setDefault == 1);
        TestScreen other("OTHER", false);
        TestScreen::OnRestoreDefaults(&other, 0);
        CHECK(cntStat == 1);
        TestScreen::OnSocialClub(&screen, 0);
        CHECK(lastStat == 0x16);
        CHECK(cntPaused == 1 && cntEnterSC == 1);
        CHECK(stubSigningOut);
    }

    if (failures == 0)
        std::printf("test_select_screen: all checks passed\n");
    return failures ? 1 : 0;
}
