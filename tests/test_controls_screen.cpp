// Host tests for ControlsScreen
// (source/game/HUD/ControlsScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_controls_screen.cpp
//       source/game/HUD/ControlsScreen.cpp
//       -o /tmp/test_controls_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CharSelectScreen, CHID::GetInputType, CAdjustableHUD::Toggle,
// KeyboardControlsScreen ctor, MobileMenu::ProcessPending,
// CRGBA, gMobileMenu, MobileSettings::settings) are weak,
// out-of-line and come first. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/HUD/ControlsScreen.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::string log_;
static const char* lastCharTitle;
static bool lastCharBack;
static int cntToggle, cntProcessPending, cntKeyboardCtor;
static int cntSelectRestore, cntSetPrevious;
static MenuScreen* lastSetPreviousThis;
static MenuScreen* lastSetPreviousArg;
static void* lastKeyboardThis;
// CHID::GetInputType script: successive calls pop the queue
// (last value repeats), so the ctor's re-calls are observable.
static int32 inputQueue[8];
static int inputQueueLen, inputCalls;

struct StubScreen : MenuScreen {
    StubScreen() : MenuScreen(true) {}
    void Render(int) override {}
    void SetPreviousScreen(MenuScreen* prev) override {
        cntSetPrevious++;
        lastSetPreviousThis = this;
        lastSetPreviousArg = prev;
        log_ += "setprev;";
    }
};

// ---- globals (weak: already-reversed data) ---------------------------------
WEAK alignas(16) uint8 stubMobileMenu[sizeof(MobileMenu)]
    asm("gMobileMenu");
WEAK MobileSettingsEntry stubSettings[MS_MAX]
    asm("_ZN14MobileSettings8settingsE");

// gMobileMenu overlay (offsets TERAMATI, as in the .cpp).
struct RawMobileMenuStack {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;    // 0x20
    uint32 stackNumEntries;    // 0x24
    MenuScreen** stackData;    // 0x28
    MenuScreen* pendingScreen; // 0x30
};
static RawMobileMenuStack& Menu() {
    return *reinterpret_cast<RawMobileMenuStack*>(&gMobileMenu);
}

// ---- weak stubs for already-reversed symbols -------------------------------
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args

WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() {}
WEAK void MenuScreen::Update(float) {}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen*) {}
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
WEAK void SelectScreen::OnRestoreDefaults(SelectScreen*, int32) {
    cntSelectRestore++;
}
WEAK void SelectScreen::Update(float) {}
WEAK void SelectScreen::Render(int) {}
WEAK float SelectScreen::GetMenuLeft() { return 20.0f; }
WEAK float SelectScreen::GetMenuRight() { return 620.0f; }
WEAK bool SelectScreen::LoopSelections() { return true; }
WEAK float SelectScreen::GetScrollY() { return 0.0f; }
WEAK float SelectScreen::GetStartY() { return 70.0f; }
WEAK float SelectScreen::GetYSize(int) { return 40.0f; }
WEAK float SelectScreen::GetEndY() { return 430.0f; }
WEAK CRect SelectScreen::GetScissorRect() { return CRect(0, 0, 0, 0); }
WEAK bool SelectScreen::IsScrolling() { return false; }
WEAK SelectScreen::MenuSelection::~MenuSelection() {}
WEAK void SelectScreen::MenuSelection::Render(SelectScreen*, CVector2D,
                                              CVector2D, float) {}
WEAK float SelectScreen::MenuSelection::GetTextPercent() { return 0.0f; }
WEAK CRGBA SelectScreen::MenuSelection::GetColor() {
    return CRGBA(255, 255, 255, 255);
}
WEAK GxtChar* SelectScreen::MenuSelection::GetTitle() { return nullptr; }
WEAK void SelectScreen::MenuSelection::SetDefault() {}
WEAK void SelectScreen::MenuSelection::Deselected() {}
WEAK void SelectScreen::ActionSelection::HandleInput(SelectScreen*,
                                                     float) {}
WEAK float SelectScreen::ActionSelection::GetTextPercent() {
    return 0.0f;
}
WEAK void SelectScreen::SettingSelection::Render(SelectScreen*,
                                                 CVector2D, CVector2D,
                                                 float) {}
WEAK void SelectScreen::SettingSelection::HandleInput(SelectScreen*,
                                                      float) {}
WEAK void SelectScreen::SettingSelection::SetDefault() {}
WEAK void SelectScreen::SettingSelection::Deselected() {}

