#pragma once

#include "WidgetWager.h" // CWidget base + SDataCell (canonical
                         // copies; do not redefine SDataCell)

// CWidgetHorseResults — FrontEnd/WidgetHorseResults.cpp in the
// original (DWARF WidgetHorseResults.h:15, byte_size 0x7F8,
// vtable 0x828A28). All 7 ledger symbols (C1/C2 share
// 0x3781FC) reimplemented in WidgetHorseResults.cpp from the
// arm64 disassembly at 0x3781FC..0x378C34 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. The
// only member is m_DataCell[7] at 0xA4, inside the base class
// tail padding (TERAMATI); there is no title string. Members
// are public here so VALIDATE_OFFSET and the host test can
// name them (layout/mangling unaffected).
//
// NOTE (integration/dedupe, coordinator): SDataCell (DWARF
// Widget.h:83) still lives in HUD/WidgetWager.h, so that
// header is included for it until it moves to the canonical
// HUD/Widget.h. HUD/Font.h and HUD/TouchInterface.h carry
// their own CRGBA/CRect/CSprite2d copies and cannot be
// included next to HUD/Widget.h; the CFont methods Widget.h
// lacks are reached through asm-labelled externals in
// WidgetHorseResults.cpp (same pattern as WidgetRaceResults).
// The destructor and GetName are inline in the original
// (weak symbols 0x378C04 D0 / 0x378C28, TERAMATI; no D1/D2
// symbol), so they are inline here too.

class CWidgetHorseResults : public CWidget {
public:
    SDataCell m_DataCell[7]; // 0x0A4

    CWidgetHorseResults(char const* pszSprite,
                        WidgetPosition const& widgetPos);
    // 0x3781FC (C1 and C2 aliases)
    ~CWidgetHorseResults() override {} // 0x378C04 (D0 only)

    void Draw() override; // 0x3782D8, slot 5
    char const* GetName() override { return "Horse Results"; }
    // 0x378C28, slot 2
    void SetWidgetInfo2(int32 nValue0, int32 nValue1,
                        int32 nValue2, int32 nValue3,
                        char* pszText0, char* pszText1) override;
    // 0x378B34, slot 32
    void Update() override; // 0x3782B4, slot 33
};
VALIDATE_SIZE(CWidgetHorseResults, 0x7F8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetHorseResults, m_DataCell, 0xA4);
#pragma GCC diagnostic pop
