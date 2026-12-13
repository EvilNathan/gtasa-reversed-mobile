// Host tests for CMenuSystem (source/game/HUD/MenuSystem.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_menu_system.cpp source/game/HUD/MenuSystem.cpp
//       -o /tmp/test_menu_system
// Stubs for already-reversed classes (CFont, CMenuManager,
// CSprite2d, CAudioEngine, CHID, CPad, CTimer,
// CVehicleModelInfo) are weak; the rest are strong test doubles.
// No libc/std/new/delete/vtable stubs.
#include "../source/game/HUD/MenuSystem.h"
#include "../source/game/HUD/HID.h"
#include "../source/game/Core/Pad.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

struct Colour {
    uint8 r, g, b, a;
};

// ---- stub state ------------------------------------------------------------
static double stubTime = 100.0;
static bool stubKeyboard;
static bool stubHIDPressed[128], stubHIDPos[128], stubHIDNeg[128];
static int16 stubPad[0x80];
static std::vector<int> audioEvents;
static std::vector<std::string> textKeys;
static int cntDrawWindow, cntDrawRect, cntPrint, cntInsertNumber;
static float lastWindowRect[4], lastRect[4];
static std::string lastWindowTitle;
static int lastWindowDim, lastWindowA, lastWindowB;
static Colour lastWindowColour, lastRectColour, lastFontColour;
static float printX[32], printY[32];
static uint16 printFirst[32];
static float lastScale, minScale;
static int cntSetScale;
static float stubStringWidth = 10.0f;
static int lastInsertFirst, lastInsertSecond;
static int lastOrientation, lastFontStyle, lastDropShadow;

static void ClearRecords()
{
    audioEvents.clear();
    textKeys.clear();
    cntDrawWindow = cntDrawRect = cntPrint = cntInsertNumber = 0;
    cntSetScale = 0;
    minScale = 1e9f;
    std::memset(stubPad, 0, sizeof(stubPad));
    std::memset(stubHIDPressed, 0, sizeof(stubHIDPressed));
    std::memset(stubHIDPos, 0, sizeof(stubHIDPos));
    std::memset(stubHIDNeg, 0, sizeof(stubHIDNeg));
    stubKeyboard = false;
    stubTime += 10.0;
}

