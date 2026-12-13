// Host tests for KeyboardControlsScreen
// (source/game/HUD/KeyboardControlsScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_keyboard_controls_screen.cpp
//       source/game/HUD/KeyboardControlsScreen.cpp
//       -o /tmp/test_keyboard_controls_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CRGBA, CHID, CFont, CWidget, CSprite2d, CAudioEngine,
// MobileMenu) are weak and come first; the rest are strong
// test doubles. No libc/std/new/delete/vtable/typeinfo stubs.
#include "../source/game/HUD/KeyboardControlsScreen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static bool stubBack, stubDown, stubUp, stubAmazon;
static int32 stubScreenWidth = 640, stubScreenHeight = 480;
static int cntReport, lastReport, cntSelectUpdate, cntSelectRender;
static int cntMenuScreenDtor, cntRemoveTop, cntDrawQuad;
static int cntPrint, cntFontBuffer, cntDrawRect, cntRestoreDefaults;
static int cntSaveMappings, cntFindPlayerPed;
static float stubWheel, stubStringWidth = 10.0f;
static int32 stubPressedKey = -1;    // LIB_KeyboardState == 0
static int32 stubPressedButton = -1; // LIB_PointerGetButton == 0
static int32 stubCoordA, stubCoordB; // LIB_PointerGetCoordinates outs
static int32 stubInputType = 2;
static bool stubImplements[128], stubReleased[128];
static void* stubPed;
static std::vector<std::string> textTags;
static struct DrawCall {
    int align, font;
    CRGBA colour;
    CVector2D pos, size;
    bool wrap;
} drawCalls[32];
static int cntDrawText;
static GxtChar stubGxt[64];
static GxtChar mappingStrings[128][2][4];
static struct ReplaceCall {
    int32 mapping, key, mouse;
    bool negate;
} replaceCalls[32];
static int cntReplace;
static void* lastSetPreviousThis;
static MenuScreen* lastSetPreviousArg;
static CRect lastDrawRect;
static float lastFontScale;

// ---- globals (weak: already-reversed data) ---------------------------------
struct RsGlobalStub {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalStub stubRsGlobal asm("RsGlobal");
WEAK int32 stubLastDevice asm("lastDevice");
WEAK alignas(16) uint8 stubAudioEngine[0x100] asm("AudioEngine");
WEAK alignas(16) uint8 stubTheText[0x100] asm("TheText");
WEAK bool stubInputDialog asm("_ZL18bInputDialogActive");
WEAK alignas(16) uint8 stubMobileMenu[sizeof(MobileMenu)]
    asm("gMobileMenu");
WEAK void* stubCHIDInstance[4] asm("_ZN4CHID11m_pInstanceE");
WEAK int32 stubCHIDIndex asm("_ZN4CHID20currentInstanceIndexE");

// ---- weak stubs for already-reversed symbols -------------------------------
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args

WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() { cntMenuScreenDtor++; }
WEAK void MenuScreen::Update(float) {}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen* prev) {
    lastSetPreviousThis = this;
    lastSetPreviousArg = prev;
}
WEAK bool MenuScreen::IsFlowScreen() { return false; }
WEAK bool MenuScreen::IsPauseScreen() { return false; }
WEAK bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
WEAK void MenuScreen::OnBack() {}
WEAK void MenuScreen::DrawBack(bool) {}
WEAK bool MenuScreen::IsFlow() { return false; }

