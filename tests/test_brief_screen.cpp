// Host tests for BriefScreen
// (source/game/HUD/BriefScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_brief_screen.cpp
//       source/game/HUD/BriefScreen.cpp
//       -o /tmp/test_brief_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CMessages, CFont, CHID, CRGBA, gMobileMenu) are weak and come
// first; the not-yet-reversed CharSelectScreen base is a strong
// test double. No libc/std/new/delete/vtable/typeinfo stubs, no
// vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/BriefScreen.h"
#include "../source/game/HUD/Messages.h"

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
static const char* lastCharTitle;
static bool lastCharBack;
static int cntCharDtor, cntCharUpdate, cntCharRender, cntGetMenuLeft;
static float lastCharUpdateDt, stubMenuLeft = 30.0f;
static int lastCharRenderArg;
static int cntMenuDrawBack;
static bool lastMenuDrawBackArg;
static float stubFontHeight = 10.0f;
static int stubNumLines = 2;
struct DrawCall {
    int32 align, font;
    CRGBA colour;
    bool shadow, wrap;
    CVector2D pos, size;
} drawCalls[64];
static int cntDraw;
struct InsertCall {
    uint16* src;
    int32 numbers[6];
    uint16* dst;
} insertCalls[64];
static int cntInsert, cntInsertString;
static uint16* lastInsertStringDst;
static uint16* lastInsertStringSrc;
static bool hidImplements[128], hidPressed[128];
static bool hidPressedPositive[128], hidPressedNegative[128];

// ---- globals (weak: already-reversed data) ---------------------------------
WEAK alignas(16) uint8 stubMobileMenu[sizeof(MobileMenu)]
    asm("gMobileMenu");
WEAK MobileSettingsEntry stubSettings[MS_MAX]
    asm("_ZN14MobileSettings8settingsE");
WEAK uint16 stubGxtString[256] asm("gGxtString");
WEAK alignas(8) uint8 stubRsGlobal[0x10] asm("RsGlobal");
WEAK int32 stubLastDevice asm("lastDevice");
WEAK CPreviousMessage CMessages::PreviousBriefs[20];

