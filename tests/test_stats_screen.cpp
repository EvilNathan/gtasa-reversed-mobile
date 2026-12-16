// Host tests for StatsScreen
// (source/game/HUD/StatsScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_stats_screen.cpp
//       source/game/HUD/StatsScreen.cpp
//       -o /tmp/test_stats_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// MobileMenu, CRGBA, CStats, CFont, CMessages, CText, CHID,
// CPed) are weak and come first, out-of-line. No
// libc/libm/std/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/HUD/StatsScreen.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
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
static std::vector<std::pair<int32, int32>> menuStats;
static bool pressedPositive = false;
static bool pressedNegative = false;
static int cntSelectUpdate = 0;
static int cntSelectRender = 0;
static int lastSelectRenderArg = -999;
static int cntItemDtor = 0;

struct DrawCall {
    std::string text;
    int32 align;
    int32 font;
    int32 alpha;
    float posX, posY, sizeX, sizeY;
};
static std::vector<DrawCall> draws;
struct SliderCall {
    float posX, posY, endX, endY, frac;
    int32 alpha;
};
static std::vector<SliderCall> sliders;
static std::vector<float> fontScales;

static std::string ToAscii(const uint16* s) {
    std::string out;
    while (*s)
        out += static_cast<char>(*s++);
    return out;
}
static void ToGxt(uint16* dst, const std::string& s) {
    for (size_t i = 0; i < s.size(); i++)
        dst[i] = static_cast<uint8>(s[i]);
    dst[s.size()] = 0;
}

