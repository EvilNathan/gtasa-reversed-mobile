#pragma once

#include "WidgetWager.h" // CWidget base + SDataCell (canonical
                         // copies; do not redefine SDataCell)

// CWidgetRaceResults — FrontEnd/WidgetRaceResults.cpp in the
// original (DWARF WidgetRaceResults.h:15, byte_size 0x660,
// vtable 0x8294A8). All 8 ledger symbols (C1/C2 share
// 0x37EDBC) reimplemented in WidgetRaceResults.cpp from the
// arm64 disassembly at 0x37EDBC..0x37F71C of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Members are public here so VALIDATE_OFFSET and the host
// test can name them (layout/mangling unaffected).
// m_DataCell sits at 0xA4, inside the base class tail
// padding (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): SDataCell (DWARF
// Widget.h:83) still lives in HUD/WidgetWager.h, so that
// header is included for it until it moves to the canonical
// HUD/Widget.h. HUD/Font.h and HUD/TouchInterface.h carry
// their own CRGBA/CRect/CSprite2d copies and cannot be
// included next to HUD/Widget.h; the CFont methods Widget.h
// lacks are reached through asm-labelled externals in
// WidgetRaceResults.cpp (same pattern as WidgetWager.cpp).
// The destructor and GetName are inline in the original
// (weak symbols 0x37F6EC D0 / 0x37F710, TERAMATI; no D1/D2
// symbol), so they are inline here too.

class CWidgetRaceResults : public CWidget {
public:
    SDataCell m_DataCell[5]; // 0x0A4
    char m_szTitle[128];     // 0x5E0

    CWidgetRaceResults(char const* pszSprite,
                       WidgetPosition const& widgetPos);
    // 0x37EDBC (C1 and C2 aliases)
    ~CWidgetRaceResults() override {} // 0x37F6EC (D0 only)

    void Draw() override; // 0x37EE78, slot 5
    char const* GetName() override { return "Race Results"; }
    // 0x37F710, slot 2
    void RenderTitleText(CRect rectCell, float fAlpha);
    // 0x37F4EC
    void SetWidgetInfo2(int32 nValue0, int32 nValue1,
                        int32 nValue2, int32 nValue3,
                        char* pszText0, char* pszText1) override;
    // 0x37F61C, slot 32
    void Update() override; // 0x37EE54, slot 33
};
VALIDATE_SIZE(CWidgetRaceResults, 0x660);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetRaceResults, m_DataCell, 0xA4);
VALIDATE_OFFSET(CWidgetRaceResults, m_szTitle, 0x5E0);
#pragma GCC diagnostic pop
