#pragma once

#include "Widget.h" // CWidget base (canonical)

#include <cstring>

// CWidgetList — FrontEnd/WidgetList.cpp in the original (DWARF
// WidgetList.h:55, byte_size 0x12108, vtable 0x828C78: base slots
// plus AddItem at slot 35; GetName stays pure, so the class is
// abstract). All 20 ledger symbols reimplemented in WidgetList.cpp
// from the arm64 disassembly at 0x379390..0x37AC04 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members are protected
// in the original; public here so VALIDATE_OFFSET and the host
// test can name them (layout/mangling unaffected). Ctor bool
// parameter names are INFERENSI from their use (DWARF carries no
// parameter names here).
//
// NOTE (integration/dedupe, coordinator): CRGBA/CRect/CSprite2d/
// CHID/CFont/CTouchInterface declarations come from HUD/Widget.h
// (minimal); the methods it lacks are reached through asm-labelled
// externals in WidgetList.cpp until the canonical headers are
// deduped. The original deleting destructor (D0, 0x37AB80) is a
// bare `brk #1` trap (abstract class, unreachable); the compiler
// generated D0 here deletes normally. Quirk noted, not kept.

void AsciiToGxtChar(char const* ascii, uint16* gxt); // external

// ItemData (DWARF WidgetList.h:24, size 0x120). Ctors and Reset
// are header-inline in the original (no symbols, TERAMATI); bodies
// TERAMATI from the inlined pattern at the ctor/AddItem call
// sites (null name/price become "0").
struct ItemData {
    char m_szItemName[128];  // 0x000
    char m_szItemPrice[128]; // 0x080
    CSprite2d m_Sprite;      // 0x100
    CRect m_RectUVs;         // 0x108
    CRGBA m_Color;           // 0x118
    bool m_bBorder;          // 0x11C

    ItemData()
        : m_RectUVs(0.0f, 1.0f, 1.0f, 0.0f),
          m_Color(255, 255, 255, 255), m_bBorder(false) {
        // Zero the tails: the temporary copy in the list ctor
        // otherwise writes uninitialised bytes (r17 hud
        // CWidgetList ctor diff @176 orig=00 rev=c0).
        std::memset(m_szItemName, 0, sizeof(m_szItemName));
        std::memset(m_szItemPrice, 0, sizeof(m_szItemPrice));
        std::strcpy(m_szItemName, "0");
        std::strcpy(m_szItemPrice, "0");
    }
    ItemData(char const* name, char const* price, CRect const& rect,
             CRGBA const& colour, bool border)
        : m_RectUVs(rect), m_Color(colour), m_bBorder(border) {
        std::memset(m_szItemName, 0, sizeof(m_szItemName));
        std::memset(m_szItemPrice, 0, sizeof(m_szItemPrice));
        std::strcpy(m_szItemName, name ? name : "0");
        std::strcpy(m_szItemPrice, price ? price : "0");
    }
    // Declared in DWARF, no symbol; body INFERENSI (back to the
    // default-constructed values, sprite texture untouched).
    void Reset() {
        std::strcpy(m_szItemName, "0");
        std::strcpy(m_szItemPrice, "0");
        m_RectUVs = CRect(0.0f, 1.0f, 1.0f, 0.0f);
        m_Color = CRGBA(255, 255, 255, 255);
        m_bBorder = false;
    }
};
VALIDATE_SIZE(ItemData, 0x120);
VALIDATE_OFFSET(ItemData, m_szItemName, 0x0);
VALIDATE_OFFSET(ItemData, m_szItemPrice, 0x80);
VALIDATE_OFFSET(ItemData, m_Sprite, 0x100);
VALIDATE_OFFSET(ItemData, m_RectUVs, 0x108);
VALIDATE_OFFSET(ItemData, m_Color, 0x118);
VALIDATE_OFFSET(ItemData, m_bBorder, 0x11C);