WEAK SelectScreen::~SelectScreen() {
    for (uint32 i = 0; i < items.numEntries; i++)
        delete items.dataPtr[i];
    std::free(items.dataPtr);
    std::free(selected.dataPtr);
}
WEAK void SelectScreen::AddItem(MenuSelection* item) {
    if (items.numAlloced < items.numEntries + 1) {
        items.numAlloced = items.numEntries + 4;
        items.dataPtr = static_cast<MenuSelection**>(std::realloc(
            items.dataPtr, items.numAlloced * sizeof(MenuSelection*)));
    }
    items.dataPtr[items.numEntries++] = item;
    if (selected.numAlloced < selected.numEntries + 1) {
        selected.numAlloced = selected.numEntries + 4;
        selected.dataPtr = static_cast<float*>(std::realloc(
            selected.dataPtr, selected.numAlloced * sizeof(float)));
    }
    selected.dataPtr[selected.numEntries++] = 0.0f;
}
WEAK void SelectScreen::Update(float) { cntSelectUpdate++; }
WEAK void SelectScreen::Render(int) { cntSelectRender++; }
WEAK float SelectScreen::GetMenuLeft() { return 0.0f; }
WEAK float SelectScreen::GetMenuRight() { return 640.0f; }
WEAK bool SelectScreen::LoopSelections() { return true; }
WEAK float SelectScreen::GetScrollY() { return 0.0f; }
WEAK float SelectScreen::GetStartY() { return 70.0f; }
WEAK float SelectScreen::GetYSize(int) { return 10.0f; }
WEAK float SelectScreen::GetEndY() { return 430.0f; }
WEAK CRect SelectScreen::GetScissorRect() { return CRect(); }
WEAK bool SelectScreen::IsScrolling() { return false; }
WEAK SelectScreen::MenuSelection::~MenuSelection() {}
WEAK void SelectScreen::MenuSelection::Render(SelectScreen*, CVector2D,
                                              CVector2D, float) {}
WEAK float SelectScreen::MenuSelection::GetTextPercent() { return 0.0f; }
WEAK CRGBA SelectScreen::MenuSelection::GetColor() {
    return CRGBA(255, 255, 255, 255);
}
WEAK GxtChar* SelectScreen::MenuSelection::GetTitle() { return stubGxt; }
WEAK void SelectScreen::MenuSelection::SetDefault() {}
WEAK void SelectScreen::MenuSelection::Deselected() {}

WEXT(void, MenuScreenDrawTextDirect,
     "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
     "9CVector2DS3_bPi",
     (void*, GxtChar*, int32 align, int32 font, CRGBA* colour, bool,
      CVector2D pos, CVector2D size, bool wrap, int32*)) {
    if (cntDrawText < 32)
        drawCalls[cntDrawText] = {align, font, *colour, pos, size, wrap};
    cntDrawText++;
}
WEXT(void, MenuScreenDrawQuad,
     "_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA",
     (void*, CVector2D, CVector2D, CRGBA*)) {
    cntDrawQuad++;
}
WEXT(void, MobileMenuRemoveTopScreen,
     "_ZN10MobileMenu15RemoveTopScreenEbb", (void*, bool, bool)) {
    cntRemoveTop++;
}
WEXT(void, CAudioEngineReportFrontendAudioEvent,
     "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     (void*, int32 event, float, float)) {
    cntReport++;
    lastReport = event;
}
WEXT(bool, CHIDImplements, "_ZN4CHID10ImplementsE10HIDMapping",
     (int32 m)) {
    return stubImplements[m & 127];
}
WEXT(bool, CHIDIsReleased, "_ZN4CHID10IsReleasedE10HIDMapping",
     (int32 m)) {
    return stubReleased[m & 127];
}
WEXT(int32, CHIDGetInputType, "_ZN4CHID12GetInputTypeEv", ()) {
    return stubInputType;
}
WEXT(void, CFontSetBackground, "_ZN5CFont13SetBackgroundEhh",
     (uint8, uint8)) {}
WEXT(void, CFontSetOrientation, "_ZN5CFont14SetOrientationEh",
     (uint8)) {}
WEXT(void, CFontSetCentreSize, "_ZN5CFont13SetCentreSizeEf", (float)) {}
WEXT(void, CFontSetProportional, "_ZN5CFont15SetProportionalEh",
     (uint8)) {}
