// CMenuSystem reimplementation from the arm64 disassembly at
// 0x520EC4..0x523118 of the locked libGTASA.so (SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
// Quirks of the original are kept as-is and marked "quirk";
// uncertain claims are labelled INFERENSI / BELUM TERBUKTI.

#include "MenuSystem.h"

#include "HID.h"          // CHID (reversed)
#include "../Core/Pad.h"  // CPad (reversed)
#include "../Core/Timer.h" // CTimer (reversed), OS_TimeAccurate

#include <cstring>
#include <new>

// ---- external declarations (minimal, see header dedupe note) ----

// CRGBA (Renderer/color.h, size 4). User ctor+dtor like the
// original, so by-value arguments pass by invisible reference.
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // 0x6C5998
    ~CRGBA() {} // inlined empty in the original (no symbol;
    // external decl made rev call the gen_stubs BSS stub
    // _ZN5CRGBAD1Ev = execute BSS, batch51 hud.md)
};
VALIDATE_SIZE(CRGBA, 0x4);

// CRect (Maths/Rect.h, size 0x10). Field order TERAMATI from the
// stack stores in DisplayStandardMenu/DisplayGridMenu; note the
// menus pass top > bottom (quirk of the original callers).
class CRect {
public:
    float left, top, right, bottom;
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};
VALIDATE_SIZE(CRect, 0x10);

class CFont { // reversed, Font.cpp
public:
    static void PrintString(float x, float y, uint16* str); // 0x6CDEB0
    static float GetStringWidth(uint16* str, uint8 wholeString,
                                uint8 introText); // 0x6CE760
    static void SetScale(float scale);            // 0x6CEFBC
    static void SetColor(CRGBA colour);           // 0x6CEE0C
    static void SetFontStyle(uint8 style);        // 0x6CEFF8
    static void SetDropShadowPosition(int8 amount); // 0x6CC8E8
    static void SetDropColor(CRGBA colour);       // 0x6CF0F0
    static void SetOrientation(uint8 orientation); // 0x6CF1DC
};

class CText { // not reversed yet
public:
    uint16* Get(char const* key); // PLT, TheText below
};
extern CText TheText; // 0xCA0888

class CMessages { // not reversed yet
public:
    static void InsertNumberInString(uint16* src, int32 a, int32 b,
                                     int32 c, int32 d, int32 e,
                                     int32 f, uint16* dst);
};

class CMenuManager { // reversed, MenuManager.cpp
public:
    void DrawWindow(CRect const& rect, char* title, uint8 dim,
                    CRGBA colour, uint8 a, uint8 b); // 0x517E08
};
extern CMenuManager FrontEndMenuManager; // 0xC1DE40

// CSprite2d::DrawRect (reversed, Sprite2d.cpp) via asm label:
// HID.h already carries a minimal CSprite2d without DrawRect.
void Sprite2dDrawRect(CRect const& rect, CRGBA const& colour)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");

class CAudioEngine { // reversed, AudioEngine.cpp
public:
    void ReportFrontendAudioEvent(int32 event, float a, float b);
};
extern CAudioEngine AudioEngine; // 0xBB65F8

// HudColour (CHudColours, not reversed yet): the colour array
// starts at the object base (TERAMATI: index 1 at +4, 3 at +0xC,
// 9 at +0x24, 13 at +0x34). 0xC20E91.
extern CRGBA HudColour[] asm("HudColour");

// CVehicleModelInfo::ms_vehicleColourTable (reversed class,
// VehicleModelInfo.cpp), 128 entries at 0xB8D818.
extern CRGBA VehicleColourTable[]
    asm("_ZN17CVehicleModelInfo21ms_vehicleColourTableE");

