#pragma once

#include "../../core/Types.h"

// CMenuSystem / CSelectableMenu — original FrontEnd/MenuSystem.h
// (DWARF: CSelectableMenu line 34, size 0x418; CMenuSystem line 73,
// size 0x01, all-static) + FrontEnd/MenuSystem.cpp. All 29 ledger
// CMenuSystem symbols reimplemented in MenuSystem.cpp from the
// arm64 disassembly at 0x520EC4..0x523118 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
// bool8 in DWARF is uint8 here (same ABI/mangling); plain bool
// stays bool (CSelectableMenu::border).
//
// NOTE (integration/dedupe, coordinator):
// - This is the canonical CSelectableMenu/CMenuSystem/MenuNumber
//   definition. Other TUs reaching MenuNumber/MenuInUse as raw
//   storage should switch to this header.
// - MenuSystem.cpp declares minimal CRGBA/CRect/CFont/CText/
//   CMessages/CMenuManager/CSprite2d/CAudioEngine copies locally
//   (asm-labelled where the mangling needs it) instead of including
//   Font.h/MenuManager.h/Sprite2d.h, which each carry their own
//   CRGBA/CRect copies and would collide. Dedupe those onto one
//   definition at integration; CHID/CPad/CTimer are included from
//   their canonical headers (already reversed).
// - NumMenusInUse is declared in DWARF (MenuSystem.h:154) but has
//   no symbol in the locked build (inlined at call sites,
//   TERAMATI), so it is inline here and emits no symbol.
// - Parameter names are DWARF where the MenuSystem.cpp CU carries
//   them (CreateNewMenu), INFERENSI elsewhere.

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

// CSelectableMenu (MenuSystem.h:34, size 0x418). No vtable, no
// ctor/dtor symbol: CreateNewMenu allocates it with operator new
// and fills fields by hand (TERAMATI), SwitchOffMenu operator
// deletes it. Fields CreateNewMenu does not touch stay
// uninitialised (quirk, kept).
class CSelectableMenu {
public:
    uint8 CarColsNum[64];          // 0x000
    uint8 type;                    // 0x040 (0 standard, 1 grid)
    char Item[4][12][10];          // 0x041 [column][row] GXT key
    uint8 pad221[3];               // 0x221
    int32 FirstNumberToInsert[4][12];  // 0x224
    int32 SecondNumberToInsert[4][12]; // 0x2E4
    char ColumnHeader[4][10];      // 0x3A4
    char MainHeader[10];           // 0x3CC
    uint8 ItemActive[12];          // 0x3D6 (bool8)
    uint8 ItemHighlight[12];       // 0x3E2 (bool8)
    uint8 ItemOrientation[4];      // 0x3EE
    int8 HeaderOrientation[4];     // 0x3F2 (-1 = use ItemOrientation)
    uint8 TotalItemsInThisMenu;    // 0x3F6
    uint8 TotalColumnsInThisMenu;  // 0x3F7
    uint8 InputEnabled;            // 0x3F8 (bool8)
    uint8 UseDPad;                 // 0x3F9 (bool8)
    uint8 pad3FA[2];               // 0x3FA
    float ColumnSize[4];           // 0x3FC
    float x_pos;                   // 0x40C
    float y_pos;                   // 0x410
    bool border;                   // 0x414
    int8 CurrentSelectedItem;      // 0x415
    int8 CurrentOptionInUse;       // 0x416 (-99 = none)
    uint8 pad417;                  // 0x417
};
VALIDATE_SIZE(CSelectableMenu, 0x418);
VALIDATE_OFFSET(CSelectableMenu, CarColsNum, 0x0);
VALIDATE_OFFSET(CSelectableMenu, type, 0x40);
VALIDATE_OFFSET(CSelectableMenu, Item, 0x41);
VALIDATE_OFFSET(CSelectableMenu, FirstNumberToInsert, 0x224);
VALIDATE_OFFSET(CSelectableMenu, SecondNumberToInsert, 0x2E4);
VALIDATE_OFFSET(CSelectableMenu, ColumnHeader, 0x3A4);
VALIDATE_OFFSET(CSelectableMenu, MainHeader, 0x3CC);
VALIDATE_OFFSET(CSelectableMenu, ItemActive, 0x3D6);
VALIDATE_OFFSET(CSelectableMenu, ItemHighlight, 0x3E2);
VALIDATE_OFFSET(CSelectableMenu, ItemOrientation, 0x3EE);
VALIDATE_OFFSET(CSelectableMenu, HeaderOrientation, 0x3F2);
VALIDATE_OFFSET(CSelectableMenu, TotalItemsInThisMenu, 0x3F6);
VALIDATE_OFFSET(CSelectableMenu, TotalColumnsInThisMenu, 0x3F7);
VALIDATE_OFFSET(CSelectableMenu, InputEnabled, 0x3F8);
VALIDATE_OFFSET(CSelectableMenu, UseDPad, 0x3F9);
VALIDATE_OFFSET(CSelectableMenu, ColumnSize, 0x3FC);
VALIDATE_OFFSET(CSelectableMenu, x_pos, 0x40C);
VALIDATE_OFFSET(CSelectableMenu, y_pos, 0x410);
VALIDATE_OFFSET(CSelectableMenu, border, 0x414);
VALIDATE_OFFSET(CSelectableMenu, CurrentSelectedItem, 0x415);
VALIDATE_OFFSET(CSelectableMenu, CurrentOptionInUse, 0x416);

