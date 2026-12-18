// Host tests for OkScreen (source/game/HUD/OkScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_ok_screen.cpp
//       source/game/HUD/OkScreen.cpp
//       source/game/HUD/ConfirmationScreen.cpp
//       -Wl,--allow-multiple-definition
//       -o /tmp/test_ok_screen
// Stubs for already-reversed symbols (MenuScreen,
// SelectScreen, CharSelectScreen, CRGBA,
// MobileMenu::RemoveTopScreen) are weak, out-of-line and
// come first; ConfirmationScreen Render/GetStartY are
// strong doubles and ~ConfirmationScreen comes from
// ConfirmationScreen.cpp (batch23/24). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/OkScreen.h"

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
static MenuScreen* prevSelf = nullptr;
static MenuScreen* prevArg = nullptr;
static void Reset() {
    log_.clear();
    prevSelf = nullptr;
    prevArg = nullptr;
}

// ---- weak stubs for already-reversed symbols -------------------------------
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() {}
WEAK void MenuScreen::Update(float) {}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen* prev) {
    prevSelf = this;
    prevArg = prev;
    log_ += "setPrev;";
}
WEAK bool MenuScreen::IsFlowScreen() { return false; }
WEAK bool MenuScreen::IsPauseScreen() { return false; }
WEAK bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
WEAK void MenuScreen::OnBack() {}
WEAK void MenuScreen::DrawBack(bool) {}
WEAK bool MenuScreen::IsFlow() { return false; }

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
WEAK SelectScreen::MenuSelection::~MenuSelection() {}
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
WEAK float SelectScreen::ActionSelection::GetTextPercent() {
    return 0.0f;
}
WEAK void SelectScreen::ActionSelection::HandleInput(SelectScreen*,
                                                     float) {}

// CharSelectScreen base (reversed): weak definitions.
WEAK CharSelectScreen::CharSelectScreen(const char* title,
                                        bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {}
WEAK CharSelectScreen::~CharSelectScreen() {}
WEAK void CharSelectScreen::Update(float) {}
WEAK void CharSelectScreen::Render(int) {}
WEAK float CharSelectScreen::GetMenuLeft() { return 0.0f; }

// ConfirmationScreen base Render/GetStartY: strong doubles
// (log/140.0f). Strong, not weak: since batch24 the lib
// ConfirmationScreen.cpp TU is pulled in for
// ~ConfirmationScreen/vtable/typeinfo, and its strong
// Render would override a weak double and break the log
// check below (same pattern as test_yes_no_screen).
void ConfirmationScreen::Render(int) {
    log_ += "confirmRender;";
}
float ConfirmationScreen::GetStartY() { return 140.0f; }

#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(void, MobileMenuRemoveTopScreen,
     "_ZN10MobileMenu15RemoveTopScreenEbb",
     (void*, bool onlyTop, bool keep)) {
    log_ += onlyTop ? "removeTop1/" : "removeTop0/";
    log_ += keep ? "1;" : "0;";
}

// ---- globals (strong data) -------------------------------------------------
// Inert weak doubles for ConfirmationScreen.cpp's Render
// references (batch24: that TU is now linked for
// ~ConfirmationScreen/vtable/typeinfo; its Render is
// shadowed by the strong double in this file, never runs).
WEXT(GxtChar*, CTextGet, "_ZN5CText3GetEPKc",
     (void*, const char*)) { return nullptr; }
WEXT(CVector2D, MenuScreenDrawTextDirect,
     "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
     "9CVector2DS3_bPi",
     (void*, GxtChar*, int32, int32, CRGBA, bool, CVector2D,
      CVector2D, bool, int32*)) { return CVector2D(); }
alignas(16) uint8 stubTheText[16] asm("TheText");
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");

// ~ConfirmationScreen comes from ConfirmationScreen.cpp
// (empty definition since batch23, batch24 cleanup).

