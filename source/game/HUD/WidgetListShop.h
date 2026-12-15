#pragma once

#include "WidgetList.h" // CWidgetList base (canonical)

#include <cstring>

// CWidgetListShop — FrontEnd/WidgetListShop.cpp in the original
// (DWARF WidgetListShop.h:53, byte_size 0x12210, vtable
// 0x828DA8). All 10 ledger symbols reimplemented in
// WidgetListShop.cpp from the arm64 disassembly at
// 0x37AC04..0x37BD2C of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members are public
// here so VALIDATE_OFFSET and the host test can name them
// (layout/mangling unaffected). Parameter names are INFERENSI
// from their use (DWARF carries no parameter names here), except
// the title/texture order, which is TERAMATI from the ctor body
// and the CTouchInterface::CreateShopWidget call site.
//
// NOTE (integration/dedupe, coordinator): HUD/Font.h and
// HUD/TouchInterface.h carry their own CRGBA/CRect/CSprite2d
// copies and cannot be included next to HUD/Widget.h (via
// WidgetList.h); the CFont/CTouchInterface methods Widget.h
// lacks are reached through asm-labelled externals in
// WidgetListShop.cpp until the canonical headers are deduped.
// The destructor and GetName are inline in the original (weak
// symbols 0x37BCCC D0 / 0x37BD20, TERAMATI; no D1/D2 symbol),
// so they are inline here too.

// SFileEntry (DWARF WidgetListShop.h:19, size 0x58). Ctors and
// Reset are header-inline in the original (no symbols,
// TERAMATI); the default ctor / Reset bodies are TERAMATI from
// the inlined pattern in _GLOBAL__sub_I_WidgetListShop.cpp and
// LoadFromFile (empty names, not "0"). The parameter ctor body
// is INFERENSI from its single inlined call site in
// LoadFromFile (plain strcpy of both names).
struct SFileEntry {
    char m_szItemName[32]; // 0x00
    char m_szFileName[32]; // 0x20
    CRect m_RectUVs;       // 0x40
    CRGBA m_Color;         // 0x50
    bool m_bBorder;        // 0x54

    SFileEntry()
        : m_RectUVs(0.0f, 1.0f, 1.0f, 0.0f),
          m_Color(255, 255, 255, 255), m_bBorder(false) {
        m_szItemName[0] = '\0';
        m_szFileName[0] = '\0';
    }
    SFileEntry(char const* name, char const* file, CRect const& rect,
               CRGBA const& colour, bool border)
        : m_RectUVs(rect), m_Color(colour), m_bBorder(border) {
        std::strcpy(m_szItemName, name);
        std::strcpy(m_szFileName, file);
    }
    void Reset() {
        m_szItemName[0] = '\0';
        m_szFileName[0] = '\0';
        m_RectUVs = CRect(0.0f, 1.0f, 1.0f, 0.0f);
        m_Color = CRGBA(255, 255, 255, 255);
        m_bBorder = false;
    }
};
VALIDATE_SIZE(SFileEntry, 0x58);
VALIDATE_OFFSET(SFileEntry, m_szItemName, 0x0);
VALIDATE_OFFSET(SFileEntry, m_szFileName, 0x20);
VALIDATE_OFFSET(SFileEntry, m_RectUVs, 0x40);
VALIDATE_OFFSET(SFileEntry, m_Color, 0x50);
VALIDATE_OFFSET(SFileEntry, m_bBorder, 0x54);

class CWidgetListShop : public CWidgetList {
public:
    static SFileEntry m_FileEntry[800]; // 0x8D8EDC
    char m_szTitle[256];                // 0x12108
    bool m_bShowThumbs;                 // 0x12208

    CWidgetListShop(char const* title, char const* textureName,
                    WidgetPosition const& pos, char const** entries,
                    int32 numEntries, bool showThumbs);
    // 0x37AC04 (C1 and C2 aliases)
    ~CWidgetListShop() override {} // 0x37BCCC (D0 only)

    void AddItem(char const* name, char const* price) override;
    // 0x37BC58, slot 35
    void AssignImage(int32 index);  // 0x37BB9C
    void AssignImages();            // 0x37AEE0
    void Draw() override;           // 0x37AFCC, slot 5
    char const* GetName() override { return "ListShop"; }
    // 0x37BD20, slot 2
    static void LoadFromFile(); // 0x37B854 (static: no this in
                                // DWARF, TERAMATI)
    void Update() override;     // 0x37AF3C, slot 33
};
VALIDATE_SIZE(CWidgetListShop, 0x12210);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetListShop, m_szTitle, 0x12108);
VALIDATE_OFFSET(CWidgetListShop, m_bShowThumbs, 0x12208);
#pragma GCC diagnostic pop