class CWidgetList : public CWidget {
public:
    ItemData m_ItemData[256];       // 0x000A8
    CRect m_RectClient;             // 0x120A8
    CRect m_RectScissor;            // 0x120B8
    int32 m_nEntries;               // 0x120C8
    float m_fRowHeight;             // 0x120CC
    float m_fScroll;                // 0x120D0
    float m_fScrollVelocity;        // 0x120D4
    int32 m_nSelectedItem;          // 0x120D8
    int32 m_nEquippedItem;          // 0x120DC
    float m_fTextScale;             // 0x120E0 (not set by the ctor)
    float m_fLastPressTime;         // 0x120E4
    float m_fLastTouchPositionY;    // 0x120E8
    bool m_bScrolling;              // 0x120EC
    bool m_bLocalize;               // 0x120ED
    bool m_bAlwaysHasSelection;     // 0x120EE
    bool m_bShowNumbers;            // 0x120EF
    CRGBA m_ColorBorder;            // 0x120F0
    CRGBA m_ColorSelectedItemLeft;  // 0x120F4
    CRGBA m_ColorSelectedItemRight; // 0x120F8
    CRGBA m_ColorEvenItem;          // 0x120FC
    CRGBA m_ColorOddItem;           // 0x12100
    CRGBA m_ColorEquippedItem;      // 0x12104

    CWidgetList(char const* textureName, WidgetPosition const& pos,
                char const** entries, int32 numEntries,
                bool alphabetize, bool localize,
                bool showNumbers); // 0x379390 (C2 only; no C1)
    ~CWidgetList() override;       // 0x37AB34

    virtual void AddItem(char const* name,
                         char const* price); // 0x37A950, slot 35
    void Alphebetize(char const** entries, int32 numEntries);
    // sic, 0x379930
    static int32 AlphabetizeSort(void const* a, void const* b);
    // 0x37A838
    void Draw() override;                    // 0x37A078
    float GetAlphaAtIndex(int32 index);      // 0x37A59C
    int32 GetSelectedEntry(char* buffer);    // 0x37A7E8
    float GetWidgetValue() override;         // 0x37AB84
    bool IsReleased(CVector2D* coords) override; // 0x37AAC4
    bool IsSwiped() override;                // 0x37AB98
    bool IsSwipedLeft() override;            // 0x37A728
    bool IsSwipedRight() override;           // 0x37A788
    void OnInitialTouch() override;          // 0x37A60C
    void SetEquippedItem(int32 item) override; // 0x37ABE0
    void SetWidgetValue(float value) override; // 0x37ABF0
    void ShrinkTextToFit(float maxWidth);    // 0x37A858
    void Update() override;                  // 0x3799F4
    void Visualize() override;               // 0x37AAE4
};
VALIDATE_SIZE(CWidgetList, 0x12108);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetList, m_ItemData, 0xA8);
VALIDATE_OFFSET(CWidgetList, m_RectClient, 0x120A8);
VALIDATE_OFFSET(CWidgetList, m_RectScissor, 0x120B8);
VALIDATE_OFFSET(CWidgetList, m_nEntries, 0x120C8);
VALIDATE_OFFSET(CWidgetList, m_fRowHeight, 0x120CC);
VALIDATE_OFFSET(CWidgetList, m_fScroll, 0x120D0);
VALIDATE_OFFSET(CWidgetList, m_fScrollVelocity, 0x120D4);
VALIDATE_OFFSET(CWidgetList, m_nSelectedItem, 0x120D8);
VALIDATE_OFFSET(CWidgetList, m_nEquippedItem, 0x120DC);
VALIDATE_OFFSET(CWidgetList, m_fTextScale, 0x120E0);
VALIDATE_OFFSET(CWidgetList, m_fLastPressTime, 0x120E4);
VALIDATE_OFFSET(CWidgetList, m_fLastTouchPositionY, 0x120E8);
VALIDATE_OFFSET(CWidgetList, m_bScrolling, 0x120EC);
VALIDATE_OFFSET(CWidgetList, m_bLocalize, 0x120ED);
VALIDATE_OFFSET(CWidgetList, m_bAlwaysHasSelection, 0x120EE);
VALIDATE_OFFSET(CWidgetList, m_bShowNumbers, 0x120EF);
VALIDATE_OFFSET(CWidgetList, m_ColorBorder, 0x120F0);
VALIDATE_OFFSET(CWidgetList, m_ColorSelectedItemLeft, 0x120F4);
VALIDATE_OFFSET(CWidgetList, m_ColorSelectedItemRight, 0x120F8);
VALIDATE_OFFSET(CWidgetList, m_ColorEvenItem, 0x120FC);
VALIDATE_OFFSET(CWidgetList, m_ColorOddItem, 0x12100);
VALIDATE_OFFSET(CWidgetList, m_ColorEquippedItem, 0x12104);
#pragma GCC diagnostic pop