// RsGlobal (0xC9B320): only maximumWidth/maximumHeight are read.
// Field names INFERENSI, offsets TERAMATI.
struct RsGlobalType {
    void* appName;       // 0x00
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal;

bool LIB_KeyboardPressed(int32 key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");

// ---- owned storage ---------------------------------------------------

CSelectableMenu* MenuNumber[2]; // 0xC21068
uint8 CMenuSystem::MenuInUse[2];     // 0xC21060
int8 CMenuSystem::CurrentMenuInUse;  // 0xC21062
uint8 CMenuSystem::num_menus_in_use; // 0xC21063

// File-local analog-repeat throttle (0xC21078, TERAMATI symbol).
float m_fLastAnalogTime asm("_ZL17m_fLastAnalogTime");

namespace {

void CopyString(char* dst, char* src)
{
    if (src)
        std::strcpy(dst, src); // quirk: unbounded, 10-byte fields
    else
        dst[0] = '\0';
}

bool ItemUsable(CSelectableMenu* menu, int32 item)
{
    return menu->ItemActive[item] && menu->Item[0][item][0] != '\0';
}

// Shared tail of ActivateItems/ActivateOneItem (duplicated in the
// original): advance CurrentSelectedItem to the next usable item,
// wrapping to 0 once; if it ends at/past TotalItems, reset to 0.
// Reads ItemActive/Item at the raw selected index, even out of
// range (quirk, TERAMATI).
void FixSelectedItem(CSelectableMenu* menu)
{
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1)
            menu->CurrentSelectedItem = 0;
        for (;;) {
            const int32 sel = menu->CurrentSelectedItem;
            if (ItemUsable(menu, sel)) {
                if (sel < menu->TotalItemsInThisMenu)
                    return;
                break;
            }
            if (sel >= menu->TotalItemsInThisMenu)
                break;
            menu->CurrentSelectedItem = int8(sel + 1);
        }
    }
    if (menu->CurrentSelectedItem >= menu->TotalItemsInThisMenu)
        menu->CurrentSelectedItem = 0;
}

// TotalItems = last non-empty Item[0] row + 1 (run-length form in
// the original, same result).
void RecountItems(CSelectableMenu* menu)
{
    menu->TotalItemsInThisMenu = 0;
    int32 run = 0;
    for (int row = 0; row < 12; row++) {
        run++;
        if (menu->Item[0][row][0] != '\0') {
            menu->TotalItemsInThisMenu =
                uint8(menu->TotalItemsInThisMenu + run);
            run = 0;
        }
    }
}

bool Paused()
{
    return CTimer::m_UserPause || CTimer::m_CodePause;
}

// Accept-button test shared by InputStandardMenu/InputGridMenu:
// pad cross newly pressed, or (only while paused, quirk) the
// keyboard key 0x35.
bool AcceptPressed()
{
    CPad* pad = CPad::GetPad(0);
    if (pad->NewState.ButtonCross && !pad->OldState.ButtonCross)
        return true;
    return Paused() && LIB_KeyboardPressed(0x35);
}

void AcceptItem(uint8 menu)
{
    CSelectableMenu* m = MenuNumber[menu];
    if (m->ItemActive[m->CurrentSelectedItem])
        m->CurrentOptionInUse = m->CurrentSelectedItem;
}

void ClearStaleOption(uint8 menu)
{
    CSelectableMenu* m = MenuNumber[menu];
    if (m->CurrentOptionInUse != m->CurrentSelectedItem)
        m->CurrentOptionInUse = -99;
}

bool AnalogThrottleElapsed()
{
    return OS_TimeAccurate() - double(m_fLastAnalogTime) > 0.15;
}

bool MenuUpPressed(CSelectableMenu* m)
{
    return CHID::IsPressedNegative(HID_MAPPING_PED_MOVE_Y) ||
           (m->UseDPad && CHID::IsPressed(HID_MAPPING_MENU_UP, nullptr));
}

bool MenuDownPressed(CSelectableMenu* m)
{
    return CHID::IsPressedPositive(HID_MAPPING_PED_MOVE_Y) ||
           (m->UseDPad &&
            CHID::IsPressed(HID_MAPPING_MENU_DOWN, nullptr));
}

bool MenuLeftPressed(CSelectableMenu* m)
{
    return CHID::IsPressedNegative(HID_MAPPING_PED_MOVE_X) ||
           (m->UseDPad &&
            CHID::IsPressed(HID_MAPPING_MENU_LEFT, nullptr));
}

bool MenuRightPressed(CSelectableMenu* m)
{
    return CHID::IsPressedPositive(HID_MAPPING_PED_MOVE_X) ||
           (m->UseDPad &&
            CHID::IsPressed(HID_MAPPING_MENU_RIGHT, nullptr));
}

// Sum of ColumnSize[0..column), truncating the running total to
// uint16 before each addition (quirk, TERAMATI).
int32 ColumnOffset(CSelectableMenu* menu, int32 column)
{
    int32 offset = 0;
    for (int32 i = 0; i < column; i++)
        offset = int32(menu->ColumnSize[i] + float(uint16(offset)));
    return offset;
}

} // namespace

