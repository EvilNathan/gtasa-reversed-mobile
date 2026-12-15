#pragma once

#include "Widget.h" // CWidget base (canonical)

#include <cstring>

// CWidgetWager — FrontEnd/WidgetWager.cpp in the original
// (DWARF WidgetWager.h:15, byte_size 0x558, vtable 0x82B630).
// All 10 ledger symbols (C1/C2 share 0x389BFC) reimplemented in
// WidgetWager.cpp from the arm64 disassembly at
// 0x389BFC..0x38A900 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members are public
// here so VALIDATE_OFFSET and the host test can name them
// (layout/mangling unaffected). m_szTitle sits at 0xA4, inside
// the base class tail padding (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): HUD/Font.h and
// HUD/TouchInterface.h carry their own CRGBA/CRect/CSprite2d
// copies and cannot be included next to HUD/Widget.h; the
// CFont/CTouchInterface methods Widget.h lacks are reached
// through asm-labelled externals in WidgetWager.cpp until the
// canonical headers are deduped. SDataCell (DWARF Widget.h:83)
// is not yet in the canonical Widget.h, so it is defined here;
// CWidgetHorseResults will need the same struct. The
// destructor, GetName and SetWidgetValue are inline in the
// original (weak symbols 0x38A8BC D0 / 0x38A8E0 / 0x38A8EC,
// TERAMATI; no D1/D2 symbol), so they are inline here too.

// SDataCell (DWARF Widget.h:83, size 0x10C). Ctors are
// header-inline in the original (no symbols, TERAMATI); the
// default ctor body is TERAMATI from the inlined pattern in
// the CWidgetWager ctor (only the first byte of each string
// and the three ints are set, the rest is left uninitialised
// stack copy). The parameter ctor body is INFERENSI from its
// inlined call site in SetWidgetInfo2 (plain strcpy of both
// strings; nulls are already replaced by "" there).
struct SDataCell {
    char m_szLabel[128];   // 0x000
    char m_szText[128];    // 0x080
    int32 m_nIntegerValue0; // 0x100
    int32 m_nIntegerValue1; // 0x104
    int32 m_nColor;         // 0x108

    SDataCell()
        : m_nIntegerValue0(0), m_nIntegerValue1(0), m_nColor(0) {
        m_szLabel[0] = '\0';
        m_szText[0] = '\0';
    }
    SDataCell(char const* label, char const* text,
              int32 integerValue0, int32 integerValue1, int32 color)
        : m_nIntegerValue0(integerValue0),
          m_nIntegerValue1(integerValue1), m_nColor(color) {
        std::strcpy(m_szLabel, label);
        std::strcpy(m_szText, text);
    }
};
VALIDATE_SIZE(SDataCell, 0x10C);
VALIDATE_OFFSET(SDataCell, m_szLabel, 0x0);
VALIDATE_OFFSET(SDataCell, m_szText, 0x80);
VALIDATE_OFFSET(SDataCell, m_nIntegerValue0, 0x100);
VALIDATE_OFFSET(SDataCell, m_nIntegerValue1, 0x104);
VALIDATE_OFFSET(SDataCell, m_nColor, 0x108);

class CWidgetWager : public CWidget {
public:
    char m_szTitle[128];     // 0x0A4
    SDataCell m_DataCell[4]; // 0x124
    bool m_bExtraCell;       // 0x554

    CWidgetWager(char const* pszSprite,
                 WidgetPosition const& widgetPos);
    // 0x389BFC (C1 and C2 aliases)
    ~CWidgetWager() override {} // 0x38A8BC (D0 only)

    void Draw() override;           // 0x389D40, slot 5
    char const* GetName() override { return "Wager"; }
    // 0x38A8E0, slot 2
    void RenderRowText(uint16* pGxtTop, uint16* pGxtBottom,
                       CRect rectCell, int32 nColorIndex,
                       float fAlpha); // 0x38A52C
    void RenderTitleText(CRect rectCell, float fAlpha);
    // 0x38A6C0
    void SetWidgetInfo2(int32 nValue0, int32 nValue1,
                        int32 nValue2, int32 nValue3,
                        char* pszText0, char* pszText1) override;
    // 0x38A7EC, slot 32
    void SetWidgetValue(float value) override {
        m_bExtraCell = (value == 1.0f);
    } // 0x38A8EC, slot 28
    void Update() override; // 0x389D1C, slot 33
};
VALIDATE_SIZE(CWidgetWager, 0x558);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetWager, m_szTitle, 0xA4);
VALIDATE_OFFSET(CWidgetWager, m_DataCell, 0x124);
VALIDATE_OFFSET(CWidgetWager, m_bExtraCell, 0x554);
#pragma GCC diagnostic pop
