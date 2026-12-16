// Host tests for DisplayScreen
// (source/game/HUD/DisplayScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_display_screen.cpp
//       source/game/HUD/DisplayScreen.cpp
//       -o /tmp/test_display_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CharSelectScreen, CRGBA) are weak, out-of-line and come
// first; no not-yet-reversed base is needed. No
// libc/std/new/delete/vtable/typeinfo stubs, no vptr
// assertions.
#undef NDEBUG
#include "../source/game/HUD/DisplayScreen.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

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
static const char* lastCharTitle;
static bool lastCharBack;
static int cntItemDtor, cntRestore, cntCharUpdate, cntCharRender;
static SelectScreen* lastRestoreScreen;
static int32 lastRestoreData;

// ---- globals (weak: already-reversed data) ---------------------------------
WEAK MobileSettingsEntry stubSettings[MS_MAX]
    asm("_ZN14MobileSettings8settingsE");

// ---- weak stubs for already-reversed symbols -------------------------------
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
WEAK void SelectScreen::OnRestoreDefaults(SelectScreen* screen,
                                          int32 data) {
    cntRestore++;
    lastRestoreScreen = screen;
    lastRestoreData = data;
}
WEAK void SelectScreen::Update(float) {}
WEAK void SelectScreen::Render(int) {}
WEAK float SelectScreen::GetMenuLeft() { return 0.0f; }
WEAK float SelectScreen::GetMenuRight() { return 640.0f; }
WEAK bool SelectScreen::LoopSelections() { return true; }
WEAK float SelectScreen::GetScrollY() { return 0.0f; }
WEAK float SelectScreen::GetStartY() { return 70.0f; }
WEAK float SelectScreen::GetYSize(int) { return 10.0f; }
WEAK float SelectScreen::GetEndY() { return 430.0f; }
WEAK CRect SelectScreen::GetScissorRect() { return CRect(); }
WEAK bool SelectScreen::IsScrolling() { return false; }
WEAK SelectScreen::MenuSelection::~MenuSelection() { cntItemDtor++; }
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

// CharSelectScreen is reversed in the ledger, so its test
// double is weak like the rest.
WEAK CharSelectScreen::CharSelectScreen(const char* title, bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {
    lastCharTitle = title;
    lastCharBack = withBack;
}
WEAK CharSelectScreen::~CharSelectScreen() {}
WEAK void CharSelectScreen::Update(float) { cntCharUpdate++; }
WEAK void CharSelectScreen::Render(int) { cntCharRender++; }
WEAK float CharSelectScreen::GetMenuLeft() { return 20.0f; }

// ---- tests -----------------------------------------------------------------
struct DisplayProbe : DisplayScreen {
    using SelectScreen::items;
    using SelectScreen::renderLastAtBottom;
    using SelectScreen::titleTag;
    using SelectScreen::OnRestoreDefaults;
};

int main() {
    static const char* names[MS_MAX];
    for (int i = 0; i < MS_MAX; i++) {
        names[i] = "TAG";
        stubSettings[i].name = names[i];
        stubSettings[i].value = 0;
    }
    // Distinct name pointers so each item's tag proves which
    // settings entry it was built from.
    stubSettings[MS_Brightness].name = "BRIGHT";
    stubSettings[MS_Visuals].name = "VISUALS";
    stubSettings[MS_Resolution].name = "RES";
    stubSettings[MS_DrawDistance].name = "DRAW";
    stubSettings[MS_Shadows].name = "SHADOWS";
    stubSettings[MS_CarReflections].name = "REFLECT";
    stubSettings[MS_Subtitles].name = "SUBS";

    DisplayScreen* screen = new DisplayScreen();
    DisplayProbe* probe = static_cast<DisplayProbe*>(screen);
    CHECK(lastCharTitle && std::strcmp(lastCharTitle, "FEH_DIS") == 0);
    CHECK(lastCharBack);
    CHECK(std::strcmp(probe->titleTag, "FEH_DIS") == 0);
    CHECK(probe->renderLastAtBottom);
    CHECK(probe->items.numEntries == 8);

    // Setting items in original (non-enum) order, zeroed
    // slider state, tag = settings[setting].name.
    const MobileSetting want[7] = {MS_Brightness, MS_Visuals,
                                   MS_Resolution, MS_DrawDistance,
                                   MS_Shadows, MS_CarReflections,
                                   MS_Subtitles};
    for (int i = 0; i < 7; i++) {
        auto* item = static_cast<SelectScreen::SettingSelection*>(
            probe->items.dataPtr[i]);
        CHECK(item->forSetting == want[i]);
        CHECK(item->tag == stubSettings[want[i]].name);
        CHECK(item->curMoveReq == 0.0f);
        CHECK(item->sliderX1 == 0.0f);
        CHECK(item->sliderX2 == 0.0f);
        CHECK(!item->sliding);
    }

    // Last item: restore-defaults action, bound directly to
    // SelectScreen::OnRestoreDefaults with data 0.
    auto* action = static_cast<SelectScreen::ActionSelection*>(
        probe->items.dataPtr[7]);
    CHECK(std::strcmp(action->tag, "MOB_RTD") == 0);
    CHECK(action->OnSelect == &DisplayProbe::OnRestoreDefaults);
    CHECK(action->data == 0);
    action->OnSelect(screen, action->data);
    CHECK(cntRestore == 1);
    CHECK(lastRestoreScreen == screen);
    CHECK(lastRestoreData == 0);

    // No DisplayScreen override: Update/Render are
    // CharSelectScreen's.
    screen->Update(0.1f);
    screen->Render(0);
    CHECK(cntCharUpdate == 1 && cntCharRender == 1);

    // Deleting destroys all eight items.
    delete screen;
    CHECK(cntItemDtor == 8);

    if (failures == 0)
        std::printf("all display_screen tests passed\n");
    return failures ? 1 : 0;
}
