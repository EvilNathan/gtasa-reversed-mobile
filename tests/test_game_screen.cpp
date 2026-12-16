// Host tests for GameScreen
// (source/game/HUD/GameScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_game_screen.cpp
//       source/game/HUD/GameScreen.cpp
//       -o /tmp/test_game_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen
// and its selections, CharSelectScreen) are weak and come
// first; the globals are strong test doubles (several have
// weak inert stubs in collision_stubs.cpp). No
// libc/std/new/delete/vtable/typeinfo stubs, and no vptr
// assertions.
#undef NDEBUG
#include "../source/game/HUD/GameScreen.h"

#include <cstdio>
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
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::vector<SelectScreen::MenuSelection*> addedItems;
static const char* charTitle = nullptr;
static bool charWithBack = false;
static int socialClubCalls = 0;
static int restoreCalls = 0;

// ---- weak definitions for reversed bases -----------------------------------
// MenuScreen base (reversed).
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

// SelectScreen selections (reversed).
WEAK SelectScreen::MenuSelection::~MenuSelection() {}
WEAK void SelectScreen::MenuSelection::Render(SelectScreen*,
                                              CVector2D, CVector2D,
                                              float) {}
WEAK float SelectScreen::MenuSelection::GetTextPercent() {
    return 0.0f;
}
WEAK CRGBA SelectScreen::MenuSelection::GetColor() {
    return CRGBA(0, 0, 0, 0);
}
WEAK uint16* SelectScreen::MenuSelection::GetTitle() {
    return nullptr;
}
WEAK void SelectScreen::MenuSelection::SetDefault() {}
WEAK void SelectScreen::MenuSelection::Deselected() {}
WEAK float SelectScreen::ActionSelection::GetTextPercent() {
    return 0.0f;
}
WEAK void SelectScreen::ActionSelection::HandleInput(SelectScreen*,
                                                     float) {}
WEAK void SelectScreen::SettingSelection::Deselected() {}
WEAK void SelectScreen::SettingSelection::Render(SelectScreen*,
                                                 CVector2D,
                                                 CVector2D, float) {}
WEAK void SelectScreen::SettingSelection::HandleInput(SelectScreen*,
                                                      float) {}
WEAK void SelectScreen::SettingSelection::SetDefault() {}

// SelectScreen base (reversed): ctor is inline in the
// original; the weak double mirrors its member init.
WEAK SelectScreen::SelectScreen(const char* tag, bool withBack)
    : MenuScreen(withBack), titleTag(tag), items{0, 0, nullptr},
      selected{0, 0, nullptr}, selectedItem(0),
      renderLastAtBottom(false) {}
WEAK SelectScreen::~SelectScreen() {}
WEAK void SelectScreen::AddItem(MenuSelection* item) {
    addedItems.push_back(item);
}
WEAK void SelectScreen::OnSocialClub(SelectScreen*, int32) {
    socialClubCalls++;
}
WEAK void SelectScreen::OnRestoreDefaults(SelectScreen*, int32) {
    restoreCalls++;
}
WEAK void SelectScreen::Update(float) {}
WEAK void SelectScreen::Render(int) {}
WEAK float SelectScreen::GetMenuLeft() { return 0.0f; }
WEAK float SelectScreen::GetMenuRight() { return 0.0f; }
WEAK bool SelectScreen::LoopSelections() { return false; }
WEAK float SelectScreen::GetScrollY() { return 0.0f; }
WEAK float SelectScreen::GetStartY() { return 0.0f; }
WEAK float SelectScreen::GetYSize(int) { return 0.0f; }
WEAK float SelectScreen::GetEndY() { return 0.0f; }
WEAK CRect SelectScreen::GetScissorRect() { return CRect(); }
WEAK bool SelectScreen::IsScrolling() { return false; }