static MobileMenu& menu() {
    return *reinterpret_cast<MobileMenu*>(stubMobileMenu);
}
static int32& rsHeight() {
    return *reinterpret_cast<int32*>(stubRsGlobal + 0xC);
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
WEAK void MenuScreen::DrawBack(bool drawSelectHelp) {
    cntMenuDrawBack++;
    lastMenuDrawBackArg = drawSelectHelp;
}
WEAK bool MenuScreen::IsFlow() { return false; }

WEAK SelectScreen::~SelectScreen() {
    std::free(items.dataPtr);
    std::free(selected.dataPtr);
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

WEAK void CMessages::InsertNumberInString(uint16* src, int32 n1,
                                          int32 n2, int32 n3,
                                          int32 n4, int32 n5,
                                          int32 n6, uint16* dst) {
    if (cntInsert < 64)
        insertCalls[cntInsert] = {src, {n1, n2, n3, n4, n5, n6}, dst};
    cntInsert++;
}
WEAK void CMessages::InsertStringInString(uint16* dst,
                                          uint16* insert) {
    cntInsertString++;
    lastInsertStringDst = dst;
    lastInsertStringSrc = insert;
}

WEXT(CVector2D, MenuScreenDrawTextDirect,
     "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
     "9CVector2DS3_bPi",
     (void*, uint16*, int32 align, int32 font, CRGBA* colour,
      bool shadow, CVector2D pos, CVector2D size, bool wrap,
      int32* numLines)) {
    if (cntDraw < 64)
        drawCalls[cntDraw] = {align, font, *colour, shadow, wrap,
                              pos, size};
    cntDraw++;
    if (numLines)
        *numLines = stubNumLines;
    return CVector2D(pos.x, pos.x + size.x);
}
WEXT(float, CFontGetHeight, "_ZN5CFont9GetHeightEb", (bool)) {
    return stubFontHeight;
}
WEXT(bool, CHIDImplements, "_ZN4CHID10ImplementsE10HIDMapping",
     (int32 mapping)) {
    return hidImplements[mapping];
}
WEXT(bool, CHIDIsPressed, "_ZN4CHID9IsPressedE10HIDMappingPf",
     (int32 mapping, float*)) {
    return hidPressed[mapping];
}
WEXT(bool, CHIDIsPressedPositive,
     "_ZN4CHID17IsPressedPositiveE10HIDMapping", (int32 mapping)) {
    return hidPressedPositive[mapping];
}
WEXT(bool, CHIDIsPressedNegative,
     "_ZN4CHID17IsPressedNegativeE10HIDMapping", (int32 mapping)) {
    return hidPressedNegative[mapping];
}

// ---- strong test double: CharSelectScreen (not reversed yet) ---------------
CharSelectScreen::CharSelectScreen(const char* title, bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {
    lastCharTitle = title;
    lastCharBack = withBack;
}
CharSelectScreen::~CharSelectScreen() { cntCharDtor++; }
void CharSelectScreen::Update(float dt) {
    cntCharUpdate++;
    lastCharUpdateDt = dt;
}
void CharSelectScreen::Render(int a) {
    cntCharRender++;
    lastCharRenderArg = a;
}
float CharSelectScreen::GetMenuLeft() {
    cntGetMenuLeft++;
    return stubMenuLeft;
}

// ---- test shell --------------------------------------------------------------
struct TestBrief : BriefScreen {
    using BriefScreen::fBriefDisplay;
    using BriefScreen::lastCoords;
    using BriefScreen::numBriefs;
};

static uint16 briefText[20][4];
static uint16 briefShort[20][4];

static void resetState() {
    std::memset(hidImplements, 0, sizeof(hidImplements));
    std::memset(hidPressed, 0, sizeof(hidPressed));
    std::memset(hidPressedPositive, 0, sizeof(hidPressedPositive));
    std::memset(hidPressedNegative, 0, sizeof(hidPressedNegative));
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
    for (int i = 0; i < 20; i++) {
        CPreviousMessage& b = CMessages::PreviousBriefs[i];
        std::memset(&b, 0, sizeof(b));
        b.pMessage = briefText[i];
        b.pShortMessage = briefShort[i];
        for (int n = 0; n < 6; n++)
            (&b.NumberToInsert)[n] = i * 10 + n;
    }
    stubLastDevice = 0;
    rsHeight() = 448;
    stubFontHeight = 10.0f;
    stubNumLines = 2; // per-brief height: 10 * 3.5 / 1 = 35
    stubMenuLeft = 30.0f;
    cntDraw = cntInsert = cntInsertString = 0;
    cntCharUpdate = cntCharRender = cntGetMenuLeft = 0;
    cntMenuDrawBack = 0;
}

int main() {
    // Ctor: first null pMessage caps numBriefs; fBriefDisplay
    // starts at 200 - total height (2 briefs * 35 = 70).
    resetState();
    CMessages::PreviousBriefs[2].pMessage = nullptr;
    {
        TestBrief brief;
        CHECK(std::strcmp(lastCharTitle, "FEH_BRI") == 0);
        CHECK(lastCharBack);
        CHECK(brief.numBriefs == 2);
        CHECK_F(brief.fBriefDisplay, 130.0f);
        // Newest first: entry 1 drawn before entry 0, at y 0/35,
        // alpha 0 in ComputeTotalHeight, width 630 - left.
        CHECK(cntDraw == 2);
        CHECK(cntInsert == 2 && cntInsertString == 2);
        CHECK(insertCalls[0].src == briefText[1]);
        CHECK(insertCalls[0].numbers[0] == 10);
        CHECK(insertCalls[0].numbers[5] == 15);
        CHECK(insertCalls[0].dst == stubGxtString);
        CHECK(lastInsertStringDst == stubGxtString);
        CHECK(drawCalls[0].align == 0 && drawCalls[0].font == 1);
        CHECK(drawCalls[0].colour.a == 0);
        CHECK(drawCalls[0].shadow && drawCalls[0].wrap);
        CHECK_F(drawCalls[0].pos.x, 30.0f);
        CHECK_F(drawCalls[0].pos.y, 0.0f);
        CHECK_F(drawCalls[0].size.x, 600.0f);
        CHECK_F(drawCalls[0].size.y, 20.0f);
        CHECK_F(drawCalls[1].pos.y, 35.0f);
        CHECK(cntGetMenuLeft == 4); // twice per brief
    }

    // Ctor: all 20 present keeps numBriefs at 20.
    resetState();
    {
        TestBrief brief;
        CHECK(brief.numBriefs == 20);
        CHECK_F(brief.fBriefDisplay, 200.0f - 20 * 35.0f);
    }

    // ComputeTotalHeight skips null entries inside the range and
    // scales by RsGlobal height / 448.
    resetState();
    CMessages::PreviousBriefs[3].pMessage = nullptr;
    {
        TestBrief brief; // numBriefs == 3
        brief.numBriefs = 5;
        CMessages::PreviousBriefs[3].pMessage = nullptr;
        cntDraw = 0;
        CHECK_F(brief.ComputeTotalHeight(), 4 * 35.0f);
        CHECK(cntDraw == 4);
        rsHeight() = 896;
        CHECK_F(brief.ComputeTotalHeight(), 4 * 17.5f);
        rsHeight() = 448;
    }

    // Render: fade alpha from y, forwards arg to base Render.
    resetState();
    CMessages::PreviousBriefs[2].pMessage = nullptr;
    {
        TestBrief brief;
        brief.fBriefDisplay = 50.0f;
        cntDraw = 0;
        brief.Render(7);
        CHECK(cntDraw == 2);
        CHECK(drawCalls[0].colour.a == 0);   // 50/50 - 1 = 0
        CHECK_F(drawCalls[0].pos.y, 50.0f);
        CHECK(drawCalls[1].colour.a == 178); // y=85: 0.7*255=178.5
        CHECK_F(drawCalls[1].pos.y, 85.0f);
        CHECK(cntCharRender == 1 && lastCharRenderArg == 7);

        brief.fBriefDisplay = 200.0f;
        cntDraw = 0;
        brief.Render(0);
        CHECK(drawCalls[0].colour.a == 255);

        brief.numBriefs = 1;
        brief.fBriefDisplay = 430.0f;
        cntDraw = 0;
        brief.Render(0);
        CHECK(drawCalls[0].colour.a == 0); // (410-430)/20 + 1 = 0
        brief.fBriefDisplay = 420.0f;
        cntDraw = 0;
        brief.Render(0);
        CHECK(drawCalls[0].colour.a == 127); // 0.5*255 = 127.5
    }

    // Update scroll down (MENU_DOWN implemented + pressed):
    // -dt*1.5*70, then clamp to [150-total, 100] = [80, 100].
    resetState();
    CMessages::PreviousBriefs[2].pMessage = nullptr;
    {
        TestBrief brief;
        brief.fBriefDisplay = 95.0f;
        hidImplements[60] = true;
        hidPressed[60] = true;
        menu().pointerCoords[0] = CVector2D(11.0f, 22.0f);
        brief.Update(0.1f); // 95 - 10.5 = 84.5, inside clamp
        CHECK_F(brief.fBriefDisplay, 84.5f);
        CHECK_F(brief.lastCoords.x, 11.0f);
        CHECK_F(brief.lastCoords.y, 22.0f);
        CHECK(cntCharUpdate == 1);
        CHECK_F(lastCharUpdateDt, 0.1f);
        brief.Update(0.1f); // 74 -> clamped up to 80
        CHECK_F(brief.fBriefDisplay, 80.0f);
    }

    // Update scroll up via LOOK_Y fallback (nothing implemented):
    // +dt*1.5*70, clamped to at most 100.
    resetState();
    CMessages::PreviousBriefs[2].pMessage = nullptr;
    {
        TestBrief brief;
        brief.fBriefDisplay = 95.0f;
        hidPressedNegative[29] = true;
        brief.Update(0.1f); // 105.5 -> 100
        CHECK_F(brief.fBriefDisplay, 100.0f);
    }

    // Update auto-scroll with no input and no pointer drag.
    resetState();
    CMessages::PreviousBriefs[2].pMessage = nullptr;
    {
        TestBrief brief;
        brief.fBriefDisplay = 90.0f;
        brief.Update(0.1f); // +0.1*0.15*70 = 1.05
        CHECK_F(brief.fBriefDisplay, 91.05f);
    }

    // Update pointer drag: pointerMode + state 3 + x > 200 moves
    // by the y delta; x <= 200 falls back to auto-scroll.
    resetState();
    CMessages::PreviousBriefs[2].pMessage = nullptr;
    {
        TestBrief brief;
        brief.fBriefDisplay = 90.0f;
        brief.lastCoords = CVector2D(300.0f, 100.0f);
        menu().pointerMode = true;
        menu().pointerState[0] = static_cast<OSPointerState>(3);
        menu().pointerCoords[0] = CVector2D(300.0f, 105.0f);
        brief.Update(0.1f); // +5
        CHECK_F(brief.fBriefDisplay, 95.0f);
        CHECK_F(brief.lastCoords.y, 105.0f);
        menu().pointerCoords[0] = CVector2D(150.0f, 130.0f);
        brief.Update(0.1f); // auto-scroll +1.05
        CHECK_F(brief.fBriefDisplay, 96.05f);
    }

    // Clamp quirk: no briefs -> lower bound 150 beats the 100 cap.
    resetState();
    CMessages::PreviousBriefs[0].pMessage = nullptr;
    {
        TestBrief brief;
        CHECK(brief.numBriefs == 0);
        brief.fBriefDisplay = 90.0f;
        brief.Update(0.1f);
        CHECK_F(brief.fBriefDisplay, 150.0f);
    }

    // DrawBack always forwards false.
    resetState();
    CMessages::PreviousBriefs[0].pMessage = nullptr;
    {
        TestBrief brief;
        brief.DrawBack(true);
        CHECK(cntMenuDrawBack == 1);
        CHECK(!lastMenuDrawBackArg);
    }

    // Deleting through the base runs the base destructor chain.
    resetState();
    CMessages::PreviousBriefs[0].pMessage = nullptr;
    {
        int before = cntCharDtor;
        MenuScreen* screen = new BriefScreen();
        delete screen;
        CHECK(cntCharDtor == before + 1);
    }

    if (failures == 0)
        std::printf("all BriefScreen tests passed\n");
    return failures ? 1 : 0;
}