// ---- globals (weak: owned by reversed TUs) ---------------------------------
struct RsGlobalType {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalType RsGlobalStub asm("RsGlobal");
WEAK int32 lastDeviceStub asm("lastDevice");
WEAK uint8 TheTextStub[64] asm("TheText");
WEAK uint16 gGxtStringStub[512] asm("gGxtString");
WEAK uint16 gGxtString2Stub[512] asm("gGxtString2");
WEAK char gStringStub[256] asm("gString");
WEAK uint8 FrontEndMenuManagerStub[256] asm("FrontEndMenuManager");
WEAK uint16 barChartStub
    asm("_ZN6CStats21m_ThisStatIsABarChartE");

// ---- weak stubs for already-reversed symbols -------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

WEAK MobileMenu::MobileMenu() {}
WEAK MobileMenu::~MobileMenu() {}
WEAK MobileMenu gMobileMenu;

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
WEAK void SelectScreen::Update(float) { cntSelectUpdate++; }
WEAK void SelectScreen::Render(int arg) {
    cntSelectRender++;
    lastSelectRenderArg = arg;
}
WEAK float SelectScreen::GetMenuLeft() { return 20.0f; }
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

extern "C" {
WEAK CVector2D DrawTextDirectStub(void*, uint16* text, int32 align,
                                  int32 font, CRGBA* colour, bool,
                                  CVector2D pos, CVector2D size, bool,
                                  int32*)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi");
WEAK CVector2D DrawTextDirectStub(void*, uint16* text, int32 align,
                                  int32 font, CRGBA* colour, bool,
                                  CVector2D pos, CVector2D size, bool,
                                  int32*) {
    draws.push_back({ToAscii(text), align, font, colour->a, pos.x,
                     pos.y, size.x, size.y});
    return CVector2D(0.0f, 0.0f);
}
WEAK void DrawSliderStub(void*, CVector2D pos, CVector2D end,
                         float frac, bool, uint8 alpha, bool)
    asm("_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb");
WEAK void DrawSliderStub(void*, CVector2D pos, CVector2D end,
                         float frac, bool, uint8 alpha, bool) {
    sliders.push_back({pos.x, pos.y, end.x, end.y, frac, alpha});
}
WEAK void AddMenuStatStub(int32 stat, int32 value)
    asm("_Z11AddMenuStat8MenuStati");
WEAK void AddMenuStatStub(int32 stat, int32 value) {
    menuStats.push_back({stat, value});
}
WEAK bool IsPressedPositiveStub(int32)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
WEAK bool IsPressedPositiveStub(int32) { return pressedPositive; }
WEAK bool IsPressedNegativeStub(int32)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
WEAK bool IsPressedNegativeStub(int32) { return pressedNegative; }

// Configurable stat lines: (label, value, barChartStat).
static std::vector<std::pair<std::string, std::string>> statLines;
static std::vector<uint16> statBars;
static float statValue = 500.0f;
static int8 weaponSkill = 1;

WEAK int32 ConstructStatLineStub(int32 line, uint8)
    asm("_ZN6CStats17ConstructStatLineEih");
WEAK int32 ConstructStatLineStub(int32 line, uint8) {
    if (line == 99999)
        return static_cast<int32>(statLines.size());
    if (line >= 0 && line < static_cast<int32>(statLines.size())) {
        ToGxt(gGxtStringStub, statLines[line].first);
        ToGxt(gGxtString2Stub, statLines[line].second);
        barChartStub = line < static_cast<int32>(statBars.size())
                           ? statBars[line]
                           : 0;
    }
    return 0;
}
WEAK float GetStatValueStub(uint16) asm("_ZN6CStats12GetStatValueEt");
WEAK float GetStatValueStub(uint16) { return statValue; }
static uint16 ratingString[64];
WEAK uint16* FindCriminalRatingStringStub()
    asm("_ZN6CStats24FindCriminalRatingStringEv");
WEAK uint16* FindCriminalRatingStringStub() {
    ToGxt(ratingString, "RATING");
    return ratingString;
}
WEAK int32 FindCriminalRatingNumberStub()
    asm("_ZN6CStats24FindCriminalRatingNumberEv");
WEAK int32 FindCriminalRatingNumberStub() { return 123; }
static uint16 textBuffer[64];
WEAK uint16* CTextGetStub(void*, const char* tag)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* CTextGetStub(void*, const char* tag) {
    ToGxt(textBuffer, tag);
    return textBuffer;
}
WEAK uint8 GxtStringCompareStub(uint16* a, uint16* b, uint16 len)
    asm("_ZN9CMessages16GxtStringCompareEPtS0_t");
WEAK uint8 GxtStringCompareStub(uint16* a, uint16* b, uint16 len) {
    for (uint16 i = 0; i < len; i++) {
        if (a[i] != b[i])
            return 0;
        if (a[i] == 0)
            return 1;
    }
    return 1;
}
WEAK float GetStringWidthStub(uint16* str, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float GetStringWidthStub(uint16* str, uint8, uint8) {
    return static_cast<float>(ToAscii(str).size()) * 10.0f;
}
WEAK float GetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float GetHeightStub(bool) { return 20.0f; }
WEAK void SetScaleStub(float scale) asm("_ZN5CFont8SetScaleEf");
WEAK void SetScaleStub(float scale) { fontScales.push_back(scale); }
WEAK void GxtCharStrcpyStub(uint16* dst, const uint16* src)
    asm("_Z13GxtCharStrcpyPtPKt");
WEAK void GxtCharStrcpyStub(uint16* dst, const uint16* src) {
    while (*src)
        *dst++ = *src++;
    *dst = 0;
}
WEAK void GxtCharStrcatStub(uint16* dst, uint16* src)
    asm("_Z13GxtCharStrcatPtS_");
WEAK void GxtCharStrcatStub(uint16* dst, uint16* src) {
    while (*dst)
        dst++;
    while (*src)
        *dst++ = *src++;
    *dst = 0;
}
WEAK void AsciiToGxtCharStub(const char* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
WEAK void AsciiToGxtCharStub(const char* ascii, uint16* gxt) {
    ToGxt(gxt, ascii);
}
static int dummyPed;
WEAK void* FindPlayerPedStub(int32) asm("_Z13FindPlayerPedi");
WEAK void* FindPlayerPedStub(int32) { return &dummyPed; }
WEAK int8 GetWeaponSkillStub(void*) asm("_ZN4CPed14GetWeaponSkillEv");
WEAK int8 GetWeaponSkillStub(void*) { return weaponSkill; }
} // extern "C"

// ---- tests -----------------------------------------------------------------
struct StatsProbe : StatsScreen {
    using SelectScreen::items;
    using SelectScreen::titleTag;
    using StatsScreen::currentCategory;
    using StatsScreen::lastCoords;
    using StatsScreen::scrollPos;
};

static bool Near(float a, float b) {
    float d = a - b;
    return d < 0.01f && d > -0.01f;
}

int main() {
    RsGlobalStub.maximumWidth = 640;
    RsGlobalStub.maximumHeight = 480;
    lastDeviceStub = 0;
    gMobileMenu.pointerMode = false;
    gMobileMenu.pointerState[0] = OSPointerState_0;
    gMobileMenu.pointerCoords[0] = CVector2D(0.0f, 0.0f);

    // Ctor: title, back, scroll/category, 8 category items,
    // menu stats reported before items are added.
    StatsScreen* screen = new StatsScreen();
    StatsProbe* probe = static_cast<StatsProbe*>(screen);
    CHECK(std::strcmp(probe->titleTag, "FEH_STA") == 0);
    CHECK(probe->hasBack);
    CHECK(Near(probe->scrollPos, -200.0f));
    CHECK(probe->currentCategory == 0);
    CHECK(menuStats.size() == 2);
    CHECK(menuStats[0] == std::make_pair(3, 1));
    CHECK(menuStats[1] == std::make_pair(14, 1));
    const char* tags[8] = {"FES_PLA", "FES_MON", "FES_WEA", "FES_CRI",
                           "FES_GAN", "FES_ACH", "FES_MIS", "FES_MSC"};
    CHECK(probe->items.numEntries == 8);
    for (uint32 i = 0; i < 8; i++) {
        auto* item = static_cast<SelectScreen::ActionSelection*>(
            probe->items.dataPtr[i]);
        CHECK(std::strcmp(item->tag, tags[i]) == 0);
        CHECK(item->OnSelect == &StatsScreen::StatsCat);
        CHECK(item->data == static_cast<int32>(i));
    }
    CHECK(Near(screen->GetMenuRight(), 200.0f));

    // StatsCat: same category is a no-op; a new one resets
    // scroll and reports stat category + 14.
    probe->scrollPos = -50.0f;
    StatsScreen::StatsCat(screen, 0);
    CHECK(Near(probe->scrollPos, -50.0f));
    CHECK(menuStats.size() == 2);
    StatsScreen::StatsCat(screen, 2);
    CHECK(probe->currentCategory == 2);
    CHECK(Near(probe->scrollPos, -200.0f));
    CHECK(menuStats.size() == 3);
    CHECK(menuStats[2] == std::make_pair(16, 1));
    StatsScreen::StatsCat(screen, 0);

    // Update: LOOK_Y positive/negative, auto-scroll, clamp.
    probe->scrollPos = -100.0f;
    pressedPositive = true;
    screen->Update(0.1f);
    CHECK(Near(probe->scrollPos, -85.0f));
    pressedPositive = false;
    pressedNegative = true;
    screen->Update(0.1f);
    CHECK(Near(probe->scrollPos, -100.0f));
    pressedNegative = false;
    screen->Update(0.1f); // auto-scroll +20/s
    CHECK(Near(probe->scrollPos, -98.0f));
    probe->scrollPos = -199.0f;
    pressedNegative = true;
    screen->Update(1.0f);
    CHECK(Near(probe->scrollPos, -200.0f)); // lower clamp only
    pressedNegative = false;
    probe->scrollPos = 500.0f;
    screen->Update(0.1f);
    CHECK(Near(probe->scrollPos, 502.0f)); // no upper clamp
    CHECK(cntSelectUpdate == 5);

    // Update drag: pointerMode + state 3 + x > 200; scroll is
    // raised to at least -30 before the y delta is subtracted.
    gMobileMenu.pointerMode = true;
    gMobileMenu.pointerState[0] = static_cast<OSPointerState>(3);
    gMobileMenu.pointerCoords[0] = CVector2D(300.0f, 50.0f);
    probe->lastCoords = CVector2D(300.0f, 40.0f);
    probe->scrollPos = -100.0f;
    screen->Update(0.1f);
    CHECK(Near(probe->scrollPos, -40.0f));
    CHECK(Near(probe->lastCoords.y, 50.0f));
    // x <= 200 falls back to auto-scroll.
    gMobileMenu.pointerCoords[0] = CVector2D(200.0f, 90.0f);
    screen->Update(0.1f);
    CHECK(Near(probe->scrollPos, -38.0f));
    gMobileMenu.pointerMode = false;
    gMobileMenu.pointerState[0] = OSPointerState_0;
    gMobileMenu.pointerCoords[0] = CVector2D(0.0f, 0.0f);

    // Render: two normal lines + criminal-rating footer.
    statLines = {{"L1", "V1"}, {"L2", "V2"}};
    statBars = {0, 0};
    probe->scrollPos = -200.0f;
    draws.clear();
    sliders.clear();
    screen->Render(7);
    CHECK(cntSelectRender == 1);
    CHECK(lastSelectRenderArg == 7);
    CHECK(draws.size() == 6); // 2 labels, 2 values, 2 footer
    CHECK(draws[0].text == "L1" && draws[0].align == 0 &&
          draws[0].font == 1 && draws[0].alpha == 255);
    CHECK(Near(draws[0].posX, 210.0f) && Near(draws[0].posY, 88.5f));
    CHECK(Near(draws[0].sizeX, 210.0f) && Near(draws[0].sizeY, 17.0f));
    CHECK(draws[1].text == "V1" && draws[1].align == 2);
    CHECK(Near(draws[1].posX, 460.0f) && Near(draws[1].posY, 88.5f));
    CHECK(draws[2].text == "L2" && Near(draws[2].posY, 122.5f));
    CHECK(draws[4].text == "RATING" && draws[4].font == 3);
    CHECK(Near(draws[4].posX, 20.0f) && Near(draws[4].posY, 480.0f));
    // Rating number x = ratingY + 10 (quirk).
    CHECK(draws[5].text == "123" && Near(draws[5].posX, 490.0f) &&
          Near(draws[5].posY, 480.0f));
    CHECK(sliders.empty());

    // Render bar chart: slider instead of value text.
    statLines = {{"BAR", "ignored"}};
    statBars = {5};
    statValue = 500.0f;
    draws.clear();
    screen->Render(0);
    CHECK(sliders.size() == 1);
    CHECK(Near(sliders[0].frac, 0.5f));
    CHECK(Near(sliders[0].posX, 460.0f) &&
          Near(sliders[0].endX, 610.0f));
    CHECK(draws.size() == 3); // label + footer only

    // Render label line: combined string, next value suppressed.
    statLines = {{"STAT328", "first"}, {"L2", "second"}};
    statBars = {0, 0};
    draws.clear();
    sliders.clear();
    screen->Render(0);
    // label, combined (weapon-skill string for STAT328 + space
    // + next value), L2 label, footer x2; L2's value suppressed.
    CHECK(draws.size() == 5);
    CHECK(draws[1].text == "WS_STD second");
    CHECK(draws[2].text == "L2");

    // ST_LAB0 label: combined is value + space + next value.
    statLines = {{"ST_LAB0", "first"}, {"L2", "second"}};
    draws.clear();
    screen->Render(0);
    CHECK(draws.size() == 5);
    CHECK(draws[1].text == "first second");

    // Render alpha at y == 50 is the leaked y-state (0 first).
    statLines = {{"L1", "V1"}};
    statBars = {0};
    probe->scrollPos = 0.0f;
    draws.clear();
    screen->Render(0);
    CHECK(draws[0].alpha == 0);
    CHECK(Near(draws[0].posY, 58.5f));

    // Render with no lines: footer + base render only.
    statLines.clear();
    statBars.clear();
    draws.clear();
    int rendersBefore = cntSelectRender;
    screen->Render(3);
    CHECK(draws.size() == 2);
    CHECK(cntSelectRender == rendersBefore + 1);
    CHECK(lastSelectRenderArg == 3);

    delete screen;
    CHECK(cntItemDtor == 8);

    if (failures == 0)
        std::printf("all StatsScreen tests passed\n");
    return failures ? 1 : 0;
}
