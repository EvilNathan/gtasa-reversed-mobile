// Host tests for SaveScreen::~SaveScreen D0
// (source/game/HUD/SaveScreenDtor.cpp, 0x366F14).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_save_screen_dtor.cpp
//       source/game/HUD/SaveScreenDtor.cpp
//       -o /tmp/test_save_screen_dtor
// Stubs for already-reversed symbols (CRGBA, MenuScreen,
// SelectScreen, CharSelectScreen, SaveSelectScreen,
// SaveScreenSelection::HandleInput) are weak, first, and
// out-of-line; the not-yet-reversed external
// Menu_PopulateSaves and the GameToSKip data are strong.
// No libc/std/new/delete/vtable/typeinfo stubs, and no
// vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/SaveScreenDtor.h"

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
#define WEAK /* Wave AO: strong, allow-multiple-definition first wins */

static std::string log_;
static int Count(const char* s) {
    int n = 0;
    for (std::string::size_type p = log_.find(s);
         p != std::string::npos; p = log_.find(s, p + 1))
        n++;
    return n;
}

// ---- weak stubs for reversed symbols (first, out-of-line) ------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

// MenuScreen base (reversed). The real D2 also destroys
// arrowTex when set; it is always nullptr here.
WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() { log_ += "menuDtor;"; }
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

// SelectScreen base (reversed): D2 deletes every item, frees
// both arrays, then the MenuScreen base runs.
WEAK SelectScreen::~SelectScreen() {
    log_ += "selectDtor;";
    for (uint32 i = 0; i < items.numEntries; i++)
        delete items.dataPtr[i];
    std::free(items.dataPtr);
    std::free(selected.dataPtr);
}
WEAK void SelectScreen::AddItem(MenuSelection* item) {
    if (items.numAlloced < items.numEntries + 1) {
        uint32 newCap = 4 * (items.numEntries + 1) / 3 + 3;
        MenuSelection** newData = static_cast<MenuSelection**>(
            std::malloc(newCap * sizeof(MenuSelection*)));
        if (items.dataPtr) {
            std::memcpy(newData, items.dataPtr,
                        items.numEntries * sizeof(MenuSelection*));
            std::free(items.dataPtr);
        }
        items.numAlloced = newCap;
        items.dataPtr = newData;
    }
    items.dataPtr[items.numEntries++] = item;
}
WEAK float SelectScreen::GetMenuLeft() { return 0.0f; }
WEAK float SelectScreen::GetMenuRight() { return 0.0f; }
WEAK bool SelectScreen::LoopSelections() { return false; }
WEAK void SelectScreen::Update(float) {}
WEAK void SelectScreen::Render(int) {}
WEAK float SelectScreen::GetScrollY() { return 0.0f; }
WEAK float SelectScreen::GetStartY() { return 0.0f; }
WEAK float SelectScreen::GetYSize(int) { return 0.0f; }
WEAK float SelectScreen::GetEndY() { return 0.0f; }
WEAK CRect SelectScreen::GetScissorRect() { return CRect(); }
WEAK bool SelectScreen::IsScrolling() { return false; }
WEAK SelectScreen::MenuSelection::~MenuSelection() {
    log_ += "menuSelDtor;";
}
WEAK void SelectScreen::MenuSelection::Render(SelectScreen*,
                                              CVector2D, CVector2D,
                                              float) {}
WEAK float SelectScreen::MenuSelection::GetTextPercent() {
    return 0.0f;
}
WEAK CRGBA SelectScreen::MenuSelection::GetColor() {
    return CRGBA();
}
WEAK GxtChar* SelectScreen::MenuSelection::GetTitle() {
    return nullptr;
}
WEAK void SelectScreen::MenuSelection::SetDefault() {}
WEAK void SelectScreen::MenuSelection::Deselected() {}