// The two menu slots (MenuSystem.cpp:26, 0xC21068).
extern CSelectableMenu* MenuNumber[2];

class CMenuSystem {
public:
    static uint8 MenuInUse[2];     // 0xC21060 (bool8)
    static int8 CurrentMenuInUse;  // 0xC21062
    static uint8 num_menus_in_use; // 0xC21063

    static void Initialise();      // 0x520EC4
    static void SwitchOffMenu(uint8 menu); // 0x520FC8
    static uint8 CreateNewMenu(uint8 type, char* Header, float x,
                               float y, float column_size,
                               uint8 num_columns, uint8 input,
                               uint8 border,
                               uint8 orientation); // 0x52105C
    static void ActivateItems(uint8 menu, uint8 item0, uint8 item1,
                              uint8 item2, uint8 item3, uint8 item4,
                              uint8 item5, uint8 item6, uint8 item7,
                              uint8 item8, uint8 item9, uint8 item10,
                              uint8 item11); // 0x5213A0
    static void FillGridWithCarColours(uint8 menu); // 0x5214DC
    static void Process(int8 menu); // 0x521678 (-99 = all/current)
    static void Display(uint8 menu, uint8 dim); // 0x521870
    static void Input(uint8 menu);              // 0x52189C
    static int8 CheckForAccept(uint8 menu);     // 0x5218C8
    static int8 CheckForSelected(uint8 menu);   // 0x5218F8
    static void InputStandardMenu(uint8 menu);  // 0x521928
    static void InputGridMenu(uint8 menu);      // 0x521CC8
    static void DisplayStandardMenu(uint8 menu,
                                    uint8 dim); // 0x521EEC
    static void DisplayGridMenu(uint8 menu, uint8 dim); // 0x5226B0
    static void ActivateOneItem(uint8 menu, uint8 item,
                                uint8 active); // 0x52291C
    static void HighlightOneItem(uint8 menu, uint8 item,
                                 uint8 highlight); // 0x5229F0
    static void SetColumnHeader(uint8 menu, uint8 column,
                                char* header); // 0x522A24
    static void SetDPadInput(uint8 menu, uint8 useDPad); // 0x522A58
    static void GetMenuPosition(uint8 menu, float* x,
                                float* y); // 0x522A70
    static void InsertOneMenuItem(uint8 menu, uint8 column,
                                  uint8 row, char* item); // 0x522A9C
    static void InsertOneMenuItemWithNumber(uint8 menu, uint8 column,
                                            uint8 row, char* item,
                                            int32 first,
                                            int32 second); // 0x522B6C
    static void InsertMenu(uint8 menu, uint8 column, char* header,
                           char* item0, char* item1, char* item2,
                           char* item3, char* item4, char* item5,
                           char* item6, char* item7, char* item8,
                           char* item9, char* item10,
                           char* item11); // 0x522C48
    static void SetColumnWidth(uint8 menu, uint8 column,
                               uint16 width); // 0x52300C
    static void SetColumnOrientation(uint8 menu, uint8 column,
                                     uint8 orientation); // 0x523034
    static void SetHeaderOrientation(uint8 menu, uint8 column,
                                     uint8 orientation); // 0x523054
    static void SetActiveMenuItem(uint8 menu, int8 item); // 0x523074
    static uint8 GetCarColourFromGrid(uint8 menu,
                                      uint8 index); // 0x52308C
    static uint8 FindCarColourFromGrid(uint8 menu,
                                       uint8 colour); // 0x5230A8
    static bool IsCarColourInGrid(uint8 menu,
                                  uint8 colour); // 0x5230DC

    // DWARF MenuSystem.h:154, no symbol in the locked build.
    static uint8 NumMenusInUse() { return num_menus_in_use; }
};
VALIDATE_SIZE(CMenuSystem, 0x1);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