WEXT(void, CFontSetEdge, "_ZN5CFont7SetEdgeEa", (int8)) {}
WEXT(void, CFontSetFontStyle, "_ZN5CFont12SetFontStyleEh", (uint8)) {}
WEXT(void, CFontSetWrapx, "_ZN5CFont8SetWrapxEf", (float)) {}
WEXT(void, CFontSetColor, "_ZN5CFont8SetColorE5CRGBA", (CRGBA*)) {}
WEXT(void, CFontSetDropColor, "_ZN5CFont12SetDropColorE5CRGBA",
     (CRGBA*)) {}
WEXT(void, CFontSetScale, "_ZN5CFont8SetScaleEf", (float scale)) {
    lastFontScale = scale;
}
WEXT(float, CFontGetStringWidth, "_ZN5CFont14GetStringWidthEPthh",
     (GxtChar*, uint8, uint8)) {
    return stubStringWidth;
}
WEXT(float, CFontGetHeight, "_ZN5CFont9GetHeightEb", (bool)) {
    return 20.0f;
}
WEXT(void, CFontPrintString, "_ZN5CFont11PrintStringEffPt",
     (float, float, GxtChar*)) {
    cntPrint++;
}
WEXT(void, CFontRenderFontBuffer, "_ZN5CFont16RenderFontBufferEv", ()) {
    cntFontBuffer++;
}
WEXT(bool, CWidgetIsInsideRect, "_ZN7CWidget12IsInsideRectE9CVector2D5CRect",
     (CVector2D pos, CRect rect)) {
    return pos.x >= rect.left && pos.x <= rect.right &&
           pos.y >= rect.bottom && pos.y <= rect.top;
}
WEXT(void, CSprite2dDrawRect,
     "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_",
     (CRect* rect, CRGBA*, CRGBA*, CRGBA*, CRGBA*)) {
    cntDrawRect++;
    lastDrawRect = *rect;
}

// ---- strong test doubles (not reversed yet) --------------------------------
EXT(bool, BackPressed, "_Z11BackPressedv", ()) { return stubBack; }
EXT(bool, DownPressed, "_Z11DownPressedv", ()) { return stubDown; }
EXT(bool, UpPressed, "_Z9UpPressedv", ()) { return stubUp; }
EXT(bool, NeedsAmazonDownload, "_Z19NeedsAmazonDownloadv", ()) {
    return stubAmazon;
}
EXT(int32, OSScreenGetWidth, "_Z17OS_ScreenGetWidthv", ()) {
    return stubScreenWidth;
}
EXT(int32, OSScreenGetHeight, "_Z18OS_ScreenGetHeightv", ()) {
    return stubScreenHeight;
}
EXT(void*, FindPlayerPed, "_Z13FindPlayerPedi", (int32)) {
    cntFindPlayerPed++;
    return stubPed;
}
EXT(float, LIBPointerGetWheel, "_Z19LIB_PointerGetWheeli", (int32)) {
    return stubWheel;
}
EXT(int32, LIBPointerGetButton, "_Z20LIB_PointerGetButtonii",
    (int32, int32 button)) {
    return button == stubPressedButton ? 0 : 1;
}
EXT(void, LIBPointerGetCoordinates, "_Z25LIB_PointerGetCoordinatesiPiS_Pf",
    (int32, int32* a, int32* b, float*)) {
    *a = stubCoordA;
    *b = stubCoordB;
}
EXT(int32, LIBKeyboardState, "_Z17LIB_KeyboardState13OSKeyboardKey",
    (int32 key)) {
    return key == stubPressedKey ? 0 : 1;
}
EXT(GxtChar*, CTextGet, "_ZN5CText3GetEPKc",
    (void*, const char* tag)) {
    textTags.emplace_back(tag);
    return stubGxt;
}
EXT(GxtChar*, CHIDKeyboardGetMappingString,
     "_ZN12CHIDKeyboard16GetMappingStringE10HIDMappingb",
     (void*, int32 mapping, bool negate)) {
    return mappingStrings[mapping & 127][negate ? 1 : 0];
}
EXT(GxtChar*, CHIDKeyboardGetMappingStringKey,
     "_ZN12CHIDKeyboard16GetMappingStringE13OSKeyboardKey",
     (int32 key)) {
    return mappingStrings[key & 127][0];
}
EXT(void, CHIDKeyboardReplaceMapping,
     "_ZN12CHIDKeyboard14ReplaceMappingE10HIDMapping"
     "13OSKeyboardKeyb12MouseButtons",
     (void*, int32 mapping, int32 key, bool negate, int32 mouse)) {
    if (cntReplace < 32)
        replaceCalls[cntReplace] = {mapping, key, mouse, negate};
    cntReplace++;
}
EXT(void, CHIDKeyboardSaveMappingsToDisk,
     "_ZN12CHIDKeyboard18SaveMappingsToDiskEv", (void*)) {
    cntSaveMappings++;
}
EXT(void, CHIDKeyboardRestoreDefaultMappings,
     "_ZN12CHIDKeyboard22RestoreDefaultMappingsEv", ()) {
    cntRestoreDefaults++;
}