// CharSelectScreen / SaveSelectScreen bases (reversed). In
// the original their destructors are implicit and D0 never
// calls them; here they are declared (LoadScreen.h /
// AudioScreen.h), so the log proves whether they ran.
WEAK CharSelectScreen::CharSelectScreen(const char* title,
                                        bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {}
WEAK CharSelectScreen::~CharSelectScreen() {
    log_ += "charDtor;";
}
WEAK void CharSelectScreen::Update(float) {}
WEAK void CharSelectScreen::Render(int) {}
WEAK float CharSelectScreen::GetMenuLeft() { return 0.0f; }
WEAK SaveSelectScreen::~SaveSelectScreen() {
    log_ += "saveSelectDtor;";
}
WEAK void SaveSelectScreen::Render(int) {}
WEAK bool SaveSelectScreen::IsSaveLoadDeleteScreen() {
    return true;
}
WEAK CRGBA SaveSelectScreen::SaveSelection::GetColor() {
    return CRGBA();
}
WEAK GxtChar* SaveSelectScreen::SaveSelection::GetTitle() {
    return nullptr;
}
// Reversed in SaveScreen.cpp (not linked here); only the
// selection vtable references it.
WEAK void SaveScreen::SaveScreenSelection::HandleInput(
    SelectScreen*, float) {}

// ---- strong doubles for not-yet-reversed externals -------------------------
int32 stubGameToSkip asm("GameToSKip");
void Menu_PopulateSaves(bool) { log_ += "populate;"; }

using Selection = SaveScreen::SaveScreenSelection;

extern "C" int wave_ao_save_screen_dtor_anchor;
int main() {
    CHECK(wave_ao_save_screen_dtor_anchor == 1);
    // Layout (TERAMATI, also VALIDATE_* in the headers).
    CHECK(sizeof(SaveScreen) == 0x68);
    CHECK(sizeof(SaveSelectScreen) == 0x60);
    // deferredSelection offset 0x60 is checked on the live
    // object below (VALIDATE_OFFSET also covers it).

    // Direct D0 call: GameToSKip = 6 adds slots 0..1.
    // SelectScreen D2 runs (items deleted, MenuScreen base
    // after it); the intermediate declared destructors do
    // NOT run (original quirk), and deferredSelection is
    // left alive for its owner.
    stubGameToSkip = 6;
    log_.clear();
    {
        SaveScreen* screen = new SaveScreen();
        Selection* deferred = new Selection(*screen, false, 5);
        screen->deferredSelection = deferred;
        CHECK(reinterpret_cast<char*>(&screen->deferredSelection) -
                  reinterpret_cast<char*>(screen) ==
              0x60);
        log_.clear();
        SaveScreenDeletingDestructor(screen);
        CHECK(Count("selectDtor;") == 1);
        CHECK(Count("menuSelDtor;") == 2); // the two items
        CHECK(Count("menuDtor;") == 1);
        CHECK(Count("saveSelectDtor;") == 0);
        CHECK(Count("charDtor;") == 0);
        CHECK(log_.find("selectDtor;") <
              log_.find("menuDtor;"));
        // Not deleted by D0: still readable, freed by us.
        CHECK(deferred->slotNum == 5 && !deferred->autosave);
        delete deferred;
    }

    // Delete through the base pointer dispatches to the
    // same D0 symbol (vtable slot), not the implicit weak
    // deleting destructor this TU also emits.
    stubGameToSkip = 7; // one item
    log_.clear();
    {
        MenuScreen* screen = new SaveScreen();
        log_.clear();
        delete screen;
        CHECK(Count("selectDtor;") == 1);
        CHECK(Count("menuSelDtor;") == 1);
        CHECK(Count("saveSelectDtor;") == 0);
        CHECK(Count("charDtor;") == 0);
    }

    // Contrast / known conflict: a stack object still uses
    // the implicit D1 from the canonical header, which runs
    // the intermediate declared destructors the original
    // does not have. Documented in SaveScreenDtor.h.
    stubGameToSkip = 8; // no items
    log_.clear();
    {
        SaveScreen screen;
        log_.clear();
    }
    CHECK(Count("saveSelectDtor;") == 1);
    CHECK(Count("charDtor;") == 1);
    CHECK(Count("selectDtor;") == 1);
    CHECK(Count("menuSelDtor;") == 0);

    if (failures == 0)
        std::printf("test_save_screen_dtor: all checks passed\n");
    return failures ? 1 : 0;
}
