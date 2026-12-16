// Host tests for LanguageScreen
// (source/game/HUD/LanguageScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_language_screen.cpp
//       source/game/HUD/LanguageScreen.cpp
//       -o /tmp/test_language_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CRGBA) are weak and come first; not-yet-reversed
// CharSelectScreen, OS_ServiceAppCommand, Menu_ApplyLanguage
// and ForceGermanBuild are strong test doubles. No
// libc/std/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/HUD/LanguageScreen.h"

#include <cstdio>
#include <cstdlib>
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
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::string log_;
static const char* lastCharTitle;
static bool lastCharBack;
static int cntItemDtor;
static int valueAtService;

// ---- globals ---------------------------------------------------------------
WEAK MobileSettingsEntry stubSettings[MS_MAX]
    asm("_ZN14MobileSettings8settingsE");
bool ForceGermanBuild; // strong: not reversed yet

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

// ---- strong stubs for not-yet-reversed symbols -----------------------------
CharSelectScreen::CharSelectScreen(const char* title, bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {
    lastCharTitle = title;
    lastCharBack = withBack;
}
CharSelectScreen::~CharSelectScreen() {}
void CharSelectScreen::Update(float) {}
void CharSelectScreen::Render(int) {}
float CharSelectScreen::GetMenuLeft() { return 20.0f; }

extern "C" int32 OSServiceAppCommand(const char* cmd, const char* arg)
    asm("_Z20OS_ServiceAppCommandPKcS0_");
extern "C" int32 OSServiceAppCommand(const char* cmd, const char* arg) {
    valueAtService = stubSettings[MS_Language].value;
    log_ += "service:";
    log_ += cmd;
    log_ += ":";
    log_ += arg;
    log_ += ";";
    return 0;
}
extern "C" void MenuApplyLanguage() asm("_Z18Menu_ApplyLanguagev");
extern "C" void MenuApplyLanguage() { log_ += "apply;"; }

// ---- tests -----------------------------------------------------------------
struct LanguageProbe : LanguageScreen {
    using SelectScreen::items;
    using SelectScreen::renderLastAtBottom;
    using SelectScreen::titleTag;
};

static void CheckItems(LanguageProbe* probe, const char* const* tags,
                       void (*const* callbacks)(SelectScreen*, int32),
                       uint32 count) {
    CHECK(probe->items.numEntries == count);
    for (uint32 i = 0; i < count; i++) {
        auto* item = static_cast<SelectScreen::ActionSelection*>(
            probe->items.dataPtr[i]);
        CHECK(std::strcmp(item->tag, tags[i]) == 0);
        CHECK(item->OnSelect == callbacks[i]);
        CHECK(item->data == 0);
    }
}

int main() {
    // Normal build: all seven languages, menu order
    // ENG FRE ITA GER SPA JPN RUS.
    ForceGermanBuild = false;
    LanguageScreen* screen = new LanguageScreen();
    LanguageProbe* probe = static_cast<LanguageProbe*>(screen);
    CHECK(lastCharTitle && std::strcmp(lastCharTitle, "FEH_LAN") == 0);
    CHECK(lastCharBack);
    CHECK(std::strcmp(probe->titleTag, "FEH_LAN") == 0);
    CHECK(!probe->renderLastAtBottom);
    const char* tags[7] = {"FEL_ENG", "FEL_FRE", "FEL_ITA", "FEL_GER",
                           "FEL_SPA", "FEL_JPN", "FEL_RUS"};
    void (*callbacks[7])(SelectScreen*, int32) = {
        &LanguageScreen::English, &LanguageScreen::French,
        &LanguageScreen::Italian, &LanguageScreen::German,
        &LanguageScreen::Spanish, &LanguageScreen::Japenese,
        &LanguageScreen::Russian};
    CheckItems(probe, tags, callbacks, 7);
    delete screen;
    CHECK(cntItemDtor == 7);

    // German build: exactly English + German.
    ForceGermanBuild = true;
    screen = new LanguageScreen();
    probe = static_cast<LanguageProbe*>(screen);
    const char* germanTags[2] = {"FEL_ENG", "FEL_GER"};
    void (*germanCallbacks[2])(SelectScreen*, int32) = {
        &LanguageScreen::English, &LanguageScreen::German};
    CheckItems(probe, germanTags, germanCallbacks, 2);
    delete screen;
    CHECK(cntItemDtor == 9);
    ForceGermanBuild = false;

    // Callbacks: value written first, then
    // SetLocale, then Menu_ApplyLanguage; args unused.
    struct Case {
        void (*fn)(SelectScreen*, int32);
        int32 value;
        const char* locale;
    };
    const Case cases[7] = {
        {&LanguageScreen::English, 0, "en"},
        {&LanguageScreen::French, 1, "fr"},
        {&LanguageScreen::Italian, 3, "it"},
        {&LanguageScreen::German, 2, "de"},
        {&LanguageScreen::Spanish, 4, "es"},
        {&LanguageScreen::Japenese, 6, "ja"},
        {&LanguageScreen::Russian, 5, "ru"},
    };
    for (const Case& c : cases) {
        stubSettings[MS_Language].value = -1;
        valueAtService = -1;
        log_.clear();
        c.fn(nullptr, 99);
        CHECK(stubSettings[MS_Language].value == c.value);
        CHECK(valueAtService == c.value);
        std::string want = "service:SetLocale:";
        want += c.locale;
        want += ";apply;";
        CHECK(log_ == want);
    }

    if (failures == 0)
        std::printf("all language_screen tests passed\n");
    return failures ? 1 : 0;
}