// CharSelectScreen base (reversed).
WEAK CharSelectScreen::CharSelectScreen(const char* title,
                                        bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {
    charTitle = title;
    charWithBack = withBack;
}
WEAK void CharSelectScreen::Update(float) {}
WEAK void CharSelectScreen::Render(int) {}
WEAK float CharSelectScreen::GetMenuLeft() { return 0.0f; }

// CRGBA (reversed, Sprite2d.cpp): weak, only GetColor above
// constructs one.
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

// ---- globals (strong data; weak inert copies may exist in
// collision_stubs.cpp) ------------------------------------------------------
MobileSettingsEntry stubSettings[MS_MAX]
    asm("_ZN14MobileSettings8settingsE");
bool hasTouchScreen = false;

// ---- helpers ---------------------------------------------------------------
struct GameShell : GameScreen {
    using SelectScreen::renderLastAtBottom;
    using SelectScreen::selectedItem;
    using SelectScreen::titleTag;
    using MenuScreen::hasBack;
    using SelectScreen::OnRestoreDefaults;
    using SelectScreen::OnSocialClub;
};

static void FreeItems() {
    for (auto* item : addedItems)
        delete item;
    addedItems.clear();
}

static void CheckSetting(size_t index, MobileSetting setting,
                         const char* name) {
    CHECK(index < addedItems.size());
    if (index >= addedItems.size())
        return;
    auto* sel = static_cast<SelectScreen::SettingSelection*>(
        addedItems[index]);
    CHECK(sel->forSetting == setting);
    CHECK(sel->tag == name);
    CHECK(sel->curMoveReq == 0.0f);
    CHECK(sel->sliderX1 == 0.0f);
    CHECK(sel->sliderX2 == 0.0f);
    CHECK(sel->sliding == false);
}

static void CheckAction(size_t index, const char* tag,
                        void (*onSelect)(SelectScreen*, int32)) {
    CHECK(index < addedItems.size());
    if (index >= addedItems.size())
        return;
    auto* sel = static_cast<SelectScreen::ActionSelection*>(
        addedItems[index]);
    CHECK(std::strcmp(sel->tag, tag) == 0);
    CHECK(sel->OnSelect == onSelect);
    CHECK(sel->data == 0);
}

int main() {
    CHECK(sizeof(GameScreen) == 0x60);
    CHECK(sizeof(CharSelectScreen) == 0x60);
    CHECK(sizeof(SelectScreen) == 0x48);

    for (int i = 0; i < MS_MAX; i++)
        stubSettings[i].name = "unset";
    stubSettings[MS_Traffic].name = "name-traffic";
    stubSettings[MS_Targeting].name = "name-targeting";
    stubSettings[MS_CamHeight].name = "name-camheight";
    stubSettings[MS_FrameLimiter].name = "name-framelimiter";

    // No touchscreen: 4 settings + restore-defaults only.
    hasTouchScreen = false;
    {
        GameShell screen;
        CHECK(charTitle != nullptr &&
              std::strcmp(charTitle, "FEH_LOA") == 0);
        CHECK(charWithBack == true);
        CHECK(std::strcmp(screen.titleTag, "FEH_LOA") == 0);
        CHECK(screen.hasBack == true);
        CHECK(screen.selectedItem == 0);
        CHECK(screen.renderLastAtBottom == true);
        CHECK(addedItems.size() == 5);
        CheckSetting(0, MS_Traffic, "name-traffic");
        CheckSetting(1, MS_Targeting, "name-targeting");
        CheckSetting(2, MS_CamHeight, "name-camheight");
        CheckSetting(3, MS_FrameLimiter, "name-framelimiter");
        CheckAction(4, "MOB_RTD",
                    &GameShell::OnRestoreDefaults);
        FreeItems();
    }

    // Touchscreen: MOB_SCI Social Club inserted before MOB_RTD.
    hasTouchScreen = true;
    {
        GameScreen* screen = new GameScreen();
        CHECK(addedItems.size() == 6);
        CheckSetting(0, MS_Traffic, "name-traffic");
        CheckSetting(1, MS_Targeting, "name-targeting");
        CheckSetting(2, MS_CamHeight, "name-camheight");
        CheckSetting(3, MS_FrameLimiter, "name-framelimiter");
        CheckAction(4, "MOB_SCI", &GameShell::OnSocialClub);
        CheckAction(5, "MOB_RTD",
                    &GameShell::OnRestoreDefaults);

        // Callbacks are the SelectScreen statics (args ignored
        // there; here they just count).
        auto* social = static_cast<SelectScreen::ActionSelection*>(
            addedItems[4]);
        auto* restore =
            static_cast<SelectScreen::ActionSelection*>(
                addedItems[5]);
        social->OnSelect(screen, social->data);
        restore->OnSelect(screen, restore->data);
        CHECK(socialClubCalls == 1);
        CHECK(restoreCalls == 1);
        FreeItems();
        delete screen; // D0 path: SelectScreen dtor + delete
    }

    if (failures == 0)
        std::printf("test_game_screen: OK\n");
    return failures ? 1 : 0;
}