// ---- globals ---------------------------------------------------------------
struct RsGlobalStub {
    void* appName;
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStub stubRsGlobal asm("RsGlobal");
Colour stubHudColour[16] asm("HudColour");
alignas(16) uint8 stubTheText[0x100] asm("TheText");
WEAK alignas(16) uint8 stubFrontEndMenuManager[0x100]
    asm("FrontEndMenuManager");
WEAK alignas(16) uint8 stubAudioEngine[0x100] asm("AudioEngine");
WEAK Colour stubVehicleColourTable[128]
    asm("_ZN17CVehicleModelInfo21ms_vehicleColourTableE");
WEAK bool CTimer::m_UserPause;
WEAK bool CTimer::m_CodePause;

// ---- external function doubles ---------------------------------------------
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args

EXT(void, CRGBACtor, "_ZN5CRGBAC1Ehhhh",
    (Colour* self, int r, int g, int b, int a)) {
    *self = Colour{uint8(r), uint8(g), uint8(b), uint8(a)};
}
EXT(void, CRGBADtor, "_ZN5CRGBAD1Ev", (Colour*)) {}
EXT(uint16*, TextGet, "_ZN5CText3GetEPKc", (void*, char const* key)) {
    textKeys.push_back(key ? key : "(null)");
    static uint16 buffer[64];
    int i = 0;
    if (key)
        for (; key[i] && i < 63; i++)
            buffer[i] = uint16(key[i]);
    buffer[i] = 0;
    return buffer;
}
EXT(void, InsertNumber, "_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_",
    (uint16* src, int a, int b, int, int, int, int, uint16* dst)) {
    cntInsertNumber++;
    lastInsertFirst = a;
    lastInsertSecond = b;
    int i = 0;
    for (; src[i]; i++)
        dst[i] = src[i];
    dst[i] = 0;
}
EXT(bool, KeyboardPressed, "_Z19LIB_KeyboardPressed13OSKeyboardKey",
    (int)) {
    return stubKeyboard;
}
double OS_TimeAccurate() { return stubTime; }

WEXT(void, FontPrintString, "_ZN5CFont11PrintStringEffPt",
     (float x, float y, uint16* str)) {
    if (cntPrint < 32) {
        printX[cntPrint] = x;
        printY[cntPrint] = y;
        printFirst[cntPrint] = str[0];
    }
    cntPrint++;
}
WEXT(float, FontGetStringWidth, "_ZN5CFont14GetStringWidthEPthh",
     (uint16*, int, int)) {
    return stubStringWidth * lastScale;
}
WEXT(void, FontSetScale, "_ZN5CFont8SetScaleEf", (float scale)) {
    lastScale = scale;
    if (scale < minScale)
        minScale = scale;
    cntSetScale++;
}
WEXT(void, FontSetColor, "_ZN5CFont8SetColorE5CRGBA", (Colour* c)) {
    lastFontColour = *c;
}
WEXT(void, FontSetFontStyle, "_ZN5CFont12SetFontStyleEh", (int style)) {
    lastFontStyle = style;
}
WEXT(void, FontSetDropShadow, "_ZN5CFont21SetDropShadowPositionEa",
     (int amount)) {
    lastDropShadow = amount;
}
WEXT(void, FontSetDropColor, "_ZN5CFont12SetDropColorE5CRGBA",
     (Colour*)) {}
WEXT(void, FontSetOrientation, "_ZN5CFont14SetOrientationEh",
     (int orientation)) {
    lastOrientation = orientation;
}
WEXT(void, MenuManagerDrawWindow,
     "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh",
     (void*, float* rect, char* title, int dim, Colour* colour, int a,
      int b)) {
    cntDrawWindow++;
    std::memcpy(lastWindowRect, rect, sizeof(lastWindowRect));
    lastWindowTitle = title ? title : "(null)";
    lastWindowDim = dim;
    lastWindowColour = *colour;
    lastWindowA = a;
    lastWindowB = b;
}
WEXT(void, Sprite2dDrawRect, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA",
     (float* rect, Colour* colour)) {
    cntDrawRect++;
    std::memcpy(lastRect, rect, sizeof(lastRect));
    lastRectColour = *colour;
}
WEXT(void, AudioReport, "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     (void*, int event, float, float)) {
    audioEvents.push_back(event);
}

WEAK CPad* CPad::GetPad(int32)
{
    return reinterpret_cast<CPad*>(stubPad);
}
WEAK bool CHID::IsPressed(HIDMapping mapping, float*)
{
    return stubHIDPressed[mapping];
}
WEAK bool CHID::IsPressedPositive(HIDMapping mapping)
{
    return stubHIDPos[mapping];
}
WEAK bool CHID::IsPressedNegative(HIDMapping mapping)
{
    return stubHIDNeg[mapping];
}

// Pad field helpers (offsets TERAMATI from Pad.h).
static void SetPad(int offset, int16 value)
{
    stubPad[offset / 2] = value;
}

int main()
{
    stubRsGlobal = RsGlobalStub{nullptr, 640, 448};
    for (int i = 0; i < 16; i++)
        stubHudColour[i] = Colour{uint8(10 + i), uint8(20 + i),
                                  uint8(30 + i), 255};
    for (int i = 0; i < 128; i++)
        stubVehicleColourTable[i] = Colour{200, 200, 200, 255};

    // ---- standard menu creation + insert + activate -----------------------
    ClearRecords();
    char title[] = "TITLE";
    uint8 menu = CMenuSystem::CreateNewMenu(0, title, 100.0f, 50.0f,
                                            80.0f, 9, 1, 1, 2);
    CHECK(menu == 0);
    CHECK(CMenuSystem::NumMenusInUse() == 1);
    CHECK(CMenuSystem::MenuInUse[0] == 1);
    CSelectableMenu* m = MenuNumber[0];
    CHECK(m->type == 0);
    CHECK(m->TotalColumnsInThisMenu == 4); // clamped from 9
    CHECK(m->TotalItemsInThisMenu == 0);
    CHECK(m->InputEnabled == 1 && m->UseDPad == 1 && m->border);
    CHECK_F(m->x_pos, 100.0f);
    CHECK_F(m->y_pos, 50.0f);
    CHECK_F(m->ColumnSize[3], 80.0f);
    CHECK(m->ItemOrientation[2] == 2);
    CHECK(m->HeaderOrientation[2] == -1);
    CHECK(std::strcmp(m->MainHeader, "TITLE") == 0);
    CHECK(m->CurrentSelectedItem == 0);
    CHECK(m->CurrentOptionInUse == -99);
    CHECK(CMenuSystem::CheckForAccept(0) == -99);
    CHECK(CMenuSystem::CheckForSelected(1) == -99); // not in use

    char header[] = "HEAD";
    char item0[] = "ITEM0", item1[] = "ITEM1", item2[] = "ITEM2";
    CMenuSystem::InsertMenu(0, 0, header, item0, item1, nullptr, item2,
                            nullptr, nullptr, nullptr, nullptr, nullptr,
                            nullptr, nullptr, nullptr);
    CHECK(std::strcmp(m->ColumnHeader[0], "HEAD") == 0);
    CHECK(m->TotalItemsInThisMenu == 4); // last non-empty row + 1
    CHECK(m->FirstNumberToInsert[0][1] == -1);
    char other[] = "OTHER";
    CMenuSystem::InsertMenu(0, 1, nullptr, other, nullptr, nullptr,
                            nullptr, nullptr, nullptr, nullptr, nullptr,
                            nullptr, nullptr, nullptr, nullptr);
    CHECK(m->TotalItemsInThisMenu == 4); // column != 0: no recount
    CHECK(m->ColumnHeader[1][0] == '\0');
    char numbered[] = "NUM";
    CMenuSystem::InsertOneMenuItemWithNumber(0, 1, 3, numbered, 42, 7);
    CHECK(m->FirstNumberToInsert[1][3] == 42);
    CHECK(m->SecondNumberToInsert[1][3] == 7);
    CHECK(m->TotalItemsInThisMenu == 4); // recount still column 0

    CMenuSystem::SetColumnWidth(0, 1, 120);
    CHECK_F(m->ColumnSize[1], 120.0f);
    CMenuSystem::SetColumnOrientation(0, 1, 0);
    CMenuSystem::SetHeaderOrientation(0, 1, 1);
    CHECK(m->ItemOrientation[1] == 0 && m->HeaderOrientation[1] == 1);
    CMenuSystem::SetColumnHeader(0, 1, nullptr);
    CHECK(m->ColumnHeader[1][0] == '\0');
    CMenuSystem::SetDPadInput(0, 0);
    CHECK(m->UseDPad == 0);
    CMenuSystem::SetDPadInput(0, 1);
    float px = 0, py = 0;
    CMenuSystem::GetMenuPosition(0, &px, &py);
    CHECK_F(px, 100.0f);
    CHECK_F(py, 50.0f);

    // ActivateItems: selected item deactivated -> advance to usable.
    CMenuSystem::SetActiveMenuItem(0, 0);
    CMenuSystem::ActivateItems(0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0);
    CHECK(m->CurrentSelectedItem == 1);
    // HighlightOneItem also reactivates (quirk).
    CMenuSystem::HighlightOneItem(0, 0, 1);
    CHECK(m->ItemHighlight[0] == 1 && m->ItemActive[0] == 1);
    // ActivateOneItem with nothing usable -> reset to 0.
    CMenuSystem::ActivateItems(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    CMenuSystem::SetActiveMenuItem(0, 3);
    CMenuSystem::ActivateOneItem(0, 3, 0);
    CHECK(m->CurrentSelectedItem == 0);
    CMenuSystem::ActivateItems(0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0);

    // ---- DisplayStandardMenu ---------------------------------------------
    ClearRecords();
    m->TotalColumnsInThisMenu = 2;
    stubStringWidth = 10.0f;
    CMenuSystem::Display(0, 1);
    CHECK(cntDrawWindow == 1);
    CHECK(lastWindowTitle == "TITLE");
    CHECK(lastWindowDim == 0);
    CHECK(lastWindowColour.a == 190);
    CHECK(lastWindowA == 0 && lastWindowB == 1);
    // right = 100+20+(80+120), top = 70 + (16*4+50) (empty header col)
    CHECK_F(lastWindowRect[0], 100.0f);
    CHECK_F(lastWindowRect[1], 184.0f);
    CHECK_F(lastWindowRect[2], 320.0f);
    CHECK_F(lastWindowRect[3], 50.0f);
    CHECK(lastFontStyle == 1 && lastDropShadow == 2);
    // 1 header (col 0) + items: col0 rows 0,1,3 + col1 rows 0,3
    CHECK(cntPrint == 6);
    CHECK(cntInsertNumber == 5);
    // header x = 100+10+80 (orientation 2), y = 50+20
    CHECK_F(printX[0], 190.0f);
    CHECK_F(printY[0], 70.0f);
    // first item row y = 50+40 (rowOffset, empty header present)
    CHECK_F(printY[1], 90.0f);
    // dimmed display: dimAmount 120
    ClearRecords();
    CMenuSystem::DisplayStandardMenu(0, 0);
    CHECK(lastWindowDim == 120);

    // String shrink: width 100*scale vs column 80 -> factor drops.
    ClearRecords();
    stubStringWidth = 100.0f;
    CMenuSystem::DisplayStandardMenu(0, 1);
    CHECK(minScale < 0.85f);
    stubStringWidth = 10.0f;

    // ---- InputStandardMenu -------------------------------------------------
    ClearRecords();
    CMenuSystem::CurrentMenuInUse = 1; // not in use -> repaired to 0
    SetPad(0x1E, 1);                   // triangle newly pressed
    CMenuSystem::InputStandardMenu(0);
    CHECK(CMenuSystem::CurrentMenuInUse == 0);
    CHECK(audioEvents.size() == 1 && audioEvents[0] == 2);

    ClearRecords();
    CMenuSystem::SetActiveMenuItem(0, 1);
    SetPad(0x20, 1); // cross newly pressed
    CMenuSystem::InputStandardMenu(0);
    CHECK(m->CurrentOptionInUse == 1);
    CHECK(audioEvents.size() == 1 && audioEvents[0] == 1);
    CHECK(CMenuSystem::CheckForAccept(0) == 1);

    // Down: skips empty row 2, lands on row 3; option cleared.
    ClearRecords();
    stubHIDPos[HID_MAPPING_PED_MOVE_Y] = true;
    CMenuSystem::InputStandardMenu(0);
    CHECK(m->CurrentSelectedItem == 3);
    // Option is cleared at the start of the next Input call.
    CHECK(m->CurrentOptionInUse == 1);
    CHECK(audioEvents.size() == 1 && audioEvents[0] == 3);
    // Throttle: immediate second down does nothing.
    stubHIDPos[HID_MAPPING_PED_MOVE_Y] = true;
    CMenuSystem::InputStandardMenu(0);
    CHECK(m->CurrentSelectedItem == 3);
    // Down again after throttle wraps to row 0.
    stubTime += 1.0;
    CMenuSystem::InputStandardMenu(0);
    CHECK(m->CurrentSelectedItem == 0);
    // Up via DPad mapping wraps to row 3.
    ClearRecords();
    stubHIDPressed[HID_MAPPING_MENU_UP] = true;
    CMenuSystem::InputStandardMenu(0);
    CHECK(m->CurrentSelectedItem == 3);

    // ---- grid menu ---------------------------------------------------------
    ClearRecords();
    stubVehicleColourTable[0] = Colour{10, 10, 10, 255};
    uint8 grid = CMenuSystem::CreateNewMenu(1, nullptr, 20.0f, 30.0f,
                                            40.0f, 2, 1, 1, 0);
    CHECK(grid == 1);
    CSelectableMenu* g = MenuNumber[1];
    CHECK(g->type == 1 && g->TotalColumnsInThisMenu == 2);
    CHECK(g->TotalItemsInThisMenu == 4);
    CHECK_F(g->ColumnSize[0], 40.0f);
    // FillGrid quirk: dark colour 0 is accepted repeatedly.
    for (int i = 0; i < 64; i++)
        CHECK(g->CarColsNum[i] == 0);
    CHECK(CMenuSystem::GetCarColourFromGrid(1, 5) == 0);
    CHECK(CMenuSystem::FindCarColourFromGrid(1, 0) == 0);
    CHECK(CMenuSystem::FindCarColourFromGrid(1, 99) == 0); // quirk
    CHECK(CMenuSystem::IsCarColourInGrid(1, 0));
    CHECK(!CMenuSystem::IsCarColourInGrid(1, 99));

    ClearRecords();
    CMenuSystem::DisplayGridMenu(1, 1);
    CHECK(cntDrawWindow == 1);
    CHECK(lastWindowTitle == "(null)");
    CHECK_F(lastWindowRect[1], 110.0f); // 30 + 40*2
    CHECK_F(lastWindowRect[2], 100.0f); // 20 + 40*2
    CHECK(cntDrawRect == 5);            // selection + 4 cells
    CHECK(lastRectColour.r == 10);

    // Grid input movement + bounds.
    ClearRecords();
    stubHIDPos[HID_MAPPING_PED_MOVE_Y] = true; // down: +2
    CMenuSystem::InputGridMenu(1);
    CHECK(g->CurrentSelectedItem == 2);
    ClearRecords();
    stubHIDPos[HID_MAPPING_PED_MOVE_X] = true; // right: +1
    CMenuSystem::InputGridMenu(1);
    CHECK(g->CurrentSelectedItem == 3);
    ClearRecords();
    stubHIDPos[HID_MAPPING_PED_MOVE_X] = true; // right at end: stays
    CMenuSystem::InputGridMenu(1);
    CHECK(g->CurrentSelectedItem == 3);
    ClearRecords();
    stubHIDNeg[HID_MAPPING_PED_MOVE_Y] = true; // up: -2
    CMenuSystem::InputGridMenu(1);
    CHECK(g->CurrentSelectedItem == 1);
    ClearRecords();
    stubHIDNeg[HID_MAPPING_PED_MOVE_X] = true; // left: -1
    CMenuSystem::InputGridMenu(1);
    CHECK(g->CurrentSelectedItem == 0);
    // Accept in grid: no audio event. (ItemActive is not
    // initialised for grid menus in the original; set it here.)
    g->ItemActive[0] = 1;
    ClearRecords();
    SetPad(0x20, 1);
    CMenuSystem::InputGridMenu(1);
    CHECK(g->CurrentOptionInUse == 0);
    CHECK(audioEvents.empty());

    // ---- Process(-99) -------------------------------------------------------
    ClearRecords();
    CMenuSystem::CurrentMenuInUse = 0;
    m->InputEnabled = 0;
    g->InputEnabled = 0;
    CMenuSystem::Process(-99);
    // Display(0,0) + Display(1,0) + Display(0,1): 3 windows.
    CHECK(cntDrawWindow == 3);
    ClearRecords();
    CMenuSystem::Process(1);
    CHECK(cntDrawWindow == 1);
    ClearRecords();
    CMenuSystem::Initialise();
    CHECK(CMenuSystem::NumMenusInUse() == 0);
    CHECK(CMenuSystem::CurrentMenuInUse == 0);
    CHECK(!CMenuSystem::MenuInUse[0] && !CMenuSystem::MenuInUse[1]);
    CMenuSystem::Process(-99);
    CHECK(cntDrawWindow == 0);

    // ---- FillGrid bright table: only colour 127 survives -------------------
    ClearRecords();
    stubVehicleColourTable[0] = Colour{200, 200, 200, 255};
    uint8 grid2 = CMenuSystem::CreateNewMenu(1, nullptr, 0.0f, 0.0f,
                                             10.0f, 99, 0, 0, 0);
    CHECK(grid2 == 0);
    CHECK(MenuNumber[0]->TotalColumnsInThisMenu == 8); // clamped
    CHECK(MenuNumber[0]->TotalItemsInThisMenu == 64);
    // First colour is accepted unconditionally (numColours == 0
    // skips the scan); the rest are colour 127.
    CHECK(MenuNumber[0]->CarColsNum[0] == 0);
    for (int i = 1; i < 64; i++)
        CHECK(MenuNumber[0]->CarColsNum[i] == 127);
    CMenuSystem::SwitchOffMenu(0);
    CHECK(CMenuSystem::NumMenusInUse() == 0);

    // Other type: only type/MenuInUse set.
    uint8 otherMenu = CMenuSystem::CreateNewMenu(7, nullptr, 1.0f, 2.0f,
                                                 3.0f, 1, 1, 1, 1);
    CHECK(MenuNumber[otherMenu]->type == 7);
    ClearRecords();
    CMenuSystem::Display(otherMenu, 1);
    CMenuSystem::Input(otherMenu);
    CHECK(cntDrawWindow == 0 && cntDrawRect == 0);
    CMenuSystem::Initialise();

    if (failures == 0)
        std::printf("all menu system tests passed\n");
    return failures ? 1 : 0;
}