// ---- test fixtures ---------------------------------------------------------
struct TestScreen : KeyboardControlsScreen {
    using SelectScreen::items;
    using SelectScreen::selected;
    using SelectScreen::selectedItem;
    using KeyboardControlsScreen::GetMenuLeft;
    using KeyboardControlsScreen::LoopSelections;
};

static bool WhitelistHas(const MappingStruct& entry, int32 index) {
    for (uint32 i = 0; i < entry.m_Whitelist.numEntries; i++)
        if (entry.m_Whitelist.dataPtr[i] == index)
            return true;
    return false;
}

static void ResetStubs() {
    stubBack = stubDown = stubUp = stubAmazon = false;
    stubWheel = 0.0f;
    stubPressedKey = stubPressedButton = -1;
    stubInputDialog = false;
    gMobileMenu.pointerState[0] = OSPointerState_0;
    gMobileMenu.pointerCoords[0] = CVector2D(0.0f, 0.0f);
    cntReplace = 0;
    cntReport = 0;
}

int main() {
    stubRsGlobal.maximumWidth = 640;
    stubRsGlobal.maximumHeight = 448;
    static uint8 fakeInstance[16];
    static uint8 fakePed[0x600];

    // Ctor on foot (no ped): 22 entries, mode 1.
    ResetStubs();
    stubPed = nullptr;
    cntFindPlayerPed = 0;
    TestScreen screen;
    CHECK(cntFindPlayerPed == 1);
    CHECK(screen.m_nAdjustmentMode == 1);
    CHECK(screen.m_MappingStructs.numEntries == 22);
    CHECK(screen.items.numEntries == 22);
    CHECK(std::strcmp(screen.m_MappingStructs.dataPtr[0].m_szTag,
                      "MOB_KMP") == 0);
    CHECK(screen.m_MappingStructs.dataPtr[0].m_Mapping == 31);
    CHECK(screen.m_MappingStructs.dataPtr[0].m_bNegate);
    CHECK(std::strcmp(screen.m_MappingStructs.dataPtr[21].m_szTag,
                      "MOB_KGI") == 0);
    // Whitelist pairs: camera closer <-> zoom in, phone <-> gang.
    CHECK(WhitelistHas(screen.m_MappingStructs.dataPtr[11], 16));
    CHECK(WhitelistHas(screen.m_MappingStructs.dataPtr[16], 11));
    CHECK(WhitelistHas(screen.m_MappingStructs.dataPtr[18], 20));
    CHECK(WhitelistHas(screen.m_MappingStructs.dataPtr[19], 21));
    CHECK(screen.m_nInitialTouchID == -1);
    CHECK_F(screen.m_RectOnFoot.left, 1000000.0f);

    // Simple virtuals.
    CHECK_F(screen.GetMenuLeft(), 20.0f);
    CHECK(!screen.LoopSelections());
    CHECK_F(screen.GetStartY(), 120.0f);
    CHECK_F(screen.GetEndY(), 410.0f);
    CHECK_F(screen.GetYSize(3), 290.0f / 10.5f);
    screen.m_fScrollY = -5.0f;
    CHECK_F(screen.GetScrollY(), -5.0f);
    stubScreenWidth = 1920;
    stubScreenHeight = 1080;
    CRect scissor = screen.GetScissorRect();
    CHECK_F(scissor.left, 0.0f);
    CHECK_F(scissor.top, 922.5f);
    CHECK_F(scissor.right, 1920.0f);
    CHECK_F(scissor.bottom, 270.0f);
    stubScreenWidth = 640;
    stubScreenHeight = 480;

    // IsScrolling.
    screen.m_fAnchorY = 0.0f;
    CHECK(!screen.IsScrolling());
    screen.m_fAnchorY = 100.0f;
    gMobileMenu.pointerCoords[0].y = 105.0f;
    CHECK(!screen.IsScrolling());
    gMobileMenu.pointerCoords[0].y = 200.0f;
    CHECK(screen.IsScrolling());
    screen.m_fAnchorY = 0.0f;

    // WhitelistAdd: absent mapping is a no-op; duplicates take
    // the last struct (31 -> index 2, 30 -> index 3).
    uint32 before = screen.m_MappingStructs.dataPtr[0]
                        .m_Whitelist.numEntries;
    screen.WhitelistAdd(HID_MAPPING_NITRO, HID_MAPPING_ATTACK);
    CHECK(screen.m_MappingStructs.dataPtr[0].m_Whitelist.numEntries ==
          before);
    screen.WhitelistAdd(HID_MAPPING_PED_MOVE_Y,
                        HID_MAPPING_PED_MOVE_X);
    CHECK(WhitelistHas(screen.m_MappingStructs.dataPtr[2], 3));
    CHECK(WhitelistHas(screen.m_MappingStructs.dataPtr[3], 2));

    // GetMappingFromTag without / with a keyboard instance.
    stubCHIDInstance[0] = nullptr;
    CHECK(screen.GetMappingFromTag("MOB_KAT") ==
          mappingStrings[100][0]);
    stubCHIDInstance[0] = fakeInstance;
    stubInputType = 2;
    CHECK(screen.GetMappingFromTag("mob_kat") ==
          mappingStrings[1][0]);
    CHECK(screen.GetMappingFromTag("MOB_KMP") ==
          mappingStrings[31][1]);
    CHECK(screen.GetMappingFromTag("NOPE") == mappingStrings[100][0]);

    // IsConflictedControl: force entry 2 to collide with 0.
    screen.m_bConflicts = false;
    CHECK(!screen.IsConflictedControl("MOB_KMP"));
    screen.m_MappingStructs.dataPtr[2].m_bNegate = true;
    CHECK(screen.IsConflictedControl("MOB_KMP"));
    CHECK(screen.m_bConflicts);
    screen.m_MappingStructs.dataPtr[2].m_bNegate = false;

    // RemapKey cascade for PHONE (index 18).
    ResetStubs();
    screen.selectedItem = 18;
    stubInputDialog = true;
    cntSaveMappings = 0;
    screen.RemapKey(static_cast<OSKeyboardKey>(30),
                    static_cast<MouseButtons>(-1));
    CHECK(cntReplace == 3);
    CHECK(replaceCalls[0].mapping == 52 && replaceCalls[0].key == 30);
    CHECK(replaceCalls[1].mapping == 33);
    CHECK(replaceCalls[2].mapping == 51);
    CHECK(cntSaveMappings == 1);
    CHECK(!stubInputDialog);
    CHECK(lastReport == 1);
    // No instance: still clears the dialog and reports.
    stubCHIDInstance[0] = nullptr;
    ResetStubs();
    stubInputDialog = true;
    screen.RemapKey(static_cast<OSKeyboardKey>(30),
                    LEFT_MOUSE_BUTTON);
    CHECK(cntReplace == 0);
    CHECK(!stubInputDialog);
    CHECK(cntReport == 1);
    stubCHIDInstance[0] = fakeInstance;

    // OnBack: dialog eats it; otherwise previous screen + pop.
    ResetStubs();
    stubInputDialog = true;
    screen.OnBack();
    CHECK(!stubInputDialog);
    CHECK(cntRemoveTop == 0);
    MenuScreen* stackData[2] = {&screen, &screen};
    auto* stack = reinterpret_cast<OSArray<MenuScreen*>*>(
        reinterpret_cast<uint8*>(&gMobileMenu) + 0x20);
    stack->numAlloced = 2;
    stack->numEntries = 2;
    stack->dataPtr = stackData;
    lastSetPreviousArg = nullptr;
    screen.OnBack();
    CHECK(lastSetPreviousArg == &screen);
    CHECK(cntRemoveTop == 1);
    stack->numEntries = 0;
    stack->dataPtr = nullptr;

    // ManageScrolling: wheel + clamp, autoscroll, drag.
    ResetStubs();
    screen.m_fScrollY = 0.0f;
    stubWheel = -2.0f;
    screen.ManageScrolling(0.1f);
    CHECK_F(screen.m_fScrollY, -2.0f * (290.0f / 10.5f) * 0.5f);
    stubWheel = 100.0f;
    screen.ManageScrolling(0.1f);
    CHECK_F(screen.m_fScrollY, 0.0f); // clamped to <= 0
    stubWheel = -100.0f;
    screen.ManageScrolling(0.1f);
    CHECK_F(screen.m_fScrollY,
            290.0f - (290.0f / 10.5f) * 22.0f); // bottom clamp
    ResetStubs();
    screen.m_fScrollY = 0.0f;
    screen.selectedItem = 10;
    stubDown = true;
    screen.ManageScrolling(0.1f);
    CHECK(screen.m_bAutoScroll);
    CHECK_F(screen.m_fScrollY,
            -(290.0f / 10.5f) * 0.1f * 7.5f);
    // Drag: state 2 inside the scissor sets the anchor, state 3
    // scrolls by the pointer delta.
    ResetStubs();
    screen.m_bAutoScroll = false;
    screen.m_fScrollY = 0.0f;
    gMobileMenu.pointerState[0] = static_cast<OSPointerState>(2);
    gMobileMenu.pointerCoords[0] = CVector2D(0.0f, 200.0f);
    screen.ManageScrolling(0.1f);
    CHECK_F(screen.m_fAnchorY, 200.0f);
    gMobileMenu.pointerState[0] = static_cast<OSPointerState>(3);
    gMobileMenu.pointerCoords[0] = CVector2D(0.0f, 190.0f);
    screen.ManageScrolling(0.1f);
    CHECK_F(screen.m_fScrollY, -10.0f);
    gMobileMenu.pointerState[0] =
        static_cast<OSPointerState>(1);
    screen.ManageScrolling(0.1f);
    CHECK_F(screen.m_fAnchorY, 0.0f);

    // Update help text/opacity on selection change.
    ResetStubs();
    screen.selectedItem = 0;
    std::strcpy(screen.m_szHelpTop, "ABC");
    screen.m_fHelpOpacityTop = 0.5f;
    screen.m_fHelpOpacityBottom = 0.0f;
    screen.m_bConflicts = true;
    screen.m_fConflictedOpacity = 0.0f;
    gMobileMenu.pointerState[0] =
        static_cast<OSPointerState>(1); // not released: early out
    screen.Update(0.1f);
    CHECK(std::strcmp(screen.m_szHelpBottom, "ABC") == 0);
    CHECK(std::strcmp(screen.m_szHelpTop, "MOB_X57") == 0);
    CHECK_F(screen.m_fHelpOpacityTop, 0.3f);
    CHECK_F(screen.m_fHelpOpacityBottom, 0.2f);
    CHECK_F(screen.m_fConflictedOpacity, 0.3f);

    // Update dialog polling: keyboard, mouse, wheel, back.
    ResetStubs();
    screen.selectedItem = 4; // ATTACK, no cascade
    stubInputDialog = true;
    stubPressedKey = 30;
    screen.Update(0.1f);
    CHECK(cntReplace == 1 && replaceCalls[0].key == 30 &&
          replaceCalls[0].mouse == -1);
    ResetStubs();
    stubInputDialog = true;
    stubPressedButton = 1;
    screen.Update(0.1f);
    CHECK(cntReplace == 1 && replaceCalls[0].key == 100 &&
          replaceCalls[0].mouse == 1);
    ResetStubs();
    stubInputDialog = true;
    stubWheel = -1.0f;
    screen.Update(0.1f);
    CHECK(cntReplace == 1 && replaceCalls[0].mouse == 4);
    ResetStubs();
    stubInputDialog = true;
    stubBack = true;
    screen.Update(0.1f);
    CHECK(cntReplace == 0);
    CHECK(!stubInputDialog);
    CHECK(lastReport == 2);

    // Update tab press/release: switch to vehicle, then restore.
    ResetStubs();
    screen.m_RectOnFoot = CRect(0.0f, 100.0f, 100.0f, 50.0f);
    screen.m_RectInCar = CRect(200.0f, 100.0f, 300.0f, 50.0f);
    screen.m_RectRestoreDefaults =
        CRect(0.0f, 200.0f, 100.0f, 150.0f);
    screen.m_nAdjustmentMode = 1;
    stubCoordA = 75;  // y (first out-param)
    stubCoordB = 250; // x (second out-param)
    gMobileMenu.pointerState[0] = static_cast<OSPointerState>(2);
    screen.Update(0.1f);
    CHECK(screen.m_nInitialTouchID == 1);
    gMobileMenu.pointerState[0] = OSPointerState_0;
    screen.m_fScrollY = -50.0f;
    screen.Update(0.1f);
    CHECK(screen.m_nAdjustmentMode == 2);
    CHECK(screen.m_MappingStructs.numEntries == 30);
    CHECK_F(screen.m_fScrollY, 0.0f);
    CHECK(lastReport == 3);
    // Restore defaults release.
    ResetStubs();
    screen.m_RectRestoreDefaults =
        CRect(0.0f, 200.0f, 100.0f, 150.0f);
    screen.m_nInitialTouchID = 2;
    stubCoordA = 175;
    stubCoordB = 50;
    cntRestoreDefaults = 0;
    cntSaveMappings = 0;
    screen.Update(0.1f);
    CHECK(cntRestoreDefaults == 1);
    CHECK(cntSaveMappings == 1);
    CHECK(lastReport == 1);

    // Render: tab rects, help draws, dialog overlay.
    ResetStubs();
    screen.opacity = 1.0f;
    screen.m_nAdjustmentMode = 1;
    cntDrawText = 0;
    cntPrint = 0;
    cntDrawQuad = 0;
    textTags.clear();
    screen.Render(0);
    CHECK_F(screen.m_RectOnFoot.left, 103.0f);
    CHECK_F(screen.m_RectOnFoot.top, 88.0f);
    CHECK_F(screen.m_RectOnFoot.right, 313.0f);
    CHECK_F(screen.m_RectOnFoot.bottom, 52.0f);
    CHECK_F(screen.m_RectInCar.left, 327.0f);
    CHECK_F(screen.m_RectRestoreDefaults.left, 215.0f);
    CHECK_F(lastDrawRect.left, 103.0f); // on-foot tab highlighted
    CHECK(cntDrawText == 3);
    CHECK(cntPrint == 3);
    CHECK(!screen.m_bConflicts);
    stubInputDialog = true;
    cntDrawText = 0;
    screen.Render(0);
    CHECK(cntDrawQuad == 1);
    CHECK(cntDrawText == 5);
    stubInputDialog = false;

    // Nested selection render/handle input.
    ResetStubs();
    screen.DoOnFootMappings();
    auto* item = static_cast<
        KeyboardControlsScreen::KeyboardMappingSelection*>(
        screen.items.dataPtr[4]);
    cntDrawText = 0;
    item->Render(&screen, CVector2D(0.0f, 100.0f),
                 CVector2D(0.0f, 20.0f), 0.5f);
    CHECK(cntDrawText == 2);
    CHECK_F(drawCalls[0].pos.x, 20.0f);
    CHECK_F(drawCalls[0].pos.y, 101.5f);
    CHECK_F(drawCalls[1].pos.x, 345.0f);
    CHECK(drawCalls[1].align == 2);
    // Conflict: same mapping+negate as another entry.
    screen.m_MappingStructs.dataPtr[5].m_Mapping =
        screen.m_MappingStructs.dataPtr[4].m_Mapping;
    screen.m_MappingStructs.dataPtr[5].m_bNegate =
        screen.m_MappingStructs.dataPtr[4].m_bNegate;
    cntDrawText = 0;
    item->Render(&screen, CVector2D(0.0f, 100.0f),
                 CVector2D(0.0f, 20.0f), 0.5f);
    CHECK(cntDrawText == 3);
    CHECK_F(drawCalls[0].pos.x, 35.0f);
    CHECK(drawCalls[1].colour.r == 255 && drawCalls[1].colour.g == 0);
    // HandleInput: menu-accept release, pointer gate, tap.
    static int onSelectCount;
    onSelectCount = 0;
    KeyboardControlsScreen::KeyboardMappingSelection selection(
        "MOB_KAT",
        [](SelectScreen*, int32) { onSelectCount++; }, 7);
    stubImplements[64] = true;
    stubReleased[64] = true;
    gMobileMenu.pointerState[0] = static_cast<OSPointerState>(2);
    selection.HandleInput(&screen, 0.1f);
    CHECK(onSelectCount == 1);
    stubReleased[64] = false;
    selection.HandleInput(&screen, 0.1f);
    CHECK(onSelectCount == 1); // pointer not released
    gMobileMenu.pointerState[0] = OSPointerState_0;
    selection.HandleInput(&screen, 0.1f);
    CHECK(onSelectCount == 2);

    // Ctor in vehicle (ped field == 50, ped fetched twice).
    ResetStubs();
    std::memset(fakePed, 0, sizeof(fakePed));
    *reinterpret_cast<int32*>(fakePed + 0x54C) = 50;
    stubPed = fakePed;
    cntFindPlayerPed = 0;
    {
        TestScreen vehicle;
        CHECK(cntFindPlayerPed == 2);
        CHECK(vehicle.m_nAdjustmentMode == 2);
        CHECK(vehicle.m_MappingStructs.numEntries == 30);
        CHECK(std::strcmp(vehicle.m_MappingStructs.dataPtr[0].m_szTag,
                          "MOB_KAC") == 0);
        // Vehicle whitelist: look-right has two partners.
        CHECK(WhitelistHas(vehicle.m_MappingStructs.dataPtr[13], 19));
        CHECK(WhitelistHas(vehicle.m_MappingStructs.dataPtr[13], 25));
        // STEER_X negate remap cascades to STEER_LEFT.
        vehicle.selectedItem = 1;
        cntReplace = 0;
        vehicle.RemapKey(static_cast<OSKeyboardKey>(28),
                         static_cast<MouseButtons>(-1));
        CHECK(cntReplace == 2);
        CHECK(replaceCalls[0].mapping == 24 &&
              replaceCalls[0].negate);
        CHECK(replaceCalls[1].mapping == 26 &&
              !replaceCalls[1].negate);
    }
    stubPed = nullptr;

    if (failures == 0)
        std::printf("all keyboard controls screen tests passed\n");
    return failures ? 1 : 0;
}