// ---- probes / helpers ------------------------------------------------------
// OkFunc/okFunc/okData are protected in the reused
// definition.
struct OkProbe : OkScreen {
    using ConfirmationScreen::subtitle;
    using MenuScreen::hasBack;
    using SelectScreen::items;
    using SelectScreen::titleTag;
    using OkScreen::okData;
    using OkScreen::okFunc;
    using OkScreen::OkFunc;
};
struct RawMenu {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;
    uint32 stackNumEntries;
    MenuScreen** stackData;
    MenuScreen* pendingScreen;
};
static RawMenu& Raw() {
    return *reinterpret_cast<RawMenu*>(stubMobileMenu);
}
static void SetStack(MenuScreen** data, uint32 num) {
    Raw().stackNumAlloced = num;
    Raw().stackNumEntries = num;
    Raw().stackData = data;
    Raw().pendingScreen = nullptr;
}
static void* okDataSeen = nullptr;
static void OkCb(void* data) {
    okDataSeen = data;
    log_ += "okCb;";
}

int main() {
    static int marker = 0;
    OkScreen* screen =
        new OkScreen("FET_LG", "FESZ_QL", OkCb, &marker);
    OkProbe* probe = static_cast<OkProbe*>(screen);
    CHECK(std::strcmp(probe->titleTag, "FET_LG") == 0);
    CHECK(std::strcmp(probe->subtitle, "FESZ_QL") == 0);
    CHECK(probe->hasBack == true); // ctor forces withBack
    CHECK(probe->okFunc == OkCb);
    CHECK(probe->okData == &marker);

    // Ctor adds exactly one FEM_OK ActionSelection, data 0,
    // pointing back at OkFunc.
    CHECK(probe->items.numEntries == 1);
    SelectScreen::ActionSelection* item =
        static_cast<SelectScreen::ActionSelection*>(
            probe->items.dataPtr[0]);
    CHECK(std::strcmp(item->tag, "FEM_OK") == 0);
    CHECK(item->data == 0);
    CHECK(item->OnSelect == &OkProbe::OkFunc);

    // Render/GetStartY are ConfirmationScreen's.
    Reset();
    screen->Render(0);
    CHECK(log_ == "confirmRender;");
    CHECK(screen->GetStartY() == 140.0f);

    // OkFunc with 2 stacked: stack[0]->SetPreviousScreen(
    // stack[1]), RemoveTopScreen(false, false), then the
    // callback with okData. The int argument is unused.
    OkScreen* other = new OkScreen("T", "S", OkCb, nullptr);
    MenuScreen* stackData[2] = {other, screen};
    SetStack(stackData, 2);
    Reset();
    okDataSeen = nullptr;
    OkProbe::OkFunc(screen, 99);
    CHECK(log_ == "setPrev;removeTop0/0;okCb;");
    CHECK(prevSelf == other);
    CHECK(prevArg == screen);
    CHECK(okDataSeen == &marker);

    // 3 stacked: only the top two are linked.
    MenuScreen* stack3[3] = {screen, other, screen};
    SetStack(stack3, 3);
    Reset();
    OkProbe::OkFunc(screen, 0);
    CHECK(log_ == "setPrev;removeTop0/0;okCb;");
    CHECK(prevSelf == other);
    CHECK(prevArg == screen);

    // 1 stacked / empty: no SetPreviousScreen, still
    // removes and still calls back (nullptr okData here).
    SetStack(stackData, 1);
    Reset();
    okDataSeen = &marker;
    OkProbe::OkFunc(other, 0);
    CHECK(log_ == "removeTop0/0;okCb;");
    CHECK(okDataSeen == nullptr);

    SetStack(nullptr, 0);
    Reset();
    OkProbe::OkFunc(screen, 0);
    CHECK(log_ == "removeTop0/0;okCb;");
    CHECK(okDataSeen == &marker);

    // Destructor runs SelectScreen's (items freed there).
    Reset();
    delete other;
    CHECK(log_ == "selectDtor;");
    delete screen;

    if (failures == 0)
        std::printf("test_ok_screen: OK\n");
    return failures ? 1 : 0;
}