WEAK CharSelectScreen::CharSelectScreen(const char* title, bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(5.0f), panelFlip(0) {
    lastCharTitle = title;
    lastCharBack = withBack;
}
WEAK CharSelectScreen::~CharSelectScreen() {}
WEAK void CharSelectScreen::Update(float) {}
WEAK void CharSelectScreen::Render(int) {}
WEAK float CharSelectScreen::GetMenuLeft() { return 245.0f; }

WEXT(int32, CHIDGetInputType, "_ZN4CHID12GetInputTypeEv", ()) {
    int32 v = inputQueue[inputCalls < inputQueueLen
                             ? inputCalls
                             : inputQueueLen - 1];
    inputCalls++;
    return v;
}
WEXT(void, CAdjustableHUDToggle, "_ZN14CAdjustableHUD6ToggleEv", ()) {
    cntToggle++;
    log_ += "toggle;";
}
WEXT(void, KeyboardControlsScreenCtor,
     "_ZN22KeyboardControlsScreenC2Ev", (void* self)) {
    cntKeyboardCtor++;
    lastKeyboardThis = self;
    log_ += "kbctor;";
    // Make the raw 0x2B0 allocation a valid MenuScreen so the
    // virtual SetPreviousScreen call in OnKeyboardControls
    // lands in the recording override.
    new (self) StubScreen();
}
WEXT(void, MobileMenuProcessPending,
     "_ZN10MobileMenu14ProcessPendingEv", (void*)) {
    cntProcessPending++;
    log_ += "process;";
}

// ---- probe -----------------------------------------------------------------
struct Probe : ControlsScreen {
    const char* Title() { return titleTag; }
    bool HasBack() { return hasBack; }
    bool RenderLast() { return renderLastAtBottom; }
    uint32 NumItems() { return items.numEntries; }
    MenuSelection* Item(uint32 i) { return items.dataPtr[i]; }
};

static void SetInput(const int32* vals, int n) {
    for (int i = 0; i < n; i++)
        inputQueue[i] = vals[i];
    inputQueueLen = n;
    inputCalls = 0;
}

// Item layout check: action, 4 settings, optional pair,
// MS_HRTF, MOB_RTD action. pairA/pairB < 0 = no pair.
static void CheckItems(Probe& p, const char* firstTag,
                       void (*firstCb)(SelectScreen*, int32),
                       int32 pairA, int32 pairB) {
    const int32 head[] = {MS_TouchLayout, MS_SteerType,
                          MS_Accelerometer, MS_InvertLook};
    uint32 n = pairA >= 0 ? 9 : 7;
    CHECK(p.NumItems() == n);
    if (p.NumItems() != n)
        return;
    auto* first =
        dynamic_cast<SelectScreen::ActionSelection*>(p.Item(0));
    CHECK(first != nullptr);
    if (first) {
        CHECK(std::strcmp(first->tag, firstTag) == 0);
        CHECK(first->OnSelect == firstCb);
        CHECK(first->data == 0);
    }
    for (uint32 i = 0; i < 4; i++) {
        auto* s = dynamic_cast<SelectScreen::SettingSelection*>(
            p.Item(1 + i));
        CHECK(s != nullptr);
        if (s) {
            CHECK(s->forSetting == head[i]);
            CHECK(s->tag == stubSettings[head[i]].name);
            CHECK(s->curMoveReq == 0.0f && !s->sliding);
        }
    }
    uint32 at = 5;
    if (pairA >= 0) {
        const int32 pair[] = {pairA, pairB};
        for (uint32 i = 0; i < 2; i++) {
            auto* s =
                dynamic_cast<SelectScreen::SettingSelection*>(
                    p.Item(at + i));
            CHECK(s != nullptr);
            if (s)
                CHECK(s->forSetting == pair[i]);
        }
        at += 2;
    }
    auto* hrtf =
        dynamic_cast<SelectScreen::SettingSelection*>(p.Item(at));
    CHECK(hrtf != nullptr);
    if (hrtf)
        CHECK(hrtf->forSetting == MS_HRTF);
    auto* last = dynamic_cast<SelectScreen::ActionSelection*>(
        p.Item(at + 1));
    CHECK(last != nullptr);
    if (last) {
        CHECK(std::strcmp(last->tag, "MOB_RTD") == 0);
        CHECK(last->data == 0);
    }
}

int main() {
    static char settingNames[MS_MAX][16];
    for (int i = 0; i < MS_MAX; i++) {
        std::snprintf(settingNames[i], sizeof(settingNames[i]),
                      "set%d", i);
        stubSettings[i].name = settingNames[i];
    }
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));

    // Keyboard (2): FEC_KEY + mouse-sensitivity pair, 3 calls.
    {
        const int32 q[] = {2};
        SetInput(q, 1);
        Probe p;
        CHECK(std::strcmp(lastCharTitle, "FEC_RED") == 0);
        CHECK(lastCharBack);
        CHECK(std::strcmp(p.Title(), "FEC_RED") == 0);
        CHECK(p.HasBack());
        CHECK(p.RenderLast());
        CheckItems(p, "FEC_KEY", &ControlsScreen::OnKeyboardControls,
                   MS_MouseSensitivityX, MS_MouseSensitivityY);
        CHECK(inputCalls == 3);
        // MOB_RTD callback is SelectScreen::OnRestoreDefaults.
        auto* last = dynamic_cast<SelectScreen::ActionSelection*>(
            p.Item(p.NumItems() - 1));
        CHECK(last != nullptr);
        if (last) {
            last->OnSelect(&p, 0);
            CHECK(cntSelectRestore == 1);
        }
    }
    // Joypad (1): FEC_ADJ + joypad-look pair, 2 calls.
    {
        const int32 q[] = {1};
        SetInput(q, 1);
        Probe p;
        CheckItems(p, "FEC_ADJ", &ControlsScreen::DoAdjustableHUD,
                   MS_JoypadLookX, MS_JoypadLookY);
        CHECK(inputCalls == 2);
        // First item's callback toggles the adjustable HUD.
        auto* first = dynamic_cast<SelectScreen::ActionSelection*>(
            p.Item(0));
        CHECK(first != nullptr);
        if (first) {
            first->OnSelect(&p, 7);
            CHECK(cntToggle == 1);
        }
    }
    // Touch (0): FEC_ADJ + bike/steer-analog pair, 4 calls.
    {
        const int32 q[] = {0};
        SetInput(q, 1);
        Probe p;
        CheckItems(p, "FEC_ADJ", &ControlsScreen::DoAdjustableHUD,
                   MS_BikeControl, MS_SteerAnalogScale);
        CHECK(inputCalls == 4);
    }
    // Unknown type (3): FEC_ADJ, no pair, 4 calls.
    {
        const int32 q[] = {3};
        SetInput(q, 1);
        Probe p;
        CheckItems(p, "FEC_ADJ", &ControlsScreen::DoAdjustableHUD,
                   -1, -1);
        CHECK(inputCalls == 4);
    }
    // Quirk: type flips 2 -> 1 between the first call and the
    // pair branches, mixing FEC_KEY with the joypad pair.
    {
        const int32 q[] = {2, 1};
        SetInput(q, 2);
        Probe p;
        CheckItems(p, "FEC_KEY", &ControlsScreen::OnKeyboardControls,
                   MS_JoypadLookX, MS_JoypadLookY);
        CHECK(inputCalls == 2);
    }

    // DoAdjustableHUD ignores its arguments.
    ControlsScreen::DoAdjustableHUD(nullptr, 123);
    CHECK(cntToggle == 2);

    // OnKeyboardControls, empty stack + nothing pending:
    // just allocates and parks the screen as pending.
    {
        log_.clear();
        Menu().stackNumEntries = 0;
        Menu().stackData = nullptr;
        Menu().pendingScreen = nullptr;
        ControlsScreen::OnKeyboardControls(nullptr, 5);
        CHECK(cntKeyboardCtor == 1);
        CHECK(cntSetPrevious == 0);
        CHECK(cntProcessPending == 0);
        CHECK(Menu().pendingScreen != nullptr);
        CHECK(static_cast<void*>(Menu().pendingScreen) ==
              lastKeyboardThis);
        CHECK(log_ == "kbctor;");
        delete Menu().pendingScreen;
        Menu().pendingScreen = nullptr;
    }
    // OnKeyboardControls, stack top + pending screen present:
    // SetPreviousScreen(top), ProcessPending, then replace.
    {
        log_.clear();
        StubScreen top, pending;
        MenuScreen* stack[] = {&pending, &top};
        Menu().stackNumEntries = 2;
        Menu().stackData = stack;
        Menu().pendingScreen = &pending;
        ControlsScreen::OnKeyboardControls(nullptr, 0);
        CHECK(cntKeyboardCtor == 2);
        CHECK(cntSetPrevious == 1);
        CHECK(lastSetPreviousArg == &top);
        CHECK(static_cast<void*>(lastSetPreviousThis) ==
              lastKeyboardThis);
        CHECK(cntProcessPending == 1);
        CHECK(static_cast<void*>(Menu().pendingScreen) ==
              lastKeyboardThis);
        CHECK(log_ == "kbctor;setprev;process;");
        delete Menu().pendingScreen;
        Menu().pendingScreen = nullptr;
        Menu().stackNumEntries = 0;
        Menu().stackData = nullptr;
    }

    if (failures == 0)
        std::printf("test_controls_screen: all checks passed\n");
    return failures ? 1 : 0;
}
