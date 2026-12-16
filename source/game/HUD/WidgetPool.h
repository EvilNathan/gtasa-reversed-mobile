#pragma once

#include "WidgetWager.h" // CWidget base + SDataCell (canonical
                         // copies; do not redefine SDataCell)

// CWidgetPool — FrontEnd/WidgetPool.cpp in the original
// (DWARF WidgetPool.h:15, byte_size 0x2C0, vtable 0x829380).
// All 7 ledger symbols (C1/C2 share 0x37E784) reimplemented
// in WidgetPool.cpp from the arm64 disassembly at
// 0x37E784..0x37EDBC of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device.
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
// WidgetPool.cpp (same pattern as WidgetRaceResults.cpp).
// The destructor and GetName are inline in the original
// (weak symbols 0x37ED8C D0 / 0x37EDB0, TERAMATI; no D1/D2
// symbol), so they are inline here too.

class CWidgetPool : public CWidget {
public:
    SDataCell m_DataCell[2]; // 0x0A4

    CWidgetPool(char const* pszSprite,
                WidgetPosition const& widgetPos);
    // 0x37E784 (C1 and C2 aliases)
    ~CWidgetPool() override {} // 0x37ED8C (D0 only)

    void Draw() override; // 0x37E804, slot 5
    char const* GetName() override { return "Pool"; }
    // 0x37EDB0, slot 2
    void SetWidgetInfo2(int32 nValue0, int32 nValue1,
                        int32 nValue2, int32 nValue3,
                        char* pszText0, char* pszText1) override;
    // 0x37ECD4, slot 32
    void Update() override; // 0x37E7E0, slot 33
};
VALIDATE_SIZE(CWidgetPool, 0x2C0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetPool, m_DataCell, 0xA4);
#pragma GCC diagnostic pop