void CMenuSystem::Initialise() // 0x520EC4
{
    SwitchOffMenu(0);
    SwitchOffMenu(1);
    CurrentMenuInUse = 0;
}

void CMenuSystem::SwitchOffMenu(uint8 menu) // 0x520FC8
{
    if (!MenuInUse[menu])
        return;
    delete MenuNumber[menu];
    MenuInUse[menu] = 0;
    num_menus_in_use = uint8(num_menus_in_use - 1);
    int32 i = 0;
    while (i <= 1 && !MenuInUse[i])
        i++;
    CurrentMenuInUse = int8(i == 2 ? 0 : i);
}

uint8 CMenuSystem::CreateNewMenu(uint8 type, char* Header, float x,
                                 float y, float column_size,
                                 uint8 num_columns, uint8 input,
                                 uint8 border,
                                 uint8 orientation) // 0x52105C
{
    // quirk: no bounds check on the slot index.
    const uint8 id = num_menus_in_use;
    CSelectableMenu* menu = new CSelectableMenu;
    MenuNumber[id] = menu;
    MenuInUse[id] = 1;
    menu->type = type;

    if (type == 1) { // grid
        menu->border = border != 0;
        menu->ColumnSize[0] = column_size;
        menu->InputEnabled = input;
        menu->UseDPad = 1;
        menu->TotalColumnsInThisMenu = num_columns < 8 ? num_columns : 8;
        menu->x_pos = x;
        menu->y_pos = y;
        menu->CurrentOptionInUse = -99;
        menu->CurrentSelectedItem = 0;
        menu->TotalItemsInThisMenu = uint8(
            menu->TotalColumnsInThisMenu * menu->TotalColumnsInThisMenu);
        FillGridWithCarColours(id);
    } else if (type == 0) { // standard
        menu->TotalItemsInThisMenu = 0;
        menu->TotalColumnsInThisMenu = num_columns < 4 ? num_columns : 4;
        menu->CurrentSelectedItem = 0;
        menu->InputEnabled = input;
        menu->UseDPad = 1;
        menu->border = border != 0;
        menu->x_pos = x;
        menu->y_pos = y;
        CopyString(menu->MainHeader, Header);
        menu->CurrentOptionInUse = -99;
        ActivateItems(id, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
        for (int column = 0; column < 4; column++) {
            menu->ColumnSize[column] = column_size;
            menu->ItemOrientation[column] = orientation;
            menu->HeaderOrientation[column] = -1;
            menu->ColumnHeader[column][0] = '\0';
            for (int row = 0; row < 12; row++) {
                menu->Item[column][row][0] = '\0';
                menu->ItemHighlight[row] = 0;
            }
        }
    }
    // other types: only type/MenuInUse are set (quirk).

    num_menus_in_use = uint8(num_menus_in_use + 1);
    return id;
}

void CMenuSystem::ActivateItems(uint8 menu, uint8 item0, uint8 item1,
                                uint8 item2, uint8 item3, uint8 item4,
                                uint8 item5, uint8 item6, uint8 item7,
                                uint8 item8, uint8 item9, uint8 item10,
                                uint8 item11) // 0x5213A0
{
    const uint8 items[12] = {item0, item1, item2, item3, item4, item5,
                             item6, item7, item8, item9, item10, item11};
    for (int i = 0; i < 12; i++)
        MenuNumber[menu]->ItemActive[i] = items[i];
    FixSelectedItem(MenuNumber[menu]);
}

void CMenuSystem::FillGridWithCarColours(uint8 menu) // 0x5214DC
{
    alignas(CRGBA) unsigned char colourStorage[64 * sizeof(CRGBA)];
    CRGBA* colours = reinterpret_cast<CRGBA*>(colourStorage);
    for (int i = 0; i < 64; i++)
        new (&colours[i]) CRGBA(0, 0, 0, 255);

    uint8 numColours = 0;
    int32 colour = 0;
    while (numColours < 64) {
        const CRGBA& table = VehicleColourTable[colour & 0xFF];
        CRGBA col(table.r, table.g, table.b, 255);
        // quirk (TERAMATI disasm 0x5215A0-0x521654): the scan
        // includes the not-yet-filled colours[numColours] slot
        // (black). The outer gate checks only r/g
        // (other.r-15 < col.r && other.g-15 < col.g, b.ge skips);
        // inside, the ccmp chain resets `used` only when
        // other.b-15 < col.b and other+15 exceeds col in every
        // channel, otherwise `used` increments -- including when
        // other.b-15 >= col.b. Whether the original source
        // intended this is BELUM TERBUKTI.
        int32 used = 0;
        for (int32 j = 0;; j++) {
            if (numColours != 0) {
                const CRGBA& other = colours[j];
                if (other.r - 15 < col.r &&
                    other.g - 15 < col.g) {
                    if (other.b - 15 < col.b &&
                        other.r + 15 > col.r &&
                        other.g + 15 > col.g &&
                        other.b + 15 > col.b)
                        used = 0;
                    else
                        used++;
                }
            }
            if (((j + 1) & 0xFF) > numColours)
                break;
        }
        if (used == 0) {
            colours[numColours] = col;
            MenuNumber[menu]->CarColsNum[numColours] =
                uint8(colour);
            numColours++;
            colour = 0; // quirk: rescan from the start
        } else if (int8(colour + 1) < 0) {
            // Overflow accept (TERAMATI disasm 0x521614-
            // 0x521654 + batch55 _al all-100 table:
            // orig CarColsNum=[0,127,127,...] vs rev
            // [0,127,128,...]): the accept block zeroes
            // the next-colour register (w11 at 0x52162c)
            // on BOTH accept paths, so colour rescans
            // from 0 and 127 is accepted again.
            colours[numColours] = col;
            MenuNumber[menu]->CarColsNum[numColours] =
                uint8(colour);
            numColours++;
            colour = 0;
        } else {
            colour++;
        }
    }
}

void CMenuSystem::Process(int8 menu) // 0x521678
{
    if (menu == -99) {
        if (CurrentMenuInUse == 0) {
            if (MenuInUse[0])
                Display(0, 0);
            if (CurrentMenuInUse != 1 && MenuInUse[1])
                Display(1, 0);
        } else if (MenuInUse[1]) {
            Display(1, 0);
        }
        if (!MenuInUse[CurrentMenuInUse])
            return;
        Display(uint8(CurrentMenuInUse), 1);
        if (MenuNumber[CurrentMenuInUse]->InputEnabled)
            Input(uint8(CurrentMenuInUse));
    } else {
        if (!MenuInUse[menu])
            return;
        Display(uint8(menu), 1);
        if (MenuNumber[menu]->InputEnabled)
            Input(uint8(menu));
    }
}

void CMenuSystem::Display(uint8 menu, uint8 dim) // 0x521870
{
    const uint8 type = MenuNumber[menu]->type;
    if (type == 0)
        DisplayStandardMenu(menu, dim);
    else if (type == 1)
        DisplayGridMenu(menu, dim);
}

void CMenuSystem::Input(uint8 menu) // 0x52189C
{
    const uint8 type = MenuNumber[menu]->type;
    if (type == 0)
        InputStandardMenu(menu);
    else if (type == 1)
        InputGridMenu(menu);
}

int8 CMenuSystem::CheckForAccept(uint8 menu) // 0x5218C8
{
    if (!MenuInUse[menu])
        return -99;
    return MenuNumber[menu]->CurrentOptionInUse;
}

int8 CMenuSystem::CheckForSelected(uint8 menu) // 0x5218F8
{
    if (!MenuInUse[menu])
        return -99;
    return MenuNumber[menu]->CurrentSelectedItem;
}

void CMenuSystem::InputStandardMenu(uint8 menu) // 0x521928
{
    // Repair CurrentMenuInUse (TERAMATI loop shape): decrement
    // while > 0 and not in use, then increment from there (or 0)
    // to the first in-use slot, ending at 2 if neither is in use.
    int32 current = CurrentMenuInUse;
    if (current < 0) {
        current = 1;
        CurrentMenuInUse = 1;
    }
    while (!(int8(current) < 1 || MenuInUse[int8(current)])) {
        current--;
        CurrentMenuInUse = int8(current);
    }
    if (int8(current) > 1)
        current = 0;
    for (;;) {
        CurrentMenuInUse = int8(current);
        if (int8(current) > 1 || MenuInUse[int8(current)])
            break;
        current++;
    }

    CPad* pad = CPad::GetPad(0);
    if (pad->NewState.ButtonTriangle && !pad->OldState.ButtonTriangle &&
        !Paused())
        AudioEngine.ReportFrontendAudioEvent(2, 0.0f, 1.0f);

    if (AcceptPressed()) {
        if (!Paused())
            AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
        AcceptItem(menu);
    }
    ClearStaleOption(menu);

    CSelectableMenu* m = MenuNumber[menu];
    if (m->TotalItemsInThisMenu < 2)
        return;
    if (!AnalogThrottleElapsed())
        return;

    if (MenuUpPressed(m)) {
        m_fLastAnalogTime = float(OS_TimeAccurate());
        AudioEngine.ReportFrontendAudioEvent(3, 0.0f, 1.0f);
        m->CurrentSelectedItem = int8(m->CurrentSelectedItem - 1);
        while (!ItemUsable(m, m->CurrentSelectedItem) &&
               m->CurrentSelectedItem >= 0)
            m->CurrentSelectedItem = int8(m->CurrentSelectedItem - 1);
    }
    if (MenuDownPressed(m)) {
        m_fLastAnalogTime = float(OS_TimeAccurate());
        AudioEngine.ReportFrontendAudioEvent(3, 0.0f, 1.0f);
        m->CurrentSelectedItem = int8(m->CurrentSelectedItem + 1);
        while (!ItemUsable(m, m->CurrentSelectedItem) &&
               m->CurrentSelectedItem < m->TotalItemsInThisMenu)
            m->CurrentSelectedItem = int8(m->CurrentSelectedItem + 1);
    }

    if (m->CurrentSelectedItem < 0) {
        m->CurrentSelectedItem = int8(m->TotalItemsInThisMenu - 1);
        while (!ItemUsable(m, m->CurrentSelectedItem)) {
            if (m->CurrentSelectedItem < 0)
                break;
            m->CurrentSelectedItem = int8(m->CurrentSelectedItem - 1);
        }
    }
    if (m->CurrentSelectedItem >= m->TotalItemsInThisMenu) {
        m->CurrentSelectedItem = 0;
        while (!ItemUsable(m, m->CurrentSelectedItem)) {
            if (m->CurrentSelectedItem >= m->TotalItemsInThisMenu)
                break;
            m->CurrentSelectedItem = int8(m->CurrentSelectedItem + 1);
        }
    }
}

void CMenuSystem::InputGridMenu(uint8 menu) // 0x521CC8
{
    if (AcceptPressed())
        AcceptItem(menu);
    ClearStaleOption(menu);

    if (!AnalogThrottleElapsed())
        return;
    CSelectableMenu* m = MenuNumber[menu];
    const int32 columns = m->TotalColumnsInThisMenu;
    const int32 total = m->TotalItemsInThisMenu;

    if (MenuUpPressed(m)) {
        m_fLastAnalogTime = float(OS_TimeAccurate());
        if (m->CurrentSelectedItem - columns >= 0)
            m->CurrentSelectedItem =
                int8(m->CurrentSelectedItem - columns);
    }
    if (MenuDownPressed(m)) {
        m_fLastAnalogTime = float(OS_TimeAccurate());
        if (total - columns > m->CurrentSelectedItem)
            m->CurrentSelectedItem =
                int8(m->CurrentSelectedItem + columns);
    }
    if (MenuLeftPressed(m)) {
        m_fLastAnalogTime = float(OS_TimeAccurate());
        if (m->CurrentSelectedItem - 1 >= 0)
            m->CurrentSelectedItem = int8(m->CurrentSelectedItem - 1);
    }
    if (MenuRightPressed(m)) {
        m_fLastAnalogTime = float(OS_TimeAccurate());
        if (total - 1 > m->CurrentSelectedItem)
            m->CurrentSelectedItem = int8(m->CurrentSelectedItem + 1);
    }
}

void CMenuSystem::DisplayStandardMenu(uint8 menu, uint8 dim) // 0x521EEC
{
    CSelectableMenu* m = MenuNumber[menu];
    const float scaleY = float(RsGlobal.maximumHeight) / 448.0f;
    const float scaleX = float(RsGlobal.maximumWidth) / 640.0f;
    const uint8 dimAmount = dim ? 0 : 120;

    int32 rowOffset = int32(scaleY * 20.0f);
    if (m->border) {
        int32 extra = 50;
        int32 totalWidth = 0;
        if (m->TotalColumnsInThisMenu != 0) {
            totalWidth = int32(m->ColumnSize[0]);
            if (m->ColumnHeader[0][0] == '\0') {
                extra = 70;
                rowOffset = int32(scaleY * 40.0f);
            }
            for (int32 column = 1; column < m->TotalColumnsInThisMenu;
                 column++) {
                totalWidth = int32(m->ColumnSize[column] +
                                   float(uint16(totalWidth)));
                if (m->ColumnHeader[column][0] == '\0') {
                    extra = 70;
                    rowOffset = int32(scaleY * 40.0f);
                }
            }
        }
        const float top =
            scaleY * float(extra) +
            ((scaleY * 16.0f) * float(m->TotalItemsInThisMenu) + m->y_pos);
        const float right =
            scaleX * 20.0f + m->x_pos + float(uint32(totalWidth));
        FrontEndMenuManager.DrawWindow(
            CRect(m->x_pos, top, right, m->y_pos), m->MainHeader,
            dimAmount, CRGBA(0, 0, 0, 190), 0, 1);
    }

    CFont::SetFontStyle(1);
    CFont::SetScale(scaleY);
    CFont::SetDropShadowPosition(2);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetOrientation(0);

    const uint8 grey = uint8(225 - dimAmount);
    for (int32 column = 0; column < m->TotalColumnsInThisMenu; column++) {
        if (m->ColumnHeader[column][0] == '\0')
            continue;
        int32 orientation = m->HeaderOrientation[column];
        if (orientation < 0)
            orientation = m->ItemOrientation[column];
        CFont::SetOrientation(uint8(orientation));
        CFont::SetColor(CRGBA(grey, grey, grey, 255));
        float x = scaleX * 10.0f + m->x_pos +
                  float(uint32(ColumnOffset(m, column)));
        if (orientation == 0)
            x = m->ColumnSize[column] * 0.5f + x;
        else if (orientation == 2)
            x = x + m->ColumnSize[column];
        const float y = scaleY * 20.0f + m->y_pos;
        CFont::PrintString(x, y, TheText.Get(m->ColumnHeader[column]));
    }

    for (int32 row = 0; row < m->TotalItemsInThisMenu; row++) {
        const float rowY = float(uint16(rowOffset));
        for (int32 column = 0; column < m->TotalColumnsInThisMenu;
             column++) {
            if (m->Item[column][row][0] == '\0')
                continue;
            int32 colourIndex;
            if (m->InputEnabled) {
                if (row == m->CurrentSelectedItem && m->ItemActive[row])
                    colourIndex = 3;
                else if (m->ItemHighlight[row])
                    colourIndex = 1;
                else if (m->ItemActive[row])
                    colourIndex = 13;
                else
                    colourIndex = 9;
            } else {
                if (m->ItemHighlight[row])
                    colourIndex = 1;
                else if (m->ItemActive[row])
                    colourIndex = 3;
                else
                    colourIndex = 13;
            }
            const CRGBA& colour = HudColour[colourIndex];
            CFont::SetColor(CRGBA(uint8(colour.r - dimAmount),
                                  uint8(colour.g - dimAmount),
                                  uint8(colour.b - dimAmount), 255));

            uint16 buffer[400];
            CMessages::InsertNumberInString(
                TheText.Get(m->Item[column][row]),
                m->FirstNumberToInsert[column][row],
                m->SecondNumberToInsert[column][row], -1, -1, -1, -1,
                buffer);
            CFont::SetOrientation(m->ItemOrientation[column]);
            CFont::SetScale(scaleY);
            float factor = 1.0f;
            while (CFont::GetStringWidth(buffer, 1, 0) >
                   m->ColumnSize[column]) {
                factor += -0.01f;
                CFont::SetScale(factor * scaleY);
            }
            float x = scaleX * 10.0f + m->x_pos +
                      float(uint32(ColumnOffset(m, column)));
            if (m->ItemOrientation[column] == 0)
                x = m->ColumnSize[column] * 0.5f + x;
            else if (m->ItemOrientation[column] == 2)
                x = x + m->ColumnSize[column];
            CFont::PrintString(x, m->y_pos + rowY, buffer);
        }
        rowOffset = int32(scaleY * 16.0f + float(uint16(rowOffset)));
    }
}

void CMenuSystem::DisplayGridMenu(uint8 menu, uint8 dim) // 0x5226B0
{
    CSelectableMenu* m = MenuNumber[menu];
    const uint8 dimAmount = dim ? 0 : 120;
    const float cell = m->ColumnSize[0];

    if (m->border) {
        const float size = cell * float(m->TotalColumnsInThisMenu);
        FrontEndMenuManager.DrawWindow(
            CRect(m->x_pos, m->y_pos + size, m->x_pos + size, m->y_pos),
            nullptr, dimAmount, CRGBA(0, 0, 0, 190), 0, 1);
    }

    const float insetX = float(RsGlobal.maximumWidth) / 640.0f * 3.0f;
    const float insetY = float(RsGlobal.maximumHeight) / 448.0f * 3.0f;
    int32 index = 0;
    for (int32 row = 0; row < m->TotalColumnsInThisMenu; row++) {
        for (int32 column = 0; column < m->TotalColumnsInThisMenu;
             column++, index++) {
            const CRGBA& colour = VehicleColourTable[m->CarColsNum[index]];
            if (index == m->CurrentSelectedItem) {
                Sprite2dDrawRect(
                    CRect(m->x_pos + cell * float(column),
                          m->y_pos + cell + cell * float(row),
                          m->x_pos + cell + cell * float(column),
                          m->y_pos + cell * float(row)),
                    CRGBA(225, 225, 225, 255));
            }
            Sprite2dDrawRect(
                CRect(m->x_pos + insetX + cell * float(column),
                      m->y_pos + cell - insetY + cell * float(row),
                      m->x_pos + cell - insetX + cell * float(column),
                      m->y_pos + insetY + cell * float(row)),
                CRGBA(colour.r, colour.g, colour.b, 255));
        }
    }
}

void CMenuSystem::ActivateOneItem(uint8 menu, uint8 item,
                                  uint8 active) // 0x52291C
{
    MenuNumber[menu]->ItemActive[item] = active;
    FixSelectedItem(MenuNumber[menu]);
}

void CMenuSystem::HighlightOneItem(uint8 menu, uint8 item,
                                   uint8 highlight) // 0x5229F0
{
    MenuNumber[menu]->ItemHighlight[item] = highlight;
    MenuNumber[menu]->ItemActive[item] = 1; // quirk
}

void CMenuSystem::SetColumnHeader(uint8 menu, uint8 column,
                                  char* header) // 0x522A24
{
    CopyString(MenuNumber[menu]->ColumnHeader[column], header);
}

void CMenuSystem::SetDPadInput(uint8 menu, uint8 useDPad) // 0x522A58
{
    MenuNumber[menu]->UseDPad = useDPad;
}

void CMenuSystem::GetMenuPosition(uint8 menu, float* x,
                                  float* y) // 0x522A70
{
    *x = MenuNumber[menu]->x_pos;
    *y = MenuNumber[menu]->y_pos;
}

void CMenuSystem::InsertOneMenuItem(uint8 menu, uint8 column, uint8 row,
                                    char* item) // 0x522A9C
{
    CSelectableMenu* m = MenuNumber[menu];
    CopyString(m->Item[column][row], item);
    m->FirstNumberToInsert[column][row] = -1;
    m->SecondNumberToInsert[column][row] = -1;
    RecountItems(m);
}

void CMenuSystem::InsertOneMenuItemWithNumber(uint8 menu, uint8 column,
                                              uint8 row, char* item,
                                              int32 first,
                                              int32 second) // 0x522B6C
{
    CSelectableMenu* m = MenuNumber[menu];
    CopyString(m->Item[column][row], item);
    m->FirstNumberToInsert[column][row] = first;
    m->SecondNumberToInsert[column][row] = second;
    RecountItems(m);
}

void CMenuSystem::InsertMenu(uint8 menu, uint8 column, char* header,
                             char* item0, char* item1, char* item2,
                             char* item3, char* item4, char* item5,
                             char* item6, char* item7, char* item8,
                             char* item9, char* item10,
                             char* item11) // 0x522C48
{
    CSelectableMenu* m = MenuNumber[menu];
    char* items[12] = {item0, item1, item2, item3, item4, item5,
                       item6, item7, item8, item9, item10, item11};
    CopyString(m->ColumnHeader[column], header);
    for (int row = 0; row < 12; row++) {
        CopyString(m->Item[column][row], items[row]);
        m->FirstNumberToInsert[column][row] = -1;
        m->SecondNumberToInsert[column][row] = -1;
    }
    if (column == 0)
        RecountItems(m);
}

void CMenuSystem::SetColumnWidth(uint8 menu, uint8 column,
                                 uint16 width) // 0x52300C
{
    MenuNumber[menu]->ColumnSize[column] = float(width);
}

void CMenuSystem::SetColumnOrientation(uint8 menu, uint8 column,
                                       uint8 orientation) // 0x523034
{
    MenuNumber[menu]->ItemOrientation[column] = orientation;
}

void CMenuSystem::SetHeaderOrientation(uint8 menu, uint8 column,
                                       uint8 orientation) // 0x523054
{
    MenuNumber[menu]->HeaderOrientation[column] = int8(orientation);
}

void CMenuSystem::SetActiveMenuItem(uint8 menu, int8 item) // 0x523074
{
    MenuNumber[menu]->CurrentSelectedItem = item;
}

uint8 CMenuSystem::GetCarColourFromGrid(uint8 menu,
                                        uint8 index) // 0x52308C
{
    return MenuNumber[menu]->CarColsNum[index];
}

uint8 CMenuSystem::FindCarColourFromGrid(uint8 menu,
                                         uint8 colour) // 0x5230A8
{
    for (int32 i = 0; i < 64; i++) {
        if (MenuNumber[menu]->CarColsNum[i] == colour)
            return uint8(i);
    }
    return 0; // quirk: not found looks like index 0
}

bool CMenuSystem::IsCarColourInGrid(uint8 menu,
                                    uint8 colour) // 0x5230DC
{
    for (int32 i = 0; i < 64; i++) {
        if (MenuNumber[menu]->CarColsNum[i] == colour)
            return true;
    }
    return false;
}
