// Host tests for ConfirmationScreen
// (source/game/HUD/ConfirmationScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_confirmation_screen.cpp
//       source/game/HUD/ConfirmationScreen.cpp
//       -o /tmp/test_confirmation_screen
// Stubs for already-reversed symbols (MenuScreen,
// SelectScreen, CharSelectScreen, CRGBA, CText::Get,
// MenuScreen::DrawTextDirect) are weak, out-of-line and
// come first; ~ConfirmationScreen (implicit in the
// original, no ledger symbol, declared in the minimal
// LoadScreen.h definition) is a strong inert double. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/ConfirmationScreen.h"

#include <cmath>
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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::string log_;
// GetMenuLeft returns menuLeftSeq[0], then [1], ... so the
// two calls in Render can be told apart.
static float menuLeftSeq[4] = {0.0f, 0.0f, 0.0f, 0.0f};
static int cntGetMenuLeft = 0;

struct TextCall {
    void* self;
    std::string tag;
    int32 align, font;
    CRGBA colour;
    bool shadow, wrap;
    CVector2D pos, size;
    bool numLinesNull;
} textCalls[4];
static int cntText = 0;

static void Reset() {
    log_.clear();
    cntText = 0;
    cntGetMenuLeft = 0;
}

// ---- weak stubs for already-reversed symbols -------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {
    log_ += "rgba;";
}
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
WEAK void CharSelectScreen::Render(int arg) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "charRender%d;", arg);
    log_ += buf;
}
WEAK float CharSelectScreen::GetMenuLeft() {
    log_ += "left;";
    return menuLeftSeq[cntGetMenuLeft++];
}

#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
static GxtChar textBuf[64];
WEXT(GxtChar*, CTextGet, "_ZN5CText3GetEPKc",
     (void*, const char* tag)) {
    log_ += "get;";
    // Encode the tag in the returned buffer for the checks.
    std::snprintf(reinterpret_cast<char*>(textBuf),
                  sizeof(textBuf), "%s", tag);
    return textBuf;
}
WEXT(CVector2D, MenuScreenDrawTextDirect,
     "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
     "9CVector2DS3_bPi",
     (void* self, GxtChar* text, int32 align, int32 font,
      CRGBA colour, bool shadow, CVector2D pos, CVector2D size,
      bool wrap, int32* numLines)) {
    log_ += "draw;";
    TextCall& call = textCalls[cntText++];
    call.self = self;
    call.tag = reinterpret_cast<char*>(text);
    call.align = align;
    call.font = font;
    call.colour = colour;
    call.shadow = shadow;
    call.wrap = wrap;
    call.pos = pos;
    call.size = size;
    call.numLinesNull = numLines == nullptr;
    return CVector2D(0.0f, 0.0f);
}

// ---- globals (strong data) -------------------------------------------------
alignas(16) uint8 stubTheText[16] asm("TheText");

// ---- strong inert double ---------------------------------------------------
// Implicit in the original (no symbol); declared in the
// minimal LoadScreen.h definition, so the probe below
// needs a definition. The reversed TU deliberately does
// not provide one (it would emit the vtable).
ConfirmationScreen::~ConfirmationScreen() {}

// ---- probe -----------------------------------------------------------------
// ConfirmationScreen's ctor is protected (only derived
// screens are instantiated in the original).
struct ConfirmProbe : ConfirmationScreen {
    ConfirmProbe(const char* title, const char* subtitle_,
                 bool withBack)
        : ConfirmationScreen(title, subtitle_, withBack) {}
    using ConfirmationScreen::subtitle;
    using MenuScreen::hasBack;
    using SelectScreen::titleTag;
};

int main() {
    ConfirmProbe* screen =
        new ConfirmProbe("FET_LG", "FESZ_QL", true);
    CHECK(std::strcmp(screen->titleTag, "FET_LG") == 0);
    CHECK(std::strcmp(screen->subtitle, "FESZ_QL") == 0);
    CHECK(screen->hasBack == true);

    // GetStartY: constant 140.0f, via the vtable too.
    CHECK_F(screen->GetStartY(), 140.0f);
    SelectScreen* asSelect = screen;
    CHECK_F(asSelect->GetStartY(), 140.0f);

    // Render: CharSelectScreen::Render(arg) first, colour
    // built, GetMenuLeft twice (first = pos.x, second feeds
    // the width), then CText::Get + DrawTextDirect.
    Reset();
    menuLeftSeq[0] = 100.0f;
    menuLeftSeq[1] = 130.0f;
    screen->Render(7);
    CHECK(log_ == "charRender7;rgba;left;left;get;draw;");
    CHECK(cntGetMenuLeft == 2);
    CHECK(cntText == 1);
    CHECK(textCalls[0].self == screen);
    CHECK(textCalls[0].tag == "FESZ_QL");
    CHECK(textCalls[0].align == 0 && textCalls[0].font == 1);
    CHECK(textCalls[0].colour.r == 240 &&
          textCalls[0].colour.g == 240 &&
          textCalls[0].colour.b == 240 &&
          textCalls[0].colour.a == 255);
    CHECK(textCalls[0].shadow && textCalls[0].wrap);
    CHECK_F(textCalls[0].pos.x, 100.0f);  // first GetMenuLeft
    CHECK_F(textCalls[0].pos.y, 70.0f);
    CHECK_F(textCalls[0].size.x, 500.0f); // 630 - second (130)
    CHECK_F(textCalls[0].size.y, 18.0f);
    CHECK(textCalls[0].numLinesNull);

    // hasBack=false changes nothing here (unlike
    // YesNoScreen::Render's help text): same single draw.
    ConfirmProbe* noBack = new ConfirmProbe("T", "S", false);
    Reset();
    menuLeftSeq[0] = 245.0f;
    menuLeftSeq[1] = 245.0f;
    noBack->Render(0);
    CHECK(log_ == "charRender0;rgba;left;left;get;draw;");
    CHECK(cntText == 1 && textCalls[0].tag == "S");
    CHECK_F(textCalls[0].pos.x, 245.0f);
    CHECK_F(textCalls[0].size.x, 385.0f); // 630 - 245

    // Destructor chain reaches SelectScreen's.
    Reset();
    delete noBack;
    CHECK(log_ == "selectDtor;");
    delete screen;

    if (failures == 0)
        std::printf("test_confirmation_screen: OK\n");
    return failures ? 1 : 0;
}
